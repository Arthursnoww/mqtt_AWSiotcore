#include <string.h>
#include <ctype.h>
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_wifi.h"
#include "nvs_flash.h"
#include "mqtt_client.h"
#include "driver/gpio.h"
#include "esp_system.h"   

/* ========= CONFIG RÁPIDA ========= */
// Wi-Fi
#define WIFI_SSID  "-----------------"
#define WIFI_PASS  "--------------"

// Tópicos
#define MQTT_TOPIC_CMD       "esp32/cmd"       // ON/OFF para LED
#define MQTT_TOPIC_STATUS    "esp32/status"    // status do LED {"led":0/1}
#define MQTT_TOPIC_GATEWAY   "esp32/dados"  // 

// LED (onboard: GPIO2)
#define LED_GPIO        2
#define LED_ACTIVE_HIGH 1

// --- AWS IoT ---
#define MQTT_BROKER_URI "-----------------------------------------------"
#define USE_AWS_IOT 1

#if USE_AWS_IOT
static const char AWS_ROOT_CA[] =
"-----BEGIN CERTIFICATE-----\n"
"MIIDQTCCAimgAwIBAgITBmyfz5m/jAo54vB4ikPmljZbyjANBgkqhkiG9w0BAQsF\n"
"ADA5MQswCQYDVQQGEwJVUzEPMA0GA1UEChMGQW1hem9uMRkwFwYDVQQDExBBbWF6\n"
"b24gUm9vdCBDQSAxMB4XDTE1MDUyNjAwMDAwMFoXDTM4MDExNzAwMDAwMFowOTEL\n"
"MAkGA1UEBhMCVVMxDzANBgNVBAoTBkFtYXpvbjEZMBcGA1UEAxMQQW1hem9uIFJv\n"
"b3QgQ0EgMTCCASIwDQYJKoZIhvcNAQEBBQADggEPADCCAQoCggEBALJ4gHHKeNXj\n"
"ca9HgFB0fW7Y14h29Jlo91ghYPl0hAEvrAIthtOgQ3pOsqTQNroBvo3bSMgHFzZM\n"
"9O6II8c+6zf1tRn4SWiw3te5djgdYZ6k/oI2peVKVuRF4fn9tBb6dNqcmzU5L/qw\n"
"IFAGbHrQgLKm+a/sRxmPUDgH3KKHOVj4utWp+UhnMJbulHheb4mjUcAwhmahRWa6\n"
"VOujw5H5SNz/0egwLX0tdHA114gk957EWW67c4cX8jJGKLhD+rcdqsq08p8kDi1L\n"
"93FcXmn/6pUCyziKrlA4b9v7LWIbxcceVOF34GfID5yHI9Y/QCB/IIDEgEw+OyQm\n"
"jgSubJrIqg0CAwEAAaNCMEAwDwYDVR0TAQH/BAUwAwEB/zAOBgNVHQ8BAf8EBAMC\n"
"AYYwHQYDVR0OBBYEFIQYzIU07LwMlJQuCFmcx7IQTgoIMA0GCSqGSIb3DQEBCwUA\n"
"A4IBAQCY8jdaQZChGsV2USggNiMOruYou6r4lK5IpDB/G/wkjUu0yKGX9rbxenDI\n"
"U5PMCCjjmCXPI6T53iHTfIUJrU6adTrCC2qJeHZERxhlbI1Bjjt/msv0tadQ1wUs\n"
"N+gDS63pYaACbvXy8MWy7Vu33PqUXHeeE6V/Uq2V8viTO96LXFvKWlJbYK8U90vv\n"
"o/ufQJVtMVT8QtPHRh8jrdkPSHCa2XV4cdFyQzR1bldZwgJcJmApzyMZFo6IQ6XU\n"
"5MsI+yMRQ+hDKXJioaldXgjUkK642M4UwtBV8ob2xJNDd2ZhwLnoQdeXeGADbkpy\n"
"rqXRfboQnoZsG4q5WTP468SQvvG5\n"
"-----END CERTIFICATE-----\n";

static const char AWS_CLIENT_CERT[] =
"-----BEGIN CERTIFICATE-----\n"
"MIIDWTCCAkGgAwIBAgIUVEOYv6L/0izfDYhY6E0EgS7fVSUwDQYJKoZIhvcNAQEL\n"
"BQAwTTFLMEkGA1UECwxCQW1hem9uIFdlYiBTZXJ2aWNlcyBPPUFtYXpvbi5jb20g\n"
"SW5jLiBMPVNlYXR0bGUgU1Q9V2FzaGluZ3RvbiBDPVVTMB4XDTI1MTAxMDE4MDQz\n"
"OFoXDTQ5MTIzMTIzNTk1OVowHjEcMBoGA1UEAwwTQVdTIElvVCBDZXJ0aWZpY2F0\n"
"ZTCCASIwDQYJKoZIhvcNAQEBBQADggEPADCCAQoCggEBAOpxCpdnMc90ytsY52oX\n"
"bZncH5VrxmLrwUbi+DFHDGspxx8lQjo/aUmvcgNR02OpfflbRilGUlQC3ZIm2wnz\n"
"mhTd+8lqX93Xw/LVamJ2a5+P8JHeqxoYYRxnA9eUPhQgegIjMKdKNZsPLjTZ8pSp\n"
"3A9o9PTMJhSG7MRIaQfFleajafMgCY0RR5c/e3DCkf2ib3dsoRRcfQAS04Vs53BR\n"
"L8TrspOkG8wYmBV+dWN7tx8VH8ddL4QavDL639bI2FWZ7N1TRr+h+BQhT+ubmEQQ\n"
"3Jn/MRmI2mCgKz4WOF2CJOfxbEyOZSW/NXjfVWWaVCRxz8/hxOV3NkY8ch7JbwZW\n"
"dg8CAwEAAaNgMF4wHwYDVR0jBBgwFoAUbcjCYPr2UU6eN59uAmXaY2NqbNcwHQYD\n"
"VR0OBBYEFL3d9/WByfaZK1Kbl0tOj6l7JqBfMAwGA1UdEwEB/wQCMAAwDgYDVR0P\n"
"AQH/BAQDAgeAMA0GCSqGSIb3DQEBCwUAA4IBAQCPJb4i/snM23CW4OY1xTwBUck5\n"
"PqN9IraEVGFRLLU4wMIWYEOLf0loomTlDxZhBZz7J/TKjadXI3/ffCx+VPVju/2B\n"
"Dbfm41ldn4uDLp0afJ2CwnHcanXgdGWT1eg9+RDJY1b6QS3so4HgrSszXXCtQLw4\n"
"led0sc3JsyjAfk4CMZsXpNFz0dE+iaqHecn3DHlr49PLKVe89yeH0Fmb3zNo+u13\n"
"1QG5Donz0xQxveH2a0MQlgLzIzwfDwRMhWXaIPi+QpQmPuJWKQ9FRhtB6QRgdwIJ\n"
"46tCqYPjZhPGOHH0Pl2QBjqKWb4yDvJL3+96Da6lst79jycn8TqEPFkzJEP2\n"
"-----END CERTIFICATE-----\n";

static const char AWS_CLIENT_KEY[] =
"-----BEGIN RSA PRIVATE KEY-----\n"
"-------------------------------------------------------\n"
"...(sua chave permanece igual aqui)...\n"
"-----END RSA PRIVATE KEY-----\n";

#define MQTT_CLIENT_ID "doit32-led"
#endif

static const char *TAG = "MQTT_LED";
static EventGroupHandle_t s_wifi_event_group;
#define WIFI_CONNECTED_BIT BIT0
static esp_mqtt_client_handle_t s_mqtt = NULL;
static volatile bool s_led_on = false;

static void wifi_event_handler(void *arg, esp_event_base_t base, int32_t id, void *data){
    if (base==WIFI_EVENT && id==WIFI_EVENT_STA_START) esp_wifi_connect();
    else if (base==WIFI_EVENT && id==WIFI_EVENT_STA_DISCONNECTED){
        esp_wifi_connect();
        ESP_LOGW(TAG,"Wi-Fi caiu, reconectando...");
    }
    else if (base==IP_EVENT && id==IP_EVENT_STA_GOT_IP){
        xEventGroupSetBits(s_wifi_event_group, WIFI_CONNECTED_BIT);
        ESP_LOGI(TAG,"Wi-Fi OK");
    }
}
static void wifi_start(void){
    s_wifi_event_group = xEventGroupCreate();
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &wifi_event_handler, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &wifi_event_handler, NULL));
    wifi_config_t wc = { .sta = { .threshold.authmode = WIFI_AUTH_WPA2_PSK } };
    strncpy((char*)wc.sta.ssid, WIFI_SSID, sizeof(wc.sta.ssid));
    strncpy((char*)wc.sta.password, WIFI_PASS, sizeof(wc.sta.password));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wc));
    ESP_ERROR_CHECK(esp_wifi_start());
}

static void led_apply(bool on){
#if LED_ACTIVE_HIGH
    gpio_set_level(LED_GPIO, on?1:0);
#else
    gpio_set_level(LED_GPIO, on?0:1);
#endif
    s_led_on = on;
}
static void led_init(void){
    gpio_config_t io = { .pin_bit_mask = 1ULL<<LED_GPIO, .mode = GPIO_MODE_OUTPUT };
    gpio_config(&io);
    led_apply(false);
}

static void publish_status(void){
    char msg[48];
    snprintf(msg, sizeof(msg), "{\"led\":%d}", s_led_on?1:0);
    int mid = esp_mqtt_client_publish(s_mqtt, MQTT_TOPIC_STATUS, msg, 0, 1, 0);
    ESP_LOGI(TAG,"PUB [%s] mid=%d %s", MQTT_TOPIC_STATUS, mid, msg);
}

static esp_err_t mqtt_event_handler_cb(esp_mqtt_event_handle_t e){
    switch (e->event_id){
    case MQTT_EVENT_CONNECTED:
        ESP_LOGI(TAG,"MQTT conectado");
        esp_mqtt_client_subscribe(s_mqtt, MQTT_TOPIC_CMD, 1);
        publish_status();
        break;
    case MQTT_EVENT_DATA:{
        char topic[128]={0}, data[128]={0};
        memcpy(topic, e->topic, e->topic_len);
        memcpy(data,  e->data,  e->data_len);
        ESP_LOGI(TAG,"RECV [%s]: %s", topic, data);
        if (strcmp(topic, MQTT_TOPIC_CMD)==0){
            for (int i=0; data[i]; ++i) data[i]=(char)toupper((unsigned char)data[i]);
            if (strstr(data,"ON"))  { led_apply(true);  publish_status(); }
            if (strstr(data,"OFF")) { led_apply(false); publish_status(); }
        }
        break;}
    default: break;
    }
    return ESP_OK;
}
static void mqtt_event_handler(void *arg, esp_event_base_t base, int32_t id, void *data){
    mqtt_event_handler_cb((esp_mqtt_event_handle_t)data);
}
static void mqtt_start(void){
    esp_mqtt_client_config_t cfg = {
        .broker.address.uri = MQTT_BROKER_URI,
#if USE_AWS_IOT
        .broker.verification.certificate = AWS_ROOT_CA,
        .credentials.authentication.certificate = AWS_CLIENT_CERT,
        .credentials.authentication.key = AWS_CLIENT_KEY,
        .credentials.client_id = MQTT_CLIENT_ID,
        .session.keepalive = 30,
#endif
    };
    s_mqtt = esp_mqtt_client_init(&cfg);
    ESP_ERROR_CHECK(esp_mqtt_client_register_event(s_mqtt, ESP_EVENT_ANY_ID, mqtt_event_handler, NULL));
    ESP_ERROR_CHECK(esp_mqtt_client_start(s_mqtt));
}


static inline uint32_t urand32(void){ return random(); }
static float frand_range(float minv, float maxv){
    uint32_t r = urand32() & 0xFFFF;
    return minv + (maxv - minv) * ((float)r / 65535.0f);
}
static int irand_range(int minv, int maxv){ // inclusive
    uint32_t r = urand32() & 0xFFFF;
    return minv + (int)( ( (maxv - minv + 1) * (float)r ) / 65536.0f );
}

static void gateway_task(void *arg)
{
    const char *node = "n00";     
    char payload[64];

    xEventGroupWaitBits(s_wifi_event_group, WIFI_CONNECTED_BIT, pdFALSE, pdTRUE, portMAX_DELAY);
    vTaskDelay(pdMS_TO_TICKS(2000)); 

    while (1) {
        // simula leituras:
        float t = frand_range(25.0f, 26.0f);     // °C
        float h = frand_range(28.0f, 29.0f);     // %UR
        int   l = irand_range(2500, 2550);       // "lux" / contagem

        // monta no formato solicitado: /n00/t28.7/h29.0/l3045/
        snprintf(payload, sizeof(payload), "/%s/t%.1f/h%.1f/l%d/", node, t, h, l);

        // imprime no terminal
        ESP_LOGI("NRF24", "RX %s", payload);

        // publica no tópico /gateway/dados
        
            int mid = esp_mqtt_client_publish(s_mqtt, MQTT_TOPIC_GATEWAY, payload, 0, 1, 0);
            if (mid >= 0) {
                ESP_LOGI("GATEWAY","Publish OK, mid=%d -> %s", mid, payload);
            } else {
                ESP_LOGW("GATEWAY","Falha ao publicar (mid=%d)", mid);
            }
            
        

        vTaskDelay(pdMS_TO_TICKS(2000)); // 2 s
    }
}

static void publisher_task(void *arg){
    xEventGroupWaitBits(s_wifi_event_group, WIFI_CONNECTED_BIT, pdFALSE, pdTRUE, portMAX_DELAY);
    vTaskDelay(pdMS_TO_TICKS(1500));
    while (1){
        publish_status();
        vTaskDelay(pdMS_TO_TICKS(3000));
    }
}

/* -------- Main -------- */
void app_main(void){
    ESP_ERROR_CHECK(nvs_flash_init());
    led_init();
    wifi_start();
    mqtt_start();

    // publica status do LED periodicamente (pode remover se quiser)
    //xTaskCreatePinnedToCore(publisher_task, "pub_task", 4096, NULL, 5, NULL, tskNO_AFFINITY);

    // nova task de gateway que gera e publica o payload simulado
    xTaskCreatePinnedToCore(gateway_task, "gateway_task", 4096, NULL, 5, NULL, tskNO_AFFINITY);
}
