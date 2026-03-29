#
# QSPI Emulation Project Makefile
# Target: dsPIC33AK512MPS512
#
# Uses MCC-style file structure with XC-DSC compiler
#

# Detect OS for mkdir command
ifeq ($(OS),Windows_NT)
    MKDIR = if not exist "$(1)" mkdir "$(1)"
    RM = if exist "$(1)" rmdir /s /q "$(1)"
    SHELL = cmd.exe
    PATHSEP = \\
else
    MKDIR = mkdir -p $(1)
    RM = rm -rf $(1)
    PATHSEP = /
endif

# Compiler and tools (XC-DSC for dsPIC33AK series)
CC = xc-dsc-gcc
AS = xc-dsc-as
LD = xc-dsc-ld
AR = xc-dsc-ar
OBJCOPY = xc-dsc-objcopy
OBJDUMP = xc-dsc-objdump
SIZE = xc-dsc-size

# Target device
DEVICE = dsPIC33AK512MPS512

# DFP Path (Device Family Pack) - must point to xc16 subfolder
DFP_PATH = C:/Users/i69379/.mchp_packs/Microchip/dsPIC33AK-MP_DFP/1.3.185/xc16

# Project directories
OBJDIR = build
OUTDIR = dist
MCC_DIR = mcc_generated_files

# Output files
TARGET = $(OUTDIR)/QSPI_33AK
ELF = $(TARGET).elf
HEX = $(TARGET).hex
MAP = $(TARGET).map

# Include paths
INCLUDES = -I. \
           -I$(MCC_DIR) \
           -I$(MCC_DIR)/system \
           -I$(MCC_DIR)/uart \
           -I$(MCC_DIR)/timer \
           -I$(MCC_DIR)/qspi

# Source files
SOURCES = main.c \
          $(MCC_DIR)/system/src/config_bits.c \
          $(MCC_DIR)/system/src/clock.c \
          $(MCC_DIR)/system/src/pins.c \
          $(MCC_DIR)/system/src/system.c \
          $(MCC_DIR)/uart/src/uart1.c \
          $(MCC_DIR)/timer/src/tmr1.c \
          $(MCC_DIR)/qspi/src/qspi_emu.c

# Object files (flat structure in build directory)
OBJECTS = $(OBJDIR)/main.o \
          $(OBJDIR)/config_bits.o \
          $(OBJDIR)/clock.o \
          $(OBJDIR)/pins.o \
          $(OBJDIR)/system.o \
          $(OBJDIR)/uart1.o \
          $(OBJDIR)/tmr1.o \
          $(OBJDIR)/qspi_emu.o

# Compiler flags
CFLAGS = -mcpu=$(DEVICE)
CFLAGS += -mdfp="$(DFP_PATH)"
CFLAGS += $(INCLUDES)
CFLAGS += -O1
CFLAGS += -Wall
CFLAGS += -ffunction-sections
CFLAGS += -fdata-sections
CFLAGS += -fno-short-double
CFLAGS += -fno-schedule-insns
CFLAGS += -fno-schedule-insns2

# Linker flags
LDFLAGS = -mcpu=$(DEVICE)
LDFLAGS += -mdfp="$(DFP_PATH)"
LDFLAGS += -Wl,--gc-sections
LDFLAGS += -Wl,--heap=512
LDFLAGS += -Wl,--stack=1024
LDFLAGS += -Wl,-Map=$(MAP)
LDFLAGS += -Wl,--report-mem

# Default target
all: directories $(HEX)
	@echo Build complete!
	@echo Output: $(HEX)

# Create output directories
directories:
	$(call MKDIR,$(OBJDIR))
	$(call MKDIR,$(OUTDIR))

# Compile rules for each source file
$(OBJDIR)/main.o: main.c
	@echo "Compiling $<..."
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJDIR)/config_bits.o: $(MCC_DIR)/system/src/config_bits.c
	@echo "Compiling $<..."
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJDIR)/clock.o: $(MCC_DIR)/system/src/clock.c
	@echo "Compiling $<..."
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJDIR)/pins.o: $(MCC_DIR)/system/src/pins.c
	@echo "Compiling $<..."
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJDIR)/system.o: $(MCC_DIR)/system/src/system.c
	@echo "Compiling $<..."
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJDIR)/uart1.o: $(MCC_DIR)/uart/src/uart1.c
	@echo "Compiling $<..."
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJDIR)/tmr1.o: $(MCC_DIR)/timer/src/tmr1.c
	@echo "Compiling $<..."
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJDIR)/qspi_emu.o: $(MCC_DIR)/qspi/src/qspi_emu.c
	@echo "Compiling $<..."
	$(CC) $(CFLAGS) -c $< -o $@

# Link object files
$(ELF): $(OBJECTS)
	@echo "Linking..."
	$(CC) $(LDFLAGS) $(OBJECTS) -o $@

# Create hex file
$(HEX): $(ELF)
	@echo "Creating HEX file..."
	$(OBJCOPY) -O ihex $< $@

# Generate assembly listing
listing: $(ELF)
	$(OBJDUMP) -S $(ELF) > $(TARGET).lst

# Clean build files
clean:
	@echo Cleaning...
ifeq ($(OS),Windows_NT)
	@if exist $(OBJDIR) rmdir /s /q $(OBJDIR)
	@if exist $(OUTDIR) rmdir /s /q $(OUTDIR)
else
	rm -rf $(OBJDIR) $(OUTDIR)
endif
	@echo Clean complete.

# Rebuild
rebuild: clean all

# Program the device using PICkit
program: $(HEX)
	@echo "Programming device..."
	ipecmd -P$(DEVICE) -TPPK5 -M -F$(HEX)

# Show project info
info:
	@echo "====================================="
	@echo "QSPI Emulation Project"
	@echo "====================================="
	@echo "Device:   $(DEVICE)"
	@echo "Compiler: $(CC)"
	@echo "DFP:      $(DFP_PATH)"
	@echo ""
	@echo "Source files:"
	@echo "  main.c"
	@echo "  $(MCC_DIR)/system/src/config_bits.c"
	@echo "  $(MCC_DIR)/system/src/clock.c"
	@echo "  $(MCC_DIR)/system/src/pins.c"
	@echo "  $(MCC_DIR)/system/src/system.c"
	@echo "  $(MCC_DIR)/uart/src/uart1.c"
	@echo "  $(MCC_DIR)/timer/src/tmr1.c"
	@echo "  $(MCC_DIR)/qspi/src/qspi_emu.c"
	@echo "====================================="

# Show help
help:
	@echo "QSPI Emulation Makefile"
	@echo ""
	@echo "Targets:"
	@echo "  all      - Build the project (default)"
	@echo "  clean    - Remove build files"
	@echo "  rebuild  - Clean and build"
	@echo "  program  - Program device with PICkit"
	@echo "  listing  - Generate assembly listing"
	@echo "  info     - Show project information"
	@echo "  help     - Show this help message"

.PHONY: all clean rebuild directories program listing info help
