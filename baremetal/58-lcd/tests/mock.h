/* 仅宿主测试强制包含，实际固件仍直接读写物理寄存器。 */
#include "mmio.h"

volatile uint32_t *mock_reg(uint32_t addr);
#undef REG32
#undef io_sync
#define REG32(addr) (*mock_reg(addr))
#define io_sync() ((void)0)
