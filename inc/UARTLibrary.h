/*
 * UARTLibrary.h
 *
 *  Created on: 7 Oct 2019
 *      Author: User
 */

#ifndef UARTLIBRARY_H_
#define UARTLIBRARY_H_

#include "FreeRTOS.h"
#include "task.h"

/*Size of the transmit buffer, where the transmit buffer is an array in which..
 *..the message to be transmitted is held/copied to*/
#define UART_TX_BUFFER_SIZE	300
/*Size of the receive buffer, where the receive buffer is an array in which..
 *..the message received is held until the termination character ('\r') is received..
 *..indicating that the whole message has been received*/
#define UART_RX_BUFFER_SIZE	100

/*Configure UART
 *Function Configures the UART: 9600 baud, 8 data bits, 1 stop bit, no parity bit
 *Interrupt source events enabled: Rx data available, Tx FIFO empty and Rx line status
 *NB: Function enable IRQ 21. Priority: 0*/
void UART_ConfigUART(void);

/*Function configures a data (message) transfer.
 *The function loads the first few (16) bytes of the message into the UART's..
 *..Tx FIFO, loads the rest of the message into the transmit buffer with the..
 *..and enables (i.e, 'kicks off') transmission.
 *NB: The array of data to be transmitted should be passed as *ptr. noBytesToTx should..
 *..be set to the number of bytes to Transmit, which must be less than UART_TX_BUFFER_SIZE.*/
void UART_InitDataTrans(char* ptr, unsigned noBytesToTx);

/*Function returns a pointer to the Receive Buffer which will contain the message..
 *..received over the UART. The number or received bytes is returned in NoBytesRxed...
 *..This function should only be used/called in the Task whose hand is: xDataRxedTaskHandle..
 *..otherwise you have no guarantees that the whole message has been received.*/
const unsigned char* UART_GrabRxedData(unsigned* NoBytesRxed);

/*Function re-loads the Tx FIFO of the UART following a call to ..
 *..UART_InitDataTrans(*,*). The function returns 0 to indicate that..
 *..there is data still to be transmitted and 1 to indicated that ..
 *..all data in the transmit buffer has been transmitted. Use this..
 *..function to re-load the Tx FIFO of the UART once the first 16 bytes..
 *..loaded in the Tx FIFO by UART_InitDataTrans(*,*) have been transmitted.*/
unsigned UART_ReLoadTxFIFO(void);

/*The following WEAK variable declaration of type TaskHandle_t (task handle)..
 *..will be overridden by the declaration of a variable with the same name..
 *..and type by the user in some other file. The user should always declare..
 *..a "TaskHandle_t xDataRxedTaskHandle" variable and initialise it to a task..
 *..which will run when data has been received (i.e. on reception of the ..
 *..terminator '\r' character)*/
TaskHandle_t __attribute__((weak)) xDataRxedTaskHandle;


/*The following WEAK variable declaration of type TaskHandle_t (task handle)..
 *..will be overridden by the declaration of a variable with the same name..
 *..and type by the user in some other file. The user should always declare..
 *..a "TaskHandle_t xDataTxedTaskHandle" variable and initialise it to a task..
 *..which will run when the data submitted for transmission is transmitted*/
TaskHandle_t __attribute__((weak)) xDataTxedTaskHandle;

#endif /* UARTLIBRARY_H_ */
