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

SMOKE_D_ASM_SRCS = smoke_d.S
SMOKE_D_OBJS = $(SMOKE_D_ASM_SRCS:.S=.o)

SMOKE_E_ASM_SRCS = smoke_e.S
SMOKE_E_OBJS = $(SMOKE_E_ASM_SRCS:.S=.o)

SMOKE_F_ASM_SRCS = smoke_f.S
SMOKE_F_OBJS = $(SMOKE_F_ASM_SRCS:.S=.o)

# Output
SMOKE_A_ELF = smoke_a.elf
SMOKE_A_BIN = smoke_a.bin
SMOKE_A_MAP = smoke_a.map

SMOKE_B_ELF = smoke_b.elf
SMOKE_B_BIN = smoke_b.bin
SMOKE_B_MAP = smoke_b.map

SMOKE_D_ELF = smoke_d.elf
SMOKE_D_BIN = smoke_d.bin
SMOKE_D_MAP = smoke_d.map

SMOKE_E_ELF = smoke_e.elf
SMOKE_E_BIN = smoke_e.bin
SMOKE_E_MAP = smoke_e.map

SMOKE_F_ELF = smoke_f.elf
SMOKE_F_BIN = smoke_f.bin
SMOKE_F_MAP = smoke_f.map

all: $(SMOKE_A_BIN) $(SMOKE_B_BIN) $(SMOKE_D_BIN) $(SMOKE_E_BIN) $(SMOKE_F_BIN)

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

# Smoke-D build (direct DRAM write, WDT reset)
$(SMOKE_D_ELF): $(SMOKE_D_OBJS) shim.ld
	$(LD) $(LDFLAGS) -o $@ $(SMOKE_D_OBJS) -Map=$(SMOKE_D_MAP)

$(SMOKE_D_BIN): $(SMOKE_D_ELF)
	$(OBJCOPY) -O binary $< $@
	$(OBJDUMP) -d $< > smoke_d.dis

# Smoke-E build (configure FIMD0, fill framebuffer, WDT reset)
$(SMOKE_E_ELF): $(SMOKE_E_OBJS) shim.ld
	$(LD) $(LDFLAGS) -o $@ $(SMOKE_E_OBJS) -Map=$(SMOKE_E_MAP)

$(SMOKE_E_BIN): $(SMOKE_E_ELF)
	$(OBJCOPY) -O binary $< $@
	$(OBJDUMP) -d $< > smoke_e.dis

# Smoke-F build (configure FIMD0, fill framebuffer, long delay, WDT reset)
$(SMOKE_F_ELF): $(SMOKE_F_OBJS) shim.ld
	$(LD) $(LDFLAGS) -o $@ $(SMOKE_F_OBJS) -Map=$(SMOKE_F_MAP)

$(SMOKE_F_BIN): $(SMOKE_F_ELF)
	$(OBJCOPY) -O binary $< $@
	$(OBJDUMP) -d $< > smoke_f.dis

%.o: %.S
	$(CC) $(ASFLAGS) -c $< -o $@

clean:
	rm -f $(SMOKE_A_OBJS) $(SMOKE_B_OBJS) $(SMOKE_D_OBJS) $(SMOKE_E_OBJS) $(SMOKE_F_OBJS) \
	      $(SMOKE_A_ELF) $(SMOKE_A_BIN) $(SMOKE_A_MAP) smoke_a.dis \
	      $(SMOKE_B_ELF) $(SMOKE_B_BIN) $(SMOKE_B_MAP) smoke_b.dis \
	      $(SMOKE_D_ELF) $(SMOKE_D_BIN) $(SMOKE_D_MAP) smoke_d.dis \
	      $(SMOKE_E_ELF) $(SMOKE_E_BIN) $(SMOKE_E_MAP) smoke_e.dis \
	      $(SMOKE_F_ELF) $(SMOKE_F_BIN) $(SMOKE_F_MAP) smoke_f.dis

# Install to output directory
install: $(SMOKE_A_BIN) $(SMOKE_B_BIN) $(SMOKE_D_BIN) $(SMOKE_E_BIN) $(SMOKE_F_BIN)
	mkdir -p ../out
	cp $(SMOKE_A_BIN) ../out/
	cp $(SMOKE_A_ELF) ../out/
	cp $(SMOKE_A_MAP) ../out/
	cp $(SMOKE_B_BIN) ../out/
	cp $(SMOKE_B_ELF) ../out/
	cp $(SMOKE_B_MAP) ../out/
	cp $(SMOKE_D_BIN) ../out/
	cp $(SMOKE_D_ELF) ../out/
	cp $(SMOKE_D_MAP) ../out/
	cp $(SMOKE_E_BIN) ../out/
	cp $(SMOKE_E_ELF) ../out/
	cp $(SMOKE_E_MAP) ../out/
	cp $(SMOKE_F_BIN) ../out/
	cp $(SMOKE_F_ELF) ../out/
	cp $(SMOKE_F_MAP) ../out/

.PHONY: all clean install