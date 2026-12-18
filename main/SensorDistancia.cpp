#include "SensorDistancia.h"
#include "esp_timer.h"
#include "esp_rom_sys.h"

SensorDistancia::SensorDistancia(
    gpio_num_t pinoTrig,
    gpio_num_t pinoEcho)
{
    trig = pinoTrig;
    echo = pinoEcho;
}

void SensorDistancia::inicializar()
{
    gpio_set_direction(trig, GPIO_MODE_OUTPUT);
    gpio_set_direction(echo, GPIO_MODE_INPUT);

    gpio_set_level(trig, 0);
}

float SensorDistancia::le()
{
    gpio_set_level(trig, 0);
    esp_rom_delay_us(2);

    gpio_set_level(trig, 1);
    esp_rom_delay_us(10);
    gpio_set_level(trig, 0);

    int64_t limite = esp_timer_get_time() + 30000;

    while (gpio_get_level(echo) == 0)
    {
        if (esp_timer_get_time() >= limite)
            return -1;
    }

    int64_t inicio = esp_timer_get_time();

    while (gpio_get_level(echo) == 1)
    {
        if (esp_timer_get_time() - inicio >= 30000)
            return -1;
    }

    int64_t fim = esp_timer_get_time();

    int64_t tempo = fim - inicio;

    float distancia = (tempo * 0.0343f) / 2.0f;

    return distancia;
}
