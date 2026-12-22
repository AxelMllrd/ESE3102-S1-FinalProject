/*
===============================================================================
 Name        : Main.c
 Author      : Basel Mohamed and Axel Mollard (basis provided by Paul Zammit)
 Decription  : Testing of whole system and FreeRTOS Tasks
===============================================================================
*/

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
#include "semphr.h"
#include "SPILibrary.h"
#include "ADCLibrary.h"
#include <string.h> // For streln

// This is Vdd/2^7. Relevant to MCP4131
#define DIG_POT_QUANTUM	(3.3/128)

// TODO: insert other include files here
// These are hooks defined below as simple traps
void vApplicationMallocFailedHook(void);
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName);
unsigned ulGetStatTimerVal(void);

// TODO: insert other definitions and declarations here
// These are declarations of the tasks (which are C functions)
// NB: Names of tasks can be anything you want but..
// ..they usually start with a “v” in freeRTOS
void vDataRxedTask(void*);
void vDataTxedTask(void*);
void vDataLogTask(void*);
void vControlTask(void*);

//Leave this here
extern uint8_t FreeRTOSDebugConfig[]; //Dummy
//Declare any global variables here

//Array required to generate task statistics
char ptrTaskList[200];

// Number of samples
#define LOG_SAMPLE_COUNT 9 //600 // 1.8s of logging at 3ms intervals
//For sampling
float log_data[LOG_SAMPLE_COUNT];

//Task handles (pointers to task-related structures)
TaskHandle_t xDataRxedTaskHandle = NULL;
TaskHandle_t xDataTxedTaskHandle = NULL;
TaskHandle_t xDataLogTaskHandle = NULL;
TaskHandle_t xControlTaskHandle = NULL;

// Mutex for adc
SemaphoreHandle_t xADCMutex = NULL;

//volatile float adc_val = 0; // To test adc by itself
volatile float Vin = 0.0f;

/*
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
*/

//****************************** MAIN ******************************

int main(void) {

/* TESTING UART BY ITSELF

	//xTaskCreate(vTestUartTask, "UART_Test", 256, NULL, 1, &xDataRxedTaskHandle);
	//vTaskStartScheduler(); //Start Scheduler
	//while (1);
*/ 
/* TESTING ADC BY ITSELF
	ConfigADC();
	while(1){
		adc_val = grabAnADConversion();
	}

*/

	// Status variables initiated during task creation
	BaseType_t xStatusDataRxedTask = pdPASS;
	BaseType_t xStatusDataTxedTask = pdPASS;
	BaseType_t xStatusDataLogTask = pdPASS;
	BaseType_t xStatusControlTask = pdPASS;

	// Leave this here
	if (FreeRTOSDebugConfig[0] == 0) { //dummy
		for (;;)
			; //dummy
	}

	// Create the tasks here using the function “xTaskCreate()”
	xTaskCreate(vDataLogTask, "vDataLogTask", 100, (void*) 1, 2, &xDataLogTaskHandle);
	xTaskCreate(vControlTask, "vControlTask", 300, (void*) 1, 3, &xControlTaskHandle);
	xTaskCreate(vDataRxedTask, "vDataRxedTask", 100, (void*) 1, 4, &xDataRxedTaskHandle);
	xTaskCreate(vDataTxedTask, "vDataTxedTask", 350, (void*) 1, 1, &xDataTxedTaskHandle);


    xADCMutex = xSemaphoreCreateMutex(); // Create MUTEX for the ADC to be used by control OR data log task

	// Configure UART, SPI, and ADC
   	UART_ConfigUART();
   	ConfigSPI();
   	ConfigADC();

 	// Leave these here
	vTaskGetRunTimeStats(ptrTaskList);	//Enable Statistics
	vTaskStartScheduler(); //Kick-off scheduler

	// Leave these here
	if (xStatusDataRxedTask == pdPASS)
		vTaskDelete(xDataRxedTaskHandle); // The task was created.  Use the task's handle to delete the task.

	if (xStatusDataTxedTask == pdPASS)
		vTaskDelete(xDataTxedTaskHandle);  //The task was created.  Use the task's handle to delete the task.

	if (xStatusDataLogTask == pdPASS)
		vTaskDelete(xDataLogTaskHandle);  //The task was created.  Use the task's handle to delete the task.

	if (xStatusControlTask == pdPASS)
		vTaskDelete(xControlTaskHandle); // The task was created.  Use the task's handle to delete the task.

	return 0;
}


// FOLLOWING IS THE DEFINITION OF THE TASKS
// TASK 1
// Data Logging task -- Runs every 3ms
// Make sure ADC is only accessed by obe task, mutex maybe??
//
void vDataLogTask(void* pvParam) {
	configASSERT(((uint32_t ) pvParam) == 1);

// Define local variables
// For delay
	TickType_t xLastWakeTime;
	const TickType_t xPeriod = pdMS_TO_TICKS(3); // Simply converts ms into ticks
	xLastWakeTime = xTaskGetTickCount(); // Current tick count. Only time you write to xLast.. then it's updated automatically
	// xLast is the time the task starts being unblocked

	//For being notified
	uint32_t xEvent;
	unsigned log_active = 0;
	unsigned idx_sample = 0;
	float adc_val = 0; // Match return value of function

	unsigned missed_samples = 0;



	while (1) {

		// Block task for precisely 3ms (consider: vTaskDelayUntil())
		vTaskDelayUntil(&xLastWakeTime, xPeriod);

		xEvent = ulTaskNotifyTake(pdTRUE, 0); // Returns how many notifications we received
		// ... cant delay bcs this task is periodic, hence 0

		if(xEvent != 0){
			// If we were notified at least once
			missed_samples = 0;
			log_active = 1;
			idx_sample = 0;

		}
		if(log_active == 1){
			if(xSemaphoreTake(xADCMutex, pdMS_TO_TICKS(1)) == pdTRUE){

				adc_val = grabAnADConversion(); // Grab one voltage value

				xSemaphoreGive(xADCMutex); // Give back Mutex, VIMP
				log_data[idx_sample] = adc_val;

				if(idx_sample == LOG_SAMPLE_COUNT-1){
					log_active = 0;
					xTaskNotifyGive(xDataTxedTaskHandle);

				}
				else idx_sample++;
			}else{
				missed_samples++; // Samples we didnt take bcs mutex was busy
			}
		}
	}
	vTaskDelete( NULL);
}


// TASK 2
// Control task -- Runs every 10ms
void vControlTask(void* pvParam) {
	// Verify the parameter passed during task creation
	configASSERT(((uint32_t ) pvParam) == 1);

	// Define local variables
	TickType_t xLastWakeTime = xTaskGetTickCount();
	const TickType_t xPeriod = pdMS_TO_TICKS(10);
	float Vout = 0.0f;
	float error = 0.0f;
	float  Kp = 1.0f /DIG_POT_QUANTUM, wiper_position = 64.f; // Kp converts the voltage error into the corresponding number of wiper steps
															 // Initialise the wiper position to mid-scale
	unsigned short command = 0; 


	//Infinite loop here
	while (1) {

		// Block until the next scheduled execution to maintain a 10 ms period
		vTaskDelayUntil(&xLastWakeTime, xPeriod);

		// Obtain the ADC mutex, shared with the Data Logging task
		if (xSemaphoreTake(xADCMutex, pdMS_TO_TICKS(1)) == pdTRUE) {
			Vout = grabAnADConversion();
			xSemaphoreGive(xADCMutex); // Release the ADC mutex
		}
		else continue; // Skip this iteration if the mutex could not be obtained

		// Calculate the error between the reference (from grabAnADConversion function) and measured output voltages
		error = Vin - Vout;

		// Update the wiper position. Given the potentiometer connections (P0A to gnd and P0B to Vdd), ...
		// ... decreasing the wiper position increases the output voltage
		wiper_position -= Kp * error;

		// Limit wiper position to the physical range of the MCP4131 (2^7)
		if (wiper_position > 128.0f) wiper_position = 128.0f;
		if (wiper_position < 0.0f) wiper_position = 0.0f;

		// Truncate the wiper position to an integer short and combine it with the write instruction
		command = WRITE_WIPER_COMMAND_DATA((unsigned short)wiper_position);


		// Send command to MCP4131
		initSPITrans(&command, 2, 16);
	}

	vTaskDelete( NULL);
}

// TASK 3
// Task runs when data has been received via UART
void vDataRxedTask(void* pvParam) {
	// Verify the parameter passed during task creation
	configASSERT(((uint32_t ) pvParam) == 1);

	//Define local variables here
	unsigned NoBytesRxed;
	const unsigned char *RxBufferPtr;
	volatile char buffer[16];
	unsigned temp = 0;

	while (1) {

		// Suspend the task until resumed by the UART ISR upon reception of data
		vTaskSuspend(NULL); 

		// Obtain a pointer to the received data and the number of bytes received
		RxBufferPtr = UART_GrabRxedData(&NoBytesRxed);

		// Copy and process the received characters (maximum of 16 bytes)
		// Note that the voltage is sent as a three-digit number (000-330)
		temp = 0;
		for (int i = 0; i < NoBytesRxed && i < 16; i++){
			char c = RxBufferPtr[i];
			buffer[i] = c;

			// Stop processing upon reaching a terminating character
			if (c == '\n' || c == '\r' || c == '\0') break;

			// Reject non-numeric characters and default to 0 V
			if (c < '0' || c > '9') {
				temp = 0;
				break;
			}

			// Convert successive ASCII digits into a decimal integer
			temp = 10 * temp + c - '0';
		}

		// Limit the reference voltage to 3.30 V
		if (temp > 330) temp = 330;
		// Convert the three-digit input to a voltage (e.g. 150 -> 1.50 V)
		Vin = (float)temp / 100.f;

		// Notify vDataLogTask to initiate data logging
		xTaskNotifyGive(xDataLogTaskHandle);
	}
	// Delete the task should execution ever reach this point (decided by Scheduler)
	vTaskDelete( NULL);
}

//TASK 4
//Task runs when data has been transmitted
void vDataTxedTask(void* pvParam) {
	configASSERT(((uint32_t ) pvParam) == 1);

	//Define local variables here
	uint32_t xLogEvent = 0;
	uint32_t LogSampleVal = 0;
	char LogTxBuffer[297]; // Buffer 99 voltages at a time (3*99)
	unsigned TxBufferIdx = 0;

	while (1) {

		xLogEvent = ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

		if(xLogEvent != 0){
			// Log data is ready to be transmitted
			for(unsigned ii=0; ii < LOG_SAMPLE_COUNT; ii++){

				LogSampleVal = (uint32_t)(100.0f * log_data[ii] + 0.5f);; // to switch it to int without losing dec places
				char hundreds = LogSampleVal / 100 +'0'; // eg 215, here i have 2 but as a character (asci)
				char tens = (LogSampleVal / 10) % 10 +'0';
				char ones = LogSampleVal%10 + '0';

				//Store in buffer
				LogTxBuffer[TxBufferIdx++] = hundreds;
				LogTxBuffer[TxBufferIdx++] = tens;
				LogTxBuffer[TxBufferIdx++] = ones;
				LogTxBuffer[TxBufferIdx++] = ' ';

				if(TxBufferIdx == 297){
					UART_InitDataTrans(LogTxBuffer, TxBufferIdx);
					vTaskSuspend(NULL);
					TxBufferIdx = 0;
				}

			}
			if(TxBufferIdx != 0){
				UART_InitDataTrans(LogTxBuffer, TxBufferIdx);
				vTaskSuspend(NULL);
				TxBufferIdx = 0;
			}

		}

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
