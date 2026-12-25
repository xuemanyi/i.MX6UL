#include "base.h"
#include "soc.h"
#include "clock.h"
#include "gpio.h"
#include "timer.h"
#include "irq.h"
#include "uart.h"
#include "bus.h"
#include "devices.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
/* 仅模型化本组访问契约，不代表真实SoC时序或电气。 */
struct cell { uintptr_t a; uint32_t v; };
struct access { uintptr_t a; uint32_t v; bool write; };
static struct cell cells[256];static size_t nc;
static struct access trace[4096];static size_t nt;
static uint32_t now;static bool frozen;
static unsigned mode, transmitted, received;
static const char *rx;
enum {NORMAL, I2C_NACK, I2C_LOST, I2C_TIMEOUT, SPI_TIMEOUT, RTC_UNSTABLE};
static uint32_t *cell(uintptr_t a)
{
	for(size_t i=0;i<nc;++i)if(cells[i].a==a)return &cells[i].v;
	assert(nc<ARRAY_SIZE(cells));cells[nc]=(struct cell){a,0};return &cells[nc++].v;
}
static void record(uintptr_t a,uint32_t v,bool write)
{
	if(nt<ARRAY_SIZE(trace))trace[nt++]=(struct access){a,v,write};
}
uint32_t irq_save(void) { return 0x93; }
void irq_restore(uint32_t state) { assert(state==0x93); }
void barrier(void) { }
uint32_t rd32(uintptr_t a)
{
	uint32_t v=*cell(a);
	if(a==GPT1+0x24) { if(!frozen)now+=100;v=now; }
	if(a==ECSPI3+0x18)v=mode==SPI_TIMEOUT?0:9;
	if(a==ECSPI3)v=0xa5;
	if(a==UART1+0x98)v=8u|((rx&&*rx)?1u:0u);
	if(a==UART1)v=(rx&&*rx)?(uint8_t)*rx++:0;
	if(mode==RTC_UNSTABLE && (a==SNVS+0x50||a==SNVS+0x54))v=++received;
	record(a,v,false);return v;
}
void wr32(uintptr_t a,uint32_t v)
{
	record(a,v,true);*cell(a)=v;
	if(a==GPT1 && (v&BIT(15)))*cell(a)=0;
	if(a==EPIT1 && (v&BIT(16)))*cell(a)=0;
	if(a==PWM1 && (v&BIT(3)))*cell(a)=0;
	if(a==UART1+0x84 && !v)*cell(a)=1;
	if(a==ANALOG)*cell(a)=v|BIT(31);
}
uint16_t rd16(uintptr_t a)
{
	uint16_t v=(uint16_t)*cell(a);
	if(a==I2C1+12) {
		v=(*cell(I2C1+8)&32)?32:0;
		if(mode==I2C_LOST&&transmitted)v|=16;
		if(mode!=I2C_TIMEOUT)v|=2;
		if(mode==I2C_NACK&&transmitted)v|=1;
	}
	if(a==I2C1+16)v=(uint16_t)received++;
	record(a,v,false);return v;
}
void wr16(uintptr_t a,uint16_t v)
{
	record(a,v,true);*cell(a)=v;if(a==I2C1+16)++transmitted;
}
static void reset(void)
{
	nc=nt=0;now=0;frozen=false;mode=NORMAL;transmitted=received=0;rx=NULL;
	assert(!gpt_init());nt=0;
}
static void i2c_cases(void)
{
	reset();assert(!i2c_init(I2C1));uint8_t bytes[2];nt=0;
	assert(!i2c_reg(I2C1,0x1e,0x0a,1,bytes,2,true));assert(bytes[0]==1&&bytes[1]==2);
	size_t final_read=0,nack=0,stop=0;
	for(size_t i=0;i<nt;++i) {
		if(trace[i].write&&trace[i].a==I2C1+8&&trace[i].v==(128|32|8))nack=i;
		if(trace[i].write&&trace[i].a==I2C1+8&&trace[i].v==(128|8))stop=i;
		if(!trace[i].write&&trace[i].a==I2C1+16)final_read=i;
	}
	assert(nack&&stop&&nack<stop&&stop<final_read);
	reset();i2c_init(I2C1);nt=0;mode=I2C_NACK;assert(i2c_reg(I2C1,30,1,1,bytes,1,false)==NACK);assert(*cell(I2C1+8)==128);
	reset();i2c_init(I2C1);nt=0;mode=I2C_LOST;assert(i2c_reg(I2C1,30,1,1,bytes,1,false)==ARBITRATION);
	assert(nt>=2&&trace[nt-3].a==I2C1+8&&trace[nt-3].v==0&&trace[nt-1].v==128);
	reset();i2c_init(I2C1);mode=I2C_TIMEOUT;assert(i2c_reg(I2C1,30,1,1,bytes,1,false)==TIMEOUT);
	reset();size_t before=nt;assert(i2c_reg(I2C1,128,1,1,bytes,1,true)==INVALID&&nt==before);
}
static void spi_cases(void)
{
	reset();assert(!spi_init());uint8_t b=0;assert(!spi_reg(1,&b,1,true)&&b==0xa5);assert(*cell(GPIO1)&BIT(20));
	mode=SPI_TIMEOUT;assert(spi_reg(1,&b,1,true)==TIMEOUT);assert(*cell(GPIO1)&BIT(20));assert(*cell(ECSPI3+8)==0);
	assert(spi_reg(1,&b,1,true)==INVALID);
}
static void callback(void *p) { ++*(unsigned *)p; }
static void clock_cases(void)
{
	reset();nt=0;assert(clock_run()==DEVICE);
	for(size_t i=0;i<nt;++i)assert(!trace[i].write);
	*cell(ANALOG+0x30)=BIT(31)|BIT(13)|1;
	*cell(ANALOG+0x10)=BIT(31)|BIT(13);
	*cell(ANALOG+0x100)=24u<<16;
	*cell(CCM+0x14)=2u<<10;
	nt=0;assert(!clock_run());assert((*cell(ANALOG)&127)==44);
	assert((*cell(CCM+0x1c)&127)==BIT(6));
	for(size_t i=0;i<nt;++i)if(trace[i].write)
		assert(trace[i].a!=ANALOG+0x10&&trace[i].a!=ANALOG+0x30&&trace[i].a!=ANALOG+0x100);
}
static void interrupt_and_pwm(void)
{
	reset();*cell(0x00a01004)=4;assert(!gic_init());unsigned count=0;
	assert(gic_attach(160,callback,&count)==INVALID);assert(!gic_attach(99,callback,&count));assert(!gic_enable(99,true));
	*cell(0x00a0200c)=99;irq_dispatch();assert(count==1&&*cell(0x00a02010)==99);
	nt=0;*cell(0x00a0200c)=1023;irq_dispatch();assert(nt==1);
	assert(!pwm_init());assert(!pwm_set(100));*cell(PWM1+4)=2;*cell(0x00a0200c)=IRQ_PWM;nt=0;irq_dispatch();
	unsigned fills=0;size_t clear=0,eoi=0;
	for(size_t i=0;i<nt;++i)if(trace[i].write) {
		if(trace[i].a==PWM1+12){assert(trace[i].v==1000);++fills;}
		if(trace[i].a==PWM1+4)clear=i;
		if(trace[i].a==0x00a02010)eoi=i;
	}
	assert(fills==2&&clear<eoi);assert(pwm_set(101)==INVALID);assert(!pwm_set(0));pwm_stop();assert(!(*cell(PWM1)&1));assert(pwm_set(50)==INVALID);
	assert(!epit_config(5000,true));epit_start();assert(*cell(EPIT1)&1);epit_stop();assert(!(*cell(EPIT1)&5));
}
static void timer_rtc_uart(void)
{
	reset();now=UINT32_MAX-150;assert(!sleep_us(300));frozen=true;assert(sleep_us(1)==TIMEOUT);
	frozen=false;struct date d={2026,12,25,12,30,10},readback;assert(!rtc_init());assert(!rtc_set(&d));assert(!rtc_read(&readback));assert(!memcmp(&d,&readback,sizeof(d)));
	mode=RTC_UNSTABLE;assert(rtc_read(&readback)==TIMEOUT);mode=NORMAL;
	assert(!uart_init());char line[8];rx="abc\r\nx\bY\n";assert(!uart_line(line,sizeof(line))&&!strcmp(line,"abc"));assert(!uart_line(line,sizeof(line))&&!strcmp(line,"Y"));
	rx="123456789\nOK\n";assert(uart_line(line,sizeof(line))==OVERFLOW);assert(!uart_line(line,sizeof(line))&&!strcmp(line,"OK"));
}
int main(void)
{
	clock_cases();i2c_cases();spi_cases();interrupt_and_pwm();timer_rtc_uart();
	puts("PASS MMIO: I2C ordering/errors, SPI cleanup, GIC/PWM/EPIT, timer, RTC and UART");return 0;
}
