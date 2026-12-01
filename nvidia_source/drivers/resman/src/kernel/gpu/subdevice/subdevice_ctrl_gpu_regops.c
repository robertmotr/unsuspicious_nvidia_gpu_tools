/* _NVRM_COPYRIGHT_BEGIN_
 *
 * Copyright 2004-2022 by NVIDIA Corporation.  All rights reserved.  All
 * information contained herein is proprietary and confidential to NVIDIA
 * Corporation.  Any use, reproduction, or disclosure without the written
 * permission of NVIDIA Corporation is prohibited.
 *
 * _NVRM_COPYRIGHT_END_
 */


#include "core/core.h"
#include "core/locks.h"
#include "gpu/subdevice/subdevice.h"
#if RMCFG_MODULE_ENABLED(NVLINK)
#include "physical/gpu/nvlink/phys_nvlink.h"
#endif // RMCFG_MODULE_ENABLED(NVLINK)
#include "virtualization/hypervisor/hypervisor.h"
#include "vgpu/rpc.h"
#include "vgpu/vgpu_events.h"
#if RMCFG_MODULE_ENABLED(GR)
#include "physical/gpu/gr/graphics.h"
#endif // RMCFG_MODULE_ENABLED(GR)
#include "kernel/gpu/mig_mgr/kernel_mig_manager.h"
#include "kernel/gpu/gr/kernel_graphics.h"
#include "kernel/gpu/fifo/kernel_channel_group_api.h"
#include "kernel/gpu/fifo/kernel_channel_group.h"
#include "kernel/gpu/fifo/kernel_channel.h"
#include "kernel/gpu/fifo/kernel_fifo.h"

#if RMCFG_MODULE_ENABLED(GRMGR)
#include "physical/gpu/gr/graphics_manager.h"
#endif // RMCFG_MODULE_ENABLED(GRMGR)
#if RMCFG_CLASS_ENABLED(PHYSICAL_CHANNEL_GPFIFO)
#include "physical/gpu/fifo/channel.h"
#endif // RMCFG_CLASS_ENABLED(PHYSICAL_CHANNEL_GPFIFO)
#if RMCFG_MODULE_ENABLED(LPWR)
#include "gpu/lpwr/lpwr.h"
#endif // RMCFG_MODULE_ENABLED(LPWR)

//
// Because the field regStatus is set and checked in multiple places in the
// call chain, it must be initialized early on in an entry point function (few
// of them). (Security Bug: 3401950)
// Note: The api doesn't mandate the caller clear the field before calling
//
static void
initRegStatus(NV2080_CTRL_GPU_REG_OP *pRegOps, NvU32 regOpCount)
{
    NvU32 i;

    for (i=0; i < regOpCount; i++)
    {
        pRegOps[i].regStatus = NV2080_CTRL_GPU_REG_OP_STATUS_SUCCESS;
    }
}

//
// Validate the specified register operation.
//
// Note: this is second level of validation, first level happens in
//       gpuValidateRegOps which will set the regStatus for error. Because
//       of that, this function should not clear or set regStatus to SUCCESS
//       unconditionally (bug: 3401950)
//
static NV_STATUS
gpuValidateRegOp
(
    OBJGPU *pGpu,
    NV2080_CTRL_GPU_REG_OP *pRegOp
)
{
    NV_STATUS status = NV_OK;

    // validate operation
    switch (pRegOp->regOp)
    {
        case NV2080_CTRL_GPU_REG_OP_READ_08:
        case NV2080_CTRL_GPU_REG_OP_READ_32:
        case NV2080_CTRL_GPU_REG_OP_READ_64:
        case NV2080_CTRL_GPU_REG_OP_WRITE_08:
        case NV2080_CTRL_GPU_REG_OP_WRITE_32:
        case NV2080_CTRL_GPU_REG_OP_WRITE_64:
        {
            break;
        }
        default:
        {
            NV_PRINTF(LEVEL_ERROR, "bad op: 0x%x\n", pRegOp->regOp);
            pRegOp->regStatus |= NV2080_CTRL_GPU_REG_OP_STATUS_INVALID_OP;
            status = NV_ERR_INVALID_ARGUMENT;
            break;
        }
    }

    // validate type
    switch (pRegOp->regType)
    {
        case NV2080_CTRL_GPU_REG_OP_TYPE_GLOBAL:
        case NV2080_CTRL_GPU_REG_OP_TYPE_GR_CTX:
            break;
        case NV2080_CTRL_GPU_REG_OP_TYPE_GR_CTX_TPC:
        case NV2080_CTRL_GPU_REG_OP_TYPE_GR_CTX_SM:
        case NV2080_CTRL_GPU_REG_OP_TYPE_GR_CTX_CROP:
        case NV2080_CTRL_GPU_REG_OP_TYPE_GR_CTX_ZROP:
        case NV2080_CTRL_GPU_REG_OP_TYPE_FB:
        {
            NV_PRINTF(LEVEL_ERROR,
                      "type: 0x%x not supported on non-Tesla chips\n",
                      pRegOp->regType);

            pRegOp->regStatus |= NV2080_CTRL_GPU_REG_OP_STATUS_INVALID_TYPE;
            status = NV_ERR_INVALID_ARGUMENT;
            break;
        }
        case NV2080_CTRL_GPU_REG_OP_TYPE_GR_CTX_QUAD:
        {
            NV_PRINTF(LEVEL_ERROR,
                      "type: 0x%x no longer supported\n",
                      pRegOp->regType);

            pRegOp->regStatus |= NV2080_CTRL_GPU_REG_OP_STATUS_INVALID_TYPE;
            status = NV_ERR_INVALID_ARGUMENT;
            break;
        }
        case NV2080_CTRL_GPU_REG_OP_TYPE_DEVICE:
        {
            // Not supported sinced T124
            pRegOp->regStatus |= NV2080_CTRL_GPU_REG_OP_STATUS_INVALID_TYPE;
            status = NV_ERR_INVALID_ARGUMENT;
            break;
        }
        default:
        {
            NV_PRINTF(LEVEL_ERROR, "bad type: 0x%x\n", pRegOp->regType);

            pRegOp->regStatus |= NV2080_CTRL_GPU_REG_OP_STATUS_INVALID_TYPE;
            status = NV_ERR_INVALID_ARGUMENT;
            break;
        }

    }

    //check register type for 8 bit ops
    if (pRegOp->regType != NV2080_CTRL_GPU_REG_OP_TYPE_GLOBAL)
    {
        if ((pRegOp->regOp == NV2080_CTRL_GPU_REG_OP_READ_08) ||
            (pRegOp->regOp == NV2080_CTRL_GPU_REG_OP_WRITE_08))
        {
            NV_PRINTF(LEVEL_ERROR,
                      "type: 0x%x not valid for 8 bit operations\n",
                      pRegOp->regType);

            pRegOp->regStatus |= NV2080_CTRL_GPU_REG_OP_STATUS_INVALID_TYPE;
            status = NV_ERR_INVALID_ARGUMENT;
        }
    }

    // make sure offset is properly aligned
    if ((pRegOp->regOp != NV2080_CTRL_GPU_REG_OP_READ_08) &&
        (pRegOp->regOp != NV2080_CTRL_GPU_REG_OP_WRITE_08) &&
        ((pRegOp->regOffset & 0x3) != 0))
    {
        NV_PRINTF(LEVEL_ERROR, "misaligned offset: 0x%x\n", pRegOp->regOffset);

        pRegOp->regStatus = NV2080_CTRL_GPU_REG_OP_STATUS_INVALID_OFFSET;
        status = NV_ERR_INVALID_ARGUMENT;
    }

    return status;
}

static NV_STATUS
gpuExecGlobalRegops
(
    OBJGPU *pGpu,
    Graphics *pGr,
    MIG_INSTANCE_REF *pRef,
    NV2080_CTRL_GPU_REG_OP *pRegOps,
    NvU32 regOpCount,
    NvBool bDoFutureOverride,
    NvU32 *pRegOpsExecuted
)
{
#if RMCFG_MODULE_ENABLED(GR)
    NvU32            regOffset;
    NvU32            i;
    NvU32            data32;
    NvU32            data32Hi;
    NvBool           bPgraphAccess;
    NvU64            bar0MapOffset = 0;
    NvU32            bar0MapSize = 0;
    GR_IO_APERTURE  *pGrAperture = NULL;
    GraphicsManager *pGrMgr = GPU_GET_GRMGR(pGpu);
    MIGManager      *pMIGManager = GPU_GET_MIG_MANAGER(pGpu);

    if (pGr != NULL)
    {
        NV_ASSERT_OK_OR_RETURN(
            grmgrGetGrBar0MapInfo_HAL(pGpu, pGrMgr, &bar0MapOffset, &bar0MapSize));
        pGrAperture = &pGr->ioApertureNonZeroBased;
    }

    *pRegOpsExecuted = 0;

    for (i = 0; i < regOpCount; i++)
    {
        if (REGOP_TYPE_IS_GR_CTX(pRegOps[i].regType))
            continue;

        // only perform register operation if it has passed validation.
        if (pRegOps[i].regStatus != NV2080_CTRL_GPU_REG_OP_STATUS_SUCCESS)
            continue;

        regOffset = pRegOps[i].regOffset;
        bPgraphAccess = (pGr != NULL) &&
            REG_VALID(&pGr->ioAperture.aperture, regOffset - (NvU32) bar0MapOffset);

        if (pMIGManager != NULL)
        {
            migmgrAdjustRegOffsetToMIGInstance(pGpu, pMIGManager, pRef, &regOffset);
        }

        if (regOffset != pRegOps[i].regOffset)
        {
            NV_PRINTF(LEVEL_INFO, "gpuExecGlobalRegops regOffset Mapped from MIG Instance Logical Engine's register (0x%x) to Global Engine's register( 0x%x). \n",
                      pRegOps[i].regOffset, regOffset);
        }

        // perform in-order global regops
        switch (pRegOps[i].regOp)
        {
            case NV2080_CTRL_GPU_REG_OP_READ_08:
            {
                if (bPgraphAccess)
                {
                    pRegOps[i].regValueLo = REG_RD08(&pGrAperture->aperture, regOffset);
                }
                else
                {
                    pRegOps[i].regValueLo = GPU_REG_RD08(pGpu, regOffset);
                }

                pRegOps[i].regValueHi = 0;
                ++*pRegOpsExecuted;

                NV_PRINTF(LEVEL_INFO,
                          "reg_op_read: offset 0x%x value 0x%x:0x%x\n",
                          regOffset, pRegOps[i].regValueLo,
                          pRegOps[i].regValueHi);

                break;
            }
            case NV2080_CTRL_GPU_REG_OP_READ_32:
            case NV2080_CTRL_GPU_REG_OP_READ_64:
            {
                if (bPgraphAccess)
                {
                    pRegOps[i].regValueLo = REG_RD32(&pGrAperture->aperture, regOffset);
                }
                else
                {
                    pRegOps[i].regValueLo = GPU_REG_RD32(pGpu, regOffset);
                }
                if (pRegOps[i].regOp == NV2080_CTRL_GPU_REG_OP_READ_64)
                {
                    if (bPgraphAccess)
                    {
                        pRegOps[i].regValueHi = REG_RD32(&pGrAperture->aperture, regOffset + 4);
                    }
                    else
                    {
                        pRegOps[i].regValueHi = GPU_REG_RD32(pGpu, regOffset + 4);
                    }
                }
                else
                {
                    pRegOps[i].regValueHi = 0;
                }
                ++*pRegOpsExecuted;

                NV_PRINTF(LEVEL_INFO,
                          "reg_op_read: offset 0x%x value 0x%x:0x%x\n",
                          regOffset, pRegOps[i].regValueLo,
                          pRegOps[i].regValueHi);
                break;
            }
            case NV2080_CTRL_GPU_REG_OP_WRITE_08:
            {
                pRegOps[i].regAndNMaskLo &= 0xFF;

                if (pRegOps[i].regAndNMaskLo == 0xFF)
                {
                    data32 = pRegOps[i].regValueLo;
                }
                else
                {
                    if (bPgraphAccess)
                    {
                        data32 =  (NvU32) REG_RD08(&pGrAperture->aperture, regOffset);
                    }
                    else
                    {
                        data32 =  (NvU32) GPU_REG_RD08(pGpu, regOffset);
                    }
                    data32 &= ~pRegOps[i].regAndNMaskLo;
                    data32 |= pRegOps[i].regValueLo;
                }

                if (bPgraphAccess)
                {
                    REG_WR08(&pGrAperture->aperture, regOffset, (NvV8) data32);
                }
                else
                {
                    GPU_REG_WR08(pGpu, regOffset, (NvV8) data32);
                }
                ++*pRegOpsExecuted;

                NV_PRINTF(LEVEL_INFO,
                          "reg_op_write: offset 0x%x value 0x%x\n", regOffset,
                          data32);

                break;
            }
            case NV2080_CTRL_GPU_REG_OP_WRITE_32:
            case NV2080_CTRL_GPU_REG_OP_WRITE_64:
            {
#if RMCFG_MODULE_ENABLED(NVLINK)
                Nvlink *pNvlink = GPU_GET_NVLINK(pGpu);
#endif // RMCFG_MODULE_ENABLED(NVLINK)

                if (pRegOps[i].regAndNMaskLo == 0xFFFFFFFF)
                {
                    data32 = pRegOps[i].regValueLo;
                }
                else
                {
                    if (bPgraphAccess)
                    {
                        data32 = REG_RD32(&pGrAperture->aperture, regOffset);
                    }
                    else
                    {
                        data32 = GPU_REG_RD32(pGpu, regOffset);
                    }
                    data32 &= ~pRegOps[i].regAndNMaskLo;
                    data32 |= pRegOps[i].regValueLo;
                }

#if RMCFG_MODULE_ENABLED(NVLINK)
                //
                // Avoid data to be written to include configuration
                // on shared NVLink throughput registers for reserved counters
                //
                if (pNvlink != NULL)
                {
                    nvlinkFilterReservedTpCounterConfig_HAL(pGpu, pNvlink,
                                                            regOffset, &data32);
                }
#endif // RMCFG_MODULE_ENABLED(NVLINK)

                if (bPgraphAccess)
                {
                    REG_WR32(&pGrAperture->aperture, regOffset, data32);
                }
                else
                {
                    GPU_REG_WR32(pGpu, regOffset, data32);
                }
                if (bDoFutureOverride)
                {
                    gpuAddOverride(pGpu, &pGpu->initOverrideTable,
                                   pRegOps[i].regOffset,
                                   pRegOps[i].regAndNMaskLo,
                                   pRegOps[i].regValueLo);
                }

                data32Hi = 0;
                if (pRegOps[i].regOp == NV2080_CTRL_GPU_REG_OP_WRITE_64)
                {
                    if (pRegOps[i].regAndNMaskHi == 0xFFFFFFFF)
                    {
                        data32Hi = pRegOps[i].regValueHi;
                    }
                    else
                    {
                        if (bPgraphAccess)
                        {
                            data32Hi = REG_RD32(&pGrAperture->aperture, regOffset + 4);
                        }
                        else
                        {
                            data32Hi = GPU_REG_RD32(pGpu, regOffset + 4);
                        }
                        data32Hi &= ~pRegOps[i].regAndNMaskHi;
                        data32Hi |= pRegOps[i].regValueHi;
                    }

                    if (bPgraphAccess)
                    {
                        REG_WR32(&pGrAperture->aperture, regOffset + 4, data32Hi);
                    }
                    else
                    {
                        GPU_REG_WR32(pGpu, regOffset + 4, data32Hi);
                    }
                    if (bDoFutureOverride)
                    {
                        gpuAddOverride(pGpu, &pGpu->initOverrideTable,
                                       pRegOps[i].regOffset + 4,
                                       pRegOps[i].regAndNMaskHi,
                                       pRegOps[i].regValueHi);
                    }
                }
                ++*pRegOpsExecuted;

                NV_PRINTF(LEVEL_INFO,
                          "reg_op_write: offset 0x%x value 0x%x:0x%x\n",
                          regOffset, data32, data32Hi);
                break;
            }
            default:
            {
                // shouldn't happen; we've already screened the regOp
                NV_ASSERT(0);
                break;
            }
        }
    }

    return NV_OK;
#else
    return NV_ERR_NOT_SUPPORTED;
#endif // RMCFG_MODULE_ENABLED(GR)
}

static NV_STATUS
gpuAddGrCtxOverrides
(
    OBJGPU *pGpu,
    Graphics *pGr,
    NV2080_CTRL_GPU_REG_OP *pRegOps,
    NvU32 regOpsCount
)
{
#if RMCFG_MODULE_ENABLED(GR)
    NvU32 i;
    NV2080_CTRL_GPU_REG_OP *pRegOp;

    NV_ASSERT_OR_RETURN(NULL != pGr, NV_ERR_INVALID_STATE);

    for (i = 0; i < regOpsCount; i++)
    {
        // skip non-gr ctx overrides
        if (!REGOP_TYPE_IS_GR_CTX(pRegOps[i].regType))
        {
            continue;
        }

        pRegOp = &pRegOps[i];

        switch (pRegOp->regOp)
        {
            case NV2080_CTRL_GPU_REG_OP_WRITE_32:
            {
                grAddContextOverride(pGpu, pGr, GRCTXOVERRIDE(pRegOp->regOffset),
                    pRegOp->regAndNMaskLo, pRegOp->regValueLo);
                break;
            }
            case NV2080_CTRL_GPU_REG_OP_WRITE_64:
            {
                grAddContextOverride(pGpu, pGr, GRCTXOVERRIDE(pRegOp->regOffset),
                    pRegOp->regAndNMaskLo, pRegOp->regValueLo);
                grAddContextOverride(pGpu, pGr, GRCTXOVERRIDE(pRegOp->regOffset + 4),
                    pRegOp->regAndNMaskHi, pRegOp->regValueHi);
                break;
            }
            default:
            {
                // skip
                break;
            }
        }
    }

    return NV_OK;
#else
    return NV_ERR_NOT_SUPPORTED;
#endif // RMCFG_MODULE_ENABLED(GR)
}

/*
 *  Validate GR ctx buffer regOffset
 */
static NV_STATUS
gpuValidateGrCtxBufferOffset
(
    OBJGPU *pGpu,
    Graphics *pGr,
    NV2080_CTRL_GPU_REG_OP *pRegOp
)
{
#if RMCFG_MODULE_ENABLED(GR)
    NV_STATUS status = NV_OK;
    NvU32     bufOffsetLo, bufOffsetHi;
    NvU32     numOffsets;
    NvU32     offsetAddr;
    NvBool    bIsHwpm = NV_FALSE;

    // if gr ctx op ensure regOffset is valid ctx buff offset
    if (REGOP_TYPE_IS_GR_CTX(pRegOp->regType))
    {
        if (NULL == pGr)
        {
            NV_PRINTF(LEVEL_ERROR, "GR not routed for GR ctx offset: 0x%x\n", pRegOp->regOffset);
            return NV_ERR_INVALID_STATE;
        }

        if (NV_OK != grGetCtxBufferOffsets_HAL(pGpu, pGr,
                                               pRegOp->regOffset,
                                               1,
                                               &bufOffsetLo,
                                               &offsetAddr,
                                               &numOffsets))
        {
            status = grGetPmCtxBufferOffsets_HAL(pGpu, pGr,
                                                 pRegOp->regOffset,
                                                 1,
                                                 &bufOffsetLo,
                                                 &offsetAddr,
                                                 &numOffsets);
            if (status != NV_OK)
            {
                NV_PRINTF(LEVEL_ERROR, "bad ctx offset: 0x%x\n",
                          pRegOp->regOffset);

                pRegOp->regStatus |= NV2080_CTRL_GPU_REG_OP_STATUS_INVALID_OFFSET;
                return NV_ERR_INVALID_ARGUMENT;
            }
            bIsHwpm = NV_TRUE;
        }

        // bufOffsetLo==0 means regOffset not found
        // However, for HWPM regOffsets, 0 can be a valid offset in PM CTXSW buffer
        if (!bIsHwpm && bufOffsetLo == 0)
        {
            NV_PRINTF(LEVEL_ERROR, "bad ctx offset: 0x%x\n",
                      pRegOp->regOffset);

            pRegOp->regStatus |= NV2080_CTRL_GPU_REG_OP_STATUS_INVALID_OFFSET;
            return NV_ERR_INVALID_ARGUMENT;
        }

        // if 64bit we need to check next offset as well
        if ((pRegOp->regOp == NV2080_CTRL_GPU_REG_OP_WRITE_64) ||
            (pRegOp->regOp == NV2080_CTRL_GPU_REG_OP_READ_64))
        {
            // Compute the priv offset for upper 32 bits in the PM Ctxsw Buffer if the register is a PM register:
            if (bIsHwpm)
            {
                status = grGetPmCtxBufferOffsets_HAL(pGpu, pGr,
                                                     pRegOp->regOffset + 4,
                                                     1,
                                                     &bufOffsetHi,
                                                     &offsetAddr,
                                                     &numOffsets);
            }
            else
            {
                status = grGetCtxBufferOffsets_HAL(pGpu, pGr,
                                                   pRegOp->regOffset + 4,
                                                   1,
                                                   &bufOffsetHi,
                                                   &offsetAddr,
                                                   &numOffsets);
            }
            if (status != NV_OK)
            {
                NV_PRINTF(LEVEL_ERROR, "bad ctx offset: 0x%x\n",
                          pRegOp->regOffset + 4);
                pRegOp->regStatus |= NV2080_CTRL_GPU_REG_OP_STATUS_INVALID_OFFSET;
                return NV_ERR_INVALID_ARGUMENT;
            }

            // bufOffsetHi==0 means regOffset+4 not found
            // However, for HWPM regOffsets, 0 can be a valid offset in PM CTXSW buffer
            if (!bIsHwpm && bufOffsetHi == 0)
            {
                NV_PRINTF(LEVEL_ERROR, "bad ctx offset: 0x%x\n",
                          pRegOp->regOffset + 4);

                pRegOp->regStatus |= NV2080_CTRL_GPU_REG_OP_STATUS_INVALID_OFFSET;
                return NV_ERR_INVALID_ARGUMENT;
            }
        }
    }

    return status;
#else
    return NV_ERR_NOT_SUPPORTED;
#endif // RMCFG_MODULE_ENABLED(GR)
}

#if RMCFG_FEATURE_ENABLED(VGPU_GSP_PLUGIN_OFFLOAD)
//
// This is a different function because the gsp Plugin runs as non admin, but
// may need access to certain privileged registers on behalf of the
// VM. So we carefully allow those exceptions here on a case by case basis.
//
// RETURNS: NV2080_CTRL_GPU_REG_OP_STATUS_* (not NV_STATUS)
//
static NvU8
gpuValidateOneRegOp_gspPlugin(OBJGPU *pGpu, NvU32 offset)
{
    NvBool status;
    NvU64  maxBar0Size = pGpu->deviceMappings[0].gpuNvLength;

    // The register offset should be 4 bytes smaller than the max bar size
    if (offset > (maxBar0Size - 4))
    {
        NV_PRINTF(LEVEL_ERROR,
                  "gspPlugin: Invalid offset: 0x%x\n", offset);
        return NV2080_CTRL_GPU_REG_OP_STATUS_INVALID_OFFSET;
    }

    if (gpuGetUserRegisterAccessPermissions(pGpu, offset))
        return NV2080_CTRL_GPU_REG_OP_STATUS_SUCCESS;

    status = gpuRegOpsAccessOverrideForGspPlugin_HAL(pGpu, offset);
    if (!status)
    {
        NV_PRINTF(LEVEL_ERROR,
                  "gspPlugin: Permission denied for register offset 0x%x\n",
                  offset);
        return NV2080_CTRL_GPU_REG_OP_STATUS_NOACCESS;
    }

    return NV2080_CTRL_GPU_REG_OP_STATUS_SUCCESS;
}
#endif   /* RMCFG_FEATURE_ENABLED(VGPU_GSP_PLUGIN_OFFLOAD) */

//
// Do some pre validation of each regop such as offset and access. There is
// another validation in gpuValidateRegOp above that runs at a later time.
// EXECUTION: CPU-RM if the call is not from GSP-PLUGIN
//            GSP-RM if the call is from GSP-PLUGIN only
//
NV_STATUS
gpuValidateRegOps
(
    OBJGPU *pGpu,
    NV2080_CTRL_GPU_REG_OP *pRegOps,
    NvU32 regOpCount,
    NvBool bNonTransactional,
    NvBool isClientGspPlugin
)
{
    NvU8   regStatus;
    NvU32  i;

    // Do the check if we are in monolithic or cpu-rm. If we are on gsp-rm, then
    // do the check only if the call is from gsp-plugin.
    if (RMCFG_IS_PLATFORM(GSP) && !isClientGspPlugin)
    {
        return NV_OK;
    }

    for (i = 0; i < regOpCount; i++)
    {
        regStatus = NV2080_CTRL_GPU_REG_OP_STATUS_SUCCESS;

#if RMCFG_FEATURE_ENABLED(VGPU_GSP_PLUGIN_OFFLOAD)
        if (isClientGspPlugin)
        {
            regStatus = gpuValidateOneRegOp_gspPlugin(pGpu,
                                                      pRegOps[i].regOffset);
        }
        else
#endif
        {
            NV_STATUS status;

            status = gpuValidateRegOffset(pGpu, pRegOps[i].regOffset);
            if (status != NV_OK)
            {
                regStatus = NV2080_CTRL_GPU_REG_OP_STATUS_INVALID_OFFSET;
            }
        }
        if (regStatus != NV2080_CTRL_GPU_REG_OP_STATUS_SUCCESS)
        {
            pRegOps[i].regStatus |= regStatus;

            if (!bNonTransactional)
            {
                return NV_ERR_INVALID_ARGUMENT;
            }
        }
    }

    return NV_OK;
}

static NV_STATUS
gpuValidateRegopsPhysical
(
    OBJGPU *pGpu,
    Graphics *pGr,
    NV2080_CTRL_GPU_REG_OP *pRegOps,
    NvU32 regOpCount,
    NvBool bNonTransactional
)
{
#if RMCFG_MODULE_ENABLED(GR)
    NvU32 i;
    NV_STATUS status = NV_OK;

    for (i = 0; i < regOpCount; i++)
    {
        // force everything to global when gr context switching is disabled
        if ((NULL != pGr) && ((pGr->CtxSwModeOverride & 0xFF) != 0) &&
                (pRegOps[i].regType != NV2080_CTRL_GPU_REG_OP_TYPE_DEVICE))
        {
            pRegOps[i].regType = NV2080_CTRL_GPU_REG_OP_TYPE_GLOBAL;
        }

        // validate operation, type, alignment etc.
        status = gpuValidateRegOp(pGpu, &pRegOps[i]);

        if (status != NV_OK && !bNonTransactional)
        {
            return status;
        }

        if (!bNonTransactional)
        {
            // validate GR ctx buffer offest
            status = gpuValidateGrCtxBufferOffset(pGpu, pGr, &pRegOps[i]);
            if (status != NV_OK)
            {
                return status;
            }
        }
    }

    return bNonTransactional ? NV_OK : status;
#else
    return NV_ERR_NOT_SUPPORTED;
#endif // RMCFG_MODULE_ENABLED(GR)
}

#if RMCFG_FEATURE_ENABLED(VIRTUALIZATION)

static NV_STATUS
gpuValidateRegOpOffsetVgpu
(
    OBJGPU *pGpu,
    Graphics *pGr,
    NV2080_CTRL_GPU_REG_OP *pRegOp
)
{
    // validate target offset falls into valid range
    if ((gpuValidateRegOffset(pGpu, pRegOp->regOffset) != NV_OK) &&
        (gpuValidateRegOffsetVgpu_HAL(pGpu, pRegOp->regOffset) != NV_OK))
    {
        pRegOp->regStatus |= NV2080_CTRL_GPU_REG_OP_STATUS_INVALID_OFFSET;
        return NV_ERR_INVALID_ARGUMENT;
    }

    return gpuValidateGrCtxBufferOffset(pGpu, pGr, pRegOp);
}

static NV_STATUS
gpuValidateRegopsVgpu
(
    OBJGPU                 *pGpu,
    Graphics               *pGr,
    NV2080_CTRL_GPU_REG_OP *pRegOps,
    NvU32                   regOpCount
)
{
#if RMCFG_MODULE_ENABLED(GR)
    NvU32     i;
    NV_STATUS status = NV_OK;

    for (i = 0; i < regOpCount; i++)
    {
        // force everything to global when gr context switching is disabled
        if ((NULL != pGr) && ((pGr->CtxSwModeOverride & 0xFF) != 0) &&
                (pRegOps[i].regType != NV2080_CTRL_GPU_REG_OP_TYPE_DEVICE))
        {
            pRegOps[i].regType = NV2080_CTRL_GPU_REG_OP_TYPE_GLOBAL;
        }

        // validate operation, type, alignment etc.
        status = gpuValidateRegOp(pGpu, &pRegOps[i]);
        if (status != NV_OK)
        {
            return status;
        }

        // validate target offset falls into valid range
        status = gpuValidateRegOpOffsetVgpu(pGpu, pGr, &pRegOps[i]);
        if (status != NV_OK)
        {
            return status;
        }
    }

    return status;
#else
    return NV_ERR_NOT_SUPPORTED;
#endif // RMCFG_MODULE_ENABLED(GR)
}

static NV_STATUS
gpuValidateRegopsVgpuNonTransaction
(
    OBJGPU                 *pGpu,
    Graphics               *pGr,
    NV2080_CTRL_GPU_REG_OP *pRegOps,
    NvU32                   regOpCount
)
{
#if RMCFG_MODULE_ENABLED(GR)
    NvU32   i;

    for (i = 0; i < regOpCount; i++)
    {
        // force everything to global when gr context switching is disabled
        if ((NULL != pGr) && ((pGr->CtxSwModeOverride & 0xFF) != 0)
                && (pRegOps[i].regType != NV2080_CTRL_GPU_REG_OP_TYPE_DEVICE))
        {
            pRegOps[i].regType = NV2080_CTRL_GPU_REG_OP_TYPE_GLOBAL;
        }

        // validate operation, type, alignment etc.
        if (gpuValidateRegOp(pGpu, &pRegOps[i]) != NV_OK)
        {
            continue;
        }

        // validate target offset falls into valid range
        if ((gpuValidateRegOffset(pGpu, pRegOps[i].regOffset) != NV_OK) &&
            (gpuValidateRegOffsetVgpu_HAL(pGpu, pRegOps[i].regOffset) != NV_OK))
        {
            pRegOps[i].regStatus |= NV2080_CTRL_GPU_REG_OP_STATUS_INVALID_OFFSET;
            continue;
        }
    }

    return NV_OK;
#else
    return NV_ERR_NOT_SUPPORTED;
#endif // RMCFG_MODULE_ENABLED(GR)
}

#endif // RMCFG_FEATURE_ENABLED(VIRTUALIZATION)

static NV_STATUS
gpuExecRegOpsNonTransaction
(
    OBJGPU *pGpu,
    Graphics *pGr,
    MIG_INSTANCE_REF *pRef,
    NV2080_CTRL_GPU_REG_OP *pRegOps,
    NvU32 regOpCount,
    KernelChannel *pKernelChannel,
    NvU32 bNonTransactional
)
{
    NV_STATUS  status         = NV_OK;
    NvU32      regOpsExecuted = 0;

    NV_ASSERT_OR_RETURN((pGpu != NULL), NV_ERR_INVALID_PARAM_STRUCT);
    NV_ASSERT_OR_RETURN((regOpCount != 0), NV_ERR_INVALID_PARAM_STRUCT);
    NV_ASSERT_OR_RETURN((pRegOps != NULL), NV_ERR_INVALID_PARAM_STRUCT);

    NV_PRINTF(LEVEL_INFO, "chid 0x%x regOpCnt 0x%x\n",
              kchannelGetDebugTag(pKernelChannel), regOpCount);

    NV_CHECK_OK_OR_RETURN(LEVEL_INFO,
        gpuValidateRegopsPhysical(pGpu, pGr, pRegOps, regOpCount, bNonTransactional));

#if RMCFG_MODULE_ENABLED(LPWR)
    Lpwr      *pLpwr          = GPU_GET_LPWR(pGpu);
    LpwrFsm   *pLpwrFsm       = LPWR_GET_LPWR_FSM_IFF(pLpwr);
    NvBool     bGrRgDisabled  = NV_FALSE;

    if (pLpwrFsm != NULL)
    {
        lpwrFsmCtrlDisable(pGpu, pLpwrFsm, RM_PMU_LPWR_CTRL_ID_GR_RG,
                           LPWR_FSM_CTRL_EN_DIS_REASON_ID_COUNTER);
        bGrRgDisabled = NV_TRUE;
    }
#endif // RMCFG_MODULE_ENABLED(LPWR)

    status = gpuExecGlobalRegops(pGpu, pGr, pRef, pRegOps, regOpCount,
                 (pKernelChannel == NULL), &regOpsExecuted);
    if (status != NV_OK)
        goto gpuExecRegOpsNonTransaction_exit;

    if (regOpCount == regOpsExecuted)
        goto gpuExecRegOpsNonTransaction_exit; // we are done.

#if RMCFG_MODULE_ENABLED(GR)
    if (NULL != pGr)
    {
        RMTIMEOUT timeout;
        // add context writes to overrides table if regops are for all the channels.
        if (pKernelChannel == NULL)
            gpuAddGrCtxOverrides(pGpu, pGr, pRegOps, regOpCount);

        gpuSetTimeout(pGpu, GPU_TIMEOUT_DEFAULT, &timeout, 0);
        status = gpuExecGrCtxRegops_HAL(pGpu, pGr, pKernelChannel, pRegOps, regOpCount, &timeout, NV_TRUE);
    }
#endif // RMCFG_MODULE_ENABLED(GR)

gpuExecRegOpsNonTransaction_exit:

#if RMCFG_MODULE_ENABLED(LPWR)
    if (bGrRgDisabled)
    {
        lpwrFsmCtrlEnable(pGpu, pLpwrFsm, RM_PMU_LPWR_CTRL_ID_GR_RG,
                          LPWR_FSM_CTRL_EN_DIS_REASON_ID_COUNTER);
    }
#endif // RMCFG_MODULE_ENABLED(LPWR)

    return status;
}

#if RMCFG_FEATURE_ENABLED(VIRTUALIZATION)

/*
 *  Special case for the VGPU plugin, which runs in the usermode
 */
static NV_STATUS
gpuExecRegOpsVgpuNonTransaction
(
    OBJGPU                 *pGpu,
    Graphics               *pGr,
    MIG_INSTANCE_REF       *pRef,
    NV2080_CTRL_GPU_REG_OP *pRegOps,
    NvU32                   regOpCount,
    KernelChannel          *pKernelChannel,
    NvU32                   bNonTransactional
)
{
    NV_STATUS  status         = NV_OK;
    NvU32      regOpsExecuted = 0;
    Lpwr      *pLpwr          = GPU_GET_LPWR(pGpu);
    LpwrFsm   *pLpwrFsm       = LPWR_GET_LPWR_FSM_IFF(pLpwr);
    NvBool     bGrRgDisabled  = NV_FALSE;
    RMTIMEOUT  timeout;

    NV_ASSERT_OR_RETURN((pGpu != NULL), NV_ERR_INVALID_PARAM_STRUCT);
    NV_ASSERT_OR_RETURN((regOpCount != 0), NV_ERR_INVALID_PARAM_STRUCT);
    NV_ASSERT_OR_RETURN((pRegOps != NULL), NV_ERR_INVALID_PARAM_STRUCT);

    NV_PRINTF(LEVEL_INFO, "chid 0x%x regOpCnt 0x%x\n",
              kchannelGetDebugTag(pKernelChannel), regOpCount);

    if (bNonTransactional)
    {
        status = gpuValidateRegopsVgpuNonTransaction(pGpu, pGr, pRegOps, regOpCount);
        if (status != NV_OK)
            goto gpuExecRegOpsVgpuNonTransaction_exit;
    }
    else
    {
        status = gpuValidateRegopsVgpu(pGpu, pGr, pRegOps, regOpCount);
        if (status != NV_OK)
            goto gpuExecRegOpsVgpuNonTransaction_exit;
    }

    if (pLpwrFsm != NULL)
    {
        lpwrFsmCtrlDisable(pGpu, pLpwrFsm, RM_PMU_LPWR_CTRL_ID_GR_RG,
                           LPWR_FSM_CTRL_EN_DIS_REASON_ID_COUNTER);
        bGrRgDisabled = NV_TRUE;
    }

    status = gpuExecGlobalRegops(pGpu, pGr, pRef, pRegOps, regOpCount,
                 (pKernelChannel == NULL), &regOpsExecuted);
    if (status != NV_OK)
        goto gpuExecRegOpsVgpuNonTransaction_exit;

    if (regOpCount == regOpsExecuted)
        goto gpuExecRegOpsVgpuNonTransaction_exit; // we are done.

    if (NULL != pGr)
    {
        // add context writes to overrides table if regops are for all the channels.
        if (pKernelChannel == NULL)
            gpuAddGrCtxOverrides(pGpu, pGr, pRegOps, regOpCount);

        gpuSetTimeout(pGpu, GPU_TIMEOUT_DEFAULT, &timeout, 0);
        status = gpuExecGrCtxRegops_HAL(pGpu, pGr, pKernelChannel, pRegOps, regOpCount, &timeout, NV_TRUE);
    }

gpuExecRegOpsVgpuNonTransaction_exit:

    if (bGrRgDisabled)
    {
        lpwrFsmCtrlEnable(pGpu, pLpwrFsm, RM_PMU_LPWR_CTRL_ID_GR_RG,
                          LPWR_FSM_CTRL_EN_DIS_REASON_ID_COUNTER);
    }

    return status;
}

#endif // RMCFG_FEATURE_ENABLED(VIRTUALIZATION)

#if RMCFG_CLASS_ENABLED(PHYSICAL_CHANNEL_GPFIFO)
NV_STATUS
gpuExecRegOps
(
    OBJGPU *pGpu,
    NV2080_CTRL_GPU_REG_OP *pRegOps,
    NvU32 regOpCount,
    Channel *pChannel
)
{
    NV_STATUS status = NV_OK;
    KernelChannel *pKernelChannel = NULL;

    pKernelChannel = channelGetKernelChannel(pChannel);

    initRegStatus(pRegOps, regOpCount);

    status = gpuValidateRegOps(pGpu, pRegOps, regOpCount,  NV_FALSE, NV_FALSE);

    if (status == NV_OK)
    {
        MIG_INSTANCE_REF partitionRef = {0};
        // TODO: check callers for GR routing
        status = gpuExecRegOpsNonTransaction(pGpu, GPU_GET_GR(pGpu), &partitionRef, pRegOps, regOpCount, pKernelChannel, NV_FALSE);
    }

    return status;
}
#endif // RMCFG_CLASS_ENABLED(PHYSICAL_CHANNEL_GPFIFO)

static NV_STATUS
gpuCtrlExecRegOpsOnPartition
(
    OBJGPU *pGpu,
    Graphics *pGr,
    MIG_INSTANCE_REF *pRef,
    NvHandle hClient,
    NvHandle hChannel,
    NV2080_CTRL_GPU_REG_OP *pRegOps,
    NvU32 regOpCount,
    NvBool bNonTransactional
)
{
    RsResourceRef         *pChanGrpRef;
    KernelChannelGroupApi *pKernelChannelGroupApi = NULL;
    KernelChannelGroup    *pKernelChannelGroup    = NULL;
    KernelChannel         *pKernelChannel         = NULL;
    NV_STATUS              status                 = NV_OK;

    //
    // No client or channel target is specified, so exec reg ops with an invalid
    // channel ID.
    //
    if (0 == hClient)
    {
        goto execRegOps;
    }

    status = CliGetKernelChannel(hClient, hChannel, &pKernelChannel);
    if (NV_OK == status)
    {
        goto execRegOps;
    }

    //
    // If retrieving a channel with the given hChannelTarget doesn't work, try
    // interpreting it as a handle to a target channel group instead.
    //
    status = CliGetChannelGroup(hClient, hChannel, &pChanGrpRef, NULL);
    NV_CHECK_OR_RETURN(LEVEL_INFO, NV_OK == status, status);

    pKernelChannelGroupApi = dynamicCast(pChanGrpRef->pResource,
                                         KernelChannelGroupApi);
    NV_ASSERT_OR_RETURN(pKernelChannelGroupApi != NULL, NV_ERR_INVALID_STATE);

    pKernelChannelGroup = pKernelChannelGroupApi->pKernelChannelGroup;

    if (pKernelChannelGroup->chanCount == 0)
    {
        return NV_ERR_INVALID_STATE;
    }

    NV_ASSERT_OR_RETURN(pKernelChannelGroup->pChanList != NULL,
                        NV_ERR_INVALID_STATE);
    NV_ASSERT_OR_RETURN(pKernelChannelGroup->pChanList->pHead != NULL,
                        NV_ERR_INVALID_STATE);
    pKernelChannel = pKernelChannelGroup->pChanList->pHead->pKernelChannel;
    NV_ASSERT_OR_RETURN(pKernelChannel != NULL, NV_ERR_INVALID_STATE);

execRegOps:
    status = gpuExecRegOpsNonTransaction(pGpu, pGr, pRef, pRegOps, regOpCount,
                                         pKernelChannel, bNonTransactional);

    return status;
}


NV_STATUS
gpuCtrlExecRegOps
(
    OBJGPU *pGpu,
    Graphics *pGr,
    NvHandle hClient,
    NvHandle hChannel,
    NV2080_CTRL_GPU_REG_OP *pRegOps,
    NvU32 regOpCount,
    NvBool bNonTransactional
)
{
    MIG_INSTANCE_REF partitionref = {0};

    initRegStatus(pRegOps, regOpCount);

    return gpuCtrlExecRegOpsOnPartition(pGpu, pGr, &partitionref, hClient, hChannel, pRegOps, regOpCount, bNonTransactional);
}

static NV_STATUS
subdeviceCtrlCmdGpuExecRegOps_cmn
(
    Subdevice    *pSubdevice,
    NvHandle      hClientTarget,
    NvHandle      hChannelTarget,
    NvU32         bNonTransactional,
    NV2080_CTRL_GR_ROUTE_INFO grRouteInfo,
    NV2080_CTRL_GPU_REG_OP   *pRegOps,
    NvU32         regOpCount,
    NvBool        isClientGspPlugin
)
{
    NvHandle          hClient;
    OBJGPU           *pGpu = GPU_RES_GET_GPU(pSubdevice);
    Graphics         *pGr = NULL;
    NV_STATUS         status = NV_OK;
    CALL_CONTEXT     *pCallContext = resservGetTlsCallContext();
    RmCtrlParams     *pRmCtrlParams = pCallContext->pControlParams;
    KernelMIGManager *pKernelMIGManager = GPU_GET_KERNEL_MIG_MANAGER(pGpu);
    MIG_INSTANCE_REF  ref = {0};
#if RMCFG_MODULE_ENABLED(GRMGR)
    GraphicsManager  *pGrMgr = GPU_GET_GRMGR(pGpu);
    NvU32             prevEngine = GR_INDEX_INVALID;
    NvBool            bRestoreGr = NV_FALSE;
#endif // RMCFG_MODULE_ENABLED(GRMGR)

    LOCK_ASSERT_AND_RETURN(rmApiLockIsOwner() && rmGpuLockIsOwner());

    NV_PRINTF(LEVEL_INFO, "client 0x%x channel 0x%x\n", hClientTarget,
              hChannelTarget);

    // sanity check list size
    if (regOpCount == 0)
    {
        NV_PRINTF(LEVEL_ERROR, "regOpCount is 0\n");
        return NV_ERR_INVALID_PARAM_STRUCT;
    }

    if (pRegOps == NULL)
    {
        NV_PRINTF(LEVEL_ERROR, "regOps is NULL\n");
        return NV_ERR_INVALID_PARAM_STRUCT;
    }

    if ((hClientTarget == 0) != (hChannelTarget == 0))
    {
        NV_PRINTF(LEVEL_ERROR,
            "hClientTarget and hChannelTarget must both be set or both be 0\n");
        return NV_ERR_INVALID_PARAM_STRUCT;
    }

    //
    // If in a VM, do RPC to the host that has hw access.
    //
    // In case of SRIOV, vGPU guest UMD such as CUDA driver read/write
    // PF registers through this RMCtrl. Since, it is a PF register the
    // validation is to be performed by host RM only. Hence, we need to
    // call RPC early and skip any validation check in Guest RM.
    //
    // More details on https://nvbugs/200741842/18
    //
    if (IS_VIRTUAL(pGpu))
    {
        NV_RM_RPC_GPU_EXEC_REG_OPS(pGpu,
                                   pRmCtrlParams->hClient,
                                   pRmCtrlParams->hObject,
                                   pRmCtrlParams->pParams,
                                   pRegOps,
                                   status);
        return status;
    }

    hClient = hClientTarget ? hClientTarget : pRmCtrlParams->hClient;

    // init once, only in monolithic-rm or the cpu-rm, or gsp-rm if the call
    // is from the gsp plugin
    if (!RMCFG_IS_PLATFORM(GSP) || isClientGspPlugin)
    {
        initRegStatus(pRegOps, regOpCount);
    }

    status = gpuValidateRegOps(pGpu, pRegOps, regOpCount, bNonTransactional,
                               isClientGspPlugin);
    if (status != NV_OK)
    {
        return status;
    }

    if (IS_GSP_CLIENT(pGpu))
    {
        NV_RM_RPC_GPU_EXEC_REG_OPS(pGpu,
                                   pRmCtrlParams->hClient,
                                   pRmCtrlParams->hObject,
                                   pRmCtrlParams->pParams,
                                   pRegOps,
                                   status);
        return status;
    }

    // Check if SMC is enabled and if required offset falls within PGRAPH range
    if (!IS_MIG_IN_USE(pGpu) ||
        kmigmgrIsClientUsingDeviceProfiling(pGpu, pKernelMIGManager, hClient))
    {
        // SMC is disabled, route to GR0 automatically
        pGr = GPU_GET_GR(pGpu);
    }
    else
    {
#if RMCFG_MODULE_ENABLED(GRMGR)
        NvBool bGrOffset = NV_FALSE;
        NvU32 i;

        NV_CHECK_OK_OR_RETURN(LEVEL_ERROR,
            kmigmgrGetInstanceRefFromClient(pGpu, pKernelMIGManager, hClient, &ref));

        for (i = 0; i < regOpCount; i++)
        {
            if (REGOP_TYPE_IS_GR_CTX(pRegOps[i].regType) ||
                grmgrIsRegOffsetGraphics_HAL(pGpu, pGrMgr, pRegOps[i].regOffset))
            {
                bGrOffset = NV_TRUE;
                break;
            }
        }

        if (bGrOffset)
        {
            NvU32 hRouteInfoChannel = DRF_VAL64(2080_CTRL_GR, _ROUTE_INFO_DATA,
                                                _CHANNEL_HANDLE,
                                                grRouteInfo.route);

            if (FLD_TEST_DRF(2080_CTRL_GR, _ROUTE_INFO_FLAGS, _TYPE, _CHANNEL,
                             grRouteInfo.flags) &&
                (hRouteInfoChannel != hChannelTarget))
            {
                NV_PRINTF(LEVEL_ERROR,
                          "hChannelTarget=0x%08x from params doesn't match hChannel=0x%08x from grRouteInfo\n",
                          hChannelTarget, hRouteInfoChannel);
                return NV_ERR_INVALID_OBJECT_HANDLE;
            }
            else if (FLD_TEST_DRF(2080_CTRL_GR, _ROUTE_INFO_FLAGS, _TYPE,
                                  _ENGID, grRouteInfo.flags) &&
                     (hChannelTarget != 0))
            {
                NV_PRINTF(LEVEL_ERROR,
                          "hChannelTarget passed through params must be 0 when targeting a SwizzID/EngineID through grRouteInfo\n");
                return NV_ERR_INVALID_PARAM_STRUCT;
            }

            kgrmgrCtrlSetChannelHandle(hChannelTarget, &grRouteInfo);
            //
            // passing in the hClientTarget provided by the PARAMS due to
            // special case where the hClient from pRmCtrlParams may not be
            // the same as hClientTarget
            //
            NV_CHECK_OK_OR_RETURN(LEVEL_INFO,
                grmgrCtrlRouteGR(pGpu, pGrMgr, hClient, &grRouteInfo, &pGr, &prevEngine));
            bRestoreGr = NV_TRUE;
        }
#else
        return NV_ERR_NOT_SUPPORTED;
#endif // RMCFG_MODULE_ENABLED(GRMGR)
    }

    status = gpuCtrlExecRegOpsOnPartition(pGpu, pGr, &ref,
                               hClientTarget, hChannelTarget, pRegOps,
                               regOpCount, bNonTransactional);

#if RMCFG_MODULE_ENABLED(GRMGR)
    if (bRestoreGr)
    {
        NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status,
            grmgrRestoreCurrentGrEngine(pGpu, pGrMgr, NV_FALSE, &prevEngine));
    }
#endif // RMCFG_MODULE_ENABLED(GRMGR)

    return status;
}

//
// subdeviceCtrlCmdGpuExecRegOps
//
// Lock Requirements:
//      Assert that API lock and GPUs lock held on entry
//
NV_STATUS
subdeviceCtrlCmdGpuExecRegOps_IMPL
(
    Subdevice *pSubdevice,
    NV2080_CTRL_GPU_EXEC_REG_OPS_PARAMS *pRegParams
)
{
    return subdeviceCtrlCmdGpuExecRegOps_cmn(pSubdevice,
                                             pRegParams->hClientTarget,
                                             pRegParams->hChannelTarget,
                                             pRegParams->bNonTransactional,
                                             pRegParams->grRouteInfo,
                                             pRegParams->regOps,
                                             pRegParams->regOpCount,
                                             NV_FALSE);
}

#if RMCFG_FEATURE_ENABLED(VGPU_GSP_PLUGIN_OFFLOAD)
//
// subdeviceCtrlCmdGpuExecRegOpsNP: This is same as the above but with the
// regOps array inlined. This created for vgpu gsp-plugin client which cannot
// pass embedded ptr. In addition, it may override access restrictions, hence
// not generally available.
//
// Lock Requirements:
//      Assert that API lock and GPUs lock held on entry
//
NV_STATUS
subdeviceCtrlCmdGpuExecRegOpsNoPtrs_IMPL
(
    Subdevice *pSubdevice,
    NV2080_CTRL_GPU_EXEC_REG_OPS_NOPTRS_PARAMS *pRegParams
)
{
    OBJGPU *pGpu = GPU_RES_GET_GPU(pSubdevice);
    NvU32 gfid;

    NV_ASSERT_OK_OR_RETURN(vgpuGetCallingContextGfid(pGpu, &gfid));

    if (IS_GFID_PF(gfid))
    {
        NV_PRINTF(LEVEL_ERROR, "RegOpsNoPtrs call is for gsp plugin only\n");
        return NV_ERR_NOT_SUPPORTED;
    }

    if (pRegParams->regOpCount > NV2080_CTRL_REG_OPS_ARRAY_MAX)
    {
        NV_PRINTF(LEVEL_ERROR, "Invalid regOpCount: %ud\n",
                  pRegParams->regOpCount);
        return NV_ERR_INVALID_PARAM_STRUCT;
    }

    return subdeviceCtrlCmdGpuExecRegOps_cmn(pSubdevice,
                                             pRegParams->hClientTarget,
                                             pRegParams->hChannelTarget,
                                             pRegParams->bNonTransactional,
                                             pRegParams->grRouteInfo,
                                             pRegParams->regOps,
                                             pRegParams->regOpCount,
                                             NV_TRUE);
}
#endif

#if RMCFG_FEATURE_ENABLED(VIRTUALIZATION)
//
// subdeviceCtrlCmdGpuExecRegOpsVgpu
//
// Allow restricted access to the priv registers
//
// Update 9/15/21: The subdeviceCtrlCmdGpuExecRegOpsNoPtrs version above was
//                 added for gsp plugin on linux environments. This *Vgpu was
//                 added for hyperV where the vgpu plugin manager runs as
//                 non admin. When gsp-plugin is ported to hyperV, the intent
//                 is to transition over to the NoPtrs version and remove this.
//
// Lock Requirements:
//      Assert that API lock and GPUs lock held on entry
//
NV_STATUS
subdeviceCtrlCmdGpuExecRegOpsVgpu_IMPL
(
    Subdevice *pSubdevice,
    NV2080_CTRL_GPU_EXEC_REG_OPS_PARAMS *pRegParams
)
{
    NV2080_CTRL_GPU_REG_OP   *pRegOps = NvP64_VALUE(pRegParams->regOps);
    NV2080_CTRL_GR_ROUTE_INFO grRouteInfo = pRegParams->grRouteInfo;
    NvU32            prevEngine = GR_INDEX_INVALID;
    OBJGPU          *pGpu = GPU_RES_GET_GPU(pSubdevice);
    GraphicsManager *pGrMgr = GPU_GET_GRMGR(pGpu);
    Graphics        *pGr = NULL;
    NvBool           bRestoreGr = NV_FALSE;
    RMAPI_PARAM_COPY paramCopy;
    NV_STATUS        cpStatus;
    KernelChannel   *pKernelChannel;
    NV_STATUS        status = NV_OK;
    CALL_CONTEXT    *pCallContext = resservGetTlsCallContext();
    RmCtrlParams *pRmCtrlParams = pCallContext->pControlParams;
    MIG_INSTANCE_REF ref = {0};

    // This CTRL call is only supported by the HOST RM
    if (!hypervisorIsVgxHyper())
        return NV_ERR_NOT_SUPPORTED;

    LOCK_ASSERT_AND_RETURN(rmApiLockIsOwner() && rmGpuLockIsOwner());

    NV_PRINTF(LEVEL_INFO, "client 0x%x channel 0x%x\n",
              pRegParams->hClientTarget, pRegParams->hChannelTarget);

    // sanity check that either both clientTarget and channelTarget are passed
    // in or both are 0
    if ((0 == pRegParams->hClientTarget) != (0 == pRegParams->hChannelTarget))
    {
        NV_PRINTF(LEVEL_ERROR,
                  "either both hClientTarget and hChannelTarget must be set or both must be 0\n");
        return NV_ERR_INVALID_PARAM_STRUCT;
    }

    // sanity check hClientTarget if specified
    if (pRegParams->hClientTarget != NV01_NULL_OBJECT)
    {
        RsClient *pRsClient;

        // get client instance
        if (NV_OK != serverGetClientUnderLock(&g_resServ, pRegParams->hClientTarget, &pRsClient))
        {
            return NV_ERR_INVALID_CLIENT;
        }
    }

    // sanity check list size
    if (pRegParams->regOpCount == 0)
    {
        return NV_ERR_INVALID_PARAM_STRUCT;
    }

    // Get access to the client's params
    RMAPI_PARAM_COPY_INIT(paramCopy, pRegOps, pRegParams->regOps, pRegParams->regOpCount, sizeof(*pRegOps));

    status = rmapiParamsAcquire(&paramCopy,
                                (pCallContext->secInfo.paramLocation != PARAM_LOCATION_KERNEL));
    if (status != NV_OK)
    {
        NV_PRINTF(LEVEL_ERROR, "rmapiParamsAcquire returned error: 0x%x\n",
                  status);

        return NV_ERR_INVALID_PARAM_STRUCT;
    }

    // sanity check we have a regOp array
    if (NULL == pRegOps)
    {
        NV_PRINTF(LEVEL_ERROR, "regOps is NULL\n");
        return NV_ERR_INVALID_PARAM_STRUCT;
    }

    // init once, only in monolithic RM or the CPU-RM.
    if (!RMCFG_IS_PLATFORM(GSP))
    {
        initRegStatus(pRegOps, pRegParams->regOpCount);
    }

    // Check if SMC is enabled and if required offset falls within PGRAPH range
    if (!IS_MIG_IN_USE(pGpu))
    {
        // Non-SMC, automatically use GR0
        pGr = GPU_GET_GR(pGpu);
    }
    else
    {
        KernelMIGManager *pKernelMIGManager = GPU_GET_KERNEL_MIG_MANAGER(pGpu);
        NvBool bGrOffset = NV_FALSE;
        NvU32 i;

        NV_CHECK_OK_OR_GOTO(status,
            LEVEL_ERROR,
            kmigmgrGetInstanceRefFromClient(pGpu, pKernelMIGManager,
                                            pRegParams->hClientTarget ? pRegParams->hClientTarget : pRmCtrlParams->hClient,
                                            &ref),
            done);

        for (i = 0; i < pRegParams->regOpCount; ++i)
        {
            if (REGOP_TYPE_IS_GR_CTX(pRegOps[i].regType) ||
                grmgrIsRegOffsetGraphics_HAL(pGpu, pGrMgr, pRegOps[i].regOffset))
            {
                bGrOffset = NV_TRUE;
                break;
            }
        }

        if (bGrOffset)
        {
            NvU32 hRouteInfoChannel = DRF_VAL64(2080_CTRL_GR, _ROUTE_INFO_DATA,
                                                _CHANNEL_HANDLE, grRouteInfo.route);

            if (FLD_TEST_DRF(2080_CTRL_GR, _ROUTE_INFO_FLAGS, _TYPE, _CHANNEL, grRouteInfo.flags) &&
                (hRouteInfoChannel != pRegParams->hChannelTarget))
            {
                NV_PRINTF(LEVEL_ERROR,
                          "hChannelTarget=0x%08x from params doesn't match hChannel=0x%08x from grRouteInfo\n",
                          pRegParams->hChannelTarget,
                          hRouteInfoChannel);
                return NV_ERR_INVALID_OBJECT_HANDLE;
            }
            else if (FLD_TEST_DRF(2080_CTRL_GR, _ROUTE_INFO_FLAGS, _TYPE, _ENGID,
                                  grRouteInfo.flags) &&
                     (0 != pRegParams->hChannelTarget))
            {
                NV_PRINTF(LEVEL_ERROR,
                          "hChannelTarget passed through params must be 0 when targeting a "
                          "SwizzID/EngineID through grRouteInfo\n");
                return NV_ERR_INVALID_PARAM_STRUCT;
            }

            kgrmgrCtrlSetChannelHandle(pRegParams->hChannelTarget, &grRouteInfo);
            //
            // passing in the hClientTarget provided by the PARAMS due to special case
            // where the hClient from RES_GET_CLIENT_HANDLE may not be the same as hClientTarget
            //
            status = grmgrCtrlRouteGR(pGpu,
                                      pGrMgr,
                                      ((pRegParams->hClientTarget) ? pRegParams->hClientTarget : RES_GET_CLIENT_HANDLE(pSubdevice)),
                                      &grRouteInfo,
                                      &pGr,
                                      &prevEngine);
            NV_CHECK_OR_RETURN(LEVEL_INFO, NV_OK == status, status);
            bRestoreGr = NV_TRUE;
        }
    }

    // get channel instance
    if (pRegParams->hClientTarget != NV01_NULL_OBJECT)
    {
        status = CliGetKernelChannel(pRegParams->hClientTarget, pRegParams->hChannelTarget, &pKernelChannel);
        if (status != NV_OK)
        {
            RsResourceRef         *pChanGrpRef;
            KernelChannelGroupApi *pKernelChannelGroupApi = NULL;
            KernelChannelGroup    *pKernelChannelGroup    = NULL;

            status = CliGetChannelGroup(pRegParams->hClientTarget, pRegParams->hChannelTarget, &pChanGrpRef, NULL);
            if (status != NV_OK)
            {
                status = NV_ERR_INVALID_OBJECT_HANDLE;
                goto done;
            }

            pKernelChannelGroupApi = dynamicCast(pChanGrpRef->pResource,
                                                 KernelChannelGroupApi);
            NV_ASSERT_OR_RETURN(pKernelChannelGroupApi != NULL, NV_ERR_INVALID_STATE);

            pKernelChannelGroup = pKernelChannelGroupApi->pKernelChannelGroup;

            if (pKernelChannelGroup->chanCount == 0)
            {
                return NV_ERR_INVALID_STATE;
            }

            pKernelChannel = pKernelChannelGroup->pChanList->pHead->pKernelChannel;

            NV_ASSERT(pKernelChannel != NULL);
        }
    }
    else
    {
        // client didn't target a specific channel
        pKernelChannel = NULL;
    }

    status = gpuExecRegOpsVgpuNonTransaction(pGpu, pGr, &ref,
                pRegOps, pRegParams->regOpCount, pKernelChannel,
                pRegParams->bNonTransactional);

done:
    // all done with client params, copyout & release as needed
    cpStatus = rmapiParamsRelease(&paramCopy);
    if (cpStatus != NV_OK)
    {
        NV_PRINTF(LEVEL_ERROR, "rmapiParamsRelease returned error: 0x%x\n",
                  cpStatus);

        status = NV_ERR_INVALID_PARAM_STRUCT;
    }

    if (bRestoreGr)
    {
        NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status,
            grmgrRestoreCurrentGrEngine(pGpu, pGrMgr, NV_FALSE, &prevEngine));
    }

    return status;
}
#endif // RMCFG_FEATURE_ENABLED(VIRTUALIZATION)
