#include "image.h"
#include <stdio.h>
#include <string.h>

int main(int argc, char **argv)
{
	int rc;
	if (argc == 3)
		rc = image_generate(argv[1], argv[2], NULL);
	else if (argc == 4 && !strcmp(argv[1], "--write")) {
		size_t written;
		rc = image_write(argv[2], argv[3], NULL, &written);
		if (rc)
			fprintf(stderr, "ERROR: target contains %zu bytes written; no rollback\n",
			        written);
	} else {
		fprintf(stderr,
		        "Usage: %s BIN NEW_IMAGE\n       %s --write IMAGE EXISTING_TARGET\n",
		        argv[0], argv[0]);
		return 2;
	}
	if (rc) {
		perror("ERROR: image operation");
		return 1;
	}
	puts("OK");
	return 0;
}
