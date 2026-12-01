# Introduction

## Build  

AMAP Library can be built as either a standlone library or is part of the fmodel/perfsim codebases.

This library is also shared with RM/MODS in order to allow the driver team access to the GPU address mapping

### Standalone

AMAPCL used to test this library in standalone mode

#### Building amapcl

> cd \hw\class\turing\perfsim\code\standalone\FBSim\AddressMappingUtil\
> make amapcl


#### Running amapcl

Here is an example command to run amapcl

```
amapcl --cfg-file config/tulit2.cfg --dram-extbank 0 --dram-subpartitions 2 -n 24 --aperture vidmem --swizzle blocklinear --pte-size 64K --dram-banks 16 --dram-page-size 2048 --chip-name galit1 --num-slice 4 --l2sets 64 --dram-ecc-on 0 --1KB-slice 0 --num-pseudo-channels 0 --2Partitions-per-FB 1 --dram-rows-part 0x9999999999999999 --enable-amap-lib 1 --use-shared-sysmem 0 -X 0x812e9000
```