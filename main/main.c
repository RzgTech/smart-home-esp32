#include <stdio.h>
#include "main.h"
#include "communication/includes/uart.h"
#include "freertos/FreeRTOS.h"

void app_main(void)
{
    uart_init();
    while(1) {
        const char *message = "Hello STM32, I am ESP32!\n";
        uart_send_string(message);
        vTaskDelay(pdMS_TO_TICKS(2000)); // Delay for 2 seconds
    }

}

void error_handler(void)
{
    printf("Error occurred!\n");
    while(1);
}
