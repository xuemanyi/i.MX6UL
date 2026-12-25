HOSTCC ?= cc
CFLAGS := -std=c11 -O2 -g -Wall -Wextra -Werror
.PHONY: all check clean
all: build/imxdownload
build/imxdownload: main.c image.c image.h ../24-common/board/alpha/dcd.c
	mkdir -p build
	$(HOSTCC) $(CFLAGS) -MMD -MP -MF build/imxdownload.d main.c image.c ../24-common/board/alpha/dcd.c -o $@
check: all
	python3 ../24-common/tests/audit.py --host build/imxdownload
clean:
	rm -rf build
