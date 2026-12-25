#ifndef LAB_IMAGE_H
#define LAB_IMAGE_H
#include <stddef.h>
#include <sys/types.h>

/* 可注入短读写/同步错误；NULL使用宿主标准接口。调用者同步使用，不保留指针。 */
struct image_io {
	ssize_t (*read)(int, void *, size_t);
	ssize_t (*write)(int, const void *, size_t);
	int (*sync)(int);
};

int image_generate(const char *source, const char *destination, const struct image_io *ops);
/* 目标必须已存在且足够大，失败时written给出实际完成的镜像字节数。 */
int image_write(const char *image, const char *target, const struct image_io *ops, size_t *written);
#endif
