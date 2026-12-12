#include "driver/uart.h"
#include "driver/gpio.h"
#include "esp_err.h"
#include "main.h"

const uart_port_t uart_num = UART_NUM_2;
QueueHandle_t uart_queue;

void uart_init(void)
{
    uart_config_t uart_config = {
        .baud_rate = 115200,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE
    };
    
    esp_err_t err = uart_param_config(uart_num, &uart_config);
    if (err != ESP_OK) {
        error_handler();
    }
    
    esp_err_t err2 = uart_set_pin(uart_num, GPIO_NUM_17, GPIO_NUM_16, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
    if (err2 != ESP_OK) {
        error_handler();
    } // Set TX to GPIO17 and RX to GPIO16, no RTS/CTS
    esp_err_t err3 = uart_driver_install(
                uart_num,
                2048,
                2048,
                10,             // Event queue size
                &uart_queue,    // Event queue handle
                0
            );
    if (err3 != ESP_OK) {
        error_handler();
    }
}

void uart_send_string(const char* str)
{
    uart_write_bytes(uart_num, str, strlen(str));
}

void uart_rx_task(void *arg)
{
    uart_event_t event;
    uint8_t data[128];
    while (1) {
        // Wait for UART event
        if (xQueueReceive(uart_queue, (void *)&event, portMAX_DELAY)) {
            switch (event.type) {
                case UART_DATA:
                    // Read data from UART
                    int len = uart_read_bytes(uart_num, data, sizeof(data) - 1, portMAX_DELAY);
                    data[len] = '\0'; // Null-terminate the string
                    printf("Received: %s\n", data);
                    break;
                case UART_FIFO_OVF:
                    printf("UART FIFO Overflow\n");
                    uart_flush_input(uart_num);
                    xQueueReset(uart_queue);
                    break;
                case UART_BUFFER_FULL:
                    printf("UART Buffer Full\n");
                    uart_flush_input(uart_num);
                    xQueueReset(uart_queue);
                    break;
                case UART_BREAK:
                    printf("UART Break Detected\n");
                    break;
                default:
                    break;
            }
        }
    }
}

