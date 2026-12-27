#include "rejsacan_can.h"

#include <string.h>
#include "esp_check.h"
#include "esp_idf_version.h"
#include "esp_log.h"
#include "esp_twai.h"
#include "esp_twai_onchip.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "rejsacan_board.h"

// The CAN hardware of the ESP32 and ESP32-S3 has faults that ESP-IDF works around in software. One of
// them makes a port that only listens disturb the bus when it sees an error. ESP-IDF v5 leaves the
// workarounds out when the "driver" component is not in the build, so CMakeLists.txt asks for it.
#if ESP_IDF_VERSION < ESP_IDF_VERSION_VAL(6, 0, 0) && !CONFIG_TWAI_ERRATA_FIX_LISTEN_ONLY_DOM
#error "Turn on TWAI_ERRATA_FIX_LISTEN_ONLY_DOM in menuconfig, or listening will disturb the CAN bus"
#endif

#define TX_QUEUE 8
// The driver keeps pointers to the frames it has queued, not copies. At most TX_QUEUE frames
// wait and one is being sent, and they go out in order, so with two more slots than TX_QUEUE
// the slot that is used next is always one that the driver is done with.
#define TX_SLOTS (TX_QUEUE + 2)

static const char *TAG = "can";

static twai_node_handle_t s_node;
static QueueHandle_t s_rx_queue;
static SemaphoreHandle_t s_tx_mutex;
static portMUX_TYPE s_tx_lock = portMUX_INITIALIZER_UNLOCKED;
static BaseType_t s_core;
static TaskHandle_t s_recovery_task;
static volatile uint32_t s_lost;

static struct {
    twai_frame_t frame;
    uint8_t data[8];
} s_tx[TX_SLOTS];
static unsigned s_tx_next;

static bool on_rx_done(twai_node_handle_t node, const twai_rx_done_event_data_t *event, void *context)
{
    can_frame_t frame = {0};
    twai_frame_t received = {
        .buffer = frame.data,
        .buffer_len = sizeof(frame.data),
    };
    if (twai_node_receive_from_isr(node, &received) != ESP_OK) {
        return false;
    }
    frame.id = received.header.id;
    frame.extended = received.header.ide;
    frame.remote = received.header.rtr;
    frame.length = received.header.dlc > 8 ? 8 : received.header.dlc;

    BaseType_t woken = pdFALSE;
    if (xQueueSendFromISR(s_rx_queue, &frame, &woken) != pdTRUE) {
        s_lost = s_lost + 1;
    }
    return woken == pdTRUE;
}

static bool on_state_change(twai_node_handle_t node, const twai_state_change_event_data_t *event, void *context)
{
    BaseType_t woken = pdFALSE;
    if (event->new_sta == TWAI_ERROR_BUS_OFF) {
        vTaskNotifyGiveFromISR(s_recovery_task, &woken);
    }
    return woken == pdTRUE;
}

// After too many errors the CAN hardware disconnects itself (bus-off). Ask it to come back.
static void recovery_task(void *arg)
{
    while (true) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        ESP_LOGW(TAG, "Bus-off after too many errors, reconnecting. Check the wiring and the bus speed");
        twai_node_status_t status = {.state = TWAI_ERROR_BUS_OFF};
        while (status.state == TWAI_ERROR_BUS_OFF) {
            vTaskDelay(pdMS_TO_TICKS(200));
            twai_node_recover(s_node);
            vTaskDelay(pdMS_TO_TICKS(50));
            if (twai_node_get_info(s_node, &status, NULL) != ESP_OK) {
                break;
            }
        }
    }
}

esp_err_t rejsacan_can_start(const rejsacan_can_config_t *config)
{
    // Low = high speed mode. Boards before v3.2 have this fixed by a resistor
    board_output(BOARD_CAN_RS, 0);

    s_rx_queue = xQueueCreate(config->rx_queue ? config->rx_queue : 64, sizeof(can_frame_t));
    s_tx_mutex = xSemaphoreCreateMutex();
    ESP_RETURN_ON_FALSE(s_rx_queue && s_tx_mutex, ESP_ERR_NO_MEM, TAG, "Out of memory");
    ESP_RETURN_ON_FALSE(xTaskCreate(recovery_task, "can_recovery", 3072, NULL, 5, &s_recovery_task) == pdPASS,
                        ESP_ERR_NO_MEM, TAG, "Out of memory");

    const twai_onchip_node_config_t node_config = {
        .io_cfg = {
            .tx = BOARD_CAN_TX,
            .rx = BOARD_CAN_RX,
            .quanta_clk_out = GPIO_NUM_NC,
            .bus_off_indicator = GPIO_NUM_NC,
        },
        .bit_timing = {
            .bitrate = config->bitrate ? config->bitrate : 500000,
            .sp_permill = 800,      // Same 80 % sample point as in the Arduino library
        },
        .fail_retry_cnt = -1,       // Keep trying until somebody acknowledges, like the Arduino library
        .tx_queue_depth = TX_QUEUE,
        .flags = {
            .enable_listen_only = config->listen_only,
        },
    };
    s_core = xPortGetCoreID();      // The CAN interrupt will be on this core
    ESP_RETURN_ON_ERROR(twai_new_node_onchip(&node_config, &s_node), TAG, "No CAN port");

    if (config->only_one_id) {
        const twai_mask_filter_config_t filter = {
            .id = config->id,
            .mask = TWAI_STD_ID_MASK,
        };
        ESP_RETURN_ON_ERROR(twai_node_config_mask_filter(s_node, 0, &filter), TAG, "Filter not accepted");
    }

    const twai_event_callbacks_t callbacks = {
        .on_rx_done = on_rx_done,
        .on_state_change = on_state_change,
    };
    ESP_RETURN_ON_ERROR(twai_node_register_event_callbacks(s_node, &callbacks, NULL), TAG, "Callbacks not accepted");
    return twai_node_enable(s_node);
}

static esp_err_t send_now(const twai_frame_t *frame)
{
    twai_node_status_t status;
    ESP_RETURN_ON_ERROR(twai_node_get_info(s_node, &status, NULL), TAG, "No status");
    if (status.state == TWAI_ERROR_BUS_OFF) {
        return ESP_ERR_INVALID_STATE;
    }
    if (status.tx_queue_remaining == 0) {
        return ESP_ERR_TIMEOUT;
    }
    // The driver starts the hardware first and only then notes that it is sending. If the CAN
    // interrupt comes in between, the driver on the ESP32 later stops the whole program with
    // "assert failed: _node_isr_main". Interrupts are off for these few microseconds to prevent that.
    // It works only on the core that has the CAN interrupt.
    esp_err_t err = ESP_ERR_INVALID_STATE;
    portENTER_CRITICAL(&s_tx_lock);
    if (xPortGetCoreID() == s_core) {
        err = twai_node_transmit(s_node, frame, 0);
    }
    portEXIT_CRITICAL(&s_tx_lock);
    return err;
}

esp_err_t rejsacan_can_send(const can_frame_t *frame, uint32_t timeout_ms)
{
    if (frame->length > 8) {
        return ESP_ERR_INVALID_ARG;
    }
    xSemaphoreTake(s_tx_mutex, portMAX_DELAY);
    twai_frame_t *tx = &s_tx[s_tx_next].frame;
    memset(tx, 0, sizeof(*tx));
    memcpy(s_tx[s_tx_next].data, frame->data, sizeof(frame->data));
    tx->header.id = frame->id;
    tx->header.ide = frame->extended;
    tx->header.rtr = frame->remote;
    tx->header.dlc = frame->length;
    tx->buffer = s_tx[s_tx_next].data;
    tx->buffer_len = frame->remote ? 0 : frame->length;

    const uint32_t start = board_millis();
    esp_err_t err = send_now(tx);
    while (err == ESP_ERR_TIMEOUT && board_millis() - start < timeout_ms) {
        vTaskDelay(1);
        err = send_now(tx);
    }
    if (err == ESP_OK) {
        s_tx_next = (s_tx_next + 1) % TX_SLOTS;
    }
    xSemaphoreGive(s_tx_mutex);
    return err;
}

bool rejsacan_can_receive(can_frame_t *frame, uint32_t timeout_ms)
{
    return xQueueReceive(s_rx_queue, frame, pdMS_TO_TICKS(timeout_ms)) == pdTRUE;
}

uint32_t rejsacan_can_lost(void)
{
    return s_lost;
}
