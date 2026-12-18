#include <stdio.h>
#include <string.h>
#include <algorithm>

#include "SensorDistancia.h"
#include "WIFI.h"
#include "MQTT.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

const char* REDE = "Moto G (4) 4709";
const char* SENHA = "lucaslucco";
const char* BROKER =
    "mqtt://broker.emqx.io:1883";

const char* TOPICO_COMANDOS =
    "grupo24250045_comandos";

const char* TOPICO_TANQUE =
    "grupo24250045_tanque";
const float ALTURA_RECIPIENTE = 13.5f;
const float DIAMETRO_INFERIOR = 11.5f;
const float DIAMETRO_SUPERIOR = 14.0f;

const float RAIO_INFERIOR =
    DIAMETRO_INFERIOR / 2.0f;

const float RAIO_SUPERIOR =
    DIAMETRO_SUPERIOR / 2.0f;

const float PI = 3.14159265f;
const float ALTURA_TOTAL = 12.00f;
const float CAPACIDADE = 1.5f;

const float ALTURA_250ML = 1.92f;
const float ALTURA_500ML = 3.84f;
const float ALTURA_750ML = 6.08f;

const float DISTANCIA_MINIMA = 5.0f;
float calcularAltura(float distancia)
{
    float altura = ALTURA_TOTAL - distancia;
    if (altura <= 0.10f)
    {
        altura = 0;
    }

    return altura;
}
float calcularLitros(float altura)
{
    float litros;

    if (altura <= 0)
    {
        litros = 0;
    }
    else if (altura <= ALTURA_250ML)
    {
        litros =
            (altura / ALTURA_250ML) * 0.25f;
    }
    else if (altura <= ALTURA_500ML)
    {
        litros = 0.25f +
            ((altura - ALTURA_250ML) /
            (ALTURA_500ML - ALTURA_250ML))
            * 0.25f;
    }
    else
    {
        litros = 0.50f +
            ((altura - ALTURA_500ML) /
            (ALTURA_750ML - ALTURA_500ML))
            * 0.25f;
    }
    if (litros > CAPACIDADE)
    {
        litros = CAPACIDADE;
    }

    return litros;
}
float calcularVolumeGeometrico(float altura)
{
    if (altura <= 0)
    {
        return 0;
    }

    if (altura > ALTURA_RECIPIENTE)
    {
        altura = ALTURA_RECIPIENTE;
    }

    float raioAgua = RAIO_INFERIOR +
        (RAIO_SUPERIOR - RAIO_INFERIOR) *
        altura / ALTURA_RECIPIENTE;

    float volume = (PI * altura / 3.0f) *
        (RAIO_INFERIOR * RAIO_INFERIOR +
         RAIO_INFERIOR * raioAgua +
         raioAgua * raioAgua);

    return volume / 1000.0f;
}
bool leituraValida(float distancia)
{
    return distancia >= DISTANCIA_MINIMA &&
           distancia <= ALTURA_TOTAL + 1.0f;
}
bool foraFaixaCalibrada(float altura)
{
    return altura > ALTURA_750ML + 0.005f;
}
float medirDistanciaFiltrada(
    SensorDistancia& sensor)
{
    float medicoes[5];

    int quantidade = 0;

    for (int i = 0; i < 5; i++)
    {
        float distancia = sensor.le();

        if (leituraValida(distancia))
        {
            medicoes[quantidade] = distancia;

            quantidade++;
        }

        if (i < 4)
        {
            vTaskDelay(pdMS_TO_TICKS(70));
        }
    }

    if (quantidade < 3)
    {
        return -1.0f;
    }

    std::sort(
        medicoes,
        medicoes + quantidade
    );

    if (quantidade % 2 != 0)
    {
        return medicoes[quantidade / 2];
    }

    return (medicoes[quantidade / 2 - 1] +
            medicoes[quantidade / 2]) / 2.0f;
}
void tratarComando(
    const char* comando,
    float distancia,
    MQTT& mqtt)
{
    char buffer[100];

    if (!leituraValida(distancia))
    {
        snprintf(
            buffer,
            sizeof(buffer),
            "Leitura invalida do sensor"
        );
    }

    else if (strcmp(comando,
                    "leia distancia") == 0)
    {
        snprintf(
            buffer,
            sizeof(buffer),
            "Distancia: %.2f cm",
            distancia
        );
    }

    else if (strcmp(comando,
                    "leia altura") == 0)
    {
        float altura =
            calcularAltura(distancia);

        snprintf(
            buffer,
            sizeof(buffer),
            "Altura: %.2f cm",
            altura
        );
    }

    else if (strcmp(comando,
                    "leia litros") == 0)
    {
        float altura =
            calcularAltura(distancia);

        float litros =
            calcularLitros(altura);

        if (foraFaixaCalibrada(altura))
        {
            snprintf(
                buffer,
                sizeof(buffer),
                "Volume: %.2f litros (fora da faixa calibrada)",
                litros
            );
        }
        else
        {
            snprintf(
                buffer,
                sizeof(buffer),
                "Volume: %.2f litros",
                litros
            );
        }
    }

    else
    {
        snprintf(
            buffer,
            sizeof(buffer),
            "Comando desconhecido"
        );
    }

    if (mqtt.pub(TOPICO_TANQUE, buffer))
    {
        printf(
            "Resposta publicada: %s\n",
            buffer
        );
    }
    else
    {
        printf(
            "Falha ao publicar resposta\n"
        );
    }
}
extern "C" void app_main()
{
    SensorDistancia meuSensor(
        GPIO_NUM_18,
        GPIO_NUM_19
    );

    WIFI meuWiFi(REDE, SENHA);

    MQTT meuMqtt(
        BROKER,
        TOPICO_COMANDOS
    );

    meuSensor.inicializar();
    meuWiFi.conectar();

    bool mqttIniciado = false;

    printf("Sistema iniciado!\n");

    while (true)
    {
        if (!mqttIniciado &&
            meuWiFi.conectado())
        {
            meuMqtt.iniciar();

            mqttIniciado = true;
        }

        char comando[32] = {};

        bool temComando =
            meuMqtt.receber(comando);

        float distancia =
            medirDistanciaFiltrada(meuSensor);

        printf("--------------------\n");

        printf(
            "WiFi: %s\n",
            meuWiFi.conectado() ?
            "Conectado" : "Desconectado"
        );

        if (leituraValida(distancia))
        {
            float altura =
                calcularAltura(distancia);

            float litros =
                calcularLitros(altura);

            float volumeGeometrico =
                calcularVolumeGeometrico(altura);

            printf(
                "Distancia: %.2f cm\n",
                distancia
            );

            printf(
                "Altura: %.2f cm\n",
                altura
            );

            printf(
                "Volume geometrico: %.2f litros\n",
                volumeGeometrico
            );

            printf(
                "Volume calibrado: %.2f litros\n",
                litros
            );

            if (foraFaixaCalibrada(altura))
            {
                printf(
                    "Aviso: volume fora da faixa calibrada\n"
                );
            }
        }
        else
        {
            printf("Leitura invalida\n");
        }

        if (temComando)
        {
            tratarComando(
                comando,
                distancia,
                meuMqtt
            );
        }

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
