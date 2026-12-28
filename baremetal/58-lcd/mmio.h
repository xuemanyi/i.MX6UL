#ifndef MMIO_H
#define MMIO_H

#include <stdint.h>

/*
 * 将已映射且 4 字节对齐的寄存器地址转为可读写的 32 位左值。
 * volatile 使轮询每次重新读取寄存器。复合赋值仍包含读和写两个步骤，
 * 只适用于允许读改写且没有并发写入者的寄存器。
 */
#define REG32(addr) (*(volatile uint32_t *)(addr))
/* 位号从 0 开始，本平台 unsigned int 为 32 位，n 的范围为 0 到 31。 */
#define BIT(n)      (1U << (n))

/* 等待先前的外设或显存写入完成，不能替代启用数据缓存时的缓存维护。 */
#define io_sync() __asm__ volatile("dsb sy" ::: "memory")

#endif
