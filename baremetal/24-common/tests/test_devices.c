#include "devices.h"
#include "bus.h"
#include "gpio.h"
#include "clock.h"
#include "timer.h"
#include "soc.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
static unsigned calls, fail_at, acknowledgements;
static uint8_t status, frame[40];
static bool touch_mode;
int i2c_reg(uintptr_t bus, uint8_t address, uint16_t reg, unsigned reg_size,
	    uint8_t *data, size_t size, bool read)
{
	(void)address;
	++calls;
	if (calls == fail_at) return TIMEOUT;
	if (touch_mode) {
		assert(bus == I2C2 && reg_size == 2);
		if (reg == 0x814e && read) { assert(size == 1); *data = status; }
		else if (reg == 0x814f && read) { assert(size <= sizeof(frame)); memcpy(data, frame, size); }
		else { assert(reg == 0x814e && !read && size == 1 && !*data); ++acknowledgements; }
	} else {
		assert(bus == I2C1 && reg_size == 1 && reg >= 10 && reg <= 15 && size == 1 && read);
		*data = (uint8_t)(reg - 10);
	}
	return OK;
}
int spi_reg(uint8_t reg, uint8_t *data, size_t size, bool read)
{
	assert(reg == 0x3b && size == 14 && read);
	++calls;
	if (calls == fail_at) return TIMEOUT;
	memset(data, 0, size);
	return OK;
}
int sleep_ms(uint32_t ms) { (void)ms; return OK; }
int clock_gate(unsigned a, unsigned b, bool c) { (void)a;(void)b;(void)c;return OK; }
void pin_mux(uintptr_t a, uintptr_t b, unsigned c, uint32_t d) { (void)a;(void)b;(void)c;(void)d; }
int gpio_output(uintptr_t a,unsigned b,bool c) { (void)a;(void)b;(void)c;return OK; }
int gpio_write(uintptr_t a,unsigned b,bool c) { (void)a;(void)b;(void)c;return OK; }
int gpio_input(uintptr_t a,unsigned b) { (void)a;(void)b;return OK; }
static void fresh(void) { calls=fail_at=acknowledgements=0;memset(frame,0,sizeof(frame)); }
static void touch_cases(void)
{
	touch_mode=true;
	struct touch t={true,true,0x14,100,100};
	struct contacts result={.count=4}, prior=result;
	fresh();status=0;assert(touch_read(&t,&result)==NO_DATA&&calls==1&&!acknowledgements);
	assert(!memcmp(&prior,&result,sizeof(result)));
	fresh();status=0x81;frame[0]=3;frame[1]=10;frame[3]=20;
	assert(!touch_read(&t,&result)&&calls==3&&acknowledgements==1&&result.count==1&&result.x[0]==10);
	prior=result;
	fresh();status=0x86;assert(touch_read(&t,&result)==DEVICE&&calls==2&&acknowledgements==1);
	assert(!memcmp(&prior,&result,sizeof(result)));
	fresh();status=0x81;fail_at=2;assert(touch_read(&t,&result)==TIMEOUT&&calls==2&&!acknowledgements);
	assert(!memcmp(&prior,&result,sizeof(result)));
	fresh();status=0x81;fail_at=3;assert(touch_read(&t,&result)==TIMEOUT&&calls==3);
	assert(!memcmp(&prior,&result,sizeof(result)));
	fresh();status=0x81;frame[1]=100;assert(touch_read(&t,&result)==DEVICE&&acknowledgements==1);
	assert(!memcmp(&prior,&result,sizeof(result)));
	fresh();status=0x80;assert(!touch_read(&t,&result)&&calls==2&&acknowledgements==1&&!result.count);
}
static void sensor_cases(void)
{
	touch_mode=false;
	struct light_sample sample={123,456,789}, before=sample;
	for(unsigned at=1;at<=6;++at) {
		fresh();fail_at=at;assert(light_read(&sample)==TIMEOUT);assert(!memcmp(&sample,&before,sizeof(sample)));
	}
	fresh();assert(!light_read(&sample)&&calls==6&&sample.als==0x0302);
	struct motion_sample motion;memset(&motion,0x55,sizeof(motion));struct motion_sample old=motion;
	fresh();fail_at=1;assert(motion_read(&motion)==TIMEOUT&&!memcmp(&motion,&old,sizeof(motion)));
	fresh();assert(!motion_read(&motion)&&motion.raw[0]==0&&motion.x100[3]==2500);
}
int main(void)
{
	touch_cases();sensor_cases();
	puts("PASS devices: ready/read/ack order, invalid frames and atomic sensor output");
	return 0;
}
