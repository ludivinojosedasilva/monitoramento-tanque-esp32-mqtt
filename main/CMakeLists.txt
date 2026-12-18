idf_component_register(
    SRCS
        "main.cpp"
        "SensorDistancia.cpp"
        "WIFI.cpp"
        "MQTT.cpp"

    INCLUDE_DIRS "."

    REQUIRES
        esp_driver_gpio
        esp_timer
        esp_rom
        esp_wifi
        esp_event
        esp_netif
        nvs_flash
        mqtt
)
