# change these as needed
# e.g for g++ do `which g++` and throw it in here
SHELL := /usr/bin/bash
CC    := gcc
CXX   := g++
NVCC  := nvcc

CFLAGS 	 := -std=gnu11 -O2 -g3 -Wall -Wextra 
CXXFLAGS := -std=c++17 -O2 -g3 -Wall -Wextra

# empty by default. `make LDFLAGS=-static` builds an amap that also runs on a machine with
# an older C library than this one (the lab PCs).
LDFLAGS :=

# the leaked part (and a very small subset of it, since the full thing is huge, like 80gb)
NV_LEAKED_SRC := nvidia_source

# the open source part:
# https://github.com/NVIDIA/open-gpu-kernel-modules
NV_OPEN_GPU_SRC := open-gpu-kernel-modules

# src/common/sdk/nvidia/inc               nvtypes.h, nvstatus.h, nvos.h, class/, ctrl/
# src/common/inc                          nvUnixVersion.h
# src/nvidia/arch/nvalloc/unix/include    nv_escape.h, nv-ioctl-numbers.h, ...
NV_OPEN_GPU_INCLUDES := \
	-I$(NV_OPEN_GPU_SRC)/src/common/sdk/nvidia/inc \
	-I$(NV_OPEN_GPU_SRC)/src/common/inc \
	-I$(NV_OPEN_GPU_SRC)/src/nvidia/arch/nvalloc/unix/include

all: rm_client amap hwcounters hwreg rmspy

build:
	mkdir -p build

# rm_client.o is the client. nvstatus.o is the driver's own nvstatusToString(), compiled as
# it is; rm_client.o calls it, so the two get linked into a program together.
rm_client: build/rm_client.o build/nvstatus.o

build/rm_client.o: rm_client/rm_client.c rm_client/rm_client.h | build
	$(CC) $(CFLAGS) $(NV_OPEN_GPU_INCLUDES) -c $< -o $@

build/nvstatus.o: $(NV_OPEN_GPU_SRC)/src/common/shared/nvstatus/nvstatus.c | build
	$(CC) $(CFLAGS) $(NV_OPEN_GPU_INCLUDES) -c $< -o $@

# amaplib and dram_hal are NVIDIA's address-map libraries, compiled exactly as they are.
# srcfiles.mk are NVIDIA's own lists of their source files (AMAPLIB_SOURCES, DRAM_HAL_SOURCES).
NV_AMAPLIB  := $(NV_LEAKED_SRC)/drivers/common/amaplib
NV_DRAM_HAL := $(NV_LEAKED_SRC)/drivers/common/dram_hal
include $(NV_AMAPLIB)/srcfiles.mk
include $(NV_DRAM_HAL)/srcfiles.mk

# drivers/common/amaplib/include     amap_v1.h
# drivers/common/dram_hal/include    hal_v1.h
# drivers/common/inc/hwref           ada/ad102/hwproject.h, the chip constants
NV_AMAPLIB_INCLUDES := \
	-I$(NV_AMAPLIB)/include \
	-I$(NV_DRAM_HAL)/include \
	-I$(NV_LEAKED_SRC)/drivers/common/inc/hwref

# amaplib/include/common.h looks at these:
#   -DUSE_LOCAL_AMAPLIB          build as an ordinary user-space library, in namespace AMAPLIB_HW
#   '-DPRINTF(...)=((void)0)'    drop its progress messages; errors still print (PRINTF_ERROR)
#   -include cinttypes           so that it finds the real PRIx64 instead of defining its own
# and -w because the warnings in NVIDIA's code are not ours to fix.
NV_AMAPLIB_FLAGS := -std=c++17 -O2 -g3 -w -DUSE_LOCAL_AMAPLIB '-DPRINTF(...)=((void)0)' \
	-include cinttypes $(NV_AMAPLIB_INCLUDES)

NV_AMAPLIB_OBJECTS := \
	$(addprefix build/amaplib_,$(AMAPLIB_SOURCES:.cpp=.o)) \
	$(addprefix build/dram_hal_,$(DRAM_HAL_SOURCES:.cpp=.o))

build/amaplib_%.o: $(NV_AMAPLIB)/src/%.cpp | build
	$(CXX) $(NV_AMAPLIB_FLAGS) -c $< -o $@

build/dram_hal_%.o: $(NV_DRAM_HAL)/src/%.cpp | build
	$(CXX) $(NV_AMAPLIB_FLAGS) -c $< -o $@

# libamap.a is everything a program needs to call amap/amap.h: our amap_lib.o, NVIDIA's two
# libraries, and rm_client. build/amap is the standalone binary.
amap: build/libamap.a build/amap

build/amap_lib.o: amap/amap_lib.cpp amap/amap.h rm_client/rm_client.h | build
	$(CXX) $(CXXFLAGS) -DUSE_LOCAL_AMAPLIB $(NV_OPEN_GPU_INCLUDES) $(NV_AMAPLIB_INCLUDES) -Irm_client -c $< -o $@

build/libamap.a: build/amap_lib.o $(NV_AMAPLIB_OBJECTS) build/rm_client.o build/nvstatus.o
	rm -f $@
	ar rcs $@ $^

build/amap: amap/amap_standalone.cpp amap/amap.h build/libamap.a
	$(CXX) $(CXXFLAGS) $(LDFLAGS) -o $@ $< build/libamap.a

# hwcounters: the library (build/libhwcounters.a, for a program that includes
# hwcounters/hwcounters.h) and the standalone binary build/hwcounters.
#   drivers/common/inc/hwref    ada/ad102/dev_perf.h, the perfmon registers
#   HWCOUNTERS_GUIDE_FILE       NVIDIA's list of signals, as a full path, so that a program
#                               linked with the library finds it wherever it is run from
HWCOUNTERS_GUIDE_FILE := $(abspath $(NV_LEAKED_SRC)/tools/pmlsplitter/chips/ad103/pm_programming_guide.memory_domains.txt)

hwcounters: build/libhwcounters.a build/hwcounters

build/hwcounters_lib.o: hwcounters/hwcounters_lib.c hwcounters/hwcounters.h rm_client/rm_client.h | build
	$(CC) $(CFLAGS) $(NV_OPEN_GPU_INCLUDES) -I$(NV_LEAKED_SRC)/drivers/common/inc/hwref -Irm_client \
	    '-DHWCOUNTERS_GUIDE_FILE="$(HWCOUNTERS_GUIDE_FILE)"' -c $< -o $@

build/libhwcounters.a: build/hwcounters_lib.o build/rm_client.o build/nvstatus.o
	rm -f $@
	ar rcs $@ $^

build/hwcounters: hwcounters/hwcounters_standalone.c hwcounters/hwcounters.h build/libhwcounters.a
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $< build/libhwcounters.a

# hwreg: the standalone binary build/hwreg, which reads registers by address.
#   drivers/common/inc/hwref    ada/ad102/dev_fbpa.h and hwproject.h, where the DRAM controllers' registers are
hwreg: build/hwreg

build/hwreg: hwreg/hwreg_standalone.c rm_client/rm_client.h build/rm_client.o build/nvstatus.o
	$(CC) $(CFLAGS) $(LDFLAGS) $(NV_OPEN_GPU_INCLUDES) -I$(NV_LEAKED_SRC)/drivers/common/inc/hwref -Irm_client \
	    -o $@ $< build/rm_client.o build/nvstatus.o

# rmspy: build/librmspy.so, to be loaded in front of a CUDA program with LD_PRELOAD (rmspy/rmspy.h).
#   kernel-open/nvidia-uvm       uvm_ioctl.h, the requests of the driver's UVM part
#   kernel-open/common/inc       the headers uvm_ioctl.h includes
rmspy: build/librmspy.so

build/librmspy.so: rmspy/rmspy_lib.c rmspy/rmspy.h | build
	$(CC) $(CFLAGS) $(NV_OPEN_GPU_INCLUDES) -I$(NV_OPEN_GPU_SRC)/kernel-open/nvidia-uvm \
	    -I$(NV_OPEN_GPU_SRC)/kernel-open/common/inc -shared -fPIC -o $@ $< -ldl -lpthread

clean:
	rm -rf build

.PHONY: all rm_client amap hwcounters hwreg rmspy clean
