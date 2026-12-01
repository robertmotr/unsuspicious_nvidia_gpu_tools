# This file contains ONLY the source files and header files for the
# dram_hal library.  It should NOT contain other values such as the
# compiler, compiler flags, object-file directory, object file names,
# or build rules.
#
# The reason is that the dram_hal files are shared with multiple
# projects, all of which have different build environments.  So we
# need a shared file that can be included by all build environments,
# without also including values that are specific to just one build
# environment.

DRAM_HAL_SOURCES := hal_v1.cpp hbm2.cpp gddr5x.cpp hbm3.cpp

DRAM_HAL_HEADERS := hal_v1.h halconf_v1.h hbm2.h gddr5x.h hbm3.h
