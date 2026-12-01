/* _NVRM_COPYRIGHT_BEGIN_
 *
 * Copyright 2014-2022 by NVIDIA Corporation.  All rights reserved.  All
 * information contained herein is proprietary and confidential to NVIDIA
 * Corporation.  Any use, reproduction, or disclosure without the written
 * permission of NVIDIA Corporation is prohibited.
 *
 * _NVRM_COPYRIGHT_END_
 */

#include "MemoryHelper.h"

#include "nvmisc.h"
#include "nvtypes.h"
#include "Logger.h"

#include <sstream>
#include <iostream>
#include <iomanip>

using namespace MemoryHelper;
using namespace Log;


// PhysAllocParams //////////////////////////////////////////////////////////
/**
 * Default physical allocation parameters
 */
PhysAllocParams::PhysAllocParams()
    : m_type(Type::Image)
    , m_location(PhysLocation::SysMem)
    , m_bContiguous(true)
    , m_bFixedAddress(false)
    , m_bUserReadOnly(false)
    , m_bDeviceReadOnly(false)
    , m_bBlacklist(true)
    , m_format(Format::Pitch)
    , m_depth(Depth::Bit32)
    , m_cpuCaching(CpuCaching::Uncached)
    , m_bGpuCaching(false)
    , m_offset(0)
    , m_pageSize(PageSize::Small)
    , m_protection(MemoryProtection::Default)
{
}

/**
 * Set allocation location
 */
PhysAllocParams& PhysAllocParams::setLocation(PhysLocation::Enum location)
{
    m_location = location;
    return *this;
}

/**
 * Set allocation contiguity
 */
PhysAllocParams& PhysAllocParams::setContiguous(bool bContiguous)
{
    m_bContiguous = bContiguous;
    return *this;
}

/**
 * Set fixed address mode
 */
PhysAllocParams& PhysAllocParams::setFixedAddress(bool bFixedAddress)
{
    m_bFixedAddress = bFixedAddress;
    return *this;
}

/**
 * Set allocation format
 */
PhysAllocParams& PhysAllocParams::setFormat(Format::Enum format)
{
    m_format = format;
    return *this;
}

/**
 * Set allocation depth
 */
PhysAllocParams& PhysAllocParams::setDepth(Depth::Enum depth)
{
    m_depth = depth;
    return *this;
}

/**
 * Set allocation type
 */
PhysAllocParams& PhysAllocParams::setType(Type::Enum type)
{
    m_type = type;
    return *this;
}

/**
 * Set offset to be used with fixed address mode
 */
PhysAllocParams& PhysAllocParams::setOffset(NvU64 offset)
{
    m_offset = offset;
    return *this;
}

/**
 * Set CPU caching type
 */
PhysAllocParams& PhysAllocParams::setCpuCaching(CpuCaching::Enum caching)
{
    m_cpuCaching = caching;
    return *this;
}

/**
 * Set user read-only flag
 */
PhysAllocParams& PhysAllocParams::setUserReadOnly(bool bReadOnly)
{
    m_bUserReadOnly = bReadOnly;
    return *this;
}

/**
 * Set device read-only flag
 */
PhysAllocParams& PhysAllocParams::setDeviceReadOnly(bool bReadOnly)
{
    m_bDeviceReadOnly = bReadOnly;
    return *this;
}

/**
 * Set pageSize of the physical allocation
 */
PhysAllocParams& PhysAllocParams::setPageSize(PageSize::Enum pageSize)
{
    m_pageSize = pageSize;
    return *this;
}

PhysAllocParams& PhysAllocParams::setBlacklist(bool bBlacklist)
{
    m_bBlacklist = bBlacklist;
    return *this;
}

/**
 * Set memory protection of the physical allocation
 */
PhysAllocParams& PhysAllocParams::setMemoryProtection(MemoryProtection::Enum protection)
{
    m_protection = protection;
    return *this;
}

/**
 * Set GPU caching type
 */
PhysAllocParams& PhysAllocParams::setGpuCaching(bool bGpuCaching)
{
    m_bGpuCaching = bGpuCaching;
    return *this;
}


/**
 * Generate attr flags for VidHeapCtrl
 */
NvU32 PhysAllocParams::getOS32AttrFlags() const
{
    NvU32 attrFlags = 0;
    switch (m_location)
    {
        case PhysLocation::VidMem:
            attrFlags = FLD_SET_DRF(OS32, _ATTR, _LOCATION, _VIDMEM,
                                    attrFlags);
            break;
        case PhysLocation::SysMem:
        case PhysLocation::EgmMem:
            attrFlags = FLD_SET_DRF(OS32, _ATTR, _LOCATION, _PCI, attrFlags);
            break;
            break;
    }

    switch(m_cpuCaching)
    {
        case CpuCaching::Uncached:
            attrFlags = FLD_SET_DRF(OS32, _ATTR, _COHERENCY, _UNCACHED,
                                    attrFlags);
            break;
        case CpuCaching::Cached:
            attrFlags = FLD_SET_DRF(OS32, _ATTR, _COHERENCY, _CACHED,
                                    attrFlags);
            break;
        case CpuCaching::WriteCombine:
            attrFlags = FLD_SET_DRF(OS32, _ATTR, _COHERENCY, _WRITE_COMBINE,
                                    attrFlags);
            break;
        case CpuCaching::WriteThrough:
            attrFlags = FLD_SET_DRF(OS32, _ATTR, _COHERENCY, _WRITE_THROUGH,
                                    attrFlags);
            break;
        case CpuCaching::WriteProtect:
            attrFlags = FLD_SET_DRF(OS32, _ATTR, _COHERENCY, _WRITE_PROTECT,
                                    attrFlags);
            break;
        case CpuCaching::WriteBack:
            attrFlags = FLD_SET_DRF(OS32, _ATTR, _COHERENCY, _WRITE_BACK,
                                    attrFlags);
            break;
    }

    if (m_bContiguous)
        attrFlags = FLD_SET_DRF(OS32, _ATTR, _PHYSICALITY, _CONTIGUOUS,
                                attrFlags);
    else
        attrFlags = FLD_SET_DRF(OS32, _ATTR, _PHYSICALITY, _NONCONTIGUOUS,
                                attrFlags);

    switch(m_format)
    {
        case Format::Pitch:
            attrFlags = FLD_SET_DRF(OS32, _ATTR, _FORMAT, _PITCH, attrFlags);
            break;
        case Format::Swizzled:
            attrFlags = FLD_SET_DRF(OS32, _ATTR, _FORMAT, _SWIZZLED,
                                    attrFlags);
            break;
        case Format::BlockLinear:
            attrFlags = FLD_SET_DRF(OS32, _ATTR, _FORMAT, _BLOCK_LINEAR,
                                    attrFlags);
            break;
        case Format::RopCompression:
            attrFlags = FLD_SET_DRF(OS32, _ATTR, _COMPR, _ANY, attrFlags);
            break;
        case Format::PostL2Compression:
            attrFlags = FLD_SET_DRF(OS32, _ATTR, _COMPR, _PLC_ANY, attrFlags);
    }

    switch(m_depth)
    {
        case Depth::Bit8:
            attrFlags = FLD_SET_DRF(OS32, _ATTR, _DEPTH, _8, attrFlags);
            break;
        case Depth::Bit16:
            attrFlags = FLD_SET_DRF(OS32, _ATTR, _DEPTH, _16, attrFlags);
            break;
        case Depth::Bit24:
            attrFlags = FLD_SET_DRF(OS32, _ATTR, _DEPTH, _24, attrFlags);
            break;
        case Depth::Bit32:
            attrFlags = FLD_SET_DRF(OS32, _ATTR, _DEPTH, _32, attrFlags);
            break;
        case Depth::Bit64:
            attrFlags = FLD_SET_DRF(OS32, _ATTR, _DEPTH, _64, attrFlags);
            break;
        case Depth::Bit128:
            attrFlags = FLD_SET_DRF(OS32, _ATTR, _DEPTH, _128, attrFlags);
            break;
    }

    switch(m_pageSize)
    {
        case PageSize::Small:
            attrFlags = FLD_SET_DRF(OS32, _ATTR, _PAGE_SIZE, _4KB, attrFlags);
            break;
        case PageSize::Big:
            attrFlags = FLD_SET_DRF(OS32, _ATTR, _PAGE_SIZE, _BIG, attrFlags);
            break;
        case PageSize::Huge:
        case PageSize::Huge512Mb:
            attrFlags = FLD_SET_DRF(OS32, _ATTR, _PAGE_SIZE, _HUGE, attrFlags);
            break;
        default:
            break;
    }

    return attrFlags;
}

/**
 * Generate attr2 flags for VidHeapCtrl
 */
NvU32 PhysAllocParams::getOS32Attr2Flags() const
{
    NvU32 attr2Flags = 0;
    if (m_bBlacklist)
        attr2Flags = FLD_SET_DRF(OS32, _ATTR2, _BLACKLIST, _ON, attr2Flags);
    else
        attr2Flags = FLD_SET_DRF(OS32, _ATTR2, _BLACKLIST, _OFF, attr2Flags);

    switch (m_pageSize)
    {
        case PageSize::Huge:
            attr2Flags = FLD_SET_DRF(OS32, _ATTR2, _PAGE_SIZE_HUGE, _2MB,
                                     attr2Flags);
            break;
        case PageSize::Huge512Mb:
            attr2Flags = FLD_SET_DRF(OS32, _ATTR2, _PAGE_SIZE_HUGE, _512MB,
                                     attr2Flags);
            break;
        default:
            break;
    }

    if (m_bUserReadOnly)
        attr2Flags = FLD_SET_DRF(OS32, _ATTR2, _PROTECTION_USER, _READ_ONLY,
                                 attr2Flags);

    if (m_bDeviceReadOnly)
        attr2Flags = FLD_SET_DRF(OS32, _ATTR2, _PROTECTION_DEVICE, _READ_ONLY,
                                 attr2Flags);

    switch(m_protection)
    {
        case MemoryProtection::Default:
            attr2Flags = FLD_SET_DRF(OS32, _ATTR2, _MEMORY_PROTECTION, _DEFAULT,
                                     attr2Flags);
            break;
        case MemoryProtection::Protected:
            attr2Flags = FLD_SET_DRF(OS32, _ATTR2, _MEMORY_PROTECTION, _PROTECTED,
                                     attr2Flags);
            break;
        case MemoryProtection::Unprotected:
            attr2Flags = FLD_SET_DRF(OS32, _ATTR2, _MEMORY_PROTECTION, _UNPROTECTED,
                                     attr2Flags);
            break;
        default:
            break;
    }

    if (m_location == PhysLocation::EgmMem)
    {
        attr2Flags = FLD_SET_DRF(OS32, _ATTR2, _USE_EGM, _TRUE, attr2Flags);
    }

    if (m_bGpuCaching)
    {
        attr2Flags =  FLD_SET_DRF(OS32, _ATTR2, _GPU_CACHEABLE, _YES, attr2Flags); 
    }

    return attr2Flags;
}

/**
 * Generate alloc flags for VidHeapCtrl
 */
NvU32 PhysAllocParams::getOS32AllocFlags() const
{
    NvU32 allocFlags = 0;

    if (m_bFixedAddress)
    {
        allocFlags |= NVOS32_ALLOC_FLAGS_FIXED_ADDRESS_ALLOCATE;
    }

    return allocFlags;
}

/**
 * Get the OS32 allocation type
 */
NvU32 PhysAllocParams::getOS32Type() const
{
    return (NvU32)m_type;
}

/**
 * Get the number of bytes per pixel for the allocation
 */
NvU32 PhysAllocParams::getBytesPP() const
{
    return (NvU32)m_depth;
}

/**
 * Get offset to be used with fixed address mode
 */
NvU64 PhysAllocParams::getOffset() const
{
    return m_offset;
}

/**
 * Get locations for physically allocated memory
 */
NvU32 PhysAllocParams::getLocation() const
{
    return m_location;
}

// CpuMappingParams /////////////////////////////////////////////////////////
/**
 * Default CPU mapping params
 */
CpuMappingParams::CpuMappingParams()
    : m_redirection(Redirection::Default)
    , m_access(Access::ReadWrite)
{
}

/**
 * Set mapping redirection
 */
CpuMappingParams& CpuMappingParams::setRedirection(Redirection::Enum redirection)
{
    m_redirection = redirection;
    return *this;
}

/**
 * Set mapping access
 */
CpuMappingParams& CpuMappingParams::setAccess(Access::Enum access)
{
    m_access = access;
    return *this;
}

/**
 * Generate flags for mapping
 */
NvU32 CpuMappingParams::getOS33Flags() const
{
    NvU32 flags = 0;

    switch(m_redirection)
    {
        case Redirection::Default:
            flags = FLD_SET_DRF(OS33, _FLAGS, _MAPPING, _DEFAULT, flags);
            break;
        case Redirection::Direct:
            flags = FLD_SET_DRF(OS33, _FLAGS, _MAPPING, _DIRECT, flags);
            break;
        case Redirection::Reflected:
            flags = FLD_SET_DRF(OS33, _FLAGS, _MAPPING, _REFLECTED, flags);
            break;
    }

    switch(m_access)
    {
        case Access::ReadWrite:
            flags = FLD_SET_DRF(OS33, _FLAGS, _ACCESS, _READ_WRITE, flags);
            break;
        case Access::ReadOnly:
            flags = FLD_SET_DRF(OS33, _FLAGS, _ACCESS, _READ_ONLY, flags);
            break;
        case Access::WriteOnly:
            flags = FLD_SET_DRF(OS33, _FLAGS, _ACCESS, _WRITE_ONLY, flags);
            break;
    }

    return flags;
}

// VirtAllocParams //////////////////////////////////////////////////////////

VirtAllocParams::VirtAllocParams()
    : m_bSparse(false)
    , m_pageSize(PageSize::Default)
{
}

/**
 * Set kernel mapping
 */
VirtAllocParams& VirtAllocParams::setSparse(bool bSparse)
{
    m_bSparse = bSparse;
    return *this;
}

/**
 * Set pageSize of the virtual allocation
 */
VirtAllocParams& VirtAllocParams::setPageSize(PageSize::Enum pageSize)
{
    m_pageSize = pageSize;
    return *this;
}

/**
 * Generate alloc flags for VidHeapCtrl
 */
NvU32 VirtAllocParams::getOS32AllocFlags() const
{
    NvU32 flags = NVOS32_ALLOC_FLAGS_VIRTUAL;
    if (m_bSparse)
    {
        flags |= NVOS32_ALLOC_FLAGS_SPARSE;
    }
    return flags;
}

/**
 * Generate attr flags for VidHeapCtrl
 */
NvU32 VirtAllocParams::getOS32AttrFlags() const
{
    NvU32 attrFlags = NVOS32_ATTR_NONE;

    switch (m_pageSize)
    {
        case PageSize::Small:
            attrFlags = FLD_SET_DRF(OS32, _ATTR, _PAGE_SIZE, _4KB, attrFlags);
            break;
        case PageSize::Big:
            attrFlags = FLD_SET_DRF(OS32, _ATTR, _PAGE_SIZE, _BIG, attrFlags);
            break;
        case PageSize::Huge:
        case PageSize::Huge512Mb:
            attrFlags = FLD_SET_DRF(OS32, _ATTR, _PAGE_SIZE, _HUGE, attrFlags);
            break;
        default:
            break;
    }

    return attrFlags;
}

/**
 * Generate attr2 flags for the VidHeapCtrl
 */
NvU32 VirtAllocParams::getOS32Attr2Flags() const
{
    NvU32 attr2Flags = NVOS32_ATTR2_NONE;

    switch (m_pageSize)
    {
        case PageSize::Huge:
            attr2Flags = FLD_SET_DRF(OS32, _ATTR2, _PAGE_SIZE_HUGE, _2MB,
                                     attr2Flags);
            break;
        case PageSize::Huge512Mb:
            attr2Flags = FLD_SET_DRF(OS32, _ATTR2, _PAGE_SIZE_HUGE, _512MB,
                                     attr2Flags);
            break;
        default:
            break;
    }

    return attr2Flags;
}

/**
 * Get the OS32 allocation type
 */
NvU32 VirtAllocParams::getOS32Type() const
{
    return (NvU32)Type::Image;
}

// GpuMappingParams /////////////////////////////////////////////////////////
/**
 * Default GPU mapping params
 */
GpuMappingParams::GpuMappingParams()
    : m_access(Access::ReadWrite)
    , m_bKernelMapping(false)
    , m_bSnoopCpuCache(true)
    , m_bEnableLoopbackMode(false)
    , m_bTlbLockEnable(false)
{
}

/**
 * Set mapping access
 */
GpuMappingParams& GpuMappingParams::setAccess(Access::Enum access)
{
    m_access = access;
    return *this;
}

/**
 * Set kernel mapping
 */
GpuMappingParams& GpuMappingParams::setKernelMapping(bool bKernelMapping)
{
    m_bKernelMapping = bKernelMapping;
    return *this;
}

/**
 * Enable Peer mapping flag
 */
GpuMappingParams& GpuMappingParams::setLoopbackFlags(bool bEnableLoopbackMode)
{
    m_bEnableLoopbackMode = bEnableLoopbackMode;
    return *this;
}

/**
 * Set tlbLock mapping flag
 */
GpuMappingParams& GpuMappingParams::setTlbLock(bool bTlbLockEnable)
{
    m_bTlbLockEnable = bTlbLockEnable;
    return *this;
}


/**
 * Generate flags for virtual mapping
 */
NvU32 GpuMappingParams::getOS46Flags() const
{
    NvU32 flags = 0;

    switch(m_access)
    {
        case Access::ReadWrite:
            flags = FLD_SET_DRF(OS46, _FLAGS, _ACCESS, _READ_WRITE, flags);
            break;
        case Access::ReadOnly:
            flags = FLD_SET_DRF(OS46, _FLAGS, _ACCESS, _READ_ONLY, flags);
            break;
        case Access::WriteOnly:
            flags = FLD_SET_DRF(OS46, _FLAGS, _ACCESS, _WRITE_ONLY, flags);
            break;
    }

    if (m_bKernelMapping)
    {
        flags = FLD_SET_DRF(OS46, _FLAGS, _KERNEL_MAPPING, _ENABLE, flags);
    }
    else
    {
        flags = FLD_SET_DRF(OS46, _FLAGS, _KERNEL_MAPPING, _NONE, flags);
    }

    if (m_bSnoopCpuCache)
    {
        flags = FLD_SET_DRF(OS46, _FLAGS, _CACHE_SNOOP, _ENABLE, flags);
    }
    else
    {
        flags = FLD_SET_DRF(OS46, _FLAGS, _CACHE_SNOOP, _DISABLE, flags);
    }

    if (m_bEnableLoopbackMode)
    {
        flags = FLD_SET_DRF(OS46, _FLAGS, _P2P_ENABLE, _NOSLI, flags);
    }

    if (m_bTlbLockEnable)
    {
        flags = FLD_SET_DRF(OS46, _FLAGS, _TLB_LOCK, _ENABLE, flags);
    }

    return flags;
}

// FlaPhysAllocParams //////////////////////////////////////////////////////////
/**
 * Default FLA physical allocation parameters
 */
FlaPhysAllocParams::FlaPhysAllocParams()
    : m_type(Type::Image)
    , m_location(PhysLocation::VidMem)
    , m_bContiguous(true)
    , m_pageSize(PageSize::Big)
{
}

/**
 * Set pageSize of the physical allocation
 */
FlaPhysAllocParams& FlaPhysAllocParams::setPageSize(PageSize::Enum pageSize)
{
    m_pageSize = pageSize;
    return *this;
}

/** 
 * Set Export Client for FLA Memory
 */
FlaPhysAllocParams& FlaPhysAllocParams::setExportClient(NvHandle hExportClient)
{
    m_hExportClient = hExportClient;
    return *this;
}

/** 
 * Set Export Memory for FLA Memory
 */
FlaPhysAllocParams& FlaPhysAllocParams::setExportMemory(NvHandle hExportMemory)
{
    m_hExportMemory = hExportMemory;
    return *this;
}

/** 
 * Set Export Subdevice for FLA Memory
 */
FlaPhysAllocParams& FlaPhysAllocParams::setExportSubdevice(NvHandle hExportSubdevice)
{
    m_hExportSubdevice = hExportSubdevice;
    return *this;
}

/**
 * Generate attr flags for VidHeapCtrl
 */
NvU32 FlaPhysAllocParams::getOS32AttrFlags() const
{
    NvU32 attrFlags = 0;
    switch (m_location)
    {
        case PhysLocation::VidMem:
            attrFlags = FLD_SET_DRF(OS32, _ATTR, _LOCATION, _VIDMEM,
                                    attrFlags);
            break;
        default:
            break;
    }

    if (m_bContiguous)
        attrFlags = FLD_SET_DRF(OS32, _ATTR, _PHYSICALITY, _CONTIGUOUS,
                                attrFlags);
    else
        attrFlags = FLD_SET_DRF(OS32, _ATTR, _PHYSICALITY, _NONCONTIGUOUS,
                                attrFlags);

    switch(m_pageSize)
    {
        case PageSize::Small:
            attrFlags = FLD_SET_DRF(OS32, _ATTR, _PAGE_SIZE, _4KB, attrFlags);
            break;
        case PageSize::Big:
            attrFlags = FLD_SET_DRF(OS32, _ATTR, _PAGE_SIZE, _BIG, attrFlags);
            break;
        case PageSize::Huge:
        case PageSize::Huge512Mb:
            attrFlags = FLD_SET_DRF(OS32, _ATTR, _PAGE_SIZE, _HUGE, attrFlags);
            break;
        default:
            break;
    }

    return attrFlags;
}

/**
 * Generate attr2 flags for VidHeapCtrl
 */
NvU32 FlaPhysAllocParams::getOS32Attr2Flags() const
{
    NvU32 attr2Flags = 0;
    switch (m_pageSize)
    {
        case PageSize::Huge:
            attr2Flags = FLD_SET_DRF(OS32, _ATTR2, _PAGE_SIZE_HUGE, _2MB,
                                     attr2Flags);
            break;
        case PageSize::Huge512Mb:
            attr2Flags = FLD_SET_DRF(OS32, _ATTR2, _PAGE_SIZE_HUGE, _512MB,
                                     attr2Flags);
            break;
        default:
            break;
    }

    return attr2Flags;
}


/**
 * Get the OS32 allocation type
 */
NvU32 FlaPhysAllocParams::getOS32Type() const
{
    return (NvU32)m_type;
}

/**
 * Get locations for physically allocated memory
 */
NvU32 FlaPhysAllocParams::getLocation() const
{
    return m_location;
}

/**
 * Generate alloc flags for NvRmAlloc
 */
NvU32 FlaPhysAllocParams::getOS02AllocFlags() const 
{
    NvU32 allocFlags = 0;

    if (m_bContiguous)
    {
        allocFlags |= NVOS02_FLAGS_PHYSICALITY_CONTIGUOUS;
    }

    return allocFlags;
}

/** 
 * Get Export Client for FLA Memory
 */
NvHandle FlaPhysAllocParams::getExportClient() const
{
    return m_hExportClient;
}

/** 
 * Get Export Memory for FLA Memory
 */
NvHandle FlaPhysAllocParams::getExportMemory() const
{
    return m_hExportMemory;
}

/** 
 * Get Export Subdevice for FLA Memory
 */
NvHandle FlaPhysAllocParams::getExportSubdevice() const
{
    return m_hExportSubdevice;
}

// FabricAllocParams //////////////////////////////////////////////////////////
/**
 * Set alignment for the fabric memory allocation
 */
FabricAllocParams& FabricAllocParams::setAlignment(NvU64 alignment)
{
    m_alignment = alignment;
    return *this;
}

/**
 * Set alloc size for the fabric memory allocation
 */
FabricAllocParams& FabricAllocParams::setAllocSize(NvU64 allocSize)
{
    m_allocSize = allocSize;
    return *this;
}

/**
 * Set page size for the fabric memory allocation
 */
FabricAllocParams& FabricAllocParams::setPageSize(NvU32 pageSize)
{
    m_pageSize = pageSize;
    return *this;
}

/**
 * Set alloc flags for the fabric memory allocation
 */
FabricAllocParams& FabricAllocParams::setAllocFlags(NvU32 allocFlags)
{
    m_allocFlags = allocFlags;
    return *this;
}

/**
 * Set physical video memory handle for the fabric memory allocation
 */
FabricAllocParams& FabricAllocParams::setVidmemHandle(NvHandle hVidMem)
{
    m_hVidMem = hVidMem;
    return *this;
}

/**
 * Set offset into the physical video memory for the fabric memory allocation
 */
FabricAllocParams& FabricAllocParams::setVidmemOffset(NvU64 vidmemOffset)
{
    m_vidmemOffset = vidmemOffset;
    return *this;
}

/**
 * Set the contiguity of the physical video memory allocation
 */
FabricAllocParams& FabricAllocParams::setVidmemContig(bool bVidmemContig)
{
    m_bVidmemContig = bVidmemContig;
    return *this;
}

/**
 * Set the format of the physical video memory allocation
 */
FabricAllocParams& FabricAllocParams::setVidmemFormat(Format::Enum format)
{
    m_vidmemFormat = format;
    return *this;
}

/**
 * Get alignment for the fabric memory allocation
 */
NvU64 FabricAllocParams::getAlignment() const
{
    return m_alignment;
}

/**
 * Get alloc size for the fabric memory allocation
 */
NvU64 FabricAllocParams::getAllocSize() const
{
    return m_allocSize;
}

/**
 * Get page size for the fabric memory allocation
 */
NvU32 FabricAllocParams::getPageSize() const
{
    return m_pageSize;
}

/**
 * Get alloc flags for the fabric memory allocation
 */
NvU32 FabricAllocParams::getAllocFlags() const
{
    return m_allocFlags;
}

/**
 * Get physical video memory handle for the fabric memory allocation
 */
NvHandle FabricAllocParams::getVidmemHandle() const
{
    return m_hVidMem;
}

/**
 * Get offset into the physical video memory for the fabric memory allocation
 */
NvU64 FabricAllocParams::getVidmemOffset() const
{
    return m_vidmemOffset;
}

/**
 * Get the contiguity of the physical video memory allocation
 */
bool FabricAllocParams::getVidmemContig() const
{
    return m_bVidmemContig;
}

/**
 * Get the format of the physical video memory allocation
 */
Format::Enum FabricAllocParams::getVidmemFormat() const
{
    return m_vidmemFormat;
}

#define PRINT_ENUM(en) case en: return os << #en;

::std::ostream& MemoryHelper::PhysLocation::operator<<(::std::ostream &os, const Enum &e)
{
    switch(e)
    {
        PRINT_ENUM(VidMem);
        PRINT_ENUM(SysMem);
        PRINT_ENUM(EgmMem);
    }
    return os << "Unknown Aperture";
}

::std::ostream& MemoryHelper::CpuCaching::operator<<(::std::ostream &os, const Enum &e)
{
    switch(e)
    {
        PRINT_ENUM(Uncached)
        PRINT_ENUM(Cached)
        PRINT_ENUM(WriteCombine)
        PRINT_ENUM(WriteThrough)
        PRINT_ENUM(WriteProtect)
        PRINT_ENUM(WriteBack)
    }
    return os << "Unknown Cache Attrib";
}
::std::ostream& MemoryHelper::Type::operator<<(::std::ostream &os, const Enum &e)
{
    switch(e)
    {
        PRINT_ENUM(Image)
        PRINT_ENUM(Depth)
        PRINT_ENUM(Texture)
        PRINT_ENUM(Video)
        PRINT_ENUM(Font)
        PRINT_ENUM(Cursor)
        PRINT_ENUM(Dma)
        PRINT_ENUM(Instance)
        PRINT_ENUM(Primary)
        PRINT_ENUM(Zcull)
        PRINT_ENUM(ShaderProgram)
        PRINT_ENUM(OwnerRm)
        PRINT_ENUM(Notifier)
        PRINT_ENUM(Stencil)
        PRINT_ENUM(Max)
    }
    return os << "Unknown Type";
}

::std::ostream& MemoryHelper::Redirection::operator<<(::std::ostream &os, const Enum &e)
{
    switch(e)
    {
        PRINT_ENUM(Default)
        PRINT_ENUM(Direct)
        PRINT_ENUM(Reflected)
    }
    return os << "Unknown Redirection";
}

::std::ostream& MemoryHelper::Access::operator<<(::std::ostream &os, const Enum &e)
{
    switch(e)
    {
        PRINT_ENUM(ReadWrite)
        PRINT_ENUM(ReadOnly)
        PRINT_ENUM(WriteOnly)
    }
    return os << "Unknown Access";
}

::std::ostream& MemoryHelper::Format::operator<<(::std::ostream &os, const Enum &e)
{
    switch(e)
    {
        PRINT_ENUM(Pitch)
        PRINT_ENUM(Swizzled)
        PRINT_ENUM(BlockLinear)
        PRINT_ENUM(RopCompression)
        PRINT_ENUM(PostL2Compression)
    }
    return os << "Unknown Format";
}

::std::ostream& MemoryHelper::Depth::operator<<(::std::ostream &os, const Enum &e)
{
    switch(e)
    {
        // Bit8 and Unknown have same value
        case Bit8: return os << "Bit8/Unknown";
        PRINT_ENUM(Bit16)
        PRINT_ENUM(Bit24)
        PRINT_ENUM(Bit32)
        PRINT_ENUM(Bit64)
        PRINT_ENUM(Bit128)
    }
    return os << "Unknown Format";
}

::std::ostream& MemoryHelper::PageSize::operator<<(::std::ostream &os, const Enum &e)
{
    switch(e)
    {
        PRINT_ENUM(Default)
        PRINT_ENUM(Small)
        PRINT_ENUM(Big)
        PRINT_ENUM(Huge)
        PRINT_ENUM(Huge512Mb)
    }
    return os << "Unknown Format";
}

::std::ostream& MemoryHelper::MemoryProtection::operator<<(::std::ostream &os, const Enum &e)
{
    switch(e)
    {
        PRINT_ENUM(Default)
        PRINT_ENUM(Protected)
        PRINT_ENUM(Unprotected)
    }
    return os << "Unknown Format";
}

#undef PRINT_ENUM

void MemoryHelper::HexDump(const ILogger& log, NvU8* buffer, NvU16 bytes, HexDumpMode::Enum mode, NvU16 bytesShow)
{
    std::ostringstream oss;
    NvU16 i = 0, j = 0;

    if (bytesShow == 0 || bytesShow > bytes)
        bytesShow = bytes;

    switch(mode)
    {
        case HexDumpMode::Byte:
            oss << "           0  1  2  3  4  5  6  7  8  9  a  b  c  d  e  f" << std::endl;
            break;
        case HexDumpMode::Word:
            oss << "          0    2    4    6    8    a    c    e" << std::endl;
            break;
        case HexDumpMode::Dword:
            oss << "          0        4        8        c" << std::endl;
            break;
        case HexDumpMode::Qword:
            oss << "          0       -        a       -" << std::endl;
            break;
        default:
            return;
    }

    while (i < bytesShow)
    {
        oss << std::setw(8) << std::setfill('0') << i << "  ";
        NvU16 rounds;

        switch(mode)
        {
            case HexDumpMode::Byte: rounds = 16; break;
            case HexDumpMode::Word: rounds = 8; break;
            case HexDumpMode::Dword: rounds = 4; break;
            case HexDumpMode::Qword: rounds = 2; break;
            default: return;
        }

        for (j = 0; j < rounds; ++j)
        {
            if (i+j < bytesShow)
            {
                switch(mode)
                {
                    case HexDumpMode::Byte:
                        oss << std::hex
                            << std::setw(mode>>2)
                            << std::setfill('0')
                            << (int)buffer[i+j] << " ";
                        break;
                    case HexDumpMode::Word:
                        oss << std::hex
                            << std::setw(mode>>2)
                            << std::setfill('0')
                            << *(NvU16*)(&buffer[i+(j<<1)]) << " ";
                        break;
                    case HexDumpMode::Dword:
                        oss << std::hex
                            << std::setw(mode>>2)
                            << std::setfill('0')
                            << *(NvU32*)(&buffer[i+(j<<2)]) << " ";
                        break;
                    case HexDumpMode::Qword:
                        oss << std::hex
                            << std::setw(mode>>2)
                            << std::setfill('0')
                            << *(NvU64*)(&buffer[i+(j<<3)]) << " ";
                        break;
                    default:
                        return;
                }
            }
            else
            {
                oss << "   ";
            }
        }

        oss << " |";

        for (j = 0; j < 16; ++j)
        {
            char c = buffer[i+j];
            c = !isprint(c) ? '.' : c;

            if (i+j < bytesShow)
                oss << c;
        }
        i += 16;
        oss << "|" << std::endl;
    }

    log.write(oss.str());
}
