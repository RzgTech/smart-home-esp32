#include "driver/uart.h"
#include "driver/gpio.h"
#include "esp_err.h"
#include "main.h"
#include "esp_log.h"
#include <uart.h>

const uart_port_t uart_num = UART_NUM_2;
QueueHandle_t uart_queue;
stm_esp_uart_t stm_esp_uart = {
		.count = 0,
		.overflow = FALSE
}; // Initialize the struct 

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
    uint8_t recv_data[STM_ESP_MESSAGE_MAX_LEN];
    while (1) {
        // Wait for UART event
        if (xQueueReceive(uart_queue, (void *)&event, portMAX_DELAY)) {
            switch (event.type) {
                case UART_DATA:
                    int bytes_to_read = event.size;

                    if (bytes_to_read > sizeof(recv_data))
                    {
                        bytes_to_read = sizeof(recv_data);
                    }

                    int len = uart_read_bytes(
                        uart_num,
                        recv_data,
                        bytes_to_read, //number of bytes to read
                        0 // No wait, if the requested number of bytes is not available, return immediately
                    );
                    if (len <= 0)
                        break;

                    for (int i = 0; i < len; i++)
                    {
                        uint8_t received_byte = recv_data[i];

                        if (stm_esp_uart.overflow)
                        {
                            if (received_byte == '\n') // End of message
                            {
                                stm_esp_uart.overflow = FALSE; // Reset overflow flag
                                stm_esp_uart.count = 0; // Reset count for next message
                                ESP_LOGW("UART", "Previous message overflowed, discarding byte: %c", received_byte);
                            }
                            continue; // Skip processing this byte
                        }

                        if (received_byte == '\n') // End of message
                        {
                            // Process the complete message
                            stm_esp_uart.data_buffer[stm_esp_uart.count] = '\0'; // Null-terminate the string
                            ESP_LOGI("UART", "Received message: %s",(char *)stm_esp_uart.data_buffer);
                            stm_esp_uart.count = 0; // Reset count for next message
                            memset(stm_esp_uart.data_buffer, 0, STM_ESP_MESSAGE_MAX_LEN);
                        }
                        else
                        {
                            if (stm_esp_uart.count < STM_ESP_MESSAGE_MAX_LEN - 1)
                            {
                                stm_esp_uart.data_buffer[stm_esp_uart.count++] = received_byte;
                            }
                            else
                            {
                                stm_esp_uart.overflow = TRUE;
                                ESP_LOGW("UART", "Buffer overflow, message too long");
                                stm_esp_uart.count = 0; // Reset count to avoid further overflow
                            }
                        }
                    }

                    break;
                case UART_FIFO_OVF:
                    ESP_LOGW("UART", "UART FIFO Overflow\n");
                    uart_flush_input(uart_num);
                    xQueueReset(uart_queue);
                    break;
                case UART_BUFFER_FULL:
                    ESP_LOGW("UART", "UART Buffer Full\n");
                    uart_flush_input(uart_num);
                    xQueueReset(uart_queue);
                    break;
                case UART_BREAK:
                    ESP_LOGI("UART", "UART Break Detected\n");
                    break;
                default:
                    break;
            }
        }
    }
}
