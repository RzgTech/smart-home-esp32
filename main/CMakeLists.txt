idf_component_register(
    SRCS
        "main.c"
        "communication/src/uart.c"

    INCLUDE_DIRS
        "."
        "communication/includes"

    REQUIRES
        esp_driver_uart
        esp_driver_gpio
)