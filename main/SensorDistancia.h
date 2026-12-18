#ifndef SENSOR_DISTANCIA_H
#define SENSOR_DISTANCIA_H

#include "driver/gpio.h"

class SensorDistancia
{
private:
    gpio_num_t trig;
    gpio_num_t echo;

public:
    SensorDistancia(gpio_num_t pinoTrig,
                    gpio_num_t pinoEcho);

    void inicializar();

    float le();
};

#endif
