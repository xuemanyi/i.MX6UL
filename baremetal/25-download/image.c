#define _POSIX_C_SOURCE 200809L
#include "image.h"
#include <stdint.h>
#include <stdbool.h>
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <linux/fs.h>

extern const uint32_t alpha_boot_words[256];

enum {
	HEADER_BYTES = 3072,
	DEVICE_OFFSET = 1024,
	MAX_PAYLOAD = 0x1ff000
};
static const struct image_io native = {read, write, fsync};

static bool valid_ops(const struct image_io *ops)
{
	return ops->read && ops->write && ops->sync;
}

static int read_exact(const struct image_io *ops, int fd, void *data, size_t size)
{
	uint8_t *p = data;
	while (size) {
		ssize_t n = ops->read(fd, p, size);
		if (n < 0 && errno == EINTR)
			continue;
		if (n <= 0) {
			if (!n)
				errno = EIO;
			return -1;
		}
		p += n;
		size -= (size_t)n;
	}
	return 0;
}

static int write_exact(const struct image_io *ops, int fd, const void *data, size_t size,
                       size_t *done)
{
	const uint8_t *p = data;
	while (size) {
		ssize_t n = ops->write(fd, p, size);
		if (n < 0 && errno == EINTR)
			continue;
		if (n <= 0) {
			if (!n)
				errno = EIO;
			return -1;
		}
		p += n;
		size -= (size_t)n;
		*done += (size_t)n;
	}
	return 0;
}

static void header_bytes(uint8_t header[HEADER_BYTES], uint32_t payload)
{
	memset(header, 0, HEADER_BYTES);
	for (unsigned i = 0; i < 256; ++i) {
		uint32_t word = i == 9 ? payload + 4096 : alpha_boot_words[i];
		for (unsigned byte = 0; byte < 4; ++byte)
			header[i * 4 + byte] = (uint8_t)(word >> (byte * 8));
	}
}

static int copy_exact(const struct image_io *ops, int src, int dst, size_t remaining, size_t *done)
{
	uint8_t buffer[8192];
	while (remaining) {
		size_t part = remaining < sizeof(buffer) ? remaining : sizeof(buffer);
		if (read_exact(ops, src, buffer, part) || write_exact(ops, dst, buffer, part, done))
			return -1;
		remaining -= part;
	}
	uint8_t extra;
	ssize_t n;
	do {
		n = ops->read(src, &extra, 1);
	} while (n < 0 && errno == EINTR);
	if (n != 0) {
		if (n > 0)
			errno = EFBIG;
		return -1;
	}
	return 0;
}

static int finish(int src, int dst, int rc)
{
	int error = errno;
	if (src >= 0 && close(src) && !rc) {
		rc = -1;
		error = errno;
	}
	if (dst >= 0 && close(dst) && !rc) {
		rc = -1;
		error = errno;
	}
	errno = error;
	return rc;
}

int image_generate(const char *source, const char *destination, const struct image_io *ops)
{
	if (!ops)
		ops = &native;
	if (!source || !destination || !valid_ops(ops)) {
		errno = EINVAL;
		return -1;
	}
	int src = open(source, O_RDONLY | O_NOFOLLOW), dst = -1, rc = -1;
	bool created = false;
	struct stat input, output = {0};
	if (src < 0 || fstat(src, &input))
		goto out;
	if (!S_ISREG(input.st_mode) || input.st_size <= 0 || input.st_size > MAX_PAYLOAD) {
		errno = EINVAL;
		goto out;
	}
	dst = open(destination, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW, 0644);
	if (dst < 0)
		goto out;
	created = true;
	if (fstat(dst, &output))
		goto out;
	uint8_t header[HEADER_BYTES];
	size_t done = 0;
	header_bytes(header, (uint32_t)input.st_size);
	if (write_exact(ops, dst, header, sizeof(header), &done) ||
	    copy_exact(ops, src, dst, (size_t)input.st_size, &done) || ops->sync(dst))
		goto out;
	rc = 0;
out:
	rc = finish(src, dst, rc);
	if (created && rc) {
		int saved = errno;
		struct stat current;
		/* 只删除本次创建且仍是同一inode的输出，不删除被替换的路径。 */
		if (!lstat(destination, &current) && current.st_dev == output.st_dev &&
		    current.st_ino == output.st_ino)
			(void)unlink(destination);
		errno = saved;
	}
	return rc;
}

int image_write(const char *image, const char *target, const struct image_io *ops, size_t *written)
{
	if (!ops)
		ops = &native;
	if (!image || !target || !written || !valid_ops(ops)) {
		errno = EINVAL;
		return -1;
	}
	*written = 0;
	int src = open(image, O_RDONLY | O_NOFOLLOW), dst = -1, rc = -1;
	struct stat input, output;
	if (src < 0 || fstat(src, &input))
		goto out;
	if (!S_ISREG(input.st_mode) || input.st_size <= HEADER_BYTES ||
	    input.st_size > HEADER_BYTES + MAX_PAYLOAD) {
		errno = EINVAL;
		goto out;
	}
	uint8_t actual[HEADER_BYTES], expected[HEADER_BYTES];
	if (read_exact(ops, src, actual, sizeof(actual)))
		goto out;
	header_bytes(expected, (uint32_t)input.st_size - HEADER_BYTES);
	if (memcmp(actual, expected, sizeof(actual))) {
		errno = EINVAL;
		goto out;
	}
	dst = open(target, O_WRONLY | O_NOFOLLOW);
	if (dst < 0 || fstat(dst, &output))
		goto out;
	if (input.st_dev == output.st_dev && input.st_ino == output.st_ino) {
		errno = EINVAL;
		goto out;
	}
	uint64_t capacity;
	if (S_ISREG(output.st_mode))
		capacity = (uint64_t)output.st_size;
	else if (S_ISBLK(output.st_mode)) {
		if (ioctl(dst, BLKGETSIZE64, &capacity))
			goto out;
	} else {
		errno = EINVAL;
		goto out;
	}
	if (capacity < (uint64_t)input.st_size + DEVICE_OFFSET) {
		errno = ENOSPC;
		goto out;
	}
	if (lseek(src, 0, SEEK_SET) != 0 || lseek(dst, DEVICE_OFFSET, SEEK_SET) != DEVICE_OFFSET)
		goto out;
	if (copy_exact(ops, src, dst, (size_t)input.st_size, written) || ops->sync(dst))
		goto out;
	rc = 0;
out:
	return finish(src, dst, rc);
}
