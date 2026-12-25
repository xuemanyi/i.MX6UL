#ifndef LAB_BUS_H
#define LAB_BUS_H
#include "base.h"
/* 单主机、主循环同步调用；GPT 及 clock_run 必须已成功。 */
int i2c_init(uintptr_t bus);
/* read=true 时 data 可能部分更新；仅返回 OK 才可使用。reg_size 为1或2。 */
int i2c_reg(uintptr_t bus, uint8_t address, uint16_t reg, unsigned reg_size,
	    uint8_t *data, size_t size, bool read);
void i2c_stop(uintptr_t bus);
int spi_init(void);
/* 整个命令及数据共享一次 CS，任何退出路径均释放 CS。 */
int spi_reg(uint8_t reg, uint8_t *data, size_t size, bool read);
void spi_stop(void);
#endif
