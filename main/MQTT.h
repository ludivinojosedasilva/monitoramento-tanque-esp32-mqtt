#ifndef MQTT_H
#define MQTT_H

#include "mqtt_client.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

class MQTT
{
private:
    const char* broker;
    const char* topicoComandos;

    esp_mqtt_client_handle_t cliente;
    QueueHandle_t fila;

    static void tratarEvento(
        void* arg,
        esp_event_base_t base,
        int32_t id,
        void* dados);

public:
    MQTT(const char* servidor,
         const char* topico);

    void iniciar();

    bool receber(char comando[32]);

    bool pub(const char* topico,
             const char* mensagem);
};

#endif
