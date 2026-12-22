/*
===============================================================================
 Name        : ADCLibrary.c
 Author      : Paul Zammit (edited by Basel Mohamed and Axel Mollard)
 Decription  : ADC config and retrieving an ADC value
===============================================================================
*/

#ifdef __USE_CMSIS
#include "LPC11xx.h"
#endif

#include "ADCLibrary.h"

volatile uint32_t rx_volt_flag = 0; // Flag indicating that an ADC conversion has been completed


// Configure ADC 
void ConfigADC(void)
{

	// Configure pin PIO0_11 as an analogue input (AD0)
	LPC_IOCON->R_PIO0_11 &= ~(7u); 
	LPC_IOCON->R_PIO0_11 |= 2u; // Select AD0 function
	LPC_IOCON->R_PIO0_11 &= ~(1u<<7); // Analogue mode enabled

	// Achieved through experimentation: Disable internal pull-up/pull-down  ...
	// ... resistors since a reading of approximately 0.6 V was obtained for a 0 V input
	LPC_IOCON->R_PIO0_11 &= ~(3u<<3); // Disable internal pull-up/pull-down resistors

	// Enable ADC peripheral clock
	LPC_SYSCON->SYSAHBCLKCTRL |= (1u<<13); //ADC enabled

	// Power ADC up
	LPC_SYSCON->PDRUNCFG &= ~(1u<<4); //Power ADC up

	// ADC settings
	LPC_ADC->CR |= 1u; //Selects ADC channel: AD0
	
	// ADC clock = 48 MHz/(CLKDIV + 1) = 48 MHz/11 = 4.36 MHz < 4.5 MHz (maximum)
	LPC_ADC->CR &= ~(0xFFu<<8);
	LPC_ADC->CR |= (10u<<8);

	// Select 10-bit resolution, requiring 11 ADC clk cycles per conversion
	LPC_ADC->CR &= ~(7u<<17);
	return;
}

// Perform a single ADC conversion and return the corresponding voltage
float grabAnADConversion(void)
{
	float Vin = 0.0f;
	unsigned DigVal = 0;

	// Start a conversion immediately
	LPC_ADC->CR &= ~(7u<<24);
	LPC_ADC->CR |= (1u<<24);

	// Block until conversion is complete
	while(!((LPC_ADC->GDR)&(1u<<31))); 

	rx_volt_flag = 1; // Conversion completed

	// Extract 10-bit convresion result from bits 15:6 of GDR
	DigVal = (((LPC_ADC->GDR)&(0x3FFu<<6))>>6);

	// Convert the digital value to a voltage using a 3.3 V measured reference
	Vin = (3.3f/1024.f)*(float)DigVal;
	return Vin;
}
