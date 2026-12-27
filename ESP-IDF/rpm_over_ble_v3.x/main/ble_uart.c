/*
 * The Nordic UART service on the NimBLE stack. See ble_uart.h.
 *
 * ESP-IDF port of "RejsaCAN v3.x - ESP32-S3 - read rpm over BLE/ble_uart.h"
 * by Magnus Thomé, https://github.com/MagnusThome/RejsaCAN-ESP32
 */

#include "ble_uart.h"

#include <stdio.h>
#include <string.h>
#include "esp_check.h"
#include "host/ble_hs.h"
#include "host/util/util.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "nvs_flash.h"
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"

static const char *TAG = "ble";

// The UUIDs are written with their last byte first
// 6E400001-B5A3-F393-E0A9-E50E24DCCA9E
static const ble_uuid128_t SERVICE_UUID = BLE_UUID128_INIT(
    0x9E, 0xCA, 0xDC, 0x24, 0x0E, 0xE5, 0xA9, 0xE0, 0x93, 0xF3, 0xA3, 0xB5, 0x01, 0x00, 0x40, 0x6E);
// 6E400002-..., from the phone to the board
static const ble_uuid128_t RX_UUID = BLE_UUID128_INIT(
    0x9E, 0xCA, 0xDC, 0x24, 0x0E, 0xE5, 0xA9, 0xE0, 0x93, 0xF3, 0xA3, 0xB5, 0x02, 0x00, 0x40, 0x6E);
// 6E400003-..., from the board to the phone
static const ble_uuid128_t TX_UUID = BLE_UUID128_INIT(
    0x9E, 0xCA, 0xDC, 0x24, 0x0E, 0xE5, 0xA9, 0xE0, 0x93, 0xF3, 0xA3, 0xB5, 0x03, 0x00, 0x40, 0x6E);

static uint8_t s_address_type;
static uint16_t s_tx_handle;
static volatile uint16_t s_connection = BLE_HS_CONN_HANDLE_NONE;
static volatile bool s_subscribed;

static void advertise(void);

static int on_access(uint16_t connection, uint16_t attribute, struct ble_gatt_access_ctxt *context, void *arg)
{
    if (context->op != BLE_GATT_ACCESS_OP_WRITE_CHR) {
        return BLE_ATT_ERR_UNLIKELY;
    }
    char text[128];
    uint16_t length = 0;
    ble_hs_mbuf_to_flat(context->om, text, sizeof(text), &length);
    if (length > 0) {
        printf("Received Value: %.*s\n", length, text);
    }
    return 0;
}

static const struct ble_gatt_svc_def SERVICES[] = {
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = &SERVICE_UUID.u,
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = &TX_UUID.u,
                .access_cb = on_access,
                .val_handle = &s_tx_handle,
                .flags = BLE_GATT_CHR_F_NOTIFY,
            },
            {
                .uuid = &RX_UUID.u,
                .access_cb = on_access,
                .flags = BLE_GATT_CHR_F_WRITE,
            },
            {0},
        },
    },
    {0},
};

static int on_gap_event(struct ble_gap_event *event, void *arg)
{
    switch (event->type) {
    case BLE_GAP_EVENT_CONNECT:
        if (event->connect.status == 0) {
            s_subscribed = false;
            s_connection = event->connect.conn_handle;
            printf("Connected\n");
        } else {
            advertise();
        }
        break;
    case BLE_GAP_EVENT_DISCONNECT:
        s_connection = BLE_HS_CONN_HANDLE_NONE;
        s_subscribed = false;
        advertise();
        printf("Disconnected. Restarted advertising...\n");
        break;
    case BLE_GAP_EVENT_SUBSCRIBE:
        if (event->subscribe.attr_handle == s_tx_handle) {
            s_subscribed = event->subscribe.cur_notify;
        }
        break;
    case BLE_GAP_EVENT_ADV_COMPLETE:
        advertise();
        break;
    default:
        break;
    }
    return 0;
}

static void advertise(void)
{
    const char *name = ble_svc_gap_device_name();
    const struct ble_hs_adv_fields fields = {
        .flags = BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP,
        .name = (const uint8_t *)name,
        .name_len = strlen(name),
        .name_is_complete = 1,
    };
    // The service does not fit next to the name, so it goes in the scan response
    const struct ble_hs_adv_fields scan_response = {
        .uuids128 = &SERVICE_UUID,
        .num_uuids128 = 1,
        .uuids128_is_complete = 1,
    };
    const struct ble_gap_adv_params parameters = {
        .conn_mode = BLE_GAP_CONN_MODE_UND,
        .disc_mode = BLE_GAP_DISC_MODE_GEN,
    };
    int error = ble_gap_adv_set_fields(&fields);
    if (error == 0) {
        error = ble_gap_adv_rsp_set_fields(&scan_response);
    }
    if (error == 0) {
        error = ble_gap_adv_start(s_address_type, NULL, BLE_HS_FOREVER, &parameters, on_gap_event, NULL);
    }
    if (error != 0) {
        ESP_LOGE(TAG, "Advertising did not start, error %d", error);
    }
}

static void on_sync(void)
{
    int error = ble_hs_util_ensure_addr(0);
    if (error == 0) {
        error = ble_hs_id_infer_auto(0, &s_address_type);
    }
    if (error != 0) {
        ESP_LOGE(TAG, "No Bluetooth address, error %d", error);
        return;
    }
    advertise();
    printf("Started advertising...\n");
}

static void host_task(void *arg)
{
    nimble_port_run();
    nimble_port_freertos_deinit();
}

esp_err_t ble_uart_start(const char *device_name)
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_RETURN_ON_ERROR(nvs_flash_erase(), TAG, "Flash");
        err = nvs_flash_init();
    }
    ESP_RETURN_ON_ERROR(err, TAG, "Flash");
    ESP_RETURN_ON_ERROR(nimble_port_init(), TAG, "NimBLE");

    ble_hs_cfg.sync_cb = on_sync;
    ble_svc_gap_init();
    ble_svc_gatt_init();
    ESP_RETURN_ON_FALSE(ble_gatts_count_cfg(SERVICES) == 0 && ble_gatts_add_svcs(SERVICES) == 0,
                        ESP_FAIL, TAG, "Service not accepted");
    ESP_RETURN_ON_FALSE(ble_svc_gap_device_name_set(device_name) == 0, ESP_FAIL, TAG, "Name not accepted");
    nimble_port_freertos_init(host_task);
    return ESP_OK;
}

void ble_uart_send(uint16_t value)
{
    if (s_connection == BLE_HS_CONN_HANDLE_NONE || !s_subscribed) {
        return;
    }
    char text[16];
    const int length = snprintf(text, sizeof(text), "%u\n", value);
    struct os_mbuf *message = ble_hs_mbuf_from_flat(text, length);
    if (message != NULL && ble_gatts_notify_custom(s_connection, s_tx_handle, message) == 0) {
        printf("BLE sent: %u\n", value);
    }
}
