#include "MQTT.h"
#include <stdio.h>
#include <string.h>
#include "esp_err.h"

MQTT::MQTT(const char* servidor,
           const char* topico)
{
    broker = servidor;
    topicoComandos = topico;
    cliente = nullptr;
    fila = nullptr;
}

void MQTT::iniciar()
{
    fila = xQueueCreate(10, 32);

    if (fila == nullptr)
    {
        printf("Erro ao criar fila MQTT\n");
        return;
    }

    esp_mqtt_client_config_t config = {};

    config.broker.address.uri = broker;

    cliente = esp_mqtt_client_init(&config);

    if (cliente == nullptr)
    {
        printf("Erro ao iniciar MQTT\n");
        return;
    }

    ESP_ERROR_CHECK(
        esp_mqtt_client_register_event(
            cliente,
            MQTT_EVENT_ANY,
            tratarEvento,
            this));

    ESP_ERROR_CHECK(
        esp_mqtt_client_start(cliente));
}

void MQTT::tratarEvento(
    void* arg,
    esp_event_base_t base,
    int32_t id,
    void* dados)
{
    MQTT* mqtt = static_cast<MQTT*>(arg);

    esp_mqtt_event_handle_t evento =
        static_cast<esp_mqtt_event_handle_t>(
            dados);

    switch (id)
    {
        case MQTT_EVENT_CONNECTED:

            printf("MQTT conectado!\n");

            esp_mqtt_client_subscribe(
                mqtt->cliente,
                mqtt->topicoComandos,
                0);

            break;

        case MQTT_EVENT_SUBSCRIBED:

            printf("Inscricao MQTT realizada!\n");

            break;

        case MQTT_EVENT_DISCONNECTED:

            printf("MQTT desconectado!\n");

            break;

        case MQTT_EVENT_DATA:
        {
            char comando[32] = {};

            if (evento->current_data_offset == 0 &&
                evento->data_len ==
                    evento->total_data_len &&
                evento->data_len > 0 &&
                evento->data_len < 32 &&
                !evento->retain)
            {
                memcpy(comando,
                       evento->data,
                       evento->data_len);

                printf("Comando recebido: %s\n",
                       comando);

                if (xQueueSend(mqtt->fila,
                               comando, 0) != pdTRUE)
                {
                    printf("Fila MQTT cheia\n");
                }
            }

            break;
        }

        case MQTT_EVENT_ERROR:

            printf("Erro na comunicacao MQTT\n");

            break;

        default:
            break;
    }
}

bool MQTT::receber(char comando[32])
{
    if (fila == nullptr)
        return false;

    return xQueueReceive(
        fila, comando, 0) == pdTRUE;
}

bool MQTT::pub(const char* topico,
               const char* mensagem)
{
    if (cliente == nullptr)
        return false;

    int resultado = esp_mqtt_client_publish(
        cliente,
        topico,
        mensagem,
        0,
        0,
        0);

    return resultado >= 0;
}
