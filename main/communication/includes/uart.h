void uart_init(void);
void uart_send_string(const char* str);
void uart_rx_task(void *arg);

#define STM_ESP_MESSAGE_MAX_LEN 100

typedef struct
{
	uint8_t overflow;
	uint8_t count;
	uint8_t data_buffer[STM_ESP_MESSAGE_MAX_LEN];
} stm_esp_uart_t;