/*
 * ADCLibrary.h
 *
 *  Created on: 8 Oct 2019
 *      Author: User
 */

#ifndef ADCLIBRARY_H_
#define ADCLIBRARY_H_

//Function returns the result of a conversion..
//Function blocks till conversion is completed =>2.5us delay
float grabAnADConversion(void);


//Configures the ADC for a 10-bit conversion..
//Not asynchronous
void ConfigADC(void);

#endif /* ADCLIBRARY_H_ */
