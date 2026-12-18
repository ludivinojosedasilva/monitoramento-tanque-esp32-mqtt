#include "WIFI.h"
#include <stdio.h>
#include <string.h>

#include "esp_wifi.h"
#include "esp_netif.h"
#include "esp_err.h"
#include "nvs_flash.h"

#define WIFI_CONECTADO BIT0
#define WIFI_FALHOU BIT1

WIFI::WIFI(const char* rede, const char* password)
{
    ssid = rede;
    senha = password;
    eventos = nullptr;
    tentativas = 0;
}

void WIFI::tratarEvento(
    void* arg,
    esp_event_base_t base,
    int32_t id,
    void* dados)
{
    WIFI* wifi = static_cast<WIFI*>(arg);

    if (base == WIFI_EVENT &&
        id == WIFI_EVENT_STA_START)
    {
        esp_wifi_connect();
    }
    else if (base == WIFI_EVENT &&
             id == WIFI_EVENT_STA_DISCONNECTED)
    {
        xEventGroupClearBits(
            wifi->eventos, WIFI_CONECTADO);

        if (wifi->tentativas < 5)
        {
            wifi->tentativas++;

            printf("Tentando conectar: %d/5\n",
                   wifi->tentativas);

            esp_wifi_connect();
        }
        else
        {
            xEventGroupSetBits(
                wifi->eventos, WIFI_FALHOU);

            printf("Falha na conexao WiFi\n");
        }
    }
    else if (base == IP_EVENT &&
             id == IP_EVENT_STA_GOT_IP)
    {
        ip_event_got_ip_t* evento =
            static_cast<ip_event_got_ip_t*>(dados);

        printf("WiFi conectado!\n");

        printf("Endereco IP: " IPSTR "\n",
               IP2STR(&evento->ip_info.ip));

        wifi->tentativas = 0;

        xEventGroupClearBits(
            wifi->eventos, WIFI_FALHOU);

        xEventGroupSetBits(
            wifi->eventos, WIFI_CONECTADO);
    }
}

bool WIFI::conectar()
{
    wifi_config_t config = {};

    if (strlen(ssid) > sizeof(config.sta.ssid) ||
        strlen(senha) > 63)
    {
        printf("Nome ou senha da rede invalido\n");
        return false;
    }

    eventos = xEventGroupCreate();

    if (eventos == nullptr)
        return false;

    esp_err_t erro = nvs_flash_init();

    if (erro == ESP_ERR_NVS_NO_FREE_PAGES ||
        erro == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        erro = nvs_flash_init();
    }

    ESP_ERROR_CHECK(erro);

    ESP_ERROR_CHECK(esp_netif_init());

    ESP_ERROR_CHECK(
        esp_event_loop_create_default());

    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg =
        WIFI_INIT_CONFIG_DEFAULT();

    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    ESP_ERROR_CHECK(
        esp_event_handler_register(
            WIFI_EVENT,
            ESP_EVENT_ANY_ID,
            tratarEvento,
            this));

    ESP_ERROR_CHECK(
        esp_event_handler_register(
            IP_EVENT,
            IP_EVENT_STA_GOT_IP,
            tratarEvento,
            this));

    memcpy(config.sta.ssid,
           ssid, strlen(ssid));

    memcpy(config.sta.password,
           senha, strlen(senha));

    ESP_ERROR_CHECK(
        esp_wifi_set_mode(WIFI_MODE_STA));

    ESP_ERROR_CHECK(
        esp_wifi_set_storage(WIFI_STORAGE_RAM));

    ESP_ERROR_CHECK(
        esp_wifi_set_config(WIFI_IF_STA, &config));

    printf("Conectando ao WiFi: %s\n", ssid);

    ESP_ERROR_CHECK(esp_wifi_start());

    EventBits_t bits = xEventGroupWaitBits(
        eventos,
        WIFI_CONECTADO | WIFI_FALHOU,
        pdFALSE,
        pdFALSE,
        pdMS_TO_TICKS(30000));

    return (bits & WIFI_CONECTADO) != 0;
}

bool WIFI::conectado()
{
    if (eventos == nullptr)
        return false;

    return (xEventGroupGetBits(eventos)
            & WIFI_CONECTADO) != 0;
}
