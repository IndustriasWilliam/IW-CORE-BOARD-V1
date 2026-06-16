/*
 * ATC-STM32.c
 *
 *  Created on: Apr 24, 2026
 *      Author: Deived
 */

#include "ATC-STM32.h"

#include <string.h>

static ATC_Context_t *atc_contexts[ATC_MAX_CONTEXTS] = { 0 };

static bool ATC_HasLineEnding(const char *cmd);
static bool ATC_QueuePop(ATC_Context_t *ctx, uint8_t *data);
static bool ATC_QueuePush(ATC_Context_t *ctx, uint8_t data);
static bool ATC_RegisterContext(ATC_Context_t *ctx);
static void ATC_ClearResponse(ATC_Context_t *ctx);
static void ATC_AppendResponseLine(ATC_Context_t *ctx, const char *line);
static bool ATC_TryReadLine(ATC_Context_t *ctx, char *line, size_t line_size);
static const char* ATC_DefaultSuccessToken(const ATC_CommandConfig_t *config);
static const char* ATC_DefaultErrorToken(const ATC_CommandConfig_t *config);
static bool ATC_LineEquals(const char *line, const char *token);

ATC_Response_t ATC_Init(ATC_Context_t *ctx, UART_HandleTypeDef *uart) {
	if ((ctx == NULL) || (uart == NULL)) {
		return AT_RES_INVALID_ARGS;
	}

	ctx->uart = uart;
	ATC_Clear(ctx);

	if (!ATC_RegisterContext(ctx)) {
		return AT_RES_CTX_FULL;
	}

	return AT_RES_OK;
}

ATC_Response_t ATC_StartReceiveIT(ATC_Context_t *ctx) {
	if ((ctx == NULL) || (ctx->uart == NULL)) {
		return AT_RES_NOT_INITIALIZED;
	}

	if (HAL_UART_Receive_IT(ctx->uart, &ctx->rx_it_byte, 1U) != HAL_OK) {
		return AT_RES_ERROR;
	}

	return AT_RES_OK;
}

ATC_Response_t ATC_HandleRxComplete(UART_HandleTypeDef *huart) {
	ATC_Context_t *ctx = ATC_FindContext(huart);

	if (ctx == NULL) {
		return AT_RES_NOT_INITIALIZED;
	}

	ATC_FeedByte(ctx, ctx->rx_it_byte);

	if (HAL_UART_Receive_IT(ctx->uart, &ctx->rx_it_byte, 1U) != HAL_OK) {
		return AT_RES_ERROR;
	}

	return AT_RES_OK;
}

ATC_Context_t* ATC_FindContext(UART_HandleTypeDef *huart) {
	uint8_t index;

	if (huart == NULL) {
		return NULL;
	}

	for (index = 0U; index < ATC_MAX_CONTEXTS; index++) {
		if ((atc_contexts[index] != NULL)
				&& (atc_contexts[index]->uart == huart)) {
			return atc_contexts[index];
		}
	}

	return NULL;
}

void ATC_Feed(ATC_Context_t *ctx, const uint8_t *data, uint16_t length) {
	uint16_t index;

	if ((ctx == NULL) || (data == NULL)) {
		return;
	}

	for (index = 0U; index < length; index++) {
		ATC_FeedByte(ctx, data[index]);
	}
}

void ATC_FeedByte(ATC_Context_t *ctx, uint8_t data) {
	if (ctx == NULL) {
		return;
	}

	(void) ATC_QueuePush(ctx, data);
}

void ATC_Clear(ATC_Context_t *ctx) {
	if (ctx == NULL) {
		return;
	}

	ctx->rx_head = 0U;
	ctx->rx_tail = 0U;
	ctx->line_index = 0U;
	ctx->rx_it_byte = 0U;

	memset(ctx->rx_queue, 0, sizeof(ctx->rx_queue));
	memset(ctx->line_buffer, 0, sizeof(ctx->line_buffer));
	ATC_ClearResponse(ctx);
}

ATC_Response_t ATC_ReadLine(ATC_Context_t *ctx, char *line, size_t line_size,
		uint32_t timeout_ms) {
	uint32_t start;

	if ((ctx == NULL) || (line == NULL) || (line_size == 0U)) {
		return AT_RES_INVALID_ARGS;
	}

	start = ATC_GetTick();

	do {
		if (ATC_TryReadLine(ctx, line, line_size)) {
			return AT_RES_OK;
		}
	} while ((ATC_GetTick() - start) < timeout_ms);

	return AT_RES_TIMEOUT;
}

ATC_Response_t ATC_WaitFor(ATC_Context_t *ctx, const char *token,
		uint32_t timeout_ms) {
	char line[ATC_LINE_BUFFER_SIZE];
	uint32_t start;

	if ((ctx == NULL) || (token == NULL)) {
		return AT_RES_INVALID_ARGS;
	}

	start = ATC_GetTick();

	do {
		if (ATC_TryReadLine(ctx, line, sizeof(line))) {
			ATC_AppendResponseLine(ctx, line);
			if (strstr(line, token) != NULL) {
				return AT_RES_OK;
			}
		}
	} while ((ATC_GetTick() - start) < timeout_ms);

	return AT_RES_TIMEOUT;
}

ATC_Response_t ATC_SendCommand(ATC_Context_t *ctx, const char *cmd,
		const ATC_CommandConfig_t *config, uint32_t timeout_ms) {
	char line[ATC_LINE_BUFFER_SIZE];
	const char *success_token;
	const char *error_token;
	bool required_token_seen = false;
	HAL_StatusTypeDef status;
	uint32_t start;

	if ((ctx == NULL) || (ctx->uart == NULL)) {
		return AT_RES_NOT_INITIALIZED;
	}

	if (cmd == NULL) {
		return AT_RES_INVALID_ARGS;
	}

	ATC_ClearResponse(ctx);
	memset(ctx->line_buffer, 0, sizeof(ctx->line_buffer));
	ctx->line_index = 0U;

	status = HAL_UART_Transmit(ctx->uart, (uint8_t*) cmd, strlen(cmd), 1000U);
	if (status != HAL_OK) {
		return AT_RES_ERROR;
	}

	if (((config == NULL) || config->append_line_ending)
			&& !ATC_HasLineEnding(cmd)) {
		status = HAL_UART_Transmit(ctx->uart, (uint8_t*) "\r\n", 2U, 1000U);
		if (status != HAL_OK) {
			return AT_RES_ERROR;
		}
	}

	success_token = ATC_DefaultSuccessToken(config);
	error_token = ATC_DefaultErrorToken(config);
	start = ATC_GetTick();

	do {
		if (!ATC_TryReadLine(ctx, line, sizeof(line))) {
			continue;
		}

		ATC_AppendResponseLine(ctx, line);

		if ((config != NULL) && (config->required_token != NULL)
				&& (strstr(line, config->required_token) != NULL)) {
			required_token_seen = true;
		}

		if (ATC_LineEquals(line, error_token)) {
			return AT_RES_ERROR;
		}

		if (ATC_LineEquals(line, success_token)) {
			if ((config == NULL) || (config->required_token == NULL)
					|| required_token_seen) {
				return AT_RES_OK;
			}
		}
	} while ((ATC_GetTick() - start) < timeout_ms);

	return AT_RES_TIMEOUT;
}

ATC_Response_t ATC_SendCmd(ATC_Context_t *ctx, const char *cmd,
		uint32_t timeout_ms) {
	return ATC_SendCommand(ctx, cmd, NULL, timeout_ms);
}

const char* ATC_GetLastResponse(const ATC_Context_t *ctx) {
	if (ctx == NULL) {
		return NULL;
	}

	return ctx->last_data_rec;
}

void ATC_Callback(UART_HandleTypeDef *uart) {
	(void) ATC_HandleRxComplete(uart);
}

uint32_t ATC_GetTick(void) {
#if defined(USE_RTOS)
	return HAL_GetTick();
#else
    return HAL_GetTick();
#endif
}

static bool ATC_HasLineEnding(const char *cmd) {
	size_t len;

	if (cmd == NULL) {
		return false;
	}

	len = strlen(cmd);

	if (len < 2U) {
		return false;
	}

	return ((cmd[len - 2U] == '\r') && (cmd[len - 1U] == '\n'));
}

static bool ATC_QueuePush(ATC_Context_t *ctx, uint8_t data) {
	uint16_t next;

	if (ctx == NULL) {
		return false;
	}

	next = (uint16_t) ((ctx->rx_head + 1U) % ATC_RX_QUEUE_SIZE);

	if (next == ctx->rx_tail) {
		return false;
	}

	ctx->rx_queue[ctx->rx_head] = data;
	ctx->rx_head = next;

	return true;
}

static bool ATC_QueuePop(ATC_Context_t *ctx, uint8_t *data) {
	if ((ctx == NULL) || (data == NULL)) {
		return false;
	}

	if (ctx->rx_head == ctx->rx_tail) {
		return false;
	}

	*data = ctx->rx_queue[ctx->rx_tail];
	ctx->rx_tail = (uint16_t) ((ctx->rx_tail + 1U) % ATC_RX_QUEUE_SIZE);

	return true;
}

static bool ATC_RegisterContext(ATC_Context_t *ctx) {
	uint8_t index;

	if ((ctx == NULL) || (ctx->uart == NULL)) {
		return false;
	}

	for (index = 0U; index < ATC_MAX_CONTEXTS; index++) {
		if ((atc_contexts[index] == ctx)
				|| (atc_contexts[index] != NULL
						&& atc_contexts[index]->uart == ctx->uart)) {
			atc_contexts[index] = ctx;
			return true;
		}
	}

	for (index = 0U; index < ATC_MAX_CONTEXTS; index++) {
		if (atc_contexts[index] == NULL) {
			atc_contexts[index] = ctx;
			return true;
		}
	}

	return false;
}

static void ATC_ClearResponse(ATC_Context_t *ctx) {
	if (ctx == NULL) {
		return;
	}

	ctx->last_data_index = 0U;
	memset(ctx->last_data_rec, 0, sizeof(ctx->last_data_rec));
}

static void ATC_AppendResponseLine(ATC_Context_t *ctx, const char *line) {
	size_t remaining;
	size_t len;

	if ((ctx == NULL) || (line == NULL)) {
		return;
	}

	if (ctx->last_data_index >= (ATC_LAST_DATA_SIZE - 1U)) {
		return;
	}

	remaining = (size_t) (ATC_LAST_DATA_SIZE - ctx->last_data_index - 1U);
	len = strlen(line);

	if (len > remaining) {
		len = remaining;
	}

	memcpy(&ctx->last_data_rec[ctx->last_data_index], line, len);
	ctx->last_data_index = (uint16_t) (ctx->last_data_index + len);

	if (ctx->last_data_index < (ATC_LAST_DATA_SIZE - 1U)) {
		ctx->last_data_rec[ctx->last_data_index++] = '\n';
		ctx->last_data_rec[ctx->last_data_index] = '\0';
	}
}

static bool ATC_TryReadLine(ATC_Context_t *ctx, char *line, size_t line_size) {
	uint8_t byte;

	if ((ctx == NULL) || (line == NULL) || (line_size == 0U)) {
		return false;
	}

	while (ATC_QueuePop(ctx, &byte)) {
		if (byte == '\0') {
			continue;
		}

		if (byte == '\r') {
			continue;
		}

		if (byte == '\n') {
			if (ctx->line_index == 0U) {
				continue;
			}

			ctx->line_buffer[ctx->line_index] = '\0';
			strncpy(line, ctx->line_buffer, line_size - 1U);
			line[line_size - 1U] = '\0';
			memset(ctx->line_buffer, 0, sizeof(ctx->line_buffer));
			ctx->line_index = 0U;
			return true;
		}

		if (ctx->line_index < (ATC_LINE_BUFFER_SIZE - 1U)) {
			ctx->line_buffer[ctx->line_index++] = (char) byte;
		}
	}

	return false;
}

static const char* ATC_DefaultSuccessToken(const ATC_CommandConfig_t *config) {
	if ((config != NULL) && (config->success_token != NULL)) {
		return config->success_token;
	}

	return "OK";
}

static const char* ATC_DefaultErrorToken(const ATC_CommandConfig_t *config) {
	if ((config != NULL) && (config->error_token != NULL)) {
		return config->error_token;
	}

	return "ERROR";
}

static bool ATC_LineEquals(const char *line, const char *token) {
	if ((line == NULL) || (token == NULL)) {
		return false;
	}

	return (strcmp(line, token) == 0);
}
