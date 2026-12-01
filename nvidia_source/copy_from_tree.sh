#!/bin/bash
#
# Copies the parts of the NVIDIA driver source tree that the tools in ../ are built from, or that
# their comments cite, into this folder. Every file keeps its path relative to the tree root, so
# a path quoted in a comment as "nvidia_source/drivers/..." is "<tree>/drivers/..." in the tree.
#
#   ./copy_from_tree.sh /path/to/integdev_gpu_drv/integ/gpu_drv/stage_rel
#
# The tree is the 2022 snapshot (files dated February 2022). It is NVIDIA proprietary source:
# keep this folder local and do not publish it with the tools.

set -euo pipefail

TREE="${1:?usage: $0 <path to .../integ/gpu_drv/stage_rel>}"
HERE="$(cd "$(dirname "$0")" && pwd)"

copy() {   # copy <path relative to the tree root>   (a file or a directory)
    mkdir -p "$HERE/$(dirname "$1")"
    # The tree's files are read-only. Replace an earlier copy, and leave the new one writable
    # by its owner so that the script can be run again.
    if [ -e "$HERE/$1" ]; then
        chmod -R u+w "$HERE/$1"
        rm -rf "$HERE/$1"
    fi
    cp -r "$TREE/$1" "$HERE/$(dirname "$1")/"
    chmod -R u+w "$HERE/$1"
}

# --- Built into bin/amap ---------------------------------------------------------------------
# The address-map library (physical address -> L2 slice and DRAM pad address) and the DRAM
# layer under it (pad address -> bank, row, column). srcfiles.mk is the source list that the
# driver's own build uses.
copy drivers/common/amaplib/include
copy drivers/common/amaplib/src
copy drivers/common/amaplib/srcfiles.mk
copy drivers/common/amaplib/README.md
copy drivers/common/dram_hal/include
copy drivers/common/dram_hal/src
copy drivers/common/dram_hal/srcfiles.mk

# --- Built into bin/hwreg, bin/hwcounters and bin/vbios --------------------------------------
# The register manuals ("hwref") of the two chips: one header per hardware block, giving every
# register's address and bit fields. AD102 is the RTX 4090, AD103 the RTX 4080.
copy drivers/common/inc/hwref/ada/ad102
copy drivers/common/inc/hwref/ada/ad103

# --- Built into bin/vbios --------------------------------------------------------------------
# Structure definitions of the VBIOS tables.
#   fbflcn ("FB falcon") is the firmware that programs the DRAM controller from the VBIOS
#   memory tables, so its header is the authoritative layout of those tables. Its build
#   description (fbfalcon-config.cfg) says which optional parts an Ada build has.
#   gpuarch.h is included by one of the fbflcn headers, and includes nv_arch.h itself.
copy uproc/fbflcn/inc
copy uproc/fbflcn/config/fbfalcon-config.cfg
copy drivers/resman/arch/nvalloc/common/inc/gpuarch.h
copy drivers/common/inc/swref/nv_arch.h
#   The BIT (BIOS Information Table): header, tokens and the pointer blocks behind them.
copy drivers/resman/inc/physical/gpu/vbios/bit.h
copy drivers/resman/inc/physical/gpu/vbios/bios_information_table_header.h
copy drivers/resman/inc/physical/gpu/vbios/biostypes.h

# --- Built into bin/hwcounters ---------------------------------------------------------------
# The "PM programming guide" lists every performance-monitor signal of a chip and how to route
# it to a counter. The full files are about 98 MB each; only the records of the memory system's
# domains (framebuffer partition, DRAM controller, L2 cache slices) are kept, plus the lines
# that describe the perfmons themselves. See hwcounters/signals.h for the format.
for chip in ad102 ad103; do
    mkdir -p "$HERE/tools/pmlsplitter/chips/$chip"
    awk '/^(PERFMON|ROUTER)\(/ { print; next }
         /^SIGNAL\(/ { keep = ($0 ~ /:--\/(fbp0|fbpa0|fbpa0s[01]|ltc[01]s[0-3])\./) }
         keep { print }' \
        "$TREE/tools/pmlsplitter/chips/$chip/pm_programming_guide.txt" \
        > "$HERE/tools/pmlsplitter/chips/$chip/pm_programming_guide.memory_domains.txt"
done

# --- Cited in comments (not compiled): how NVIDIA's own code does what the tools do ----------
# The driver's use of the address-map library, and where the values fbinfo reports come from.
copy drivers/resman/src/physical/gpu/mem_sys/mem_sys.c
copy drivers/resman/src/physical/gpu/mem_sys/arch/pascal/mem_sys_ecc_gp100.c
copy drivers/resman/src/physical/gpu/mem_sys/arch/pascal/mem_sys_ecc_gp102.c
copy drivers/resman/src/physical/gpu/mem_sys/arch/ampere/mem_sys_ga102.c
copy drivers/resman/src/physical/gpu/mem_sys/arch/fermi/mem_sys_partition_gf100.c
copy drivers/resman/src/kernel/gpu/mem_sys/kern_mem_sys_ctrl.c
copy drivers/resman/inc/physical/gpu/mem_sys/mem_sys.h
copy drivers/resman/src/kernel/gpu/subdevice/subdevice_ctrl_gpu_regops.c
copy drivers/resman/src/physical/gpu/hwpm/objhwpm.c
# NVIDIA's hardware diagnostics (MODS): the address decode and the performance-monitor
# experiment that amap and hwcounters follow step by step.
copy diag/mods/gpu/framebuf/amapv1fb.cpp
copy diag/mods/gpu/framebuf/gpufb.cpp
copy diag/mods/gpu/perfmon/gpupm.cpp
copy diag/mods/gpu/perfmon/gm10xpm.cpp
copy diag/mods/gpu/perfmon/tu10xpm.cpp

# Counter streaming (bin/hwcounters): where each step of hwcounters/ was found.
#   The driver's own tests of the streaming path, run against Ampere and Ada boards: buffer
#   allocation, the profiler calls in order, the register programming of a mode E perfmon and
#   of the PMA, and how a test reads the records back.
copy drivers/resman/tests/profilerv2/fixtures/profilerv2testfixture.cpp
copy drivers/resman/tests/profilerv2/fixtures/profilerv2testvectors.cpp
copy drivers/resman/tests/profilerv2/hal/pmhalga100.cpp
copy drivers/resman/tests/profilerv2/hal/pmhalad102.cpp
copy drivers/resman/tests/common/MemoryHelper.cpp
#   The driver (firmware side) checking and setting up a PMA stream.
copy drivers/resman/src/physical/gpu/hwpm/profiler_v2/profiler_v2_ctrl.c
copy drivers/resman/src/physical/gpu/hwpm/profiler_v2/profiler_v2.c
copy drivers/resman/src/physical/gpu/hwpm/hwpm_streamout.c
copy drivers/resman/src/physical/gpu/hwpm/arch/ampere/hwpm_ga100.c
copy drivers/resman/src/physical/gpu/hwpm/pm_reserv_mgr.c
#   The registers a profiler object may access on top of the user register list (the select
#   registers of the perfmons fbpa0s0 and fbpa0s1 are among them).
copy drivers/resman/src/physical/gpu/hwpm/arch/ampere/hwpm_allow_list_ga102.c
copy drivers/resman/inc/physical/gpu/hwpm/arch/ampere/hwpm_allow_lists_ga102.h
#   NVIDIA's generator of performance-monitor programming ("pmlsplitter"): the register writes
#   for a mode E perfmon (GF100ChipManager::SetRegisterWrites, inherited by Ada) and for the
#   PMA's pulse and record stream on Ampere and Ada (GA100ChipManager::SetUpPMAControl).
copy tools/pmlsplitter/src/gf100/gf100ChipManager.cpp
copy tools/pmlsplitter/src/ga100/ga100ChipManager.cpp
copy tools/pmlsplitter/src/pmlsplitter.cpp
#   MODS diagnostics for Jetson Orin (T234), same performance-monitor generation: a complete
#   streaming setup, and the record layouts, copied there from NVIDIA's profiler library.
copy diag/mods/tegra/dev/sochwpm/t234hwpmctrl.cpp
copy diag/mods/tegra/dev/sochwpm/hwpmrecordformat.h
copy diag/mods/tegra/dev/sochwpm/socmodebuffer.cpp

echo "copied into $HERE"
