/**
 * @file common.h
 * @brief Common structures shared among litters
 * @author Kun Fang (kfang@nvidia.com)
 * @date Mar. 22, 2016
 * @version 1.0
 */

#ifndef COMMON_H
#define COMMON_H

#if !(defined NV_LDDM) && !(defined NV_UNIX) && !(__riscv)
    #include <assert.h>
    #define AMAP_ASSERT(x) assert(x)
#endif

#if defined(__riscv)
    #include "nvtypes.h"
    typedef NvS32 int32_t;
    typedef NvU32 uint32_t;
    typedef NvS64 int64_t;
    typedef NvU64 uint64_t;
    typedef NvU16 uint16_t;
    typedef NvU8  uint8_t;

    #define AMAPLIB_INLINE inline 

    #define PRINTF(...)
    #define PRINTF_ERROR(...)
    #undef AMAP_ASSERT
    #define AMAP_ASSERT(x)
#elif ((defined _MSC_VER) || (defined XP_WIN)) && (!defined SRT_BUILD)

    typedef __int32 int32_t;
    typedef unsigned __int32 uint32_t;
    typedef __int64 int64_t;
    typedef unsigned __int64 uint64_t;
    typedef unsigned short uint16_t;
    typedef unsigned char uint8_t;

    #define AMAPLIB_INLINE __forceinline 

    #if (defined NV_LDDM)
        #include "utils\nvprintf.h"
        #include "utils\nvassert.h"

        #define PRINTF(fmt, ...) NV_PRINTF(LEVEL_INFO, fmt, ##__VA_ARGS__)
        #define PRINTF_ERROR(fmt, ...) NV_PRINTF(LEVEL_ERROR, fmt, ##__VA_ARGS__)
        #undef AMAP_ASSERT
        #define AMAP_ASSERT(x) NV_ASSERT(x)
    #elif (defined AMAP_TESTBENCH)
        //#include <stdint.h>
        #include <stdio.h>
        #define PRINTF printf
        #define PRINTF_ERROR printf
    #else
        #define PRINTF(...)
        #define PRINTF_ERROR(...)
    #endif
/**
 * define used for HW AMAPLib and Perfsim
 */
#elif (defined AMAP_TESTBENCH) || (defined USE_LOCAL_AMAPLIB)
    #include <stdint.h>
    #include <stdio.h>
    #ifndef PRINTF
        #define PRINTF printf
    #endif
    #ifndef PRIx64
        #define PRIx64 "I64x"
    #endif
    #define PRINTF_ERROR printf
    #define AMAPLIB_INLINE inline 
    
/**
 * define used for SRT test
 */
#elif (defined SRT_BUILD)
    #include <stdint.h>
    #include <stdio.h>
    #define AMAPLIB_INLINE inline 
    #if (defined NV_LDDM) ||(defined NV_UNIX)
        #include "utils/nvprintf.h"
        #include "utils/nvassert.h"

        #define PRINTF(fmt, ...) NV_PRINTF(LEVEL_INFO, fmt, ##__VA_ARGS__)
        #define PRINTF_ERROR(fmt, ...) NV_PRINTF(LEVEL_ERROR, fmt, ##__VA_ARGS__)
        #undef AMAP_ASSERT
        #define AMAP_ASSERT(x) NV_ASSERT(x)
    #else
        #define PRINTF printf
        #define PRINTF_ERROR printf
    #endif
/**
 * define used by MODS
 */
#elif (defined NV_MODS)
    #include <stdint.h>
    #ifndef MATS_STANDALONE
        //mods build
        #include "core/include/modsdrv.h"
        #define PRINTF(fmt, ...) ModsDrvPrintf(PRI_DEBUG, fmt, ##__VA_ARGS__)
        #define PRINTF_ERROR PRINTF
    #else
        //standalone mats build
        enum PrintLevel { priNone, priDebug, priLow, priNormal, priHigh};
        uint32_t Printf (int32_t priority, const char * format, ...);
        #define PRINTF(fmt, ...)  Printf(priDebug, fmt, ##__VA_ARGS__)
        #define PRINTF_ERROR PRINTF
    #endif
    #define AMAPLIB_INLINE inline 
	
/**
 * define used by vGPU plugin
 */
#elif (defined VMIOP_BUILD)
    #include "vmiop-log.h"
    #define AMAPLIB_INLINE inline
    #define PRINTF(fmt, ...) vmiop_debug_printf(vmiop_log_debug, fmt, ##__VA_ARGS__)
    #define PRINTF_ERROR(fmt, ...) vmiop_error(fmt, ##__VA_ARGS__)
    #define AMAP_ASSERT(x) vmiop_assert_return(x, vmiop_error_inval)

/**
 * define used by Unix kernel mode driver.
 */
#elif (defined NV_UNIX && (!defined SRT_BUILD))
    #include "nvstdint.h"

    //
    // For PowerPC, weak symbols gets created as a section under seperate groups.
    // Now, when the objcopy attempts to trim the debug symbols, then the debug 
    // binary doesnt copy the groups for the weak symbols. It just copies the 
    // internal sections for those groups. So, it results into following error:
    // "no group info for section .text._ZN6....."
    // The inline functions are getting organised as seperate groups. Hence  
    // disabling inline functions on PowerPc Debug builds.
    //
    #if (defined DEBUG) && (defined NVCPU_FAMILY_PPC)
        #define AMAPLIB_INLINE 
    #else
        #define AMAPLIB_INLINE inline
    #endif

    #if (defined DEBUG) || (defined DEVELOP)
        #include "utils/nvprintf.h"
        #include "utils/nvassert.h"

        #define PRINTF(fmt, ...) NV_PRINTF(LEVEL_INFO, fmt, ##__VA_ARGS__)
        #define PRINTF_ERROR(fmt, ...) NV_PRINTF(LEVEL_ERROR, fmt, ##__VA_ARGS__)
        #define AMAP_ASSERT(x) NV_ASSERT(x)
    #else
        //
        // Ensure that prints and asserts are disabled on release builds.
        // NV_PRINTF() macro in nvprintf.h disables print on release builds,
        // but it goes ahead and enables NvLog on release builds. NvLog
        // requires RM precompiled header files to be added in this header
        // file. On adding RM precompiled header files into this header file,
        // the C++ compiler complains hundreds of errors about typecasting
        // not correctly done in the RM header files. C Compiler used for RM
        // compilation does implicit typecasting and hence no errors were
        // reported till now on RM builds, but the C++ compiler requires
        // explicit typecasting. This requires elaborate cleanup of most of
        // the RM header files and also RM's generated header files.
        // Moreover, all those header files are missing the extern "C" 
        // declaration block and hence C++ compiler goes ahead and mangles
        // the RM function names and later on linking time, the compiler does
        // not find function with that mangled name.
        //
        #define PRINTF(fmt, ...)
        #define PRINTF_ERROR(fmt, ...)
        #define AMAP_ASSERT(x)
    #endif

#endif

#define AMAP_ERROR_TAG "[AMAP lib error] "
#define AMAP_INFO_TAG "[AMAP lib] "

#ifndef NV_ALIGN_DOWN
#define NV_ALIGN_DOWN(v, gran)      ((v) & ~((gran) - 1))
#endif

#ifndef NV_ALIGN_UP
#define NV_ALIGN_UP(v, gran)        (((v) + ((gran) - 1)) & ~((gran)-1))
#endif


#define CEILING_POS(X) ((X-(int)(X)) > 0 ? (int)(X+1) : (int)(X))
#define CEILING(X) ( ((X) > 0) ? CEILING_POS(X) : (int)(X) )
#define CEILING_DIV(x,y) (((x) + (y) - 1) / (y))
#define FLOOR(X) ( ((X) > 0) ? int(X) : int(X)-1 )
#define MOD(x, y) (int(x) % int(y))
#define FLOOR_DIV(x,y) ((MOD(x, y) == 0) ? CEILING_DIV(x,y) : (CEILING_DIV(x,y) - 1))

#define PAGESIZE_TRC 64 * 1024 //64k page size
#define GOBSIZE 512
#define NUMGOBS PAGESIZE_TRC/GOBSIZE

#ifdef USE_LOCAL_AMAPLIB
namespace AMAPLIB_HW {
#endif

/**
 * @brief specify supported LITTER name by AMAP Library
 */
enum AmapLitter {
    LITTER_GMLIT4,
    LITTER_GPLIT3,
    LITTER_GPLIT4,
    LITTER_GVLIT1,
    LITTER_GVLIT3,
    LITTER_GVLIT5,
    LITTER_TULIT2,
    LITTER_TULIT1 = LITTER_TULIT2,
    LITTER_GALIT1,
    LITTER_GALIT2,
    LITTER_GALIT5,
    LITTER_GALIT6,
    LITTER_ADLIT5,
    LITTER_GLIT1,
	LITTER_GHLIT1,
    LITTER_GBLIT1,
#ifdef USE_MEMSYS
    LITTER_PERFSIM,
    LITTER_EXP0,
    LITTER_EXP1,
    LITTER_EXP2,
#endif
    LITTER_INVALID = ~0
};

/**
 * @brief specify current version of AMAP Library
 */
enum AmapVersion {
    AMAP_V1,
    AMAP_INVALID_VERSION = ~0
};

/**
 * @brief specify supported PTE Kind by AMAP Library
 */
enum AmapPteKind {
    PTE_KIND_PITCH,                 /**< pitchlinear kind  */
    PTE_KIND_BLOCKLINEAR_GENERIC,   /**< blocklinear generic kind */
    PTE_KIND_BLOCKLINEAR_Z64,       /**< blocklinear z64 kind */
    PTE_KIND_PITCH_NO_SWIZZLE,      /**< pitchlinear no swizzle kind */
    PTE_KIND_INVALID,               /**< sparse texture kind though the name is very misleading */
    PTE_KIND_NOTVALID = ~0
};

/**
 * @brief specify supported Aperture by AMAP Library
 */
enum AmapAperture {
    APERTURE_LOCAL,         /**< vidmem aperture */
    APERTURE_PEER,          /**< peer vidmem aperature */
    APERTURE_SYSTEM,        /**< sysmem aperture */
    APERTURE_INVALID = ~0
};

/**
 * @brief specify supported virtual page size by AMAP Library
 */
enum AmapPageSize {
    PAGESIZE_4K,                /**< 4KB page size */
    PAGESIZE_64K,               /**< 64KB page size */
    PAGESIZE_128K,              /**< 128KB page size */
    PAGESIZE_2M = PAGESIZE_128K, /**< 2MB page size same to 128KB page size support */
    PAGESIZE_512M,
    PAGESIZE_INVALID = ~0
};

/**
* @brief specify supported SMC partition size for L2 to use
*/
enum AmapSMCSize {
    SIZE_FULL_GPU,
    SIZE_HALF_GPU,
    SIZE_QUARTER_GPU,
    SIZE_ONE_EIGHTH_GPU,
    SIZE_INVALID = ~0
};

#ifdef USE_LOCAL_AMAPLIB
}
#endif
#endif
