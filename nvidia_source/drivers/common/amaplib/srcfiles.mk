# This file contains ONLY the source files and header files for the
# amaplib library.  It should NOT contain other values such as the
# compiler, compiler flags, object-file directory, object file names,
# or build rules.
#
# The reason is that the amaplib files are shared with multiple
# projects, all of which have different build environments.  So we
# need a shared file that can be included by all build environments,
# without also including values that are specific to just one build
# environment.

AMAPLIB_SOURCES := amaplib_v1.cpp gmlit4.cpp gplit3.cpp gplit4.cpp  gvlit1.cpp gvlit5.cpp tulit2.cpp galit1.cpp galit2.cpp galit5.cpp adlit5.cpp ghlit1.cpp gblit1.cpp

AMAPLIB_HEADERS := amap_v1.h gmlit4.h gplit3.h gvlit1.h gplit4.h gvlit5.h tulit2.h galit1.h galit2.h galit5.h adlit5.h ghlit1.h gblit1.h common.h amaplib_v1.h
