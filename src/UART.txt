#ifdef __USE_CMSIS
#include "LPC11xx.h"
#endif

#include "UARTLibrary.h"
#include "stdio.h"
#include "math.h"
#include "stdbool.h"




void UART_IRQHandler(void); // Not defined in header file


/*Function returns a pointer to the Receive Buffer which will contain the message..
 *..received over the UART. The number or received bytes is returned in NoBytesRxed...
 *..This function should only be used/called in the Task whose handle is: xDataRxedTaskHandle..
 *..otherwise you have no guarantees that the whole message has been received.*/

static unsigned char RxBufferMessage[UART_RX_BUFFER_SIZE];
static volatile unsigned RxNoBytesCount = 0; // To write the value of bytes received somewhere
static volatile unsigned RxMessageIdx = 0;
static unsigned TxStatusFlag = 0;

const unsigned char* UART_GrabRxedData(unsigned* NoBytesRxed){
	// If called by another tasked, it will just be stuck in an infinite loop. Preferably
	// we write some kind of output error message
	if (xDataRxedTaskHandle == NULL ){
		while(1);
	}

	if (NoBytesRxed != NULL){
		*NoBytesRxed = RxNoBytesCount;
	}

	return RxBufferMessage;

}

void UART_IRQHandler(void){

	BaseType_t xHigherPriorityTaskWoken = pdFALSE;
	unsigned IIRVal = LPC_UART->IIR;

	if (!(IIRVal & 1)) {
		switch ((IIRVal >> 1) & 7u) { //  321x AND 0111
		case 1: // THRE (starter code)
		{
			TxStatusFlag = UART_ReLoadTxFIFO();

			if(TxStatusFlag == 1){ // Returns 0 if more bytes remain and 1 when all are sent
				if(xDataTxedTaskHandle != NULL){ // Make sure it's from the TX task
					xHigherPriorityTaskWoken
					= xTaskResumeFromISR(xDataTxedTaskHandle);
				}
			}
			break;
		}

		case 2: // RDA
		{
			while (LPC_UART->LSR & 0x01) { // Only read while RBR has valid data (LSR=1)
				unsigned char CurrentRxByte = (unsigned char)(LPC_UART->RBR & 0xFF); // Mask 8 bits of 32

				if (CurrentRxByte == '\r') { // End of message?
					RxBufferMessage[RxMessageIdx] = '\0';
					RxNoBytesCount = RxMessageIdx; // Store how many bytes were transferred
					RxMessageIdx = 0; // Reset the index

					// Go to Rx data task
					if (xDataRxedTaskHandle != NULL) { // Make sure the right task called before going
						xHigherPriorityTaskWoken =
								xTaskResumeFromISR(xDataRxedTaskHandle);
					}
				} else if (CurrentRxByte != '\n') {
					if (RxMessageIdx < (UART_RX_BUFFER_SIZE - 1)) { // Makes sure limit isnt exceeded
						RxBufferMessage[RxMessageIdx++] = CurrentRxByte;
					}
				}
			}
			break;
		}

		case 3: // RLS (starter code)
		{
			while (1);

			break;
		}

		case 6: // CTI (same logic as RDA but for one bit)
		{
			while (LPC_UART->LSR & 0x01) {
				unsigned char CurrentRxByte = (unsigned char)(LPC_UART->RBR & 0xFF);

				if (CurrentRxByte == '\r') {
					RxBufferMessage[RxMessageIdx] = '\0';
					RxNoBytesCount = RxMessageIdx;
					RxMessageIdx = 0;

					if (xDataRxedTaskHandle != NULL) {
						xHigherPriorityTaskWoken =
								xTaskResumeFromISR(xDataRxedTaskHandle);
					}
				}else if (CurrentRxByte != '\n') {
				    if (RxMessageIdx < (UART_RX_BUFFER_SIZE - 1)) {
				    	RxBufferMessage[RxMessageIdx++] = CurrentRxByte;
				    }
				}
			}
			break;
		}
		default:
			while (1)
				;
		}
	}

	// Switch immediately to an unblocked higher-priority task on ISR exit
	portYIELD_FROM_ISR(xHigherPriorityTaskWoken); // [Added by me]
	return;

}
