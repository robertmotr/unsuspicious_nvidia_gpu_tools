// Paths in comments are relative to open-gpu-kernel-modules/
// kernel side receiver: RmIoctl() in src/nvidia/arch/nvalloc/unix/src/escape.c
#include "rm_client.h"
#include "nvstatuscodes.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>

#include <nvos.h>                           /* NVOS*_PARAMETERS, request structures */
#include <nv-ioctl-numbers.h>               /* NV_IOCTL_MAGIC */
#include <nv_escape.h>                      /* NV_ESC_RM_*, one number per kind of request */
#include <nv-unix-nvos-params-wrappers.h>   /* nv_ioctl_nvos33_parameters_with_fd */
#include <nvUnixVersion.h>                  /* NV_VERSION_STRING */
#include <class/cl0000.h>                   /* NV01_NULL_OBJECT */
#include <class/cl0080.h>                   /* NV01_DEVICE_0, NV0080_ALLOC_PARAMETERS */
#include <class/cl2080.h>                   /* NV20_SUBDEVICE_0, NV2080_ALLOC_PARAMETERS */

#define CONTROL_NODE        "/dev/nvidiactl"
#define DRIVER_VERSION_FILE "/proc/driver/nvidia/version"

static int open_device_node(const char *path)
{
    int fd = open(path, O_RDWR | O_CLOEXEC);

    if (fd < 0) {
        fprintf(stderr, "rm_client: cannot open %s: %s\n", path, strerror(errno));
    }
    return fd;
}

static NV_STATUS rm_ioctl(const rm_client_t *client, unsigned int escape_number,
                          void *request, size_t request_size, const NvU32 *request_status)
{
    unsigned long ioctl_number = _IOC(_IOC_READ | _IOC_WRITE, NV_IOCTL_MAGIC, escape_number,
                                      request_size);

    if (ioctl(client->control_fd, ioctl_number, request) < 0) {
        fprintf(stderr, "rm_client: ioctl 0x%x failed: %s\n", escape_number, strerror(errno));
        return NV_ERR_OPERATING_SYSTEM;
    }
    return *request_status;
}

/*
 * With hObjectNew 0 the driver generates a handle and returns it in the same field
 * (clientAssignResourceHandle_IMPL, src/nvidia/src/libraries/resserv/src/rs_client.c).
 */
NV_STATUS rm_alloc(const rm_client_t *client, NvHandle hParent, NvHandle *hObject,
                   NvU32 hClass, void *params, NvU32 paramsSize)
{
    NVOS21_PARAMETERS request = {
        .hRoot         = client->hClient,
        .hObjectParent = hParent,
        .hObjectNew    = *hObject,
        .hClass        = hClass,
        .pAllocParms   = NV_PTR_TO_NvP64(params),
        .paramsSize    = paramsSize,
    };

    NV_STATUS status = rm_ioctl(client, NV_ESC_RM_ALLOC, &request, sizeof(request),
                                &request.status);
    if (status == NV_OK) {
        *hObject = request.hObjectNew;
    }
    return status;
}

NV_STATUS rm_control(const rm_client_t *client, NvHandle hObject, NvU32 cmd,
                     void *params, NvU32 paramsSize)
{
    NVOS54_PARAMETERS request = {
        .hClient    = client->hClient,
        .hObject    = hObject,
        .cmd        = cmd,
        .params     = NV_PTR_TO_NvP64(params),
        .paramsSize = paramsSize,
    };

    return rm_ioctl(client, NV_ESC_RM_CONTROL, &request, sizeof(request), &request.status);
}

NV_STATUS rm_free(const rm_client_t *client, NvHandle hParent, NvHandle hObject)
{
    NVOS00_PARAMETERS request = {
        .hRoot         = client->hClient,
        .hObjectParent = hParent,
        .hObjectOld    = hObject,
    };

    return rm_ioctl(client, NV_ESC_RM_FREE, &request, sizeof(request), &request.status);
}

static NV_STATUS create_client_device_subdevice(rm_client_t *client, unsigned int gpu_index)
{
    NV_STATUS status;

    status = rm_alloc(client, NV01_NULL_OBJECT, &client->hClient, NV01_ROOT_CLIENT, NULL, 0);
    if (status != NV_OK) {
        return status;
    }

    NV0080_ALLOC_PARAMETERS device_params = {
        .deviceId     = gpu_index,
        .hClientShare = client->hClient,   /* give the device its own address space */
    };
    status = rm_alloc(client, client->hClient, &client->hDevice, NV01_DEVICE_0,
                      &device_params, sizeof(device_params));
    if (status != NV_OK) {
        return status;
    }

    NV2080_ALLOC_PARAMETERS subdevice_params = {
        .subDeviceId = 0,                  /* the only GPU of this device */
    };
    return rm_alloc(client, client->hDevice, &client->hSubdevice, NV20_SUBDEVICE_0,
                    &subdevice_params, sizeof(subdevice_params));
}

NV_STATUS rm_client_open(rm_client_t *client, unsigned int gpu_index)
{
    char gpu_node[32];

    memset(client, 0, sizeof(*client));
    snprintf(gpu_node, sizeof(gpu_node), "/dev/nvidia%u", gpu_index);

    client->control_fd = open_device_node(CONTROL_NODE);

    /*
     * Opening the GPU's own node makes the kernel module bring the GPU up if nothing else is
     * using it, and keeps it up while the file stays open (nvidia_open,
     * kernel-open/nvidia/nv.c). Without it, creating the device object can fail on an idle
     * machine.
     */
    client->gpu_fd = open_device_node(gpu_node);

    if (client->control_fd < 0 || client->gpu_fd < 0) {
        rm_client_close(client);
        return NV_ERR_OPERATING_SYSTEM;
    }

    NV_STATUS status = create_client_device_subdevice(client, gpu_index);
    if (status != NV_OK) {
        fprintf(stderr, "rm_client: cannot set up GPU %u: %s\n", gpu_index,
                nvstatusToString(status));
        rm_client_close(client);
    }
    return status;
}

void rm_client_close(rm_client_t *client)
{
    if (client->hClient != 0) {
        /* Freeing the client frees every object under it. */
        rm_free(client, client->hClient, client->hClient);
        client->hClient = 0;
    }
    if (client->gpu_fd >= 0) {
        close(client->gpu_fd);
        client->gpu_fd = -1;
    }
    if (client->control_fd >= 0) {
        close(client->control_fd);
        client->control_fd = -1;
    }
}

void rm_warn_if_driver_differs(void)
{
    char  running_driver[256];
    FILE *file = fopen(DRIVER_VERSION_FILE, "r");

    if (file == NULL) {
        return;
    }
    if (fgets(running_driver, sizeof(running_driver), file) != NULL &&
        strstr(running_driver, NV_VERSION_STRING) == NULL) {
        fprintf(stderr,
                "note: built with the headers of driver %s; the running driver is\n"
                "      %s"
                "      (structures can differ between releases; calls then fail)\n",
                NV_VERSION_STRING, running_driver);
    }
    fclose(file);
}

NV_STATUS rm_map_memory(const rm_client_t *client, NvHandle hMemory, NvU64 length, bool writable,
                        rm_mapping_t *mapping)
{
    NvU32 access_flags    = DRF_DEF(OS33, _FLAGS, _ACCESS, _READ_WRITE);
    int   mmap_protection = PROT_READ | PROT_WRITE;

    if (!writable) {
        access_flags    = DRF_DEF(OS33, _FLAGS, _ACCESS, _READ_ONLY);
        mmap_protection = PROT_READ;
    }
    memset(mapping, 0, sizeof(*mapping));

    int mapping_fd = open_device_node(CONTROL_NODE);
    if (mapping_fd < 0) {
        return NV_ERR_OPERATING_SYSTEM;
    }

    nv_ioctl_nvos33_parameters_with_fd request = {
        .params = {
            .hClient = client->hClient,
            .hDevice = client->hDevice,
            .hMemory = hMemory,
            .length  = length,
            .flags   = access_flags,
        },
        .fd = mapping_fd,
    };

    NV_STATUS status = rm_ioctl(client, NV_ESC_RM_MAP_MEMORY, &request, sizeof(request),
                                &request.params.status);
    if (status != NV_OK) {
        close(mapping_fd);
        return status;
    }
    mapping->length         = length;
    mapping->hMemory        = hMemory;
    mapping->pLinearAddress = request.params.pLinearAddress;

    void *address = mmap(NULL, length, mmap_protection, MAP_SHARED, mapping_fd, 0);
    /* The mapping keeps its own reference to the file. */
    close(mapping_fd);

    if (address == MAP_FAILED) {
        fprintf(stderr, "rm_client: mmap failed: %s\n", strerror(errno));
        rm_unmap_memory(client, mapping);   /* withdraws the prepared mapping from the driver */
        return NV_ERR_OPERATING_SYSTEM;
    }
    mapping->address = address;
    return NV_OK;
}

NV_STATUS rm_unmap_memory(const rm_client_t *client, rm_mapping_t *mapping)
{
    NVOS34_PARAMETERS request = {
        .hClient        = client->hClient,
        .hDevice        = client->hDevice,
        .hMemory        = mapping->hMemory,
        .pLinearAddress = mapping->pLinearAddress,
    };

    if (mapping->address != NULL) {
        munmap(mapping->address, mapping->length);
    }
    memset(mapping, 0, sizeof(*mapping));

    return rm_ioctl(client, NV_ESC_RM_UNMAP_MEMORY, &request, sizeof(request), &request.status);
}

NV_STATUS rm_exec_reg_ops(const rm_client_t *client, NV2080_CTRL_GPU_REG_OP *regOps,
                          NvU32 regOpCount)
{
    // without bNonTransactional, one refused register makes the whole call fail with NV_ERR_INVALID_ARGUMENT and nothing is carried out.
    // With it the call succeeds, the allowed operations are carried out, and each operation has its own regStatus
    // src/nvidia/src/kernel/gpu/subdevice/subdevice_ctrl_gpu_regops.c
    NV2080_CTRL_GPU_EXEC_REG_OPS_PARAMS params = {
        .bNonTransactional = NV_TRUE,
        .regOpCount        = regOpCount,
        .regOps            = NV_PTR_TO_NvP64(regOps),
    };

    return rm_control(client, client->hSubdevice, NV2080_CTRL_CMD_GPU_EXEC_REG_OPS,
                      &params, sizeof(params));
}

static NV_STATUS exec_one_reg_op(const rm_client_t *client, NV2080_CTRL_GPU_REG_OP *regOp)
{
    NV_STATUS status = rm_exec_reg_ops(client, regOp, 1);

    if (status != NV_OK)
        return status;

    if (regOp->regStatus != NV2080_CTRL_GPU_REG_OP_STATUS_SUCCESS)
        return NV_ERR_GENERIC;

    return NV_OK;
}

NV_STATUS rm_read_register(const rm_client_t *client, NvU32 offset, NvU32 *value)
{
    NV2080_CTRL_GPU_REG_OP regOp = {
        .regOp     = NV2080_CTRL_GPU_REG_OP_READ_32,
        .regType   = NV2080_CTRL_GPU_REG_OP_TYPE_GLOBAL,
        .regOffset = offset,
    };

    NV_STATUS status = exec_one_reg_op(client, &regOp);
    if (status == NV_OK) {
        *value = regOp.regValueLo;
    }
    return status;
}

//a mask of all ones replaces the whole register
NV_STATUS rm_write_register(const rm_client_t *client, NvU32 offset, NvU32 value)
{
    NV2080_CTRL_GPU_REG_OP regOp = {
        .regOp         = NV2080_CTRL_GPU_REG_OP_WRITE_32,
        .regType       = NV2080_CTRL_GPU_REG_OP_TYPE_GLOBAL,
        .regOffset     = offset,
        .regValueLo    = value,
        .regAndNMaskLo = NV_U32_MAX,
    };

    return exec_one_reg_op(client, &regOp);
}
