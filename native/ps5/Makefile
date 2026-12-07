ifndef PS5_PAYLOAD_SDK
$(error Set PS5_PAYLOAD_SDK to an installed ps5-payload-sdk)
endif
include $(PS5_PAYLOAD_SDK)/toolchain/prospero.mk

ELF := ../../build/UniversalFrameProbe.elf
CFLAGS += -std=c11 -O2 -Wall -Wextra -Werror -I..

.PHONY: all clean resource
all: $(ELF)
$(ELF): main.c ../probe.c ../probe.h notify.h
	mkdir -p ../../build
	$(CC) $(CFLAGS) -o $@ main.c ../probe.c
RESOURCE_ELF := ../../build/UniversalResourceProbe.elf
resource: $(RESOURCE_ELF)
$(RESOURCE_ELF): resource_probe.c notify.h
	mkdir -p ../../build
	$(CC) $(CFLAGS) -o $@ $<
clean:
	rm -f $(ELF) $(RESOURCE_ELF)
