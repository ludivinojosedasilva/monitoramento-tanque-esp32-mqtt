#ifndef WIFI_H
#define WIFI_H

#include "esp_event.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"

class WIFI
{
private:
    const char* ssid;
    const char* senha;

    EventGroupHandle_t eventos;
    int tentativas;

    static void tratarEvento(
        void* arg,
        esp_event_base_t base,
        int32_t id,
        void* dados);

public:
    WIFI(const char* rede, const char* password);

    bool conectar();

    bool conectado();
};

#endif
