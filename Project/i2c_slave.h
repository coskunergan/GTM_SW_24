/*
 *  Slave I2C Library
 *
 *  Created on: Agu 22, 2022
 *
 *  Author: Coskun ERGAN
 */
#ifndef I2C_SLAVE_H
#define I2C_SLAVE_H

void xI2CSlaveInitMinimal(unsigned portBASE_TYPE uxRxQueueLength, unsigned portBASE_TYPE uxTxQueueLength);
void vI2CSlaveAddrSet(uint8_t adr);
void vI2CSlaveClose(void);

#endif /* ifndef I2C_SLAVE_H */
