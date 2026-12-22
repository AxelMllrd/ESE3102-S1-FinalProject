/*
===============================================================================
 Name        : SPILibrary.c
 Author      : Paul Zammit (edited by Basel Mohamed and Axel Mollard)
 Decription  : SPI configuration, transmission initiation function, and test main
===============================================================================
*/

#ifdef __USE_CMSIS
#include "LPC11xx.h"
#endif

#include "SPILibrary.h"

//Global Vars
unsigned char SPI_TxBuffer[SPI_BUFFER_SIZE];
unsigned SPI_idxTxBuffer =0;
unsigned SPI_noByteToTx = 0; // Bytes still to be loaded into the Tx FIFO
unsigned char SPI_RxBuffer[SPI_BUFFER_SIZE];
unsigned SPI_idxRxBuffer =0;

//Main
/*
int main(void) {

	// Local Variables
	unsigned char CDat = INC_WIPER_COMMAND_DATA; // Step = 3.08/(2^7) = 0.0240625V
	unsigned short SDat = WRITE_WIPER_COMMAND_DATA(0x000);

	// Configure SPI
	ConfigSPI();

	// Repeatedly sweep the wiper from code 0 to code 128
	while (1)
	{
		// Each sweep starts with a 16-bit write of code 0
		initSPITrans(&SDat,2,16);

		for(int ii = 0; ii<0x80; ii++)
		{
			// Each 8-bit increment command advances the wiper by one position
			initSPITrans(&CDat,1,8);

			#ifdef __READ_WIPER_VALS__
				// Read 30 Wiper values for debugging purposes (debug capture)
				if(idxBuffer < SPI_BUFFER_SIZE)
				{
					SDat = READ_WIPER_COMMAND_DATA;
					initSPITrans(&SDat,2,16);

					// Reassemble the response from the two bytes stored by the ISR
					buffer[idxBuffer] = (unsigned short)((SPI_RxBuffer[1]<<8)|SPI_RxBuffer[0]);
					idxBuffer++;
				}
			#endif

		}
	}

	return 0 ;
}
*/
// Confgure the SPI interface
void ConfigSPI(void)
{
	/*Configure SSP/SPI pins:
	 * MOSI0=>PIO0_9, MISO0=>PIO0_8, SSEL0=>PIO0_2, SCK0=>PIO2_11*/

	// MOSI
	LPC_IOCON->PIO0_9 &= ~(7u);
	LPC_IOCON->PIO0_9 |= 1u; // MOSI0

	// MISO
	LPC_IOCON->PIO0_8 &= ~(7u);
	LPC_IOCON->PIO0_8 |= 1u; // MISO0

	// SSEL
	LPC_IOCON->PIO0_2 &= ~(7u);
	LPC_IOCON->PIO0_2 |= 1u; // SSEL0
	LPC_IOCON->SSEL1_LOC &= ~3u; // SSEL1 on PIO2_0

	// SCK
	// Route SCK0 to PIO2_11 as wired on the board, then select its pin function
	LPC_IOCON->SCK_LOC &= ~3u;
	LPC_IOCON->SCK_LOC |= 1u; 
	LPC_IOCON->PIO2_11 &= ~(7u);
	LPC_IOCON->PIO2_11 |= 1u; // SCK0

	// Enable SSP0 peripheral clock
	LPC_SYSCON->SYSAHBCLKCTRL |= (1u<<11); // SSP0 enabled (default)
	// Set SSP0 Clock divider
    LPC_SYSCON->SSP0CLKDIV = 0x01u; // SSP0 running at 48MHz
	// Deassert reset on SSP0 block
	LPC_SYSCON->PRESETCTRL |= 1;

	// SSP0 frame settings
	LPC_SSP0->CR0 &= ~0xFu;
	LPC_SSP0->CR0 |= 0x7u;// 8 data bits/Tx -- Changed later accordingly
	LPC_SSP0->CR0 &= ~(1u<<6);// CPOL = 0 - clock polarity -clock low between frames (default)
	LPC_SSP0->CR0 &= ~(1u<<7); // CPHA = 0 - captures serial data on the first clock (L -> H)

	// SCK0 = 48 MHz / (CPSR x (SCR + 1)) = 200 kHz
	// An even prescaler of 240 was used since 8u (6 MHz) proved too fast for this application
	LPC_SSP0->CR0 &= ~(0xFFu<<8); // SCR = 0 (default)
	LPC_SSP0->CPSR = 240u;

	// Enable intrrupt events in peripheral
	LPC_SSP0->IMSC |= 0x07u; // Rx overrun, Rx FIFO half full - Tx FIFO half empty enabled later on

	// Assign SSP0 (IRQ 20) the highest configurable priority and enable it
	NVIC_SetPriority(20, 0ul); 
	NVIC_EnableIRQ (20);
	return;
}

// Start one transfer and wait for transmission to finish
inline void initSPITrans(void* dataPtr, unsigned noBytes, unsigned dataUnitSizeInBits)
{
	char* datPtr = (char*)dataPtr;

	// Fill up Tx buffer by copying the data byte by byte
	for(int ii = 0; (ii<SPI_BUFFER_SIZE)&&(ii<noBytes); ii++)
		SPI_TxBuffer[ii] = datPtr[ii];

	SPI_noByteToTx = noBytes;

	if(dataUnitSizeInBits == 8)
	{
		// 8 data bits transfer: select 8-bit frames
		LPC_SSP0->CR0 &= ~0xFu;
		LPC_SSP0->CR0 |= 7u;

		// Fill up to eight entries in the Tx FIFO
		// This should clear any pending "Tx FIFO is at least half empty" intrs from ...
		// ... previous Tx
		for(int ii = 0; ((ii<8)&&SPI_noByteToTx); ii++)
		{
			LPC_SSP0->DR = SPI_TxBuffer[SPI_idxTxBuffer];
			SPI_idxTxBuffer++;
			SPI_noByteToTx--;
		}
	}
	else if(dataUnitSizeInBits == 16)
	{
		// Select 16 bit frame for transfer
		// Now each FIFO entry holds two bytes
		LPC_SSP0->CR0 |= 0x0Fu;

		// Make sure we have an even no. of bytes to Tx. By ...
		// ... padding an unpaired final byte with a zero high byte
		if(SPI_noByteToTx%2 != 0)
		{
			SPI_noByteToTx++;
			SPI_TxBuffer[SPI_noByteToTx-1] = 0;
		}

		// Fill FIFO up
		// This should clear any pending "Tx FIFO is at least half empty" intrs from ...
		// ... previous Tx
		for(int ii = 0; ((ii<8)&&SPI_noByteToTx); ii++)
		{
			LPC_SSP0->DR = (unsigned short)((SPI_TxBuffer[SPI_idxTxBuffer+1]<<8)|SPI_TxBuffer[SPI_idxTxBuffer]);
			SPI_idxTxBuffer+=2;
			SPI_noByteToTx-=2;
		}
	}
	else
		while(1); // Trap

	// Start SSP0 and enable the interrupt used to refill the Tx FIFO
	LPC_SSP0->CR1 |= (1<<1); // Enable SSP0 to start Tx
	LPC_SSP0->IMSC |= (1u<<3); // Enable Tx FIFO half empty interrupt

	// Wait until all bytes have been queued and SSP0 is no longer busy
	while(((LPC_SSP0->SR)&(1u<<4))||(SPI_noByteToTx!=0));

	// Restore buffer indices for next go
	SPI_idxTxBuffer = 0;
	SPI_idxRxBuffer = 0;

	return;
}



// SSP0 handler
void SSP0_IRQHandler (void)
{
	unsigned IntrStat = LPC_SSP0->MIS; // Read interrupt source

	if(IntrStat&(1<<0))// Rx overrun: a received frame has been lost
		while(1); // Trap

	else if((IntrStat&(1<<1))||(IntrStat&(1<<2))) // Rx time-out OR Rx FIFO is at least half full
	{
		// A timeout allows short transfers to be serviced even if the FIFO ...
		// ... never reaches the half-full threshold. SR.2 indicates unread data
		while((SPI_idxRxBuffer<SPI_BUFFER_SIZE)&&((LPC_SSP0->SR)&(1u<<2))) // SR.2 = Rx FIFO not empty
		{
			if(((LPC_SSP0->CR0)&0xFu) == 0x07u) // 8-bit transfer
			{
				SPI_RxBuffer[SPI_idxRxBuffer] = (unsigned char)((LPC_SSP0->DR)&0xFF); // One byte
				SPI_idxRxBuffer++;
			}
			else if(((LPC_SSP0->CR0)&0xFu) == 0x0Fu) // 16-bit transfer
			{
				unsigned short dat = (LPC_SSP0->DR);
				SPI_RxBuffer[SPI_idxRxBuffer] = (unsigned char)(dat&0xFF); // First byte
				SPI_idxRxBuffer++;
				SPI_RxBuffer[SPI_idxRxBuffer] = (unsigned char)((dat&0xFF00)>>8); // Second byte
				SPI_idxRxBuffer++;
			}
		}

		// Wrap the write index (back to 0) when the receive buffer is full
		if(!(SPI_idxRxBuffer<SPI_BUFFER_SIZE))
			SPI_idxRxBuffer = 0;
	}

	else if(IntrStat&(1<<3)) // Tx FIFO is at least half empty
	{
		// Queue remaining frames while the FIFO has space (SR.1 = 1)
		while((SPI_idxTxBuffer<SPI_BUFFER_SIZE)&&((LPC_SSP0->SR)&(1u<<1))&&(SPI_noByteToTx))//SR.1 = Tx fifo not full
		{
			if(((LPC_SSP0->CR0)&0xFu) == 0x07u) // 8-bit transfer
			{
				LPC_SSP0->DR = (unsigned short)(SPI_TxBuffer[SPI_idxTxBuffer]);
				SPI_idxTxBuffer++;
				SPI_noByteToTx--;
			}
			else if(((LPC_SSP0->CR0)&0xFu) == 0x0Fu)  // 16-bit transfer
			{
				LPC_SSP0->DR = (unsigned short)((SPI_TxBuffer[SPI_idxTxBuffer+1]<<8)|SPI_TxBuffer[SPI_idxTxBuffer]);
				SPI_idxTxBuffer+=2;
				SPI_noByteToTx-=2;
			}
		}

		if(!(SPI_idxTxBuffer<SPI_BUFFER_SIZE))
			SPI_idxTxBuffer = 0;
		// Disable  only when SSP0 is idle, the Rx FIFO is empty, and ...
		// ... no further bytes are waiting to be queued

		if(!(((LPC_SSP0->SR)&(1u<<4))||((LPC_SSP0->SR)&(1u<<2))||(SPI_noByteToTx!=0)))
		{
			
			LPC_SSP0->IMSC &= ~(1u<<3); // Disable Tx FIFO half empty intr
			LPC_SSP0->CR1 &= ~(1<<1);// Disable SSP0 Txing
		}
	}
	else
		while(1); // Trap
	return;
}
