#define _POSIX_C_SOURCE 200809L
#include "image.h"
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
static unsigned reads,writes;static int fail_write,fail_sync;static size_t bytes;
static ssize_t short_read(int fd,void *p,size_t n)
{
	if(++reads==1){errno=EINTR;return -1;}return read(fd,p,n>17?17:n);
}
static ssize_t short_write(int fd,const void *p,size_t n)
{
	if(++writes==1){errno=EINTR;return -1;}
	if(fail_write&&bytes>=100){errno=EIO;return -1;}
	ssize_t result=write(fd,p,n>13?13:n);if(result>0)bytes+=(size_t)result;return result;
}
static int sync_file(int fd) { if(fail_sync){errno=EIO;return -1;}return fsync(fd); }
static void reset(void) { reads=writes=0;bytes=0;fail_write=fail_sync=0; }
int main(void)
{
	char directory[]="/tmp/imx25-image-XXXXXX";assert(mkdtemp(directory));
	char source[256],image[256],target[256],alias[256];
	snprintf(source,sizeof(source),"%s/source",directory);snprintf(image,sizeof(image),"%s/image",directory);
	snprintf(target,sizeof(target),"%s/target",directory);snprintf(alias,sizeof(alias),"%s/alias",directory);
	int fd=open(source,O_RDWR|O_CREAT|O_EXCL,0600);assert(fd>=0);
	unsigned char payload[8193];for(size_t i=0;i<sizeof(payload);++i)payload[i]=(unsigned char)(i*7);
	assert(write(fd,payload,sizeof(payload))==(ssize_t)sizeof(payload));assert(!close(fd));
	const struct image_io ops={short_read,short_write,sync_file};reset();assert(!image_generate(source,image,&ops));
	assert(reads>2&&writes>2);assert(image_generate(source,image,NULL)==-1&&errno==EEXIST);
	fd=open(target,O_RDWR|O_CREAT|O_EXCL,0600);assert(fd>=0&&ftruncate(fd,65536)==0);assert(!close(fd));
	size_t written;reset();assert(!image_write(image,target,&ops,&written)&&written==8193+3072);
	assert(!link(image,alias));assert(image_write(image,alias,NULL,&written)<0&&written==0);assert(!unlink(alias));
	reset();fail_write=1;assert(image_write(image,target,&ops,&written)<0&&written==bytes&&written>=100);
	assert(!unlink(image));reset();fail_write=1;assert(image_generate(source,image,&ops)<0&&access(image,F_OK)<0);
	reset();fail_sync=1;assert(image_generate(source,image,&ops)<0&&access(image,F_OK)<0);
	reset();assert(!image_generate(source,image,NULL));fail_sync=1;assert(image_write(image,target,&ops,&written)<0&&written==8193+3072);
	fd=open(image,O_RDWR);assert(fd>=0);unsigned char bad=0;assert(pwrite(fd,&bad,1,0)==1);assert(!close(fd));
	assert(image_write(image,target,NULL,&written)<0&&written==0);
	assert(!unlink(source)&&!unlink(image)&&!unlink(target)&&!rmdir(directory));
	puts("PASS image faults: short IO, EINTR, partial write, sync failure, inode and bad header");return 0;
}
