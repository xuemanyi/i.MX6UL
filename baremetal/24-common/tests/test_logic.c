#define _POSIX_C_SOURCE 200809L
#include "logic.h"
#include "graphics.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
static void formatting(void)
{
	char output[128], reference[128];
	const int values[] = {0,1,-1,INT32_MIN,INT32_MAX,-999999};
	for (unsigned i = 0; i < ARRAY_SIZE(values); ++i) {
		snprintf(reference, sizeof(reference), "%d/%u/%x/c/%%", values[i], (unsigned)values[i], (unsigned)values[i]);
		for (size_t n = 1; n < sizeof(output); ++n) {
			memset(output, '!', sizeof(output));
			int rc = format(output, n, "%d/%u/%x/%c/%%", values[i], (unsigned)values[i], (unsigned)values[i], 'c');
			assert(rc == (strlen(reference) < n ? (int)strlen(reference) : OVERFLOW));
			assert(!strncmp(reference, output, n - 1)); assert(output[n - 1] == 0 || strlen(output) < n - 1);
			if (n < sizeof(output)) assert(output[n] == '!');
		}
	}
	assert(format(output, sizeof(output), "%s", "abc") == 3 && !strcmp(output,"abc"));
	assert(format(output, 1, "x") == OVERFLOW && !output[0]);
	assert(format(output, 0, "x") == INVALID);
	assert(format(output, sizeof(output), "%") == INVALID);
	assert(format(output, sizeof(output), "%f") == INVALID);
	assert(format(output, sizeof(output), "%s", (const char *)NULL) == INVALID);
}
static void parsing(void)
{
	int32_t a = 123, b = 456, sum;
	assert(!parse_pair(" -2147483648\t+2147483647 ", &a, &b));
	assert(a == INT32_MIN && b == INT32_MAX);
	assert(!sum_checked(a,b,&sum) && sum == -1);
	const char *bad[] = {"","1","1 2 3","1-2","2147483648 0","-2147483649 0","1 2x","+ 3","1\n2"};
	for (unsigned i=0;i<ARRAY_SIZE(bad);++i) { a=123;b=456;assert(parse_pair(bad[i],&a,&b)<0); assert(a==123&&b==456); }
	assert(sum_checked(INT32_MAX,1,&sum)==OVERFLOW);
	assert(sum_checked(INT32_MIN,-1,&sum)==OVERFLOW);
	assert(parse_pair("1 2",&a,&a)==INVALID);
}
static void calendar(void)
{
	unsigned checked=0;
	for (uint64_t value=0;value<=UINT32_MAX;value+=86400) {
		struct date d; uint32_t roundtrip;
		assert(!date_decode((uint32_t)value,&d)); assert(!date_encode(&d,&roundtrip)); assert(roundtrip==value);
		time_t t=(time_t)value; struct tm ref;
		assert(gmtime_r(&t,&ref));
		assert(d.year==(unsigned)ref.tm_year+1900 && d.month==(unsigned)ref.tm_mon+1 && d.day==(unsigned)ref.tm_mday);
		++checked;
	}
	struct date end; uint32_t v;
	assert(!date_decode(UINT32_MAX,&end)); assert(end.year==2106&&end.month==2&&end.day==7&&end.hour==6&&end.minute==28&&end.second==15);
	assert(!date_encode(&end,&v) && v==UINT32_MAX);
	++end.second; assert(date_encode(&end,&v)==OVERFLOW);
	struct date bad={2100,2,29,0,0,0}; assert(date_encode(&bad,&v)==INVALID);
	bad.year=2000;assert(!date_encode(&bad,&v));
	printf("PASS calendar: %u days versus libc UTC and epoch boundaries\n", checked);
}
static void buttons(void)
{
	struct debounce d; debounce_init(&d,false,UINT32_MAX-10000);
	assert(!debounce_update(&d,true,UINT32_MAX-9999));
	assert(!debounce_update(&d,false,UINT32_MAX-8000));
	assert(!debounce_update(&d,true,UINT32_MAX-7000));
	assert(!debounce_update(&d,true,10000)); assert(debounce_update(&d,true,14000)==1);
	assert(!debounce_update(&d,true,100000)); assert(!debounce_update(&d,false,100001));
	assert(debounce_update(&d,false,120001)==2); assert(!debounce_update(&d,true,120002));
	assert(debounce_update(&d,true,140002)==1);
}
static void samples(void)
{
	uint8_t light[6]={3,255,0x34,0x12,15,63};struct light_sample l;
	assert(!light_decode(light,&l)&&l.ir==1023&&l.als==0x1234&&l.proximity==1023);
	light[0]=128;struct light_sample sentinel=l;assert(light_decode(light,&l)==DEVICE&&!memcmp(&l,&sentinel,sizeof(l)));
	uint8_t imu[14]={0x80,0,0x7f,0xff,0,0,0,0,0,0,0,0,0xff,0xff};struct motion_sample m;
	assert(!motion_decode(imu,&m)&&m.raw[0]==-32768&&m.raw[1]==32767&&m.raw[6]==-1);
	assert(m.x100[0]==-1600&&m.x100[3]==2500);
	uint8_t touch[16]={1,10,0,20,0,0,0,0,2,30,0,40,0,0,0,0};struct contacts c;
	assert(!contacts_decode(true,touch,sizeof(touch),2,100,100,&c)&&c.count==2&&c.x[1]==30&&c.y[0]==20);
	struct contacts before=c;touch[8]=1;assert(contacts_decode(true,touch,sizeof(touch),2,100,100,&c)==DEVICE&&!memcmp(&c,&before,sizeof(c)));
	assert(contacts_decode(true,touch,sizeof(touch),6,100,100,&c)==INVALID);
	touch[1]=100;assert(contacts_decode(true,touch,8,1,100,100,&c)==DEVICE);
	uint8_t ft[6]={0x80,20,0x30,10,0,0};assert(!contacts_decode(false,ft,6,1,100,100,&c)&&c.id[0]==3&&c.x[0]==10&&c.y[0]==20);
	ft[0]=0x40;assert(!contacts_decode(false,ft,6,1,100,100,&c)&&!c.count);
}
static void drawing(void)
{
	uint32_t data[102]; for (unsigned i=0;i<102;++i)data[i]=0xdeadbeef;
	struct surface s;assert(!surface_init(&s,data+1,10,10,100));
	rectangle(&s,-2,-2,4,4,1);assert(data[1]==1&&data[12]==1&&data[13]==0xdeadbeef);
	pixel(&s,-1,0,9);pixel(&s,10,9,9);rectangle(&s,INT32_MAX,INT32_MAX,UINT32_MAX,UINT32_MAX,7);
	line(&s,0,0,9,9,3);assert(data[1]==3&&data[100]==3);
	text(&s,9,9,"OVERFLOW",4);assert(data[0]==0xdeadbeef&&data[101]==0xdeadbeef);
	assert(surface_init(&s,data,10,10,99)==INVALID);
}
int main(void)
{
	formatting();parsing();calendar();buttons();samples();drawing();
	puts("PASS logic: formatting, input, debounce, samples, touch and drawing");return 0;
}
