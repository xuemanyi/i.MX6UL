#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
void *lab_memcpy(void *restrict dst, const void *restrict src, size_t n);
void *lab_memset(void *dst, int value, size_t n);
int main(void)
{
	unsigned char source[128], target[130];
	for(size_t i=0;i<sizeof(source);++i)source[i]=(unsigned char)(i*11);
	for(size_t n=0;n<=sizeof(source);++n) {
		memset(target,0xa5,sizeof(target));
		assert(lab_memcpy(target+1,source,n)==target+1);
		assert(!memcmp(target+1,source,n)&&target[0]==0xa5&&target[n+1]==0xa5);
		assert(lab_memset(target+1,0x123,n)==target+1);
		for(size_t i=1;i<=n;++i)assert(target[i]==0x23);
		assert(target[0]==0xa5&&target[n+1]==0xa5);
	}
	puts("PASS memory fallback: lengths, canaries, return values and byte conversion");
	return 0;
}
