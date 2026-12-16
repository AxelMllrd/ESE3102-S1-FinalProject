/*
 * SPILibrary.h
 *
 *  Created on: 8 Oct 2019
 *      Author: User
 */

#ifndef SPILIBRARY_H_
#define SPILIBRARY_H_

//Pre-Procs/Macros
#define SPI_BUFFER_SIZE	30
#define INC_WIPER_COMMAND_DATA		(unsigned char)0x04 /*b0000,01,D9 D8*/
#define DEC_WIPER_COMMAND_DATA		(unsigned char)0x08 /*b0000,10,D9 D8*/
#define WRITE_WIPER_COMMAND_DATA(X)	(unsigned short)((0x00<<10)|(X&0x3FF)) /*b0000,00,D9 D8,D7-D0*/
#define READ_WIPER_COMMAND_DATA		(unsigned short)((0x03<<10)|(0x3FF)) /*b0000,11,D9 D8,D7-D0*/
#define WRITE_TCON_COMMAND_DATA(X)	(unsigned short)((0x10<<10)|(X&0x3FF)) /*b0100,00,D9 D8,D7-D0*/
#define READ_TCON_COMMAND_DATA		(unsigned short)((0x13<<10)|(0x3FF)) /*b0100,11,D9 D8,D7-D0*/
#define READ_STATUS_COMMAND_DATA	(unsigned short)((0x17<<10)|(0x3FF)) /*b0101,11,D9 D8,D7-D0*/

//Confgure the SPI interface
void ConfigSPI(void);

//Initiate an SPI transfer
void initSPITrans(void* dataPtr, unsigned noBytes, unsigned dataUnitSizeInBits);

#endif /* SPILIBRARY_H_ */
