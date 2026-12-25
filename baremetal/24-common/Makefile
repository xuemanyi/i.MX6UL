CROSS_COMPILE ?= arm-linux-gnueabihf-
HOSTCC ?= cc
LABS := 25-download 26-led-s 27-led-c 28-led-stm32 29-led-register 30-led-bsp \
 31-beep 32-key 33-clk 34-interrupt 35-epit-timer 36-key-filter \
 37-high-precision-delay 38-uart 39-printf 40-lcd 41-rtc 42-i2c 43-spi 44-touch-screen 45-pwm-backlight
HOSTFLAGS := -std=c11 -O1 -g -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all
LOGIC := core/format.c core/input.c core/date.c core/samples.c core/graphics.c
MODEL := soc/imx6ul/clock.c soc/imx6ul/gpio.c soc/imx6ul/gic.c drivers/gpt.c drivers/epit.c \
 drivers/uart.c drivers/i2c.c drivers/ecspi.c drivers/rtc.c drivers/pwm.c core/date.c
.PHONY: all check test clean
all:
	@set -e; for lab in $(LABS); do $(MAKE) -C ../$$lab CROSS_COMPILE=$(CROSS_COMPILE) HOSTCC=$(HOSTCC); done
check: all
	@set -e; for lab in $(LABS); do $(MAKE) -C ../$$lab check CROSS_COMPILE=$(CROSS_COMPILE) HOSTCC=$(HOSTCC); done
build/test_logic: tests/test_logic.c $(LOGIC) $(wildcard include/*.h)
	mkdir -p build
	$(HOSTCC) $(HOSTFLAGS) -Iinclude $< $(LOGIC) -o $@
build/test_mmio: tests/test_mmio.c $(MODEL) $(wildcard include/*.h)
	mkdir -p build
	$(HOSTCC) $(HOSTFLAGS) -DLAB_TEST -Iinclude $< $(MODEL) -o $@
build/test_image: tests/test_image.c ../25-download/image.c ../25-download/image.h board/alpha/dcd.c
	mkdir -p build
	$(HOSTCC) $(HOSTFLAGS) -I../25-download $< ../25-download/image.c board/alpha/dcd.c -o $@
build/test_devices: tests/test_devices.c devices/touch.c devices/ap3216c.c devices/icm20608.c core/samples.c $(wildcard include/*.h)
	mkdir -p build
	$(HOSTCC) $(HOSTFLAGS) -Iinclude $< devices/touch.c devices/ap3216c.c devices/icm20608.c core/samples.c -o $@
build/memory_test.o: runtime/memory.c
	mkdir -p build
	$(HOSTCC) $(HOSTFLAGS) -fno-builtin -Dmemcpy=lab_memcpy -Dmemset=lab_memset -c $< -o $@
build/test_memory: tests/test_memory.c build/memory_test.o
	$(HOSTCC) $(HOSTFLAGS) $^ -o $@
test: build/test_logic build/test_mmio build/test_image build/test_devices build/test_memory
	$(MAKE) -C ../25-download HOSTCC=$(HOSTCC)
	./build/test_logic
	./build/test_mmio
	./build/test_image
	./build/test_devices
	./build/test_memory
	python3 tests/test_images.py
clean:
	@set -e; for lab in $(LABS); do $(MAKE) -C ../$$lab clean; done
	rm -rf build
