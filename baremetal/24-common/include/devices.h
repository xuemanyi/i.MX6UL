#ifndef LAB_DEVICES_H
#define LAB_DEVICES_H
#include "logic.h"
int light_init(void);
int light_read(struct light_sample *out);
int motion_init(void);
int motion_read(struct motion_sample *out);
struct touch { bool goodix, ready; uint8_t address; unsigned width, height; };
int touch_init(struct touch *t, unsigned width, unsigned height);
int touch_read(struct touch *t, struct contacts *out);
int rtc_init(void);
int rtc_set(const struct date *d);
int rtc_read(struct date *out);
int pwm_init(void);
int pwm_set(unsigned percent);
void pwm_stop(void);
#endif
