/*
 * ATC-STM32.h
 *
 *  Created on: Apr 24, 2026
 *      Author: Deived
 */

#ifndef INC_ATC_STM32_H_
#define INC_ATC_STM32_H_

#include "stm32h7xx.h"

#include "main.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define ATC_MAX_CONTEXTS        4U
#define ATC_RX_QUEUE_SIZE       512U
#define ATC_LINE_BUFFER_SIZE    128U
#define ATC_LAST_DATA_SIZE      512U
#define ATC_COMMAND_CONFIG_DEFAULT  {NULL, NULL, NULL, true}

typedef enum {
    AT_RES_OK = 0,
    AT_RES_ERROR = -1,
    AT_RES_TIMEOUT = -2,
    AT_RES_INVALID_ARGS = -3,
    AT_RES_NOT_INITIALIZED = -4,
    AT_RES_CTX_FULL = -5,
    AT_RES_BUSY = -6,
    AT_RES_OVERFLOW = -7
} ATC_Response_t;

typedef struct {
    const char *success_token;
    const char *error_token;
    const char *required_token;
    bool append_line_ending;
} ATC_CommandConfig_t;

typedef struct {
    UART_HandleTypeDef *uart;
    uint8_t rx_it_byte;
    uint8_t rx_queue[ATC_RX_QUEUE_SIZE];
    volatile uint16_t rx_head;
    volatile uint16_t rx_tail;
    char line_buffer[ATC_LINE_BUFFER_SIZE];
    uint16_t line_index;
    char last_data_rec[ATC_LAST_DATA_SIZE];
    uint16_t last_data_index;
} ATC_Context_t;

ATC_Response_t ATC_Init(ATC_Context_t *ctx, UART_HandleTypeDef *uart);
ATC_Response_t ATC_StartReceiveIT(ATC_Context_t *ctx);
ATC_Response_t ATC_HandleRxComplete(UART_HandleTypeDef *huart);
ATC_Context_t *ATC_FindContext(UART_HandleTypeDef *huart);
void ATC_Feed(ATC_Context_t *ctx, const uint8_t *data, uint16_t length);
void ATC_FeedByte(ATC_Context_t *ctx, uint8_t data);
void ATC_Clear(ATC_Context_t *ctx);
ATC_Response_t ATC_ReadLine(ATC_Context_t *ctx, char *line, size_t line_size, uint32_t timeout_ms);
ATC_Response_t ATC_WaitFor(ATC_Context_t *ctx, const char *token, uint32_t timeout_ms);
ATC_Response_t ATC_SendCommand(ATC_Context_t *ctx, const char *cmd, const ATC_CommandConfig_t *config, uint32_t timeout_ms);
ATC_Response_t ATC_SendCmd(ATC_Context_t *ctx, const char *cmd, uint32_t timeout_ms);
const char *ATC_GetLastResponse(const ATC_Context_t *ctx);
void ATC_Callback(UART_HandleTypeDef *uart);
uint32_t ATC_GetTick(void);

#endif /* INC_ATC_STM32_H_ */
