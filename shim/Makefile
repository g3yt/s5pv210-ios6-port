# Makefile for S5PV210 Shim
# Build with arm-none-eabi- toolchain

CROSS_COMPILE ?= arm-none-eabi-
CC = $(CROSS_COMPILE)gcc
LD = $(CROSS_COMPILE)ld
OBJCOPY = $(CROSS_COMPILE)objcopy
OBJDUMP = $(CROSS_COMPILE)objdump

ASFLAGS = -mcpu=cortex-a8 -mfpu=vfpv3 -mfloat-abi=softfp -marm \
          -x assembler-with-cpp

LDFLAGS = -T shim.ld -nostdlib -static

# Smoke source files (pure assembly, no C, no stack, no vectors.S)
SMOKE_A_ASM_SRCS = smoke_a.S
SMOKE_A_OBJS = $(SMOKE_A_ASM_SRCS:.S=.o)

SMOKE_B_ASM_SRCS = smoke_b.S
SMOKE_B_OBJS = $(SMOKE_B_ASM_SRCS:.S=.o)

SMOKE_C_ASM_SRCS = smoke_c.S
SMOKE_C_OBJS = $(SMOKE_C_ASM_SRCS:.S=.o)

# Output
SMOKE_A_ELF = smoke_a.elf
SMOKE_A_BIN = smoke_a.bin
SMOKE_A_MAP = smoke_a.map

SMOKE_B_ELF = smoke_b.elf
SMOKE_B_BIN = smoke_b.bin
SMOKE_B_MAP = smoke_b.map

SMOKE_C_ELF = smoke_c.elf
SMOKE_C_BIN = smoke_c.bin
SMOKE_C_MAP = smoke_c.map

all: $(SMOKE_A_BIN) $(SMOKE_B_BIN) $(SMOKE_C_BIN)

# Smoke-A build (COUNT = 0x04000000)
$(SMOKE_A_ELF): $(SMOKE_A_OBJS) shim.ld
	$(LD) $(LDFLAGS) -o $@ $(SMOKE_A_OBJS) -Map=$(SMOKE_A_MAP)

$(SMOKE_A_BIN): $(SMOKE_A_ELF)
	$(OBJCOPY) -O binary $< $@
	$(OBJDUMP) -d $< > smoke_a.dis

# Smoke-B build (COUNT = 0x10000000)
$(SMOKE_B_ELF): $(SMOKE_B_OBJS) shim.ld
	$(LD) $(LDFLAGS) -o $@ $(SMOKE_B_OBJS) -Map=$(SMOKE_B_MAP)

$(SMOKE_B_BIN): $(SMOKE_B_ELF)
	$(OBJCOPY) -O binary $< $@
	$(OBJDUMP) -d $< > smoke_b.dis

# Smoke-C build (zImage-style header fallback, COUNT = 0x04000000)
$(SMOKE_C_ELF): $(SMOKE_C_OBJS) shim.ld
	$(LD) $(LDFLAGS) -o $@ $(SMOKE_C_OBJS) -Map=$(SMOKE_C_MAP)

$(SMOKE_C_BIN): $(SMOKE_C_ELF)
	$(OBJCOPY) -O binary $< $@
	$(OBJDUMP) -d $< > smoke_c.dis

%.o: %.S
	$(CC) $(ASFLAGS) -c $< -o $@

clean:
	rm -f $(SMOKE_A_OBJS) $(SMOKE_B_OBJS) $(SMOKE_C_OBJS) \
	      $(SMOKE_A_ELF) $(SMOKE_A_BIN) $(SMOKE_A_MAP) smoke_a.dis \
	      $(SMOKE_B_ELF) $(SMOKE_B_BIN) $(SMOKE_B_MAP) smoke_b.dis \
	      $(SMOKE_C_ELF) $(SMOKE_C_BIN) $(SMOKE_C_MAP) smoke_c.dis

# Install to output directory
install: $(SMOKE_A_BIN) $(SMOKE_B_BIN) $(SMOKE_C_BIN)
	mkdir -p ../out
	cp $(SMOKE_A_BIN) ../out/
	cp $(SMOKE_A_ELF) ../out/
	cp $(SMOKE_A_MAP) ../out/
	cp $(SMOKE_B_BIN) ../out/
	cp $(SMOKE_B_ELF) ../out/
	cp $(SMOKE_B_MAP) ../out/
	cp $(SMOKE_C_BIN) ../out/
	cp $(SMOKE_C_ELF) ../out/
	cp $(SMOKE_C_MAP) ../out/

.PHONY: all clean install
