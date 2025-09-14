/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file           : main.c
 * @brief          : Main program body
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
#include "main.h"
#include "dma.h"
#include "i2c.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <string.h>
#include "ssd1306.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

#define RX_BUFFER_SIZE 12

#define FRAME_ID_TO_BE_RESPONDED 0x34
#define FRAME_ID_TO_BE_RESPONDED_BIS 0x39
#define PATTERN_TO_BE_SENT 0x11
#define PATTERN_TO_BE_SENT_BIS 0x77
#define MIN_PAYLOAD_SIZE 8
#define MAX_PAYLOAD_SIZE 8
#define PAYLOAD_SIZE_CHANGE_PERIOD 1000 // ms
#define TX_BUFFER_SIZE (MAX_PAYLOAD_SIZE + 1) // payload + checksum
#define LIN_WATCHDOG 500 // ms

#define ENC_KNOB_CNT_MIN 0 // 0
#define ENC_KNOB_CNT_MAX 511 // 127

#define USE_ENCODER_READINGS

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

COM_InitTypeDef BspCOMInit;

/* USER CODE BEGIN PV */
uint8_t rxData[RX_BUFFER_SIZE];
uint8_t txData[TX_BUFFER_SIZE];
volatile uint8_t lin_data_received_flag = 0;
volatile uint16_t lin_payload_size_rx = 0;
uint8_t lin_payload_size_tx = MIN_PAYLOAD_SIZE;
HAL_StatusTypeDef lin_status;
uint32_t PayloadChangeSoftTimer;
uint32_t LinBusSoftWatchdog;
uint8_t encoder_reading = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
void HAL_UART_LINBreakCallback(UART_HandleTypeDef *huart);
uint8_t Pid_Calc(uint8_t ID);
uint8_t Checksum_Calc(uint8_t PID, uint8_t *data, uint8_t size);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
 * @brief  The application entry point.
 * @retval int
 */
int main(void)
{

	/* USER CODE BEGIN 1 */

	/* USER CODE END 1 */

	/* MCU Configuration--------------------------------------------------------*/

	/* Reset of all peripherals, Initializes the Flash interface and the Systick. */
	HAL_Init();

	/* USER CODE BEGIN Init */

	/* USER CODE END Init */

	/* Configure the system clock */
	SystemClock_Config();

	/* USER CODE BEGIN SysInit */

	/* USER CODE END SysInit */

	/* Initialize all configured peripherals */
	MX_GPIO_Init();
	MX_DMA_Init();
	MX_USART1_UART_Init();
	MX_I2C3_Init();
	MX_TIM2_Init();
	/* USER CODE BEGIN 2 */

	HAL_TIM_Encoder_Start_IT(&htim2, TIM_CHANNEL_ALL);
	__HAL_TIM_SET_COUNTER(&htim2, ENC_KNOB_CNT_MIN);

	ssd1306_Init();
	ssd1306_Fill(Black);
	ssd1306_SetCursor(20, 0);
	ssd1306_WriteString("ufnalski.edu.pl", Font_6x8, White);
	ssd1306_SetCursor(12, 11);
	ssd1306_WriteString("LIN bus TX scanner", Font_6x8, White);
	ssd1306_SetCursor(5, 22);
	ssd1306_WriteString("[slave node edition]", Font_6x8, White);
	ssd1306_SetCursor(2, 33);
	ssd1306_WriteString("Tested on:", Font_6x8, White);
	ssd1306_SetCursor(16, 44);
	ssd1306_WriteString("Opel Crossland X", Font_6x8, White);
	ssd1306_SetCursor(16, 55);
	ssd1306_WriteString("climatronic panel", Font_6x8, White);
	ssd1306_UpdateScreen();

	LinBusSoftWatchdog = HAL_GetTick();
	memset(rxData, 0x00, RX_BUFFER_SIZE);
	lin_status = HAL_UARTEx_ReceiveToIdle_IT(&huart1, rxData, RX_BUFFER_SIZE);
	if (lin_status == HAL_OK)
	{
		LinBusSoftWatchdog = HAL_GetTick();
	}

	PayloadChangeSoftTimer = HAL_GetTick();

	/* USER CODE END 2 */

	/* Initialize COM1 port (115200, 8 bits (7-bit data + 1 stop bit), no parity */
	BspCOMInit.BaudRate = 115200;
	BspCOMInit.WordLength = COM_WORDLENGTH_8B;
	BspCOMInit.StopBits = COM_STOPBITS_1;
	BspCOMInit.Parity = COM_PARITY_NONE;
	BspCOMInit.HwFlowCtl = COM_HWCONTROL_NONE;
	if (BSP_COM_Init(COM1, &BspCOMInit) != BSP_ERROR_NONE)
	{
		Error_Handler();
	}

	/* USER CODE BEGIN BSP */

	/* -- Sample board code to send message over COM1 port ---- */
	printf("\r\nWelcome to LIN bus world!\r\n");

	/* USER CODE END BSP */

	/* Infinite loop */
	/* USER CODE BEGIN WHILE */

	while (1)
	{

#ifdef USE_ENCODER_READINGS
		encoder_reading = __HAL_TIM_GET_COUNTER(&htim2) / 4;
#else
		encoder_reading = PATTERN_TO_BE_SENT;
#endif

		if (HAL_GetTick() - PayloadChangeSoftTimer > PAYLOAD_SIZE_CHANGE_PERIOD)
		{
			PayloadChangeSoftTimer = HAL_GetTick();
			lin_payload_size_tx++;
			if (lin_payload_size_tx > MAX_PAYLOAD_SIZE)
			{
				lin_payload_size_tx = MIN_PAYLOAD_SIZE;
			}
		}

		if (HAL_GetTick() - LinBusSoftWatchdog > LIN_WATCHDOG)
		{
			HAL_GPIO_TogglePin(BLUE_LED_GPIO_Port, BLUE_LED_Pin);
			MX_USART1_UART_Init();
			memset(rxData, 0x00, RX_BUFFER_SIZE);
			HAL_UARTEx_ReceiveToIdle_IT(&huart1, rxData, RX_BUFFER_SIZE);
			LinBusSoftWatchdog = HAL_GetTick();
		}
		/* USER CODE END WHILE */

		/* USER CODE BEGIN 3 */
	}
	/* USER CODE END 3 */
}

/**
 * @brief System Clock Configuration
 * @retval None
 */
void SystemClock_Config(void)
{
	RCC_OscInitTypeDef RCC_OscInitStruct =
	{ 0 };
	RCC_ClkInitTypeDef RCC_ClkInitStruct =
	{ 0 };

	/** Configure the main internal regulator output voltage
	 */
	HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1);

	/** Initializes the RCC Oscillators according to the specified parameters
	 * in the RCC_OscInitTypeDef structure.
	 */
	RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
	RCC_OscInitStruct.HSIState = RCC_HSI_ON;
	RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
	RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
	RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
	RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV4;
	RCC_OscInitStruct.PLL.PLLN = 85;
	RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
	RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
	RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
	if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
	{
		Error_Handler();
	}

	/** Initializes the CPU, AHB and APB buses clocks
	 */
	RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
			| RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
	RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
	RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV2;
	RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
	RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

	if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
	{
		Error_Handler();
	}
}

/* USER CODE BEGIN 4 */
void HAL_UART_LINBreakCallback(UART_HandleTypeDef *huart)
{
	if (huart->Instance == USART1)
	{
		__NOP();
	}
}

// https://community.st.com/t5/stm32-mcus-products/stm32f09xx-usart-lin-break-interrupt-management-using-hal/td-p/306369
//// At the beginning of the file stm32g4xx_hal_uart.c, where other prototypes are placed
//
//#if defined (USART_CR2_LINEN)
//extern void HAL_UART_LINBreakCallback(UART_HandleTypeDef *);
//#endif
//
////...
//
//// Inside function HAL_UART_IRQHandler
//
//#if defined (USART_CR2_LINEN)
//  /* UART LIN break has been detected ----------------------------------------*/
//  if(isrflags & USART_ISR_LBDF)
//  {
//    __HAL_UART_CLEAR_IT(huart, UART_CLEAR_LBDF);
//
//    /* Call the callback function to signal LIN break detection */
//    HAL_UART_LINBreakCallback(huart);
//  }
//#endif /* USART_CR2_LINEN */
//
//void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
//{
//	if (htim->Instance == TIM2)
//	{
//		if (__HAL_TIM_GET_COUNTER(&htim2) < ENC_KNOB_CNT_MIN)
//		{
//			__HAL_TIM_SET_COUNTER(&htim2, ENC_KNOB_CNT_MIN);
//		}
//		else if (__HAL_TIM_GET_COUNTER(&htim2) > ENC_KNOB_CNT_MAX)
//		{
//			__HAL_TIM_SET_COUNTER(&htim2, ENC_KNOB_CNT_MAX);
//		}
//	}
//}

uint8_t Pid_Calc(uint8_t ID)
{
	if (ID > 0x3F)
		Error_Handler();
	uint8_t IDBuf[6];
	for (int i = 0; i < 6; i++)
	{
		IDBuf[i] = (ID >> i) & 0x01;
	}

	uint8_t P0 = (IDBuf[0] ^ IDBuf[1] ^ IDBuf[2] ^ IDBuf[4]) & 0x01;
	uint8_t P1 = ~((IDBuf[1] ^ IDBuf[3] ^ IDBuf[4] ^ IDBuf[5]) & 0x01);

	ID = ID | (P0 << 6) | (P1 << 7);
	return ID;
}

uint8_t Checksum_Calc(uint8_t PID, uint8_t *data, uint8_t size)
{
	uint8_t buffer[size + 2];
	uint16_t sum = 0;
	buffer[0] = PID;
	for (int i = 0; i < size; i++)
	{
		buffer[i + 1] = data[i];
	}

	for (int i = 0; i < size + 1; i++)
	{
		sum = sum + buffer[i];
		if (sum > 0xff)
			sum = sum - 0xff;
	}

	sum = 0xff - sum;
	return sum;
}

void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
	if (huart->Instance == USART1)
	{

		if ((Size == 3) && (rxData[2] == Pid_Calc(FRAME_ID_TO_BE_RESPONDED)))
		{
			memset(txData, encoder_reading, lin_payload_size_tx);
			txData[lin_payload_size_tx] = Checksum_Calc(rxData[2], txData,
					lin_payload_size_tx);
			HAL_UART_Transmit_DMA(&huart1, txData, lin_payload_size_tx + 1);
		}

		if ((Size == 3)
				&& (rxData[2] == Pid_Calc(FRAME_ID_TO_BE_RESPONDED_BIS)))
		{
			memset(txData, PATTERN_TO_BE_SENT_BIS, lin_payload_size_tx);
			txData[lin_payload_size_tx] = Checksum_Calc(rxData[2], txData,
					lin_payload_size_tx);
			HAL_UART_Transmit_DMA(&huart1, txData, lin_payload_size_tx + 1);
		}

		memset(rxData, 0x00, RX_BUFFER_SIZE);
		lin_status = HAL_UARTEx_ReceiveToIdle_IT(&huart1, rxData,
		RX_BUFFER_SIZE);
		if (lin_status == HAL_OK)
		{
			LinBusSoftWatchdog = HAL_GetTick();
		}

	}
}
/* USER CODE END 4 */

/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file           : main.c
 * @brief          : Main program body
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

/**
 * @}
 */

/**
 * @}
 */

/**
 * @brief  This function is executed in case of error occurrence.
 * @retval None
 */
void Error_Handler(void)
{
	/* USER CODE BEGIN Error_Handler_Debug */
	/* User can add his own implementation to report the HAL error return state */
	__disable_irq();
	while (1)
	{
	}
	/* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
