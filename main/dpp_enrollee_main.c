#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "nvs_flash.h"
#include "driver/gpio.h"

// ======================= НАЛАШТУВАННЯ =======================
#define WIFI_SSID       "ESP32_Hidden"
#define WIFI_PASS       "12345678"
#define WIFI_CHANNEL    13
#define MAX_STA_CONN    4
#define LED_GPIO        38              // GPIO світлодіода на ESP32-S3 DevKitC
// ============================================================

static int sta_count = 0;   // кількість підключених клієнтів

static void wifi_event_handler(void* arg, esp_event_base_t event_base,
                               int32_t event_id, void* event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_AP_STACONNECTED) {
        sta_count++;
    } 
    else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_AP_STADISCONNECTED) {
        if (sta_count > 0) sta_count--;
    }
}

// Завдання для блимання світлодіода
void led_task(void *pvParameter)
{
    while (1) {
        if (sta_count > 0) {
            gpio_set_level(LED_GPIO, 1);
            vTaskDelay(pdMS_TO_TICKS(100));   // 100 мс увімкнено
            gpio_set_level(LED_GPIO, 0);
            vTaskDelay(pdMS_TO_TICKS(100));   // 100 мс вимкнено
        } else {
            gpio_set_level(LED_GPIO, 0);      // постійно вимкнено
            vTaskDelay(pdMS_TO_TICKS(200));   // чекати, щоб не грузити CPU
        }
    }
}

void app_main(void)
{
    // LED
    gpio_reset_pin(LED_GPIO);
    gpio_set_direction(LED_GPIO, GPIO_MODE_OUTPUT);
    gpio_set_level(LED_GPIO, 0);

    // Ініціалізація WiFi
    nvs_flash_init();
    esp_netif_init();
    esp_event_loop_create_default();
    esp_netif_create_default_wifi_ap();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    esp_wifi_init(&cfg);

    // 🔧 Додаємо конфігурацію країни для доступу до каналів 12–13
    wifi_country_t country = {
        .cc = "CN",
        .schan = 1,
        .nchan = 13,
        .policy = WIFI_COUNTRY_POLICY_MANUAL,
    };
    esp_wifi_set_country(&country);

    esp_event_handler_instance_t instance_any_id;
    esp_event_handler_instance_register(WIFI_EVENT,
                                        ESP_EVENT_ANY_ID,
                                        &wifi_event_handler,
                                        NULL,
                                        &instance_any_id);

    wifi_config_t wifi_config = {
        .ap = {
            .ssid = WIFI_SSID,
            .ssid_len = strlen(WIFI_SSID),
            .password = WIFI_PASS,
            .channel = WIFI_CHANNEL,
            .max_connection = MAX_STA_CONN,
            .authmode = WIFI_AUTH_WPA_WPA2_PSK,
            .ssid_hidden = 1
        },
    };

    if (strlen(WIFI_PASS) == 0) {
        wifi_config.ap.authmode = WIFI_AUTH_OPEN;
    }

    esp_wifi_set_mode(WIFI_MODE_AP);
    esp_wifi_set_config(WIFI_IF_AP, &wifi_config);
    esp_wifi_start();

    // Стартуємо завдання блимання LED
    xTaskCreate(&led_task, "led_task", 2048, NULL, 5, NULL);
}
