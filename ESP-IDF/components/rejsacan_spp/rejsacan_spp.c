#include "rejsacan_spp.h"

#include <inttypes.h>
#include "esp_bt.h"
#include "esp_bt_device.h"
#include "esp_bt_main.h"
#include "esp_check.h"
#include "esp_gap_bt_api.h"
#include "esp_log.h"
#include "esp_spp_api.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/stream_buffer.h"
#include "freertos/task.h"
#include "nvs_flash.h"

#define BUFFER_BYTES    8192
#define CHUNK_BYTES     512

#define CONNECTED       BIT0    // Somebody has opened the serial port
#define MAY_WRITE       BIT1    // The last chunk was taken and the link is not congested

static const char *TAG = "bluetooth";

static const char *s_name;
static StreamBufferHandle_t s_buffer;
static EventGroupHandle_t s_state;
static volatile uint32_t s_handle;

static void spp_callback(esp_spp_cb_event_t event, esp_spp_cb_param_t *param)
{
    switch (event) {
    case ESP_SPP_INIT_EVT:
        esp_spp_start_srv(ESP_SPP_SEC_NONE, ESP_SPP_ROLE_SLAVE, 0, s_name);
        break;
    case ESP_SPP_START_EVT:
        esp_bt_gap_set_scan_mode(ESP_BT_CONNECTABLE, ESP_BT_GENERAL_DISCOVERABLE);
        ESP_LOGI(TAG, "Ready, look for \"%s\"", s_name);
        break;
    case ESP_SPP_SRV_OPEN_EVT:
        if (param->srv_open.status == ESP_SPP_SUCCESS) {
            s_handle = param->srv_open.handle;
            xEventGroupSetBits(s_state, CONNECTED | MAY_WRITE);
            ESP_LOGI(TAG, "Connected");
        }
        break;
    case ESP_SPP_CLOSE_EVT:
        if (param->close.handle == s_handle) {
            xEventGroupClearBits(s_state, CONNECTED | MAY_WRITE);
            ESP_LOGI(TAG, "Disconnected");
        }
        break;
    case ESP_SPP_WRITE_EVT:
        if (!param->write.cong) {
            xEventGroupSetBits(s_state, MAY_WRITE);
        }
        break;
    case ESP_SPP_CONG_EVT:
        if (!param->cong.cong) {
            xEventGroupSetBits(s_state, MAY_WRITE);
        }
        break;
    default:
        break;
    }
}

static void gap_callback(esp_bt_gap_cb_event_t event, esp_bt_gap_cb_param_t *param)
{
    switch (event) {
    case ESP_BT_GAP_CFM_REQ_EVT:
        esp_bt_gap_ssp_confirm_reply(param->cfm_req.bda, true);
        break;
    case ESP_BT_GAP_AUTH_CMPL_EVT:
        ESP_LOGI(TAG, "Pairing %s", param->auth_cmpl.stat == ESP_BT_STATUS_SUCCESS ? "done" : "failed");
        break;
    default:
        break;
    }
}

// Moves the bytes from the buffer to the radio, one chunk at a time
static void sender_task(void *arg)
{
    static uint8_t chunk[CHUNK_BYTES];
    while (true) {
        xEventGroupWaitBits(s_state, CONNECTED | MAY_WRITE, pdFALSE, pdTRUE, portMAX_DELAY);
        const size_t length = xStreamBufferReceive(s_buffer, chunk, sizeof(chunk), pdMS_TO_TICKS(100));
        if (length > 0 && (xEventGroupGetBits(s_state) & CONNECTED)) {
            xEventGroupClearBits(s_state, MAY_WRITE);
            if (esp_spp_write(s_handle, length, chunk) != ESP_OK) {
                xEventGroupSetBits(s_state, MAY_WRITE);
            }
        }
    }
}

esp_err_t rejsacan_spp_start(const char *device_name)
{
    s_name = device_name;
    s_state = xEventGroupCreate();
    s_buffer = xStreamBufferCreate(BUFFER_BYTES, 1);
    ESP_RETURN_ON_FALSE(s_state && s_buffer, ESP_ERR_NO_MEM, TAG, "Out of memory");
    ESP_RETURN_ON_FALSE(xTaskCreate(sender_task, "spp_sender", 3072, NULL, 5, NULL) == pdPASS,
                        ESP_ERR_NO_MEM, TAG, "Out of memory");

    // Bluetooth keeps the keys of paired devices in flash
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_RETURN_ON_ERROR(nvs_flash_erase(), TAG, "Flash");
        err = nvs_flash_init();
    }
    ESP_RETURN_ON_ERROR(err, TAG, "Flash");

    ESP_RETURN_ON_ERROR(esp_bt_controller_mem_release(ESP_BT_MODE_BLE), TAG, "Controller memory");
    esp_bt_controller_config_t controller = BT_CONTROLLER_INIT_CONFIG_DEFAULT();
    ESP_RETURN_ON_ERROR(esp_bt_controller_init(&controller), TAG, "Controller");
    ESP_RETURN_ON_ERROR(esp_bt_controller_enable(ESP_BT_MODE_CLASSIC_BT), TAG, "Controller");
    ESP_RETURN_ON_ERROR(esp_bluedroid_init(), TAG, "Bluedroid");
    ESP_RETURN_ON_ERROR(esp_bluedroid_enable(), TAG, "Bluedroid");

    ESP_RETURN_ON_ERROR(esp_bt_gap_register_callback(gap_callback), TAG, "Pairing");
    esp_bt_io_cap_t no_screen_or_keys = ESP_BT_IO_CAP_NONE;
    ESP_RETURN_ON_ERROR(esp_bt_gap_set_security_param(ESP_BT_SP_IOCAP_MODE, &no_screen_or_keys, sizeof(uint8_t)),
                        TAG, "Pairing");
    ESP_RETURN_ON_ERROR(esp_bt_gap_set_device_name(device_name), TAG, "Name");

    ESP_RETURN_ON_ERROR(esp_spp_register_callback(spp_callback), TAG, "Serial port");
    const esp_spp_cfg_t spp = {
        .mode = ESP_SPP_MODE_CB,
        .enable_l2cap_ertm = true,
    };
    return esp_spp_enhanced_init(&spp);
}

bool rejsacan_spp_write(const char *data, size_t length)
{
    if (s_state == NULL || !(xEventGroupGetBits(s_state) & CONNECTED)) {
        return true;
    }
    if (xStreamBufferSpacesAvailable(s_buffer) < length) {
        return false;
    }
    xStreamBufferSend(s_buffer, data, length, 0);
    return true;
}
