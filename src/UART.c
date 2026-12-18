#ifdef __USE_CMSIS
#include "LPC11xx.h"
#endif

#include "UARTLibrary.h"
#include "stdio.h"
#include "math.h"
#include "stdbool.h"
void UART_IRQHandler(void); // Not defined in header file

// Global vars for rxing
static unsigned char RxBufferMessage[UART_RX_BUFFER_SIZE];
static volatile unsigned RxNoBytesCount = 0; // To write the value of bytes received somewhere
static volatile unsigned RxMessageIdx = 0;
static unsigned TxStatusFlag = 0;

// Global variables for transmission
static unsigned char TxData[UART_TX_BUFFER_SIZE];
static volatile unsigned indexInTxData = 0;
static volatile unsigned NoBytesToTx = 0;

void UART_ConfigUART(void) {
	// Mandatory configuration
	LPC_SYSCON->SYSAHBCLKCTRL |= (1u << 16); // Enable IO config clock
	LPC_IOCON->PIO1_6 = 0xD1; // Enable RXD Bit 0=1 and 0xD0 is the default, so we only modify the mode
	LPC_IOCON->PIO1_7 = 0xD1; // Enable TXD

	// Enable UART
	LPC_SYSCON->SYSAHBCLKCTRL |= (1 << 12); //Enable UART clock
	LPC_SYSCON->UARTCLKDIV = 0x1; //Clock divide

	// Baud rate
	LPC_UART->LCR = (1u << 7); // DLB=1 is a condition for the next two lines
	LPC_UART->DLM = 0;
	LPC_UART->DLL = 0xFA; // 250 in dec
	LPC_UART->LCR &= ~(1u << 7); // DLB=0 for the remainder of config
	LPC_UART->FDR = 1u | (4u << 4); // Div = 1, Mul =4

	// Set to Rs232 8N1
	LPC_UART->LCR = 3u; // Bits 1:0 = 3 (8 bits of message) and bit 2 = 0 (1 stop bit)

	// Set FIFO
	LPC_UART->FCR = 7u | (1u << 6); // Set bits 0,1,2 (en FIFO, reset TX, RX) and bit 6 (4 bytes)

	// Enable interrupts
	LPC_UART->IER = 5u; // Set bits 0,1,2
	NVIC_SetPriority(UART_IRQn, 2); // Moderate priority
	NVIC_EnableIRQ(UART_IRQn);

	return;
}

void UART_InitDataTrans(char* ptr, unsigned noBytesToTx){

    // Make sure that bounds of the Tx buffer are respected
    configASSERT(ptr != NULL);
    configASSERT(noBytesToTx > 0);
    configASSERT(noBytesToTx < UART_TX_BUFFER_SIZE);


    // Make sure that a previous transmission is not in progress
    configASSERT((LPC_UART->IER & (1u<<1)) == 0);
    configASSERT((LPC_UART->LSR & (1u<<5)) != 0);

    // Disable THRE interrupt
    LPC_UART->IER &= ~(1u<<1);

    // Disable transmission
    LPC_UART->TER = 0u;

    unsigned tmp = noBytesToTx;
    unsigned ii = 0;

    // Fill up Tx FIFO with the first 16 bytes..
    //..or fewer if the message is shorter than 16 bytes
    for(; (ii < 16) && (tmp > 0); ii++){
        LPC_UART->THR = (unsigned char)ptr[ii];
        tmp--;
    }

    // Initialise the global Tx buffer with the remaining bytes
    for(unsigned jj = 0; jj < tmp; jj++){
        TxData[jj] = ptr[ii + jj];
    }

    NoBytesToTx = tmp;
    indexInTxData = 0;

    // Kick-off transmission
    LPC_UART->TER = (1u<<7);

    // Enable THRE interrupt to reload FIFO when it is empty
    LPC_UART->IER |= (1u<<1);

}

unsigned UART_ReLoadTxFIFO(void){

    // Check whether there is any more data to be loaded..
    //..into the Tx FIFO
    if(NoBytesToTx == 0){

        // Disable THRE interrupt since transmission is complete
        LPC_UART->IER &= ~(1u<<1);

        indexInTxData = 0;

        return 1;
    }

    // Reload Tx FIFO with a maximum of 16 bytes
    for(unsigned ii = 0; (ii < 16) && (NoBytesToTx > 0); ii++){

        LPC_UART->THR = TxData[indexInTxData];
        indexInTxData++;
        NoBytesToTx--;
    }

    return 0; // Data still to be transmitted
}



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
