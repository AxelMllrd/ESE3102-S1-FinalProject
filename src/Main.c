#ifdef __USE_CMSIS
#include "LPC11xx.h"
#endif

#include <cr_section_macros.h>
#include "FreeRTOS.h"
#include "FreeRTOSConfig.h"
#include "task.h"
#include "math.h"
#include "stdio.h"
#include "UARTLibrary.h"
#include "SPILibrary.h"
#include "ADCLibrary.h"
#include <string.h> // For streln

//#include "test.h"

/*
#ifdef TEST_PROJECT
int main(void) {
	main_test();

	return 0;
}

#define main __main_testing__
#endif // TEST_PROJECT
*/

//This is Vdd/2^7. Relevant to MCP4131
#define DIG_POT_QUANTUM	(3.08/128)

// TODO: insert other include files here
//These are hooks defined below as simple traps
void vApplicationMallocFailedHook(void);
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName);
unsigned ulGetStatTimerVal(void);

// TODO: insert other definitions and declarations here
//These are declarations of the tasks (which are C functions)
//NB: Names of tasks can be anything you want but..
//..they usually start with a “v” in freeRTOS
void vDataRxedTask(void*);
void vDataTxedTask(void*);
void vDataLogTask(void*);
void vControlTask(void*);

//Leave this here
extern uint8_t FreeRTOSDebugConfig[]; //Dummy
//Declare any global variables here

//Array required to generate task statistics
char ptrTaskList[200];

//Task handles (pointers to task-related structures)
TaskHandle_t xDataRxedTaskHandle = NULL;
TaskHandle_t xDataTxedTaskHandle = NULL;
TaskHandle_t xDataLogTaskHandle = NULL;
TaskHandle_t xControlTaskHandle = NULL;

//volatile float adc_val = 0; // To test adc by itself

//----------- TEST UART TASK FOR UART----------
void vTestUartTask(void *pvParam) {
	// Required data to be passed to UART_InitDataTrans
    unsigned NoBytesRxed; // Number of bytes
    const unsigned char *RxBufferPtr; // Pointer

    char RxMessage[] = "Received Voltage : ";
    UART_InitDataTrans(RxMessage, strlen(RxMessage));

    while (1) {
        vTaskSuspend(NULL);
        RxBufferPtr = UART_GrabRxedData(&NoBytesRxed); // Grab the read data
        UART_InitDataTrans((char *)RxBufferPtr, NoBytesRxed); // Initiate data trasnfer
    }
}

//----------- main----------

int main(void) {

	UART_ConfigUART();

	xTaskCreate(vTestUartTask, "UART_Test", 256, NULL, 1, &xDataRxedTaskHandle);

	vTaskStartScheduler(); //Start Scheduler

	while (1);

/* TESTING ADC ALONE
	ConfigADC();
	while(1){
		adc_val = grabAnADConversion();
	}

*/

/*
//Status variables initiated during task creation
	BaseType_t xStatusDataRxedTask;
	BaseType_t xStatusDataTxedTask;
	BaseType_t xStatusDataLogTask;
	BaseType_t xStatusControlTask;

//Leave this here
	if (FreeRTOSDebugConfig[0] == 0) { //dummy
		for (;;)
			; //dummy
	}

//Create the tasks here using the function “xTaskCreate()”
	//Configure UART
	//Configure SPI
	//Configure ADC

//Leave these here
	vTaskGetRunTimeStats(ptrTaskList);	//Enable Statistics
	vTaskStartScheduler(); //Kick-off scheduler

	//Leave these here
	if (xStatusDataRxedTask == pdPASS)
		vTaskDelete(xDataRxedTaskHandle); // The task was created.  Use the task's handle to delete the task.

	if (xStatusDataTxedTask == pdPASS)
		vTaskDelete(xDataTxedTaskHandle);  //The task was created.  Use the task's handle to delete the task.

	if (xStatusDataLogTask == pdPASS)
		vTaskDelete(xDataLogTaskHandle);  //The task was created.  Use the task's handle to delete the task.

	if (xStatusControlTask == pdPASS)
		vTaskDelete(xControlTaskHandle); // The task was created.  Use the task's handle to delete the task.
		*/

	return 0;
}


//FOLLOWING IS THE DEFINITION OF THE TASKS
//TASK 1
//Data Logging task -- Runs every 3ms
void vDataLogTask(void* pvParam) {
	configASSERT(((uint32_t ) pvParam) == 1);

//Define local variables

//Infinite loop here
	while (1) {

		// Block task for precisely 3ms (consider: vTaskDelayUntil())

		//If Vin has changed (this must be signalled by the UART data..
		//.. receive function), start logging Vout values until..
		//..an appropriate time later

		//Whenever a certain number of Vout values have been logged and..
		//..buffered, “notify” (i.e., unblock) the UART data transmit task..
		//.. (consider xTaskNotifyGive() function)
	}
	//Include this. Might be used by scheduler
	vTaskDelete( NULL);
}
//TASK 2
//Control task -- Runs every 10ms
void vControlTask(void* pvParam) {

	configASSERT(((uint32_t ) pvParam) == 1);

	//Define local variables

	//Infinite loop here
	while (1) {
		// Block task for precisely 10ms (consider: vTaskDelayUntil())

		//When it unblocks, sample Vout and calculate the error

		//Control the wiper position of the MCP4131
	}

	vTaskDelete( NULL);
}

//TASK 3
//Task runs when data has been received
void vDataRxedTask(void* pvParam) {
	//Line required by scheduler
	configASSERT(((uint32_t ) pvParam) == 1);

	//Define local variables here

	//infinite loop
	while (1) {

		//This task should suspends itself and is re-animated..
		//.. by the UART ISR when data is received

		//grab the received data from the UART buffer..
		//..(which should be a Vin value)

		//Parse the received data to formulate a float..
		//..(ex 125-> 1.25v). Be sure not to exceed Vdd
	}
	//Include this. Might be used by scheduler
	vTaskDelete( NULL);
}

//TASK 4
//Task runs when data has been transmitted
void vDataTxedTask(void* pvParam) {
	configASSERT(((uint32_t ) pvParam) == 1);

	//Define local variables here
	//Infinite loop goes here
	while (1) {

		//Wait indefinitely to be “notified” i.e. unblocked..
		//..(consider the “ulTaskNotifyTake()” freeRTOS function)..
		//..by the data logging task when enough data has been collected

		//Once notified by the data logging task, dispatch the..
		//..logged data to the UART to be transmitted

		//Task suspends itself and is re-animated by UART ISR..
		//..when the first buffer-full is transmitted

		//Reload the UART buffer when the first buffer-full has been..
		//.. transmitted and then suspend the task again until all data..
		//.. has been transmitted. When the reloaded data is transmitted..
		//.. repeat the procedure until all data has been transmitted
	}
	//Include this. Might be used by scheduler
	vTaskDelete( NULL);
}

//Hooks
void vApplicationMallocFailedHook(void) {
	while (1);
}

//Hooks
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName) {
	while (1);
}
