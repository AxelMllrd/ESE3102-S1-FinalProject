#ifdef __USE_CMSIS
#include "LPC11xx.h"
#endif

#include "ADCLibrary.h"

volatile uint32_t rx_volt_flag = 0;

//ADC Function
void ConfigADC(void)
{

	//Configure pin: AD0/PIO0_11
	LPC_IOCON->R_PIO0_11 &= ~(7u); //AD0 function
	LPC_IOCON->R_PIO0_11 |= 2u; //AD0 function
	LPC_IOCON->R_PIO0_11 &= ~(1u<<7); //Analogue mode enabled

	// Bcs we are getting 0.6 V at 000 input
	LPC_IOCON->R_PIO0_11 &= ~(3u<<3); // Disable internal pull-up/pull-down resistors

	//Enable ADC peripheral clock
	LPC_SYSCON->SYSAHBCLKCTRL |= (1u<<13); //ADC enabled

	//Power ADC up
	LPC_SYSCON->PDRUNCFG &= ~(1u<<4); //Power ADC up

	//ADC settings
	LPC_ADC->CR |= 1u; //Selects ADC channel: AD0
	//CLKDIV = 10+1 => ADC clock = 48MHz/11=4.3MHz < 4.5MHz (max val possible)
	LPC_ADC->CR &= ~(0xFFu<<8);
	LPC_ADC->CR |= (10u<<8);
	//10-bit conversion => 11 ADC clk cycles
	LPC_ADC->CR &= ~(7u<<17);
	return;
}

float grabAnADConversion(void)
{
	float Vin = 0.0f;
	unsigned DigVal = 0;

	//Start a conversion NOW
	LPC_ADC->CR &= ~(7u<<24);
	LPC_ADC->CR |= (1u<<24);
	while(!((LPC_ADC->GDR)&(1u<<31))); //Block till conversion is complete
	rx_volt_flag = 1; // Voltage logged
	DigVal = (((LPC_ADC->GDR)&(0x3FFu<<6))>>6);
	Vin = (3.3f/1024.f)*(float)DigVal;
	return Vin;
}
