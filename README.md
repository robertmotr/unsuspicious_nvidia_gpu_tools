# nv_gpu_tools
- A lot of work has gone into unslopifying the original tools. We have documented a lot of stuff, manually cut down a lot of slop, and overall made it more readable.
- There is still a ton of work left to "unslopify" this. Unfortunately, our time is limited. Right now its in a working state, but in the future it might be best to just learn from this and make it by hand, from scratch.
- Usage of hwcounters requires `NVreg_RestrictProfilingToAdminUsers=0` set as a kernel module parameter
    - This is set to zero on the UTM lab machines
- We've only tested this on the UTM lab machines with 4080s, and some of the code is slightly hardcoded for the 4080 to save time. 

# Clone:
`git clone --recurse-submodules https://www.github.com/robertmotr/unsuspicious_nvidia_gpu_tools.git`
- Please don't omit the `recurse-submodules` part, we have open-gpu-kernel-modules as a submodule. The code uses it.

# Build:
Inside the directory:
- To build:
    - run `make`
- To clean: 
    - run `make clean`
- See Makefile for more details if anything goes wrong.

# Usage:
TODO: update this
- try running the binaries in `build/` if you're curious

this follows the steps of going from getting a physical address to getting hardware counters running the hardware mapping that physical address.

## rm_client:

## rmspy:

## amap:

## hwcounters:

## hwreg (optional):