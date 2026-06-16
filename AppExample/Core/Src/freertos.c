/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * File Name          : freertos.c
 * Description        : Code for freertos applications
 ******************************************************************************
 * @attention
 *
 * Copyright (c) 2025 STMicroelectronics.
 * All rights reserved.
 *
 * This software is licensed under terms that can be found in the LICENSE file
 * in the root directory of this software component.
 * If no LICENSE file comes with this software, it is provided AS-IS.
 *
 ******************************************************************************
 */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "stdio.h"
#include "lis3dh_driver.h"
#include "bsp_bus.h"
#include "MAX31865Conf.h"
#include "MAX31865.h"
#include "ATC-STM32.h"
#include "usart.h"
#include <gui/common/ReportJob.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define SHIFT_REGISTER_BITS            8U
#define SHIFT_REGISTER_CHANNEL_COUNT   8U
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */
/* Heap do FreeRTOS alocado pela aplicacao e colocado na DTCMRAM (libera a
 * RAM_D2 para o heap do newlib usado pela geracao de PDF). */
uint8_t ucHeap[configTOTAL_HEAP_SIZE] __attribute__((section(".dtcm_data")));

osThreadId_t TouchGFXTaskHandle;
const osThreadAttr_t TouchGFXTask_attributes = { .name = "GUI_Task", .priority =
		(osPriority_t) osPriorityNormal, .stack_size = 4096 * 5 };

/* USER CODE END Variables */
/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  /* Stack ampliada: a geracao do PDF (PDFGen + fopen) roda nesta task. */
  .stack_size = 1024 * 6,
  .priority = (osPriority_t) osPriorityNormal,
};

ATC_Context_t ctx;
volatile uint32_t at_rx_irq_count = 0U;
volatile uint32_t uart7_error_count;
volatile uint32_t uart7_last_error;
/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */
extern void TouchGFX_Task(void *argument);
extern void videoTaskFunc(void *argument);
static void ShiftRegisterSend(uint8_t data);
bool ShiftRegisterSelectChannel(uint8_t channel); /* nao-static: usado pelo Model */
/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void *argument);

extern void MX_USB_HOST_Init(void);
void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/* Hook prototypes */
void vApplicationStackOverflowHook(xTaskHandle xTask, signed char *pcTaskName);
void vApplicationMallocFailedHook(void);

/* USER CODE BEGIN 4 */
void vApplicationStackOverflowHook(xTaskHandle xTask, signed char *pcTaskName) {
	/* Run time stack overflow checking is performed if
	 configCHECK_FOR_STACK_OVERFLOW is defined to 1 or 2. This hook function is
	 called if a stack overflow is detected. */
	printf("overflow detected in %s task\r\n", pcTaskName);
}
/* USER CODE END 4 */

/* USER CODE BEGIN 5 */
void vApplicationMallocFailedHook(void) {
	/* vApplicationMallocFailedHook() will only be called if
	 configUSE_MALLOC_FAILED_HOOK is set to 1 in FreeRTOSConfig.h. It is a hook
	 function that will get called if a call to pvPortMalloc() fails.
	 pvPortMalloc() is called internally by the kernel whenever a task, queue,
	 timer or semaphore is created. It is also called by various parts of the
	 demo application. If heap_1.c or heap_2.c are used, then the size of the
	 heap available to pvPortMalloc() is defined by configTOTAL_HEAP_SIZE in
	 FreeRTOSConfig.h, and the xPortGetFreeHeapSize() API function can be used
	 to query the size of free heap space that remains (although it does not
	 provide information on how the remaining heap might be fragmented). */

	printf("malloc failed\r\n");
}

/* USER CODE END 5 */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
	/* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */

	/* add semaphores, ... */
	BSP_I2C3_Init();
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
	/* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
	/* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
//	/* add threads, ... */
	TouchGFXTaskHandle = osThreadNew(TouchGFX_Task, NULL,
			&TouchGFXTask_attributes);

//  videoTaskHandle = osThreadNew(videoTaskFunc, NULL, &videoTask_attributes);
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
	/* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_StartDefaultTask */
/**
 * @brief  Function implementing the defaultTask thread.
 * @param  argument: Not used
 * @retval None
 */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument)
{
  /* init code for USB_HOST */
//  MX_USB_HOST_Init();
  /* USER CODE BEGIN StartDefaultTask */
	TickType_t start_tick = 0;

	/* Leitura dos sensores (MAX31865 + mux) implementada no Model. */
	extern void appsensors_init(void);
	extern void appsensors_step(void);
	extern void reportJob_process(void);

	appsensors_init();

	/* Infinite loop */
	for (;;) {
		if ((xTaskGetTickCount() - start_tick) > 100) {
			HAL_GPIO_TogglePin(LED1_GPIO_Port, LED1_Pin);
			start_tick = xTaskGetTickCount();
		}

		/* Le um canal por iteracao (round-robin). O atraso abaixo acomoda a
		 * conversao do RTD antes da proxima leitura; ao completar os 8 canais,
		 * o Model atualiza o grafico e a dashboard. */
		appsensors_step();

		/* Geracao de relatorio HTML solicitada pela GUI (fora da task da GUI). */
		reportJob_process();

		osDelay(70);
	}
  /* USER CODE END StartDefaultTask */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

static void ShiftRegisterSend(uint8_t data)
{
	int32_t i;

	HAL_GPIO_WritePin(SRCLR_GPIO_Port, SRCLR_Pin, GPIO_PIN_SET);
	HAL_GPIO_WritePin(RCLK_GPIO_Port, RCLK_Pin, GPIO_PIN_RESET);

	for (i = (int32_t) SHIFT_REGISTER_BITS - 1; i >= 0; i--) {
		GPIO_PinState bitState =
				((data >> i) & 0x01U) != 0U ? GPIO_PIN_SET : GPIO_PIN_RESET;

		HAL_GPIO_WritePin(SRCLK_GPIO_Port, SRCLK_Pin, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(SER_GPIO_Port, SER_Pin, bitState);
		HAL_Delay(1);
		HAL_GPIO_WritePin(SRCLK_GPIO_Port, SRCLK_Pin, GPIO_PIN_SET);
		HAL_Delay(1);
	}

	HAL_GPIO_WritePin(RCLK_GPIO_Port, RCLK_Pin, GPIO_PIN_SET);
}

bool ShiftRegisterSelectChannel(uint8_t channel)
{
	if (channel >= SHIFT_REGISTER_CHANNEL_COUNT) {
		return false;
	}

	ShiftRegisterSend((uint8_t) (1U << channel));
	return true;
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
	if ((huart != NULL) && (ATC_FindContext(huart) != NULL)) {

//		ATC_Context_t *ctx = ATC_FindContext(huart);
//		 if (dbg_i < sizeof(dbg_rx)) {
//		            dbg_rx[dbg_i++] = ctx->rx_it_byte;
//		        }
//
//
//		at_rx_irq_count++;
//		(void)ATC_HandleRxComplete(huart);
	}
}

void HAL_UART_TxCpltCallback(UART_HandleTypeDef *UartHandle)
{
	HAL_GPIO_TogglePin(LED3_GPIO_Port, LED3_Pin);
}
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart == &huart7) {
        uint32_t err = HAL_UART_GetError(huart);

        printf("UART7 error = 0x%08lX\r\n", err);

        __HAL_UART_CLEAR_OREFLAG(huart);
        __HAL_UART_CLEAR_FEFLAG(huart);
        __HAL_UART_CLEAR_NEFLAG(huart);
        __HAL_UART_CLEAR_PEFLAG(huart);

        HAL_UART_Receive_IT(huart, &ctx.rx_it_byte, 1);
    }
}
/* USER CODE END Application */

