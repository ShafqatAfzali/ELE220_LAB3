#include <stdbool.h>
#include "main.h"
#include "cmsis_os2.h"
#include "my_printf.h"
#include <stdio.h>

GPIO_TypeDef* EXT_LED_GPIO_Port[4] = {
    EXT_LED1_GPIO_Port,
    EXT_LED2_GPIO_Port,
    EXT_LED3_GPIO_Port,
    EXT_LED4_GPIO_Port
};

uint16_t EXT_LED_Pin[4] = {
    EXT_LED1_Pin,
    EXT_LED2_Pin,
    EXT_LED3_Pin,
    EXT_LED4_Pin
};

int led_delay[4]={
		400,
		500,
		600,
		700};

char* thread_name[4]={
		"led_1_thread",
		"led_2_thread",
		"led_3_thread",
		"led_4_thread"};

osThreadId_t thread_ids[4];

osSemaphoreId_t semaphor_id;


bool led_pin_def[4]={
		false, //PA6 led_1
		true, //PB6 led_2
		false, //PA5 led_3
		true //PA7 led_4
};


void Idle_Thread_Func(void *arg)
{
    while (true) {
		//den røde led-en (led8=PA10) skal vise at det er i sovemodus

		HAL_GPIO_WritePin(SLEEP_LED_GPIO_Port, SLEEP_LED_Pin,GPIO_PIN_SET);

    	__WFE();

		HAL_GPIO_WritePin(SLEEP_LED_GPIO_Port, SLEEP_LED_Pin,GPIO_PIN_RESET);

    }
}


void Thread_Func(void *arg)
{

	uint32_t thread_number= (uint32_t) arg;

	//alle led-ene slått av i starten
	if(!led_pin_def[thread_number]){
		HAL_GPIO_WritePin(EXT_LED_GPIO_Port[thread_number], EXT_LED_Pin[thread_number],GPIO_PIN_SET);

	}


	while (true){


			osSemaphoreAcquire(semaphor_id,osWaitForever);

			if(led_pin_def[thread_number]){
				HAL_GPIO_WritePin(EXT_LED_GPIO_Port[thread_number], EXT_LED_Pin[thread_number],GPIO_PIN_SET);
				MyPrintf("\nLED %u ON",(thread_number+1));
				osDelay(led_delay[thread_number]);

				HAL_GPIO_WritePin(EXT_LED_GPIO_Port[thread_number], EXT_LED_Pin[thread_number],GPIO_PIN_RESET);
				MyPrintf("\nLED %u OFF",(thread_number+1));
				osDelay(led_delay[thread_number]);
			} else{
				HAL_GPIO_WritePin(EXT_LED_GPIO_Port[thread_number], EXT_LED_Pin[thread_number],GPIO_PIN_RESET);
				MyPrintf("\nLED %u ON",(thread_number+1));
				osDelay(led_delay[thread_number]);

				HAL_GPIO_WritePin(EXT_LED_GPIO_Port[thread_number], EXT_LED_Pin[thread_number],GPIO_PIN_SET);
				MyPrintf("\nLED %u OFF",(thread_number+1));
				osDelay(led_delay[thread_number]);
			}

			osSemaphoreRelease(semaphor_id);
	}
}


bool My_Threads_Init(uint32_t nmb_of_leds)
{


	if(nmb_of_leds>4){
		MyPrintf("\ntoo many leds to turn on");
		return false;
	} else{

		semaphor_id=osSemaphoreNew(nmb_of_leds,nmb_of_leds,NULL);
		MyPrintf("\n%u token at start",osSemaphoreGetCount(semaphor_id));

		for(int i=0; i<4; i++){
			osThreadAttr_t thread_spes={};

			thread_spes.name=thread_name[i];

			thread_ids[i] = osThreadNew(Thread_Func, (void*)(uint32_t)i, &thread_spes);
			//MyPrintf("\n!!!!!!!!!!!!!  starta thread %i  !!!!!!!!!!!!!",i);
			if(thread_ids[i]==NULL){
				MyPrintf("failed to create thread %i",i);
				break;
				return false;
			}
		}


		//lager idle thread slik at det går i sleep mode når denne kjøres;
	    osThreadAttr_t idle_spes = {};
	    idle_spes.name="idle_thread";
	    idle_spes.priority=osPriorityIdle;
	    osThreadNew(Idle_Thread_Func, NULL, &idle_spes);

		return true;
	}



}
