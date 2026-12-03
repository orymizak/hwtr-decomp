BASENAME := hotwheelsturbo
YAML     := $(BASENAME).yaml
LD_SCRIPT := $(BASENAME).ld
BUILD    := build
ELF      := $(BUILD)/$(BASENAME).elf
ROM      := $(BUILD)/$(BASENAME).z64
ROM_SHA1 := 94913a07e49005ffd43dfdfa16ff5862bdb93748

CROSS   := mips-linux-gnu-
AS      := $(CROSS)as
LD      := $(CROSS)ld
OBJCOPY := $(CROSS)objcopy
PYTHON  ?= python3

KMC_DIR := tools/gcc_2.7.2
KMC_CC  := $(KMC_DIR)/gcc

# Opciones por archivo: el juego mezcla -O2 y -O0
OPTFLAGS := -O2
CFLAGS   := -G0 -mips3 -mgp32 -mfp32 -Iinclude -Itools/ultralib/include

$(BUILD)/src/lz.o: OPTFLAGS := -O0
$(BUILD)/src/boot.o: OPTFLAGS := -O0
# __os{Pi,Si}CreateAccessQueue van insertadas en línea en __os{Pi,Si}GetAccess: estos archivos de libultra usan -O3.
$(BUILD)/src/libultra/io/piacs.o: OPTFLAGS := -O3
$(BUILD)/src/libultra/audio/drvrnew.o: OPTFLAGS := -O3
$(BUILD)/src/libultra/audio/env.o: OPTFLAGS := -O3
$(BUILD)/src/libultra/io/pfsreadwritefile.o: OPTFLAGS := -O3
$(BUILD)/src/libultra/io/contpfs.o: OPTFLAGS := -O3
$(BUILD)/src/libultra/io/motor.o: OPTFLAGS := -O3
$(BUILD)/src/libultra/io/controller.o: OPTFLAGS := -O3
$(BUILD)/src/libultra/io/contreaddata.o: OPTFLAGS := -O3
$(BUILD)/src/libultra/gu/mtxutil.o: OPTFLAGS := -O3
$(BUILD)/src/libultra/gu/perspective.o: OPTFLAGS := -O3
$(BUILD)/src/libultra/audio/save.o: OPTFLAGS := -O3
$(BUILD)/src/libultra/audio/resample.o: OPTFLAGS := -O3
$(BUILD)/src/libultra/audio/auxbus.o: OPTFLAGS := -O3
$(BUILD)/src/libultra/io/siacs.o: OPTFLAGS := -O3
# osSpTaskLoad lleva insertado _VirtualToPhysicalTask (estático): -O3.
$(BUILD)/src/libultra/io/sptask.o: OPTFLAGS := -O3

# KMC libc: -O1 (ldiv.c comes from ultralib and uses the default -O2).
$(BUILD)/src/libc/math.o: OPTFLAGS := -O1
$(BUILD)/src/libc/memset.o: OPTFLAGS := -O1
$(BUILD)/src/libc/rand.o: OPTFLAGS := -O1
$(BUILD)/src/libc/strcat.o: OPTFLAGS := -O1
$(BUILD)/src/libc/strcmp.o: OPTFLAGS := -O1
$(BUILD)/src/libc/strcpy.o: OPTFLAGS := -O1
$(BUILD)/src/libc/strcasecmp.o: OPTFLAGS := -O1
$(BUILD)/src/libc/strlwr.o: OPTFLAGS := -O1
$(BUILD)/src/libc/tolower.o: OPTFLAGS := -O1
$(BUILD)/src/libc/toupper.o: OPTFLAGS := -O1

ASFLAGS := -EB -march=vr4300 -mtune=vr4300 -mabi=32 -Iinclude
LDFLAGS := -EB -T $(LD_SCRIPT) -T undefined_syms.txt -T undefined_syms_auto.txt -T undefined_funcs_auto.txt \
           -Map $(BUILD)/$(BASENAME).map --no-check-sections

OBJECTS = $(shell grep -oE 'build/[^ ]+\.o' $(LD_SCRIPT) 2>/dev/null | sort -u)

ifeq ($(shell uname -s),Darwin)
    TOOLCHAIN_OS := mac
else
    TOOLCHAIN_OS := linux
endif
GCC_URL      := https://github.com/decompals/mips-gcc-2.7.2/releases/download/v0.1/gcc-2.7.2-$(TOOLCHAIN_OS).tar.gz
BINUTILS_URL := https://github.com/decompals/mips-binutils-2.6/releases/download/v0.3/binutils-2.6-$(TOOLCHAIN_OS).tar.gz

.PHONY: all split extract verify progress report clean toolchain

all: verify

ULTRALIB_REV := e24c836796df4bf520ff8b11a5c9d2cea3a66cbd

toolchain:
	mkdir -p $(KMC_DIR)
	curl -fsSL $(GCC_URL) | tar -xz -C $(KMC_DIR)
	curl -fsSL $(BINUTILS_URL) | tar -xz -C $(KMC_DIR)
	test -d tools/ultralib || git clone https://github.com/decompals/ultralib.git tools/ultralib
	git -C tools/ultralib checkout -q $(ULTRALIB_REV)

split:
	$(PYTHON) -m splat split $(YAML)
	$(PYTHON) tools/fix_jump_labels.py
	$(PYTHON) tools/prune_undefined_syms.py

extract:
	$(PYTHON) tools/extract_files.py

progress: $(ELF)
	$(PYTHON) tools/progress.py --readme

# objdiff report for ByteMatch; commit report/us/report.json afterwards.
report: verify
	$(PYTHON) tools/objdiff_report.py

verify: $(ROM)
	@sha1=$$(shasum $(ROM) | cut -d' ' -f1); \
	if [ "$$sha1" = "$(ROM_SHA1)" ]; then echo "$(ROM): OK"; \
	else echo "$(ROM): NO coincide ($$sha1)"; exit 1; fi

$(ROM): $(ELF)
	$(OBJCOPY) -O binary $< $@

$(ELF): $(OBJECTS) $(LD_SCRIPT)
	$(LD) $(LDFLAGS) -o $@

$(BUILD)/src/%.o: src/%.c
	@mkdir -p $(dir $@)
	$(PYTHON) tools/cc.py $(OPTFLAGS) $< $@

ULTRALIB_ASFLAGS := -x assembler-with-cpp -w -nostdinc -c -G 0 -mips3 -mgp32 -mfp32 \
                    -DMIPSEB -D_LANGUAGE_ASSEMBLY -D_MIPS_SIM=1 -D_ULTRA64 \
                    -D_MIPS_SZLONG=32 -D__USE_ISOC99 -DBUILD_VERSION=VERSION_J \
                    -D_FINALROM -DNDEBUG -P \
                    -Itools/ultralib/include -Itools/ultralib/include/compiler/gcc -Itools/ultralib/include/PR

$(BUILD)/asm/libultra/%.o: tools/ultralib/src/%.s
	@mkdir -p $(dir $@)
	COMPILER_PATH=$(KMC_DIR) $(KMC_CC) $(ULTRALIB_ASFLAGS) -I$(dir $<) $< -o $@

$(BUILD)/asm/libc/%.o: src/libc/%.s
	@mkdir -p $(dir $@)
	$(AS) $(ASFLAGS) -o $@ $<

$(BUILD)/asm/%.o: asm/%.s
	@mkdir -p $(dir $@)
	$(AS) $(ASFLAGS) -o $@ $<

$(BUILD)/assets/%.o: assets/%.bin
	@mkdir -p $(dir $@)
	$(OBJCOPY) -I binary -O elf32-tradbigmips -B mips $< $@

clean:
	rm -rf $(BUILD)
