/*
 * userApp.c
 *
 *  Created on: Dec 8, 2023
 *      Author: Niall.OKeeffe@atu.ie
 */

#include "userApp.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include <stdio.h>
#include <stdlib.h>

//--------------------------------------------------------------
//used for real time stats, do not delete code from this section
extern TIM_HandleTypeDef htim7;
extern volatile unsigned long ulHighFrequencyTimerTicks;
void configureTimerForRunTimeStats(void)
{
    ulHighFrequencyTimerTicks = 0;
    HAL_TIM_Base_Start_IT(&htim7);
}
unsigned long getRunTimeCounterValue(void)
{
	return ulHighFrequencyTimerTicks;
}
//end of real time stats code
//----------------------------------------------------------------

extern UART_HandleTypeDef huart1;
extern TIM_HandleTypeDef htim6;


static void displayTask(void * pvParameters);
TaskHandle_t displayTaskHandle = NULL;
SemaphoreHandle_t timeSemaphore = NULL;
uint8_t buffer[9] = "0";

// _write function used for printf
int _write(int file, char *ptr, int len) {
	HAL_UART_Transmit(&huart1, (uint8_t *)ptr, len, HAL_MAX_DELAY);
	return len;
}


void TIM6_Handler() {
	BaseType_t xHigherPriorityTaskWoken = pdFALSE;
	xSemaphoreGiveFromISR(timeSemaphore, &xHigherPriorityTaskWoken);
	portYIELD_FROM_ISR( xHigherPriorityTaskWoken );

}

void HAL_UART_RxCpltCallback (UART_HandleTypeDef * huart){
	uint8_t h, m, s;
	uint32_t total_seconds;
	BaseType_t xHigherPriorityTaskWoken = pdFALSE;
	printf("%s\r\n", buffer);
	h = atoi ((char *)buffer);
	m = atoi((char *)&buffer[3]);
	s = atoi((char *)&buffer[6]);
	total_seconds = h*3600 + m*60 + s;
	xTaskNotifyFromISR(displayTaskHandle, total_seconds, eSetValueWithOverwrite, &xHigherPriorityTaskWoken);
	portYIELD_FROM_ISR( xHigherPriorityTaskWoken );
	/*if(ch == 'r'){
		vTaskNotifyGiveFromISR(displayTaskHandle, &xHigherPriorityTaskWoken);
		portYIELD_FROM_ISR( xHigherPriorityTaskWoken );
	}
	else{
		printf("Invalid entry, enter 'r' to reset time\r\n\n");
	}
	HAL_UART_Receive_IT(&huart1, buffer, 8);*/

	//portYIELD_FROM_ISR( xHigherPriorityTaskWoken );
}

void userApp() {
	printf("Starting application\r\n\n");

	HAL_UART_Receive_IT(&huart1, buffer, 8);
	__HAL_TIM_CLEAR_IT(&htim6, TIM_IT_UPDATE);
	HAL_NVIC_GetPendingIRQ(TIM6_DAC_IRQn);
	HAL_TIM_Base_Start_IT(&htim6);

	xTaskCreate(displayTask, "Display Task 1", 200, NULL, 2, &displayTaskHandle);
	timeSemaphore = xSemaphoreCreateBinary();
	vTaskStartScheduler();

	while(1) {
	}
}

void displayTask(void * pvParameters) {
	uint32_t sec = 0, TNV;						//Task Notification Value(TNV)
	printf("Starting Display Task\r\n\n");
	printf("Time: %02lu:%02lu:%02lu\r\n", sec/3600, (sec%3600)/60, sec%60);
	while(1) {
		//check for semaphore
		if(xSemaphoreTake(timeSemaphore, 1) == pdTRUE){
			sec++;
			printf("Time: %02lu:%02lu:%02lu\r\n", sec/3600, (sec%3600)/60, sec%60);
			//printf("Time: %lu\r\n", sec);
		}

		//check for task notification
		TNV = ulTaskNotifyTake(pdTRUE, 1);
		if(TNV > 0){
			printf("Setting time\r\n\n");
			sec = TNV;
			printf("Time: %02lu:%02lu:%02lu\r\n", sec/3600, (sec%3600)/60, sec%60);
		}
	}
}


