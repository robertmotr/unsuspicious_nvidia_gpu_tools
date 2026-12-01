/*
 * rm_client.h - a small client for the NVIDIA kernel driver's Resource Manager ("RM").
 *
 *     rm_client_t client;
 *     NvU32       value;
 *
 *     if (rm_client_open(&client, 0) != NV_OK) {          // GPU 0
 *         return 1;
 *     }
 *     if (rm_read_register(&client, 0x00000000, &value) == NV_OK) {
 *         printf("0x%08x\n", value);
 *     }
 *     rm_client_close(&client);
 *
 * RM is the part of the driver that owns the GPU. A program talks to it with ioctls on
 * /dev/nvidiactl, and every request is one of three kinds:
 *
 *   alloc     create an object under a parent object (a client, a device, a memory block, ...)
 *   control   send a numbered command with a parameter structure to an object
 *   free      destroy an object and everything under it
 *
 * Objects are named by handles and form a tree. rm_client_open() creates the three objects
 * everything else sits under:
 *
 *   client             the root of the tree; one per program
 *    └─ device         one GPU
 *        └─ subdevice  the object most hardware queries are sent to
 *
 * The structures, classes and command numbers are the driver's own, from
 * open-gpu-kernel-modules/. Those headers ARE the driver's ioctl interface, so they have to
 * come from the same release as the driver that is running; see rm_warn_if_driver_differs().
 *
 * Functions return NV_OK on success. nvstatusToString() (nvstatus.h) gives the text of any
 * other status.
 */
#ifndef RM_CLIENT_H
#define RM_CLIENT_H

#include <stdbool.h>

#include <nvtypes.h>
#include <nvstatus.h>
#include <ctrl/ctrl2080/ctrl2080gpu.h>   /* NV2080_CTRL_GPU_REG_OP */

typedef struct {
    int      control_fd;   /* /dev/nvidiactl: every request goes through this one */
    int      gpu_fd;       /* /dev/nvidia<gpu_index>: held open so the driver keeps the GPU up */
    NvHandle hClient;
    NvHandle hDevice;
    NvHandle hSubdevice;
} rm_client_t;

/* Opens the driver and creates the client, device and subdevice for one GPU. */
NV_STATUS rm_client_open(rm_client_t *client, unsigned int gpu_index);
void      rm_client_close(rm_client_t *client);

/* Prints a note when the running driver is not the release these headers belong to. */
void rm_warn_if_driver_differs(void);

/*
 * The three requests.
 *
 * rm_alloc: *hObject is the handle for the new object. Set it to 0 and the driver picks a
 * free handle and writes it back, which is the easy way.
 */
NV_STATUS rm_alloc(const rm_client_t *client, NvHandle hParent, NvHandle *hObject,
                   NvU32 hClass, void *params, NvU32 paramsSize);
NV_STATUS rm_control(const rm_client_t *client, NvHandle hObject, NvU32 cmd,
                     void *params, NvU32 paramsSize);
NV_STATUS rm_free(const rm_client_t *client, NvHandle hParent, NvHandle hObject);

/*
 * CPU access to a system memory object the client allocated under its device (class
 * NV01_MEMORY_SYSTEM). `writable` must be false for memory that was allocated with
 * NVOS32_ATTR2_PROTECTION_USER_READ_ONLY: the driver refuses to map that for writing.
 */
typedef struct {
    void    *address;          /* where this process sees the memory; NULL when not mapped */
    NvU64    length;
    NvHandle hMemory;
    NvP64    pLinearAddress;   /* the driver's name for the mapping; it wants it back to unmap */
} rm_mapping_t;

NV_STATUS rm_map_memory(const rm_client_t *client, NvHandle hMemory, NvU64 length, bool writable,
                        rm_mapping_t *mapping);
NV_STATUS rm_unmap_memory(const rm_client_t *client, rm_mapping_t *mapping);

/*
 * GPU registers, read and written by the driver on the caller's behalf
 * (NV2080_CTRL_CMD_GPU_EXEC_REG_OPS). The driver checks every register offset first
 * (gpuValidateRegOffset_IMPL, open-gpu-kernel-modules/src/nvidia/src/kernel/gpu/gpu_access.c):
 *
 *   - root may use any offset inside the register space;
 *   - anyone else may use only the offsets on the driver's "user register access map", a
 *     bitmap with one bit per register.
 *
 * rm_read_register() and rm_write_register() handle one 32-bit register and return
 *
 *   NV_OK                              the driver did it
 *   NV_ERR_GENERIC                     the driver refused this register
 *   any other status                   the control call itself failed
 *
 * rm_exec_reg_ops() sends any number of operations in one call. Its return value is only the
 * status of the call; whether each operation was carried out is in that operation's regStatus
 * (NV2080_CTRL_GPU_REG_OP_STATUS_*). ctrl2080gpu.h documents the fields of an operation.
 *
 * Caution: a successful write only means the driver passed the write on to the GPU. A
 * register behind a hardware privilege mask that excludes the caller silently keeps its old
 * value (seen on an RTX 4090, driver 580.95.05). Read the register back to know.
 */
NV_STATUS rm_read_register(const rm_client_t *client, NvU32 offset, NvU32 *value);
NV_STATUS rm_write_register(const rm_client_t *client, NvU32 offset, NvU32 value);
NV_STATUS rm_exec_reg_ops(const rm_client_t *client, NV2080_CTRL_GPU_REG_OP *regOps,
                          NvU32 regOpCount);

#endif /* RM_CLIENT_H */
