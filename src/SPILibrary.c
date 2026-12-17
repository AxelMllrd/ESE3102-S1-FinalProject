/*
===============================================================================
 Name        : SPITest.c
 Author      : Paul Zammit
 Version     :
 Copyright   : n/a
 Description : Generating a saw-tooth waveform using a digital-pot (not practical)
===============================================================================
*/

#ifdef __USE_CMSIS
#include "LPC11xx.h"
#endif

#include "SPILibrary.h"

//Global Vars
unsigned char SPI_TxBuffer[SPI_BUFFER_SIZE];
unsigned SPI_idxTxBuffer =0;
unsigned SPI_noByteToTx = 0;
unsigned char SPI_RxBuffer[SPI_BUFFER_SIZE];
unsigned SPI_idxRxBuffer =0;

//Main
/*
int main(void) {

	//Local Vars
	unsigned char CDat = INC_WIPER_COMMAND_DATA; //Step = 3.08/(2^7) = 0.0240625V
	unsigned short SDat = WRITE_WIPER_COMMAND_DATA(0x000);


	//Now we'll generate a saw-tooth at the wiper..
	//..starting at Vdd down to zero
	while (1)
	{
		initSPITrans(&SDat,2,16);

		for(int ii = 0; ii<0x80; ii++)
		{
			initSPITrans(&CDat,1,8);

			#ifdef __READ_WIPER_VALS__
				//Read 30 Wiper values for debugging purposes
				if(idxBuffer < SPI_BUFFER_SIZE)
				{
					SDat = READ_WIPER_COMMAND_DATA;
					initSPITrans(&SDat,2,16);
					buffer[idxBuffer] = (unsigned short)((SPI_RxBuffer[1]<<8)|SPI_RxBuffer[0]);
					idxBuffer++;
				}
			#endif

		}
	}

	return 0 ;
}
*/
//Confgure the SPI interface
void ConfigSPI(void)
{
	/*Configure SSP/SPI pins:
	 * MOSI0=>PIO0_9, MISO0=>PIO0_8, SSEL0=>PIO0_2, SCK0=>PIO2_11*/
	//MOSI
	LPC_IOCON->PIO0_9 &= ~(7u);
	LPC_IOCON->PIO0_9 |= 1u; //MOSI0

	//MISO
	LPC_IOCON->PIO0_8 &= ~(7u);
	LPC_IOCON->PIO0_8 |= 1u; //MISO0

	//SSEL
	LPC_IOCON->PIO0_2 &= ~(7u);
	LPC_IOCON->PIO0_2 |= 1u; //SSEL0
	LPC_IOCON->SSEL1_LOC &= ~3u; //SSEL1 on PIO2_0

	//SCK
	LPC_IOCON->SCK_LOC &= ~3u;
	LPC_IOCON->SCK_LOC |= 1u; //SCK0 on PIO2_11 (see board's schematic)
	LPC_IOCON->PIO2_11 &= ~(7u);
	LPC_IOCON->PIO2_11 |= 1u; //SCK0

	//Enable SSP0/1 peripheral clock
	LPC_SYSCON->SYSAHBCLKCTRL |= (1u<<11); //SSP0 enabled (default)

	//Set SSP0/1 Clock divider
    LPC_SYSCON->SSP0CLKDIV = 0x01u; //SSP0 running at 48MHz

	//Deassert reset on SSP0 block
	LPC_SYSCON->PRESETCTRL |= 1;

	//SSP0 frame settings
	LPC_SSP0->CR0 &= ~0xFu;
	LPC_SSP0->CR0 |= 0x7u;//8 data bits/Tx -- Changed later accordingly
	LPC_SSP0->CR0 &= ~(1u<<6);//CPOL = 0 - clock polarity -clock low between frames (default)
	LPC_SSP0->CR0 &= ~(1u<<7); //CPHA = 0 - captures serial data on the first clock (L -> H)

	//Set SCK0 frequency
	LPC_SSP0->CR0 &= ~(0xFFu<<8); //SCR = 0 (default)
	LPC_SSP0->CPSR = 240u;//8u or240u; //SCR = 0 => clock = 48MHz/(8x(0+1)) = 6MHz -- must be even

	//Enable intr events in peripheral
	LPC_SSP0->IMSC |= 0x07u;//Rx overrun, Rx FIFO half full - Tx FIFO half empty ebaled later on

	//NVIC Enable SSP0 IRQ
	//Assign a priority to IRQ 20 -- SSP0
	NVIC_SetPriority(20, 0ul); //Highest priority
	//Enable SSP0 intr in NIVC
	NVIC_EnableIRQ (20);
	return;
}

//Initiate a transmission
inline void initSPITrans(void* dataPtr, unsigned noBytes, unsigned dataUnitSizeInBits)
{
	char* datPtr = (char*)dataPtr;

	//Fill up Tx buffer
	for(int ii = 0; (ii<SPI_BUFFER_SIZE)&&(ii<noBytes); ii++)
		SPI_TxBuffer[ii] = datPtr[ii];

	SPI_noByteToTx = noBytes;

	if(dataUnitSizeInBits == 8)
	{
		//8 data bits transfer
		LPC_SSP0->CR0 &= ~0xFu;
		LPC_SSP0->CR0 |= 7u;

		//Fill FIFO up
		//This should clear any pending "Tx FIFO is at least half empty" intrs from..
		//.. previous Tx
		for(int ii = 0; ((ii<8)&&SPI_noByteToTx); ii++)
		{
			LPC_SSP0->DR = SPI_TxBuffer[SPI_idxTxBuffer];
			SPI_idxTxBuffer++;
			SPI_noByteToTx--;
		}
	}
	else if(dataUnitSizeInBits == 16)
	{
		//16 data bits transfer
		LPC_SSP0->CR0 |= 0x0Fu;

		//be sure we have an even no. of bytes to Tx
		if(SPI_noByteToTx%2 != 0)
		{
			SPI_noByteToTx++;
			SPI_TxBuffer[SPI_noByteToTx-1] = 0;
		}

		//Fill FIFO up
		//This should clear any pending "Tx FIFO is at least half empty" intrs from..
		//.. previous Tx
		for(int ii = 0; ((ii<8)&&SPI_noByteToTx); ii++)
		{
			LPC_SSP0->DR = (unsigned short)((SPI_TxBuffer[SPI_idxTxBuffer+1]<<8)|SPI_TxBuffer[SPI_idxTxBuffer]);
			SPI_idxTxBuffer+=2;
			SPI_noByteToTx-=2;
		}
	}
	else
		while(1); //Trap

	//Enable hence Kick-off Tx
	LPC_SSP0->CR1 |= (1<<1); //Enable SSP0 to start Tx
	LPC_SSP0->IMSC |= (1u<<3); //Enable Tx FIFO half empty intr

	//Block till SSP controller is not busy and FIFO is empty - ie. Tx complete
	//SR.2 = Rx FIFO not empty, SR.4 = busy = 1 when Tx FIFO not empty and SPI Tx/Rx going on
	while(((LPC_SSP0->SR)&(1u<<4))||(SPI_noByteToTx!=0));

	//Restore buffer indices for next go
	SPI_idxTxBuffer = 0;
	SPI_idxRxBuffer = 0;

	return;
}



//SSP0 handler
void SSP0_IRQHandler (void)
{
	unsigned IntrStat = LPC_SSP0->MIS;

	if(IntrStat&(1<<0))//Rx overrun
		while(1); //Trap

	else if((IntrStat&(1<<1))||(IntrStat&(1<<2))) //Rx time-out OR Rx FIFO is at least half full
	{
		while((SPI_idxRxBuffer<SPI_BUFFER_SIZE)&&((LPC_SSP0->SR)&(1u<<2)))//SR.2 = Rx fifo not empty
		{
			if(((LPC_SSP0->CR0)&0xFu) == 0x07u)//8-bit transfer
			{
				SPI_RxBuffer[SPI_idxRxBuffer] = (unsigned char)((LPC_SSP0->DR)&0xFF);
				SPI_idxRxBuffer++;
			}
			else if(((LPC_SSP0->CR0)&0xFu) == 0x0Fu)//16-bit transfer
			{
				unsigned short dat = (LPC_SSP0->DR);
				SPI_RxBuffer[SPI_idxRxBuffer] = (unsigned char)(dat&0xFF);
				SPI_idxRxBuffer++;
				SPI_RxBuffer[SPI_idxRxBuffer] = (unsigned char)((dat&0xFF00)>>8);
				SPI_idxRxBuffer++;
			}
		}

		if(!(SPI_idxRxBuffer<SPI_BUFFER_SIZE))
			SPI_idxRxBuffer = 0;
	}

	else if(IntrStat&(1<<3)) //Tx FIFO is at least half empty
	{
		while((SPI_idxTxBuffer<SPI_BUFFER_SIZE)&&((LPC_SSP0->SR)&(1u<<1))&&(SPI_noByteToTx))//SR.1 = Tx fifo not full
		{
			if(((LPC_SSP0->CR0)&0xFu) == 0x07u)//8-bit transfer
			{
				LPC_SSP0->DR = (unsigned short)(SPI_TxBuffer[SPI_idxTxBuffer]);
				SPI_idxTxBuffer++;
				SPI_noByteToTx--;
			}
			else if(((LPC_SSP0->CR0)&0xFu) == 0x0Fu)//16-bit transfer
			{
				LPC_SSP0->DR = (unsigned short)((SPI_TxBuffer[SPI_idxTxBuffer+1]<<8)|SPI_TxBuffer[SPI_idxTxBuffer]);
				SPI_idxTxBuffer+=2;
				SPI_noByteToTx-=2;
			}
		}

		if(!(SPI_idxTxBuffer<SPI_BUFFER_SIZE))
			SPI_idxTxBuffer = 0;

		if(!(((LPC_SSP0->SR)&(1u<<4))||((LPC_SSP0->SR)&(1u<<2))||(SPI_noByteToTx!=0)))
		{
			//Disabled after Tx/Rx is complete
			LPC_SSP0->IMSC &= ~(1u<<3); //Disable Tx FIFO half empty intr
			LPC_SSP0->CR1 &= ~(1<<1);// disable SSP0 Txing
		}
	}
	else
		while(1);
	return;
}
