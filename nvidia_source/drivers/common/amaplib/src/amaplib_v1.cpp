#include "common.h"
#include "gmlit4.h"
#include "gplit3.h"
#include "gplit4.h"
#include "gvlit1.h"
#include "gvlit5.h"
#include "tulit2.h"
#include "galit1.h"
#include "galit2.h"
#include "galit5.h"
#include "adlit5.h"
#include "ghlit1.h"
#include "gblit1.h"
#ifdef USE_MEMSYS
#include "tulit3.h"
#include "exp0.h"
#include "exp1.h"
#include "exp2.h"
#endif
#ifdef ENABLE_AMAP_LIB
#include "amap_v1f.h"
#else
#include "amap_v1.h"
#endif

// Use NvPort if available
#if defined(PORT_IS_KERNEL_BUILD)
#include "nvport/nvport.h"
#else
#include <stdlib.h>
#define NV_OK                               0x00000000
#define NV_ERR_GENERIC                      0x0000FFFF
#define portMemAllocNonPaged malloc
#define portMemFree          free
#endif

uint32_t nv_amap_malloc(void **ppAddress, unsigned int size)
{
    *ppAddress = portMemAllocNonPaged(size);
    return (*ppAddress == NULL) ? NV_ERR_GENERIC : NV_OK;
}

void nv_amap_free(void *pAddress)
{
    portMemFree(pAddress);
}

//uint32_t test = 0;

#ifdef USE_LOCAL_AMAPLIB
namespace AMAPLIB_HW {
#endif

static int partition_change_count = 100;
static int SMC_change_count = 100;

typedef struct {
    AmapLitter litter;
    union {
        gmlit4::AmapConf gmlit4;
        gplit3::AmapConf gplit3;
        gplit4::AmapConf gplit4;
        gvlit1::AmapConf gvlit1;
        gvlit5::AmapConf gvlit5;
        tulit2::AmapConf tulit2;
        galit1::AmapConf galit1;
        galit2::AmapConf galit2;
		galit5::AmapConf galit5;
		adlit5::AmapConf adlit5;
		ghlit1::AmapConf ghlit1;
        gblit1::AmapConf gblit1;
#ifdef USE_MEMSYS
        tulit3::AmapConf tulit3;
        exp0::AmapConf exp0;
        exp1::AmapConf exp1;
        exp2::AmapConf exp2;
#endif
    };
} AmapConfV1;

uint32_t getNumL2Sectors(const void *amapConf) {

   const AmapConfV1 *conf  = (const AmapConfV1 *)amapConf;

   switch(conf->litter) {
        case LITTER_GMLIT4: {
            const gmlit4::AmapConf *gmlit4Conf = &conf->gmlit4;
            return gmlit4Conf->numL2Sectors;
        }
        case LITTER_GPLIT3: {
            const gplit3::AmapConf *gplit3Conf = &conf->gplit3;
            return gplit3Conf->numL2Sectors;
        }
        case LITTER_GPLIT4: {
            const gplit4::AmapConf *gplit4Conf = &conf->gplit4;
            return gplit4Conf->numL2Sectors;
        }
        case LITTER_GVLIT1: {
            const gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1;
            return gvlit1Conf->numL2Sectors;
        }
        case LITTER_TULIT2: {
            const tulit2::AmapConf *tulit2Conf = &conf->tulit2;
            return tulit2Conf->numL2Sectors;
        }
        case LITTER_GVLIT5: {
            const gvlit5::AmapConf *gvlit5Conf = &conf->gvlit5; 
            return gvlit5Conf->numL2Sectors;
        }
        case LITTER_GALIT1: {
            const galit1::AmapConf *litterConf = &conf->galit1;
            return litterConf->numL2Sectors;
        }
        case LITTER_GALIT2: {
            const galit2::AmapConf *litterConf = &conf->galit2;
            return litterConf->numL2Sectors;
        }
		case LITTER_GALIT5: {
			const galit5::AmapConf *litterConf = &conf->galit5;
			return litterConf->numL2Sectors;
		}
		case LITTER_ADLIT5: {
			const adlit5::AmapConf *litterConf = &conf->adlit5;
			return litterConf->numL2Sectors;
		}
		case LITTER_GHLIT1: {
			const ghlit1::AmapConf *litterConf = &conf->ghlit1;
			return litterConf->numL2Sectors;
		}
        case LITTER_GBLIT1: {
            const gblit1::AmapConf *litterConf = &conf->gblit1;
            return litterConf->numL2Sectors;
        }
#ifdef USE_MEMSYS
        case LITTER_PERFSIM: {
            const tulit3::AmapConf *litterConf = &conf->tulit3;
            return litterConf->numL2Sectors;
        }
        case LITTER_EXP0: {
            const exp0::AmapConf *litterConf = &conf->exp0;
            return litterConf->numL2Sectors;
        }
        case LITTER_EXP1: {
            const exp1::AmapConf *litterConf = &conf->exp1;
            return litterConf->numL2Sectors;
        }
        case LITTER_EXP2: {
            const exp2::AmapConf *litterConf = &conf->exp2;
            return litterConf->numL2Sectors;
        }
#endif
        default:
            AMAP_ASSERT(0 && "Unsupported litter!");
            return 0;
   }
  return 0;
}

uint32_t getNumPartitions(const void *amapConf) {

   const AmapConfV1 *conf  = (const AmapConfV1 *)amapConf;
   switch(conf->litter) {
       case LITTER_TULIT2: {
           const tulit2::AmapConf *tulit2Conf = &conf->tulit2; 
           return tulit2Conf->numPartitions;
       }
       case LITTER_GALIT1: {
           const galit1::AmapConf *litterConf = &conf->galit1;
           return litterConf->numPartitions_configured;
       }
       case LITTER_GALIT2: {
           const galit2::AmapConf *litterConf = &conf->galit2;
           return litterConf->numPartitions_configured;
       }
	   case LITTER_GALIT5: {
		   const galit5::AmapConf *litterConf = &conf->galit5;
		   return litterConf->numPartitions_configured;
	   }
	   case LITTER_ADLIT5: {
		   const adlit5::AmapConf *litterConf = &conf->adlit5;
		   return litterConf->numPartitions_configured;
	   }
	   case LITTER_GHLIT1: {
		   const ghlit1::AmapConf *litterConf = &conf->ghlit1;
		   return litterConf->numPartitions_configured;
	   }
       case LITTER_GBLIT1: {
           const gblit1::AmapConf *litterConf = &conf->gblit1;
           return litterConf->numPartitions_configured;
       }
#ifdef USE_MEMSYS
       case LITTER_PERFSIM: {
           const tulit3::AmapConf *litterConf = &conf->tulit3;
           return litterConf->numPartitions;
       }
       case LITTER_EXP0: {
           const exp0::AmapConf *litterConf = &conf->exp0;
           return litterConf->numPartitions;
       }
       case LITTER_EXP1: {
           const exp1::AmapConf *litterConf = &conf->exp1;
           return litterConf->numPartitions;
       }
       case LITTER_EXP2: {
           const exp2::AmapConf *litterConf = &conf->exp2;
           return litterConf->numPartitions;
       }
#endif
       default:
           AMAP_ASSERT(0 && "Unsupported litter!");
           return 0;
   }
   return 0;
}

uint32_t getNumPartitionsUsed(const void *amapConf) {

   const AmapConfV1 *conf  = (const AmapConfV1 *)amapConf;
   switch(conf->litter) {
       case LITTER_GALIT1: {
           const galit1::AmapConf *litterConf = &conf->galit1;
           return litterConf->numPartitions;
       }
       case LITTER_GALIT2: {
           const galit2::AmapConf *litterConf = &conf->galit2;
           return litterConf->numPartitions;
       }
	   case LITTER_GALIT5: {
		   const galit5::AmapConf *litterConf = &conf->galit5;
		   return litterConf->numPartitions;
	   }
	   case LITTER_ADLIT5: {
		   const adlit5::AmapConf *litterConf = &conf->adlit5;
		   return litterConf->numPartitions;
	   }
	   case LITTER_GHLIT1: {
		   const ghlit1::AmapConf *litterConf = &conf->ghlit1;
		   return litterConf->numPartitions;
	   }
       case LITTER_GBLIT1: {
           const gblit1::AmapConf *litterConf = &conf->gblit1;
           return litterConf->numPartitions;
       }
       default:
           return getNumPartitions(amapConf);
   }
   return 0;
}

uint32_t getNumL2Slices(const void *amapConf) {

    const AmapConfV1 *conf = (const AmapConfV1 *)amapConf;
    switch (conf->litter) {
    case LITTER_TULIT2: {
        const tulit2::AmapConf *tulit2Conf = &conf->tulit2;
        return tulit2Conf->numXbarL2Slices;
    }
    case LITTER_GALIT1: {
        const galit1::AmapConf *litterConf = &conf->galit1;
        return litterConf->numXbarL2Slices;
    }
    case LITTER_GALIT2: {
        const galit2::AmapConf *litterConf = &conf->galit2;
        return litterConf->numXbarL2Slices;
    }
	case LITTER_GALIT5: {
		const galit5::AmapConf *litterConf = &conf->galit5;
		return litterConf->numXbarL2Slices;
	}
	case LITTER_ADLIT5: {
		const adlit5::AmapConf *litterConf = &conf->adlit5;
		return litterConf->numXbarL2Slices;
	}
	case LITTER_GHLIT1: {
		const ghlit1::AmapConf *litterConf = &conf->ghlit1;
		return litterConf->numXbarL2Slices;
	}
    case LITTER_GBLIT1: {
        const gblit1::AmapConf *litterConf = &conf->gblit1;
        return litterConf->numXbarL2Slices;
    }
#ifdef USE_MEMSYS
    case LITTER_PERFSIM: {
        const tulit3::AmapConf *litterConf = &conf->tulit3;
        return litterConf->numXbarL2Slices;
    }
    case LITTER_EXP0: {
        const exp0::AmapConf *litterConf = &conf->exp0;
        return litterConf->numXbarL2Slices;
    }
    case LITTER_EXP1: {
        const exp1::AmapConf *litterConf = &conf->exp1;
        return litterConf->numXbarL2Slices;
    }
    case LITTER_EXP2: {
        const exp2::AmapConf *litterConf = &conf->exp2;
        return litterConf->numXbarL2Slices;
    }
#endif
    default:
        AMAP_ASSERT(0 && "Unsupported litter!");
        return 0;
    }
    return 0;
}

uint32_t getNumSlicesFS(const void *amapConf) {

	const AmapConfV1 *conf = (const AmapConfV1 *)amapConf;
	switch (conf->litter) {
	case LITTER_GHLIT1: {
		const ghlit1::AmapConf *litterConf = &conf->ghlit1;
		return litterConf->numSlicesFS;
	}
	case LITTER_GALIT2: {
		return 0;
	}
    case LITTER_GBLIT1: {
        const gblit1::AmapConf *litterConf = &conf->gblit1;
        return litterConf->numSlicesFS;
    }
	default:
		AMAP_ASSERT(0 && "Unsupported litter!");
		return 0;
	}
	return 0;
}

uint32_t getNumPCs(const void *amapConf) {

    const AmapConfV1 *conf = (const AmapConfV1 *)amapConf;
    switch (conf->litter) {
    case LITTER_GHLIT1: {
        const ghlit1::AmapConf *litterConf = &conf->ghlit1;
        return litterConf->numDRAMPseudoChannels;
    }
    case LITTER_GALIT2: {
        const galit2::AmapConf *litterConf = &conf->galit2;
        return litterConf->numDRAMPseudoChannels;
    }
    case LITTER_GBLIT1: {
        const gblit1::AmapConf *litterConf = &conf->gblit1;
        return litterConf->numDRAMPseudoChannels;
    }
    default:
        AMAP_ASSERT(0 && "Unsupported litter!");
        return 0;
    }
    return 0;
}

void* _configNewAmapV1(const ConfParamsV1 *confParams, const char *filename, const char* funcname, uint32_t linenumber) {

    PRINTF("%s: %d %s() called configNewAmap\n", filename, linenumber, funcname);
    AmapConfV1 *amapConf;
    uint32_t rc;

    rc = nv_amap_malloc((void **)&amapConf, sizeof(AmapConfV1));
    if (rc != NV_OK)
    {
        return NULL;
    }

    amapConf->litter = (AmapLitter)confParams->litter;

    switch(amapConf->litter) {
        case LITTER_GMLIT4: {
            gmlit4::AmapConf *gmlit4Conf = &(amapConf->gmlit4);
            gmlit4::configAmap(confParams, gmlit4Conf);
            break;
        }
        case LITTER_GPLIT3: {
            gplit3::AmapConf *gplit3Conf = &(amapConf->gplit3);
            gplit3::configAmap(confParams, gplit3Conf);
            break;
        }
        case LITTER_GPLIT4: {
            gplit4::AmapConf *gplit4Conf = &(amapConf->gplit4);
            gplit4::configAmap(confParams, gplit4Conf);
            break;
        }
        case LITTER_GVLIT1: {
            gvlit1::AmapConf *gvlit1Conf = &(amapConf->gvlit1);
            gvlit1::configAmap(confParams, gvlit1Conf);
            break;
        }
        case LITTER_GVLIT5: {
            gvlit5::AmapConf *gvlit5Conf = &(amapConf->gvlit5);
            gvlit5::configAmap(confParams, gvlit5Conf);
            break;
        }
        case LITTER_TULIT2: {
            tulit2::AmapConf *tulit2Conf = &(amapConf->tulit2);
            tulit2::configAmap(confParams, tulit2Conf);
            break;
        }
        case LITTER_GALIT1: {
            galit1::AmapConf *litterConf = &(amapConf->galit1);
            galit1::configAmap(confParams, litterConf);
            break;
        }
        case LITTER_GALIT2: {
            galit2::AmapConf *litterConf = &(amapConf->galit2);
            galit2::configAmap(confParams, litterConf);
            break;
        }
		case LITTER_GALIT5: {
			galit5::AmapConf *litterConf = &(amapConf->galit5);
			galit5::configAmap(confParams, litterConf);
			break;
		}
		case LITTER_ADLIT5: {
			adlit5::AmapConf *litterConf = &(amapConf->adlit5);
			adlit5::configAmap(confParams, litterConf);
			break;
		}
		case LITTER_GHLIT1: {
			ghlit1::AmapConf *litterConf = &(amapConf->ghlit1);
			ghlit1::configAmap(confParams, litterConf);
			break;
		}
        case LITTER_GBLIT1: {
            gblit1::AmapConf *litterConf = &(amapConf->gblit1);
            gblit1::configAmap(confParams, litterConf);
            break;
        }
#ifdef USE_MEMSYS
        case LITTER_PERFSIM: {
            tulit3::AmapConf *litterConf = &(amapConf->tulit3);
            tulit3::configAmap(confParams, litterConf);
            break;
        }
        case LITTER_EXP0: {
            exp0::AmapConf *litterConf = &(amapConf->exp0);
            exp0::configAmap(confParams, litterConf);
            break;
        }
        case LITTER_EXP1: {
            exp1::AmapConf *litterConf = &(amapConf->exp1);
            exp1::configAmap(confParams, litterConf);
            break;
        }
        case LITTER_EXP2: {
            exp2::AmapConf *litterConf = &(amapConf->exp2);
            exp2::configAmap(confParams, litterConf);
            break;
        }
#endif
        default:
            AMAP_ASSERT(0 && "Unsupported litter!");
            break;
    }

    return (void*)amapConf;
}

void* setDefaultAmapV1(enum AmapLitter litter, ConfParamsV1 *confParams) {
    if (litter != LITTER_GMLIT4 && litter != LITTER_GPLIT3 && litter != LITTER_GVLIT1 && litter != LITTER_TULIT2  && litter != LITTER_GALIT1) {
        AMAP_ASSERT(0 && "Unsupported litter!");
    }

    confParams->litter = litter;

    AmapConfV1 *amapConf;
    uint32_t rc;

    rc = nv_amap_malloc((void **)&amapConf, sizeof(AmapConfV1));
    if (rc != NV_OK)
    {
        return NULL;
    }

    amapConf->litter = (AmapLitter)confParams->litter;

    switch(litter) {
        case LITTER_GMLIT4: {
            confParams->numPartitions    = 16;
            confParams->numSlices        = 2;
            confParams->numBanks         = 16;
            confParams->numExtBanks      = 0;
            confParams->dramPageSize     = 2048;
            confParams->numPseudoChannels= 2;
            confParams->b2PAsPerFb       = 1;
            confParams->isECCOn          = 0;

            gmlit4::AmapConf *gmlit4Conf = &(amapConf->gmlit4);
            gmlit4::configAmap(confParams, gmlit4Conf);
            break;
        }

        case LITTER_GPLIT3: {
            confParams->numPartitions    = 12;
            confParams->numSlices        = 2;
            confParams->numBanks         = 16;
            confParams->numExtBanks      = 0;
            confParams->dramPageSize     = 2048;
            confParams->numPseudoChannels= 1;
            confParams->b2PAsPerFb       = 0;
            confParams->isECCOn          = 0;

            gplit3::AmapConf *gplit3Conf = &(amapConf->gplit3);
            gplit3::configAmap(confParams, gplit3Conf);
            break;
        }

        case LITTER_GPLIT4: {
            confParams->numPartitions = 2;
            confParams->numFBs = 1;
            confParams->numSlices = 2;
            confParams->numBanks = 16;
            confParams->numExtBanks = 0;
            confParams->dramPageSize = 2048;
            confParams->numPseudoChannels = 1;
            confParams->b2PAsPerFb = 0;
            confParams->isECCOn = 0;

            gplit4::AmapConf *gplit4Conf = &(amapConf->gplit4);
            gplit4::configAmap(confParams, gplit4Conf);
            break;
        }

        case LITTER_GVLIT1: {
            confParams->numPartitions    = 16;
            confParams->numSlices        = 4;
            confParams->numBanks         = 16;
            confParams->numExtBanks      = 0;
            confParams->dramPageSize     = 2048;
            confParams->numPseudoChannels= 2;
            confParams->b2PAsPerFb       = 1;
            confParams->isECCOn          = 0;

            gvlit1::AmapConf *gvlit1Conf = &(amapConf->gvlit1);
            gvlit1::configAmap(confParams, gvlit1Conf);
            break;
        }

        case LITTER_GVLIT5: {
            confParams->numPartitions = 2;
            confParams->numSlices = 2;
            confParams->numBanks = 16;
            confParams->numExtBanks = 0;
            confParams->dramPageSize = 2048;
            confParams->numPseudoChannels = 1;
            confParams->b2PAsPerFb = 0;
            confParams->isECCOn = 0;

            gvlit5::AmapConf *gvlit5Conf = &(amapConf->gvlit5);
            gvlit5::configAmap(confParams, gvlit5Conf);
            break;
        }

        case LITTER_TULIT2: {
            confParams->numPartitions    = 16;
            confParams->numSlices        = 4;
            confParams->numBanks         = 16;
            confParams->numExtBanks      = 0;
            confParams->dramPageSize     = 2048;
            confParams->numPseudoChannels= 2;
            confParams->b2PAsPerFb       = 0;
            confParams->isECCOn          = 0;

            tulit2::AmapConf *tulit2Conf = &(amapConf->tulit2);
            tulit2::configAmap(confParams, tulit2Conf);
            break;
        }

        case LITTER_GALIT1: {
            confParams->numPartitions = 24;
            confParams->numSlices = 4;
            confParams->numSlicesFS      = 0;
            confParams->numBanks = 16;
            confParams->numExtBanks = 0;
            confParams->dramPageSize = 2048;
            confParams->numPseudoChannels = 2;
            confParams->b2PAsPerFb = 1;
            confParams->isECCOn = 0;

            galit1::AmapConf *litterConf = &(amapConf->galit1);
            galit1::configAmap(confParams, litterConf);
            break;
        }
        case LITTER_GALIT2: {
            confParams->numPartitions = 12;
            confParams->numSlices = 4;
            confParams->numBanks = 16;
            confParams->numExtBanks = 0;
            confParams->dramPageSize = 4096;
            confParams->numPseudoChannels = 2;
            confParams->b2PAsPerFb = 0;
            confParams->isECCOn = 0;

            galit2::AmapConf *litterConf = &(amapConf->galit2);
            galit2::configAmap(confParams, litterConf);
            break;
        }
		case LITTER_GALIT5: {
			confParams->numPartitions = 2;
			confParams->numSlices = 4;
			confParams->numBanks = 16;
			confParams->numExtBanks = 0;
			confParams->dramPageSize = 2048;
			confParams->numPseudoChannels = 1;
			confParams->b2PAsPerFb = 0;
			confParams->isECCOn = 0;

			galit5::AmapConf *litterConf = &(amapConf->galit5);
			galit5::configAmap(confParams, litterConf);
			break;
		}
		case LITTER_ADLIT5: {
			confParams->numPartitions = 2;
			confParams->numSlices = 4;
			confParams->numBanks = 16;
			confParams->numExtBanks = 0;
			confParams->dramPageSize = 2048;
			confParams->numPseudoChannels = 1;
			confParams->b2PAsPerFb = 0;
			confParams->isECCOn = 0;

			adlit5::AmapConf *litterConf = &(amapConf->adlit5);
			adlit5::configAmap(confParams, litterConf);
			break;
		}
		case LITTER_GHLIT1: {
			confParams->numPartitions = 24;
			confParams->numSlices = 4;
			confParams->numSlicesFS = 0;
			confParams->numBanks = 16;
			confParams->numExtBanks = 0;
			confParams->dramPageSize = 2048;
			confParams->numPseudoChannels = 2;
			confParams->b2PAsPerFb = 1;
			confParams->isECCOn = 0;

			ghlit1::AmapConf *litterConf = &(amapConf->ghlit1);
			ghlit1::configAmap(confParams, litterConf);
			break;
		}
        case LITTER_GBLIT1: {
            confParams->numPartitions = 24;
            confParams->numSlices = 4;
            confParams->numSlicesFS = 0;
            confParams->numBanks = 16;
            confParams->numExtBanks = 0;
            confParams->dramPageSize = 2048;
            confParams->numPseudoChannels = 2;
            confParams->b2PAsPerFb = 1;
            confParams->isECCOn = 0;

            gblit1::AmapConf *litterConf = &(amapConf->gblit1);
            gblit1::configAmap(confParams, litterConf);
            break;
        }
#ifdef USE_MEMSYS
        case LITTER_PERFSIM: {
            confParams->numPartitions = 24;
            confParams->numSlices = 4;
            confParams->numSlicesFS      = 0;
            confParams->numBanks = 16;
            confParams->numExtBanks = 0;
            confParams->dramPageSize = 2048;
            confParams->numPseudoChannels = 2;
            confParams->b2PAsPerFb = 1;
            confParams->isECCOn = 0;

            tulit3::AmapConf *litterConf = &(amapConf->tulit3);
            tulit3::configAmap(confParams, litterConf);
            break;
        }
        case LITTER_EXP0: {
            confParams->numPartitions = 24;
            confParams->numSlices = 4;
            confParams->numSlicesFS      = 0;
            confParams->numBanks = 16;
            confParams->numExtBanks = 0;
            confParams->dramPageSize = 2048;
            confParams->numPseudoChannels = 2;
            confParams->b2PAsPerFb = 1;
            confParams->isECCOn = 0;

            exp0::AmapConf *litterConf = &(amapConf->exp0);
            exp0::configAmap(confParams, litterConf);
            break;
        }
        case LITTER_EXP1: {
            confParams->numPartitions = 24;
            confParams->numSlices = 4;
            confParams->numSlicesFS      = 0;
            confParams->numBanks = 16;
            confParams->numExtBanks = 0;
            confParams->dramPageSize = 2048;
            confParams->numPseudoChannels = 2;
            confParams->b2PAsPerFb = 1;
            confParams->isECCOn = 0;

            exp1::AmapConf *litterConf = &(amapConf->exp1);
            exp1::configAmap(confParams, litterConf);
            break;
        }
        case LITTER_EXP2: {
            confParams->numPartitions = 24;
            confParams->numSlices = 4;
            confParams->numSlicesFS      = 0;
            confParams->numBanks = 16;
            confParams->numExtBanks = 0;
            confParams->dramPageSize = 2048;
            confParams->numPseudoChannels = 2;
            confParams->b2PAsPerFb = 1;
            confParams->isECCOn = 0;

            exp2::AmapConf *litterConf = &(amapConf->exp2);
            exp2::configAmap(confParams, litterConf);
            break;
        }
#endif
        default:
            AMAP_ASSERT(0 && "Unsupported litter!");
            break;
    }
    return (void*)amapConf;
}

void* _configNewAmapTrcV1(const ConfParamsV1 *confParams, const CbcSwizzleParamsV1 *cbcParams, const char *filename, const char * funcname, uint32_t linenumber) {

    PRINTF("%s: %d %s() called configNewAmapTrc\n", filename, linenumber, funcname);
    AmapConfV1 *amapConf;
    uint32_t rc;

    rc = nv_amap_malloc((void **)&amapConf, sizeof(AmapConfV1));
    if (rc != NV_OK)
    {
        return NULL;
    }

    amapConf->litter = (AmapLitter)confParams->litter;

    switch(amapConf->litter) {
        case LITTER_GMLIT4: {
            gmlit4::AmapConf *gmlit4Conf = &(amapConf->gmlit4);
            gmlit4::configAmap(confParams, gmlit4Conf);
            gmlit4::configCBCSwizzle(cbcParams, gmlit4Conf);
            break;
        }
        case LITTER_GPLIT3: {
            gplit3::AmapConf *gplit3Conf = &(amapConf->gplit3);
            gplit3::configAmap(confParams, gplit3Conf);
            gplit3::configCBCSwizzle(cbcParams, gplit3Conf);
            break;
        }
        case LITTER_GPLIT4: {
            gplit4::AmapConf *gplit4Conf = &(amapConf->gplit4);
            gplit4::configAmap(confParams, gplit4Conf);
            gplit4::configCBCSwizzle(cbcParams, gplit4Conf);
            break;
        }
        case LITTER_GVLIT1: {
            gvlit1::AmapConf *gvlit1Conf = &(amapConf->gvlit1);
            gvlit1::configAmap(confParams, gvlit1Conf);
            gvlit1::configCBCSwizzle(cbcParams, gvlit1Conf);
            break;
        }
        case LITTER_GVLIT5: {
            gvlit5::AmapConf *gvlit5Conf = &(amapConf->gvlit5);
            gvlit5::configAmap(confParams, gvlit5Conf);
            gvlit5::configCBCSwizzle(cbcParams, gvlit5Conf);
            break;
        }
        case LITTER_TULIT2: {
            tulit2::AmapConf *tulit2Conf = &(amapConf->tulit2);
            tulit2::configAmap(confParams, tulit2Conf);
            tulit2::configCBCSwizzle(cbcParams, tulit2Conf);
            break;
        }
        //case LITTER_GALIT1: {
        //    galit1::AmapConf *galit1Conf = &(amapConf->galit1);
        //    galit1::configAmap(confParams, galit1Conf);
        //    galit1::configCBCSwizzle(cbcParams, galit1Conf);
        //    break;
        //}
        // TRC should not apply to ampere and onwards
        default:
            AMAP_ASSERT(0 && "Unsupported litter!");
            break;
    }

    return (void*)amapConf;
}


void freeAmapConfV1(void *amapConf){
    if(amapConf)
        nv_amap_free(amapConf);
}

void printAmapConfV1(const void *amapConf) {
    
    const AmapConfV1 *conf = (const AmapConfV1 *)amapConf;

    switch(conf->litter) {
        case LITTER_GMLIT4: {
            const gmlit4::AmapConf *gmlit4Conf = &(conf->gmlit4);
            gmlit4::printAmapConf(gmlit4Conf);
            break;
        }
        case LITTER_GPLIT3: {
            const gplit3::AmapConf *gplit3Conf = &(conf->gplit3);
            gplit3::printAmapConf(gplit3Conf);
            break;
        }
        case LITTER_GPLIT4: {
            const gplit4::AmapConf *gplit4Conf = &(conf->gplit4);
            gplit4::printAmapConf(gplit4Conf);
            break;
        }
        case LITTER_GVLIT1: {
            const gvlit1::AmapConf *gvlit1Conf = &(conf->gvlit1);
            gvlit1::printAmapConf(gvlit1Conf);
            break;
        }
        case LITTER_GVLIT5: {
            const gvlit5::AmapConf *gvlit5Conf = &(conf->gvlit5);
            gvlit5::printAmapConf(gvlit5Conf);
            break;
        }
        case LITTER_TULIT2: {
            const tulit2::AmapConf *tulit2Conf = &(conf->tulit2);
            tulit2::printAmapConf(tulit2Conf);
            break;
        }
        case LITTER_GALIT1: {
            const galit1::AmapConf *litterConf = &(conf->galit1);
            galit1::printAmapConf(litterConf);
            break;
        }
        case LITTER_GALIT2: {
            const galit2::AmapConf *litterConf = &(conf->galit2);
            galit2::printAmapConf(litterConf);
            break;
        }
		case LITTER_GALIT5: {
			const galit5::AmapConf *litterConf = &(conf->galit5);
			galit5::printAmapConf(litterConf);
			break;
		}
		case LITTER_ADLIT5: {
			const adlit5::AmapConf *litterConf = &(conf->adlit5);
			adlit5::printAmapConf(litterConf);
			break;
		}
		case LITTER_GHLIT1: {
			const ghlit1::AmapConf *litterConf = &(conf->ghlit1);
			ghlit1::printAmapConf(litterConf);
			break;
		}
        case LITTER_GBLIT1: {
            const gblit1::AmapConf *litterConf = &(conf->gblit1);
            gblit1::printAmapConf(litterConf);
            break;
        }
#ifdef USE_MEMSYS
        case LITTER_PERFSIM: {
            const tulit3::AmapConf *litterConf = &(conf->tulit3);
            tulit3::printAmapConf(litterConf);
            break;
        }
        case LITTER_EXP0: {
            const exp0::AmapConf *litterConf = &(conf->exp0);
           exp0::printAmapConf(litterConf);
            break;
        }
        case LITTER_EXP1: {
            const exp1::AmapConf *litterConf = &(conf->exp1);
            exp1::printAmapConf(litterConf);
            break;
        }
        case LITTER_EXP2: {
            const exp2::AmapConf *litterConf = &(conf->exp2);
            exp2::printAmapConf(litterConf);
            break;
        }
#endif
        default:
            AMAP_ASSERT(0 && "Unsupported litter!");
            break;
    }
    return;
}

void getFBConfParams(const void *amapConf, FBConfParamsV1 *fbConf) {

  const AmapConfV1 *conf = (const AmapConfV1 *)amapConf;
  AddressMapV1 amap;

    switch(conf->litter) {
        case LITTER_GPLIT3: {
            const gplit3::AmapConf *gplit3Conf = &conf->gplit3;
            gplit3::getFBConfParamsLitter(gplit3Conf, &amap);
            break;
    }
        case LITTER_GVLIT1: {
            const gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1; 
            gvlit1::getFBConfParamsLitter(gvlit1Conf, &amap);
            break;
        }
        case LITTER_GVLIT5: {
            const gvlit5::AmapConf *gvlit5Conf = &conf->gvlit5;
            gvlit5::getFBConfParamsLitter(gvlit5Conf, &amap);
            break;
        }
        case LITTER_TULIT2: {
            const tulit2::AmapConf *tulit2Conf = &conf->tulit2; 
            tulit2::getFBConfParamsLitter(tulit2Conf, &amap);
            break;
        }
        case LITTER_GALIT1: {
            const galit1::AmapConf *litterConf = &conf->galit1;
            galit1::getFBConfParamsLitter(litterConf, &amap);
            break;
        }
        case LITTER_GALIT2: {
            const galit2::AmapConf *litterConf = &conf->galit2;
            galit2::getFBConfParamsLitter(litterConf, &amap);
            break;
        }
		case LITTER_GALIT5: {
			const galit5::AmapConf *litterConf = &conf->galit5;
			galit5::getFBConfParamsLitter(litterConf, &amap);
			break;
		}
		case LITTER_ADLIT5: {
			const adlit5::AmapConf *litterConf = &conf->adlit5;
			adlit5::getFBConfParamsLitter(litterConf, &amap);
			break;
		}
		case LITTER_GHLIT1: {
			const ghlit1::AmapConf *litterConf = &conf->ghlit1;
			ghlit1::getFBConfParamsLitter(litterConf, &amap);
			break;
		}
        case LITTER_GBLIT1: {
            const gblit1::AmapConf *litterConf = &conf->gblit1;
            gblit1::getFBConfParamsLitter(litterConf, &amap);
            break;
        }
#ifdef USE_MEMSYS
        case LITTER_PERFSIM: {
            const tulit3::AmapConf *litterConf = &(conf->tulit3);
            tulit3::getFBConfParamsLitter(litterConf, &amap);
            break;
        }
        case LITTER_EXP0: {
            const exp0::AmapConf *litterConf = &(conf->exp0);
            exp0::getFBConfParamsLitter(litterConf, &amap);
            break;
        }
        case LITTER_EXP1: {
            const exp1::AmapConf *litterConf = &(conf->exp1);
            exp1::getFBConfParamsLitter(litterConf, &amap);
            break;
        }
        case LITTER_EXP2: {
            const exp2::AmapConf *litterConf = &(conf->exp2);
            exp2::getFBConfParamsLitter(litterConf, &amap);
            break;
        }
#endif
        default:
            AMAP_ASSERT(0 && "Unsupported litter!");
            break;
        }
  
     fbConf->dramBankBits      = amap.dramBankBits;
     fbConf->pseudoChannelBits = amap.pseudoChannelBits;
     fbConf->colBitsAboveBit8  = amap.colBitsAboveBit8;

}

void mapDramToFTTagV1(const void *amapConf, const MemParamsV1 *memParams, const DramParamsV1 *dram, uint64_t *pFTTag, uint32_t *pFTSet) {

    AddressMapV1 amap;
    amap.pteKind = (AmapPteKind)memParams->pteKind;
    amap.pageSize = (AmapPageSize)memParams->pageSize;
    amap.aperture = (AmapAperture)memParams->aperture;
    amap.swizid = memParams->remoteSwizid;

    amap.row = dram->row;
    amap.bank = dram->bank;
    amap.column = dram->column;
    amap.extBank = dram->extBank;
    amap.subPartition = dram->subPartition;
    amap.pseudoChannel = dram->pseudoChannel;
    amap.partition = dram->partition;

    const AmapConfV1 *conf = (const AmapConfV1 *)amapConf;
    switch (conf->litter) {
        case LITTER_GALIT2: {
        const galit2::AmapConf *litterConf = &conf->galit2;
        galit2::transFTTag(litterConf, &amap);
        galit2::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_GHLIT1: {
        const ghlit1::AmapConf *litterConf = &conf->ghlit1;
        ghlit1::transFTTag(litterConf, &amap);
        ghlit1::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_GBLIT1: {
        const gblit1::AmapConf *litterConf = &conf->gblit1;
        gblit1::transFTTag(litterConf, &amap);
        gblit1::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    default:
        AMAP_ASSERT(0 && "Unsupported litter!");
        return;
    }

    *pFTTag = amap.ftTag;
    *pFTSet = amap.ftSet;
}


void mapPaToGpcV1(const void *amapConf, const MemParamsV1 *memParams, const uint64_t pa, GpcParamsV1 *gpcParams) {
    AddressMapV1 amap;
    amap.pteKind  = (AmapPteKind)memParams->pteKind;
    amap.pageSize = (AmapPageSize)memParams->pageSize;
    amap.aperture = (AmapAperture)memParams->aperture;
    amap.swizid = memParams->remoteSwizid;
    amap.pa = pa;

    // The gmlit4 amap code does not set pseudochannel when there is only one channel
    amap.pseudoChannel = 0;
    amap.gnicPort = 0;
    amap.gpc = 0;

    amap.swizid = memParams->remoteSwizid;

    const AmapConfV1 *conf  = (const AmapConfV1 *)amapConf;
    switch(conf->litter) {
        case LITTER_GALIT1: {
            //const galit1::AmapConf *litterConf = &conf->galit1;
            //galit1::transPA2Gpc(litterConf, &amap);
            break;
        }
        case LITTER_GALIT2: {
            const galit2::AmapConf *litterConf = &conf->galit2;
            galit2::transPA2Gpc(litterConf, &amap);
            break;
        }    
        case LITTER_GBLIT1: {
            const gblit1::AmapConf *litterConf = &conf->gblit1;
            gblit1::transPA2Gpc(litterConf, &amap);
            break;
        }
#ifdef USE_MEMSYS
        case LITTER_PERFSIM: {
            const tulit3::AmapConf *litterConf = &(conf->tulit3);
            tulit3::transPA2Gpc(litterConf, &amap);
            break;
        }
        case LITTER_EXP0: {
            const exp0::AmapConf *litterConf = &(conf->exp0);
            exp0::transPA2Gpc(litterConf, &amap);
            break;
        }
        case LITTER_EXP1: {
            const exp1::AmapConf *litterConf = &(conf->exp1);
            exp1::transPA2Gpc(litterConf, &amap);
            break;
        }
        case LITTER_EXP2: {
            const exp2::AmapConf *litterConf = &(conf->exp2);
            exp2::transPA2Gpc(litterConf, &amap);
            break;
        }
#endif
        default:
            //AMAP_ASSERT(0 && "Unsupported litter!");
            return;
    }
    gpcParams->gnicPort = amap.gnicPort;
    gpcParams->gpc = amap.gpc;
}

    
void mapPaToFBPadrV1(const void *amapConf, const MemParamsV1 *memParams, const uint64_t pa, FBPadrV1 *fbpadr) {

    const AmapConfV1 *conf  = (const AmapConfV1 *)amapConf;

    AddressMapV1 amap;
    amap.pteKind  = (AmapPteKind)memParams->pteKind;
    amap.pageSize = (AmapPageSize)memParams->pageSize;
    amap.aperture = (AmapAperture)memParams->aperture;
    amap.pa = pa;
    amap.swizid = memParams->remoteSwizid;

    amap.pseudoChannel = 0;

    switch(conf->litter) {
        case LITTER_GMLIT4: {
            const gmlit4::AmapConf *gmlit4Conf = &conf->gmlit4; 
            gmlit4::transPA2RBC(gmlit4Conf, &amap);
            break;
        }
        case LITTER_GPLIT3: {
            const gplit3::AmapConf *gplit3Conf = &conf->gplit3; 
            gplit3::transPA2RBC(gplit3Conf, &amap);
            break;
        }
        case LITTER_GPLIT4: {
            const gplit4::AmapConf *gplit4Conf = &conf->gplit4;
            gplit4::transPA2RBC(gplit4Conf, &amap);
            break;
        }
        case LITTER_GVLIT1: {
            const gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1; 
            gvlit1::transPA2RBC(gvlit1Conf, &amap);
            break;
        }
        case LITTER_GVLIT5: {
            const gvlit5::AmapConf *gvlit5Conf = &conf->gvlit5;
            gvlit5::transPA2RBC(gvlit5Conf, &amap);
            break;
        }
        case LITTER_TULIT2: {
            const tulit2::AmapConf *tulit2Conf = &conf->tulit2; 
            tulit2::transPA2RBC(tulit2Conf, &amap);
            break;
        }
        case LITTER_GALIT1: {
            const galit1::AmapConf *litterConf = &conf->galit1;
            galit1::transPA2RBC(litterConf, &amap);
            galit1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GALIT2: {
            const galit2::AmapConf *litterConf = &conf->galit2;
            galit2::transPA2RBC(litterConf, &amap);
            galit2::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
		case LITTER_GALIT5: {
			const galit5::AmapConf *litterConf = &conf->galit5;
			galit5::transPA2RBC(litterConf, &amap);
			galit5::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
		case LITTER_ADLIT5: {
			const adlit5::AmapConf *litterConf = &conf->adlit5;
			adlit5::transPA2RBC(litterConf, &amap);
			adlit5::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
		case LITTER_GHLIT1: {
			const ghlit1::AmapConf *litterConf = &conf->ghlit1;
			ghlit1::transPA2RBC(litterConf, &amap);
			ghlit1::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
        case LITTER_GBLIT1: {
            const gblit1::AmapConf *litterConf = &conf->gblit1;
            gblit1::transPA2RBC(litterConf, &amap);
            gblit1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
#ifdef USE_MEMSYS
        case LITTER_PERFSIM: {
            const tulit3::AmapConf *litterConf = &(conf->tulit3);
            tulit3::transPA2RBC(litterConf, &amap);
            tulit3::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP0: {
            const exp0::AmapConf *litterConf = &(conf->exp0);
            exp0::transPA2RBC(litterConf, &amap);
            exp0::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP1: {
            const exp1::AmapConf *litterConf = &(conf->exp1);
            exp1::transPA2RBC(litterConf, &amap);
            exp1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP2: {
            const exp2::AmapConf *litterConf = &(conf->exp2);
            exp2::transPA2RBC(litterConf, &amap);
            exp2::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
#endif
        default:
            AMAP_ASSERT(0 && "Unsupported litter!");
            break;
    }

    fbpadr->fbPadr = amap.fbPadr;
}


void mapPaToDramV1(const void *amapConf, const MemParamsV1 *memParams, const uint64_t pa, DramParamsV1 *dramParams) {

    const AmapConfV1 *conf  = (const AmapConfV1 *)amapConf;

    AddressMapV1 amap;
    amap.pteKind  = (AmapPteKind)memParams->pteKind;
    amap.pageSize = (AmapPageSize)memParams->pageSize;
    amap.aperture = (AmapAperture)memParams->aperture;
    amap.pa = pa;
    amap.swizid = memParams->remoteSwizid;

    // The gmlit4 amap code does not set pseudochannel when there is only one channel
    amap.pseudoChannel = 0;

    switch(conf->litter) {
        case LITTER_GMLIT4: {
            const gmlit4::AmapConf *gmlit4Conf = &conf->gmlit4; 
            gmlit4::transPA2RBC(gmlit4Conf, &amap);
            gmlit4::debugAmap(gmlit4Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GPLIT3: {
            const gplit3::AmapConf *gplit3Conf = &conf->gplit3; 
            gplit3::transPA2RBC(gplit3Conf, &amap);
            gplit3::debugAmap(gplit3Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GPLIT4: {
            const gplit4::AmapConf *gplit4Conf = &conf->gplit4;
            gplit4::transPA2RBC(gplit4Conf, &amap);
            gplit4::debugAmap(gplit4Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GVLIT1: {
            const gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1; 
            gvlit1::transPA2RBC(gvlit1Conf, &amap);
            gvlit1::debugAmap(gvlit1Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GVLIT5: {
            const gvlit5::AmapConf *gvlit5Conf = &conf->gvlit5;
            gvlit5::transPA2RBC(gvlit5Conf, &amap);
            gvlit5::debugAmap(gvlit5Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_TULIT2: {
            const tulit2::AmapConf *tulit2Conf = &conf->tulit2; 
            tulit2::transPA2RBC(tulit2Conf, &amap);
            tulit2::debugAmap(tulit2Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GALIT1: {
            const galit1::AmapConf *litterConf = &conf->galit1;
            galit1::transPA2RBC(litterConf, &amap);
            galit1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GALIT2: {
            const galit2::AmapConf *litterConf = &conf->galit2;
            galit2::transPA2RBC(litterConf, &amap);
            galit2::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
		case LITTER_GALIT5: {
			const galit5::AmapConf *litterConf = &conf->galit5;
			galit5::transPA2RBC(litterConf, &amap);
			galit5::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
		case LITTER_ADLIT5: {
			const adlit5::AmapConf *litterConf = &conf->adlit5;
			adlit5::transPA2RBC(litterConf, &amap);
			adlit5::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
		case LITTER_GHLIT1: {
			const ghlit1::AmapConf *litterConf = &conf->ghlit1;
			ghlit1::transPA2RBC(litterConf, &amap);
			ghlit1::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
        case LITTER_GBLIT1: {
            const gblit1::AmapConf *litterConf = &conf->gblit1;
            gblit1::transPA2RBC(litterConf, &amap);
            gblit1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
#ifdef USE_MEMSYS
        case LITTER_PERFSIM: {
            const tulit3::AmapConf *litterConf = &(conf->tulit3);
            tulit3::transPA2RBC(litterConf, &amap);
            tulit3::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP0: {
            const exp0::AmapConf *litterConf = &(conf->exp0);
            exp0::transPA2RBC(litterConf, &amap);
            exp0::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP1: {
            const exp1::AmapConf *litterConf = &(conf->exp1);
            exp1::transPA2RBC(litterConf, &amap);
            exp1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP2: {
            const exp2::AmapConf *litterConf = &(conf->exp2);
            exp2::transPA2RBC(litterConf, &amap);
            exp2::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
#endif
        default:
            AMAP_ASSERT(0 && "Unsupported litter!");
            return;
    }

    dramParams->row           = amap.row;
    dramParams->bank          = amap.bank;
    dramParams->column        = amap.column;
    dramParams->extBank       = amap.extBank;
    dramParams->subPartition  = amap.subPartition;
    dramParams->pseudoChannel = amap.pseudoChannel;
    dramParams->partition     = amap.partition;
}

void mapDramToPaV1(const void *amapConf, const MemParamsV1 *memParams, const DramParamsV1 *dramParams, uint64_t *pa) {

    AddressMapV1 amap;
    amap.pteKind  = (AmapPteKind)memParams->pteKind;
    amap.pageSize = (AmapPageSize)memParams->pageSize;
    amap.aperture = (AmapAperture)memParams->aperture;
    amap.swizid = memParams->remoteSwizid;

    amap.row           = dramParams->row; 
    amap.bank          = dramParams->bank; 
    amap.column        = dramParams->column; 
    amap.extBank       = dramParams->extBank; 
    amap.subPartition  = dramParams->subPartition; 
    amap.pseudoChannel = dramParams->pseudoChannel; 
    amap.partition     = dramParams->partition;

    const AmapConfV1 *conf  = (const AmapConfV1 *)amapConf;
    switch(conf->litter) {
        case LITTER_GMLIT4: {
            const gmlit4::AmapConf *gmlit4Conf = &conf->gmlit4; 
            gmlit4::transRBC2PA(gmlit4Conf, &amap);
            gmlit4::debugAmap(gmlit4Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GPLIT3: {
            const gplit3::AmapConf *gplit3Conf = &conf->gplit3; 
            gplit3::transRBC2PA(gplit3Conf, &amap);
            gplit3::debugAmap(gplit3Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GPLIT4: {
            const gplit4::AmapConf *gplit4Conf = &conf->gplit4;
            gplit4::transRBC2PA(gplit4Conf, &amap);
            gplit4::debugAmap(gplit4Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GVLIT1: {
            const gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1; 
            gvlit1::transRBC2PA(gvlit1Conf, &amap);
            gvlit1::debugAmap(gvlit1Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GVLIT5: {
            const gvlit5::AmapConf *gvlit5Conf = &conf->gvlit5;
            gvlit5::transRBC2PA(gvlit5Conf, &amap);
            gvlit5::debugAmap(gvlit5Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_TULIT2: {
            const tulit2::AmapConf *tulit2Conf = &conf->tulit2; 
            tulit2::transRBC2PA(tulit2Conf, &amap);
            tulit2::debugAmap(tulit2Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GALIT1: {
            const galit1::AmapConf *litterConf = &conf->galit1;
            galit1::transRBC2PA(litterConf, &amap);
            galit1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GALIT2: {
            const galit2::AmapConf *litterConf = &conf->galit2;
            galit2::transRBC2PA(litterConf, &amap);
            galit2::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
		case LITTER_GALIT5: {
			const galit5::AmapConf *litterConf = &conf->galit5;
			galit5::transRBC2PA(litterConf, &amap);
			galit5::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
		case LITTER_ADLIT5: {
			const adlit5::AmapConf *litterConf = &conf->adlit5;
			adlit5::transRBC2PA(litterConf, &amap);
			adlit5::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
		case LITTER_GHLIT1: {
			const ghlit1::AmapConf *litterConf = &conf->ghlit1;
			ghlit1::transRBC2PA(litterConf, &amap);
			ghlit1::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
        case LITTER_GBLIT1: {
            const gblit1::AmapConf *litterConf = &conf->gblit1;
            gblit1::transRBC2PA(litterConf, &amap);
            gblit1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
#ifdef USE_MEMSYS
        case LITTER_PERFSIM: {
            const tulit3::AmapConf *litterConf = &(conf->tulit3);
            tulit3::transRBC2PA(litterConf, &amap);
            tulit3::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP0: {
            const exp0::AmapConf *litterConf = &(conf->exp0);
            exp0::transRBC2PA(litterConf, &amap);
            exp0::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP1: {
            const exp1::AmapConf *litterConf = &(conf->exp1);
            exp1::transRBC2PA(litterConf, &amap);
            exp1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP2: {
            const exp2::AmapConf *litterConf = &(conf->exp2);
            exp2::transRBC2PA(litterConf, &amap);
            exp2::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
#endif
        default:
            AMAP_ASSERT(0 && "Unsupported litter!");
            return;
    }

    *pa = amap.pa;
}

void mapPaTouGPUV1(const void *amapConf, const MemParamsV1 *memParams, const uint64_t pa, uGPUParamsV1 *uGPU) {

    AddressMapV1 amap;
    amap.pteKind = (AmapPteKind)memParams->pteKind;
    amap.pageSize = (AmapPageSize)memParams->pageSize;
    amap.aperture = (AmapAperture)memParams->aperture;
    amap.swizid = memParams->remoteSwizid;

    amap.pa = pa;
    amap.swizid = memParams->remoteSwizid;

    const AmapConfV1 *conf = (const AmapConfV1 *)amapConf;
    switch (conf->litter) {
    case LITTER_GALIT1: {
        const galit1::AmapConf *litterConf = &conf->galit1;
        galit1::transPA2Padr(litterConf, &amap);
        break;
    }
    case LITTER_GALIT2: {
        const galit2::AmapConf *litterConf = &conf->galit2;
        galit2::transPA2Padr(litterConf, &amap);
        break;
    }
	case LITTER_GALIT5: {
		const galit5::AmapConf *litterConf = &conf->galit5;
		galit5::transPA2Padr(litterConf, &amap);
		break;
	}
	case LITTER_ADLIT5: {
		const adlit5::AmapConf *litterConf = &conf->adlit5;
		adlit5::transPA2Padr(litterConf, &amap);
		break;
	}
	case LITTER_GHLIT1: {
		const ghlit1::AmapConf *litterConf = &conf->ghlit1;
		ghlit1::transPA2Padr(litterConf, &amap);
		break;
	}
    case LITTER_GBLIT1: {
        const gblit1::AmapConf *litterConf = &conf->gblit1;
        gblit1::transPA2Padr(litterConf, &amap);
        break;
    }
#ifdef USE_MEMSYS
    case LITTER_PERFSIM: {
        const tulit3::AmapConf *litterConf = &(conf->tulit3);
        tulit3::transPA2Padr(litterConf, &amap);
        tulit3::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_EXP0: {
        const exp0::AmapConf *litterConf = &(conf->exp0);
        exp0::transPA2Padr(litterConf, &amap);
        exp0::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_EXP1: {
        const exp1::AmapConf *litterConf = &(conf->exp1);
        exp1::transPA2Padr(litterConf, &amap);
        exp1::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_EXP2: {
        const exp2::AmapConf *litterConf = &(conf->exp2);
        exp2::transPA2Padr(litterConf, &amap);
        exp2::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
#endif
    default:
        //AMAP_ASSERT(0 && "Unsupported litter!");
        return;
    }

    uGPU->die = 0;
    uGPU->uGPU = amap.uGpu;
}

void mapPaToXbarV1(const void *amapConf, const MemParamsV1 *memParams, const uint64_t pa, XbarParamsV1 *xbarParams) {

    AddressMapV1 amap;
    amap.pteKind  = (AmapPteKind)memParams->pteKind;
    amap.pageSize = (AmapPageSize)memParams->pageSize;
    amap.aperture = (AmapAperture)memParams->aperture;
    amap.swizid = memParams->remoteSwizid;

    amap.pa = pa;
    amap.swizid = memParams->remoteSwizid;

    const AmapConfV1 *conf  = (const AmapConfV1 *)amapConf;
    switch(conf->litter) {
        case LITTER_GMLIT4: {
            const gmlit4::AmapConf *gmlit4Conf = &conf->gmlit4; 
            gmlit4::transPA2Padr(gmlit4Conf, &amap);
            gmlit4::debugAmap(gmlit4Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GPLIT3: {
            const gplit3::AmapConf *gplit3Conf = &conf->gplit3; 
            gplit3::transPA2Padr(gplit3Conf, &amap);
            gplit3::debugAmap(gplit3Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GPLIT4: {
            const gplit4::AmapConf *gplit4Conf = &conf->gplit4;
            gplit4::transPA2Padr(gplit4Conf, &amap);
            gplit4::debugAmap(gplit4Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GVLIT1: {
            const gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1; 
            gvlit1::transPA2Padr(gvlit1Conf, &amap);
            gvlit1::debugAmap(gvlit1Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GVLIT5: {
            const gvlit5::AmapConf *gvlit5Conf = &conf->gvlit5;
            gvlit5::transPA2Padr(gvlit5Conf, &amap);
            gvlit5::debugAmap(gvlit5Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_TULIT2: {
            const tulit2::AmapConf *tulit2Conf = &conf->tulit2; 
            tulit2::transPA2Padr(tulit2Conf, &amap);
            tulit2::debugAmap(tulit2Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GALIT1: {
            const galit1::AmapConf *litterConf = &conf->galit1;
            galit1::transPA2Padr(litterConf, &amap);
            galit1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GALIT2: {
            const galit2::AmapConf *litterConf = &conf->galit2;
            galit2::transPA2Padr(litterConf, &amap);
            galit2::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
		case LITTER_GALIT5: {
			const galit5::AmapConf *litterConf = &conf->galit5;
			galit5::transPA2Padr(litterConf, &amap);
			galit5::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
		case LITTER_ADLIT5: {
			const adlit5::AmapConf *litterConf = &conf->adlit5;
			adlit5::transPA2Padr(litterConf, &amap);
			adlit5::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
		case LITTER_GHLIT1: {
			const ghlit1::AmapConf *litterConf = &conf->ghlit1;
			ghlit1::transPA2Padr(litterConf, &amap);
			ghlit1::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
        case LITTER_GBLIT1: {
            const gblit1::AmapConf *litterConf = &conf->gblit1;
            gblit1::transPA2Padr(litterConf, &amap);
            gblit1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
#ifdef USE_MEMSYS
        case LITTER_PERFSIM: {
            const tulit3::AmapConf *litterConf = &(conf->tulit3);
            tulit3::transPA2Padr(litterConf, &amap);
            tulit3::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP0: {
            const exp0::AmapConf *litterConf = &(conf->exp0);
            exp0::transPA2Padr(litterConf, &amap);
            exp0::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP1: {
            const exp1::AmapConf *litterConf = &(conf->exp1);
            exp1::transPA2Padr(litterConf, &amap);
            exp1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP2: {
            const exp2::AmapConf *litterConf = &(conf->exp2);
            exp2::transPA2Padr(litterConf, &amap);
            exp2::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
#endif
        default:
            AMAP_ASSERT(0 && "Unsupported litter!");
            return;
    }

    xbarParams->padr         = amap.padr;
    xbarParams->partition    = amap.partition;
    xbarParams->slice        = amap.slice;
    xbarParams->l2SectorMask = amap.l2SectorMask;
}

void mapPaToXbarTrcV1(const void *amapConf, const MemParamsV1 *memParams, const uint64_t pa, XbarParamsV1 *xbarParams) {

    AddressMapV1 amap;
    amap.pteKind  = (AmapPteKind)memParams->pteKind;
    amap.pageSize = (AmapPageSize)memParams->pageSize;
    amap.aperture = (AmapAperture)memParams->aperture;
    amap.swizid = memParams->remoteSwizid;
    
    amap.pa = pa;
    amap.swizid = memParams->remoteSwizid;
    
    const AmapConfV1 *conf  = (const AmapConfV1 *)amapConf;
    switch(conf->litter) {
        case LITTER_GMLIT4: {
            const gmlit4::AmapConf *gmlit4Conf = &conf->gmlit4; 
            gmlit4::transPA2PadrTrc(gmlit4Conf, &amap);
            gmlit4::debugAmap(gmlit4Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GPLIT3: {
            const gplit3::AmapConf *gplit3Conf = &conf->gplit3; 
            gplit3::transPA2PadrTrc(gplit3Conf, &amap);
            gplit3::debugAmap(gplit3Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GPLIT4: {
            const gplit4::AmapConf *gplit4Conf = &conf->gplit4;
            gplit4::transPA2PadrTrc(gplit4Conf, &amap);
            gplit4::debugAmap(gplit4Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GVLIT1: {
            const gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1; 
            gvlit1::transPA2PadrTrc(gvlit1Conf, &amap);
            gvlit1::debugAmap(gvlit1Conf, &amap, __FUNCTION__);
            break;
        }
         case LITTER_GVLIT5: {
             const gvlit5::AmapConf *gvlit5Conf = &conf->gvlit5;
             gvlit5::transPA2PadrTrc(gvlit5Conf, &amap);
             gvlit5::debugAmap(gvlit5Conf, &amap, __FUNCTION__);
             break;
         }
        case LITTER_TULIT2: {
            const tulit2::AmapConf *tulit2Conf = &conf->tulit2; 
            tulit2::transPA2PadrTrc(tulit2Conf, &amap);
            tulit2::debugAmap(tulit2Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GALIT1: {
            const galit1::AmapConf *galit1Conf = &conf->galit1; 
            galit1::transPA2Padr(galit1Conf, &amap);
            galit1::debugAmap(galit1Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GALIT2: {
            const galit2::AmapConf *galit2Conf = &conf->galit2;
            galit2::transPA2Padr(galit2Conf, &amap);
            galit2::debugAmap(galit2Conf, &amap, __FUNCTION__);
            break;
        }
		case LITTER_GALIT5: {
			const galit5::AmapConf *galit5Conf = &conf->galit5;
			galit5::transPA2Padr(galit5Conf, &amap);
			galit5::debugAmap(galit5Conf, &amap, __FUNCTION__);
			break;
		}
		case LITTER_ADLIT5: {
			const adlit5::AmapConf *adlit5Conf = &conf->adlit5;
			adlit5::transPA2Padr(adlit5Conf, &amap);
			adlit5::debugAmap(adlit5Conf, &amap, __FUNCTION__);
			break;
		}
		case LITTER_GHLIT1: {
			const ghlit1::AmapConf *litterConf = &conf->ghlit1;
			ghlit1::transPA2Padr(litterConf, &amap);
			ghlit1::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
        case LITTER_GBLIT1: {
            const gblit1::AmapConf *litterConf = &conf->gblit1;
            gblit1::transPA2Padr(litterConf, &amap);
            gblit1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
#ifdef USE_MEMSYS
        case LITTER_PERFSIM: {
            const tulit3::AmapConf *litterConf = &(conf->tulit3);
            tulit3::transPA2Padr(litterConf, &amap);
            tulit3::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP0: {
            const exp0::AmapConf *litterConf = &(conf->exp0);
            exp0::transPA2Padr(litterConf, &amap);
            exp0::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP1: {
            const exp1::AmapConf *litterConf = &(conf->exp1);
            exp1::transPA2Padr(litterConf, &amap);
            exp1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP2: {
            const exp2::AmapConf *litterConf = &(conf->exp2);
            exp2::transPA2Padr(litterConf, &amap);
            exp2::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
#endif
        default:
            AMAP_ASSERT(0 && "Unsupported litter!");
            return;
    }
    
    xbarParams->padr         = amap.padr;
    xbarParams->partition    = amap.partition;
    xbarParams->slice        = amap.slice;
}

void mapXbarToPaV1(const void *amapConf, const MemParamsV1 *memParams, const XbarParamsV1 *xbarParams, uint64_t *pa) { 

    AddressMapV1 amap;
    amap.pteKind  = (AmapPteKind)memParams->pteKind;
    amap.pageSize = (AmapPageSize)memParams->pageSize;
    amap.aperture = (AmapAperture)memParams->aperture;
    amap.swizid = memParams->remoteSwizid;

    amap.padr         = xbarParams->padr;
    amap.partition    = xbarParams->partition;
    amap.slice        = xbarParams->slice;
    amap.l2SectorMask = xbarParams->l2SectorMask; 

    amap.l2Offset = 0;

    amap.swizid = memParams->remoteSwizid;

    const AmapConfV1 *conf  = (const AmapConfV1 *)amapConf;
    switch(conf->litter) {
        case LITTER_GMLIT4: {
            const gmlit4::AmapConf *gmlit4Conf = &conf->gmlit4; 
            gmlit4::transPadr2PA(gmlit4Conf, &amap);
            gmlit4::debugAmap(gmlit4Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GPLIT3: {
            const gplit3::AmapConf *gplit3Conf = &conf->gplit3; 
            gplit3::transPadr2PA(gplit3Conf, &amap);
            gplit3::debugAmap(gplit3Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GPLIT4: {
            const gplit4::AmapConf *gplit4Conf = &conf->gplit4;
            gplit4::transPadr2PA(gplit4Conf, &amap);
            gplit4::debugAmap(gplit4Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GVLIT1: {
            const gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1; 
            gvlit1::transPadr2PA(gvlit1Conf, &amap);
            gvlit1::debugAmap(gvlit1Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GVLIT5: {
            const gvlit5::AmapConf *gvlit5Conf = &conf->gvlit5;
            gvlit5::transPadr2PA(gvlit5Conf, &amap);
            gvlit5::debugAmap(gvlit5Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_TULIT2: {
            const tulit2::AmapConf *tulit2Conf = &conf->tulit2; 
            tulit2::transPadr2PA(tulit2Conf, &amap);
            tulit2::debugAmap(tulit2Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GALIT1: {
            const galit1::AmapConf *litterConf = &conf->galit1;
            galit1::transPadr2PA(litterConf, &amap);
            galit1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GALIT2: {
            const galit2::AmapConf *litterConf = &conf->galit2;
            //galit2::transPadr2PA(litterConf, &amap);
			// we need to use another interface because transPadr2PA won't have 3 slice reverse mapping included
			galit2::transXbar2Paks(litterConf, &amap);
            galit2::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
		case LITTER_GALIT5: {
			const galit5::AmapConf *litterConf = &conf->galit5;
			//galit5::transPadr2PA(litterConf, &amap);
			// we need to use another interface because transPadr2PA won't have 3 slice reverse mapping included
			galit5::transXbar2Paks(litterConf, &amap);
			galit5::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
		case LITTER_ADLIT5: {
			const adlit5::AmapConf *litterConf = &conf->adlit5;
			//adlit5::transPadr2PA(litterConf, &amap);
			// we need to use another interface because transPadr2PA won't have 3 slice reverse mapping included
			adlit5::transXbar2Paks(litterConf, &amap);
			adlit5::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
		case LITTER_GHLIT1: {
			const ghlit1::AmapConf *litterConf = &conf->ghlit1;
			ghlit1::transPadr2PA(litterConf, &amap);
			ghlit1::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
        case LITTER_GBLIT1: {
            const gblit1::AmapConf *litterConf = &conf->gblit1;
            gblit1::transPadr2PA(litterConf, &amap);
            gblit1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
#ifdef USE_MEMSYS
        case LITTER_PERFSIM: {
            const tulit3::AmapConf *litterConf = &(conf->tulit3);
			tulit3::transXbar2Paks(litterConf, &amap);
            //            tulit3::transPadr2PA(litterConf, &amap);
            tulit3::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP0: {
            const exp0::AmapConf *litterConf = &(conf->exp0);
			exp0::transXbar2Paks(litterConf, &amap);
            //            tulit3::transPadr2PA(litterConf, &amap);
            exp0::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP1: {
            const exp1::AmapConf *litterConf = &(conf->exp1);
			exp1::transXbar2Paks(litterConf, &amap);
            //            tulit3::transPadr2PA(litterConf, &amap);
            exp1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP2: {
            const exp2::AmapConf *litterConf = &(conf->exp2);
			exp2::transXbar2Paks(litterConf, &amap);
            //            tulit3::transPadr2PA(litterConf, &amap);
            exp2::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
#endif
        default:
            AMAP_ASSERT(0 && "Unsupported litter!");
            return;
    }

    *pa = amap.pa;
}

void mapL3ToPaV1(const void *amapConf, const MemParamsV1 *memParams, const L3ParamsV1 *l3, uint64_t *pa) {
    AddressMapV1 amap;
    amap.pteKind = (AmapPteKind)memParams->pteKind;
    amap.pageSize = (AmapPageSize)memParams->pageSize;
    amap.aperture = (AmapAperture)memParams->aperture;
    amap.swizid = memParams->remoteSwizid;

    // currently we are doing a 4 to 6 expansion trick so we can pretend the L2 to have 4 slice and directly reverse map it.
    amap.padr = l3->l3Padr;
    amap.partition = l3->l3Partition;
    amap.slice = l3->l3Slice;
    amap.l2SectorMask = l3->l3SectorMask;

    amap.l2Offset = 0;

    amap.swizid = memParams->remoteSwizid;

    const AmapConfV1 *conf = (const AmapConfV1 *)amapConf;
    switch (conf->litter) {
    // place holder
    case LITTER_GHLIT1: {
        const ghlit1::AmapConf *litterConf = &conf->ghlit1;
        ghlit1::transPadr2PA(litterConf, &amap);
        ghlit1::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_GBLIT1: {
        const gblit1::AmapConf *litterConf = &conf->gblit1;
        gblit1::transPadr2PA(litterConf, &amap);
        gblit1::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
#ifdef USE_MEMSYS
    case LITTER_EXP2: {
        const exp2::AmapConf *litterConf = &(conf->exp2);
        exp2::transL32Pa(litterConf, &amap);
        exp2::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_EXP1: {
        const exp1::AmapConf *litterConf = &(conf->exp1);
        exp1::transL32Pa(litterConf, &amap);
        exp1::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
#endif
    default:
        AMAP_ASSERT(0 && "Unsupported litter!");
        return;
    }

    *pa = amap.pa;
}

void mapXbarToDramV1(const void *amapConf, const MemParamsV1 *memParams, const XbarParamsV1 *xbarParams, DramParamsV1 *dramParams) {

    AddressMapV1 amap;
    amap.pteKind  = (AmapPteKind)memParams->pteKind;
    amap.pageSize = (AmapPageSize)memParams->pageSize;
    amap.aperture = (AmapAperture)memParams->aperture;
    amap.swizid = memParams->remoteSwizid;

    amap.padr         = xbarParams->padr;
    amap.partition    = xbarParams->partition;
    amap.slice        = xbarParams->slice;
    amap.l2SectorMask = xbarParams->l2SectorMask; 

    amap.l2Offset = 0;
    // The gmlit4 amap code does not set pseudochannel when there is only one channel
    amap.pseudoChannel = 0;


    const AmapConfV1 *conf  = (const AmapConfV1 *)amapConf;
    switch(conf->litter) {
        case LITTER_GMLIT4: {
            const gmlit4::AmapConf *gmlit4Conf = &conf->gmlit4; 
            gmlit4::transPadr2RBC(gmlit4Conf, &amap);
            gmlit4::debugAmap(gmlit4Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GPLIT3: {
            const gplit3::AmapConf *gplit3Conf = &conf->gplit3; 
            gplit3::transPadr2RBC(gplit3Conf, &amap);
            gplit3::debugAmap(gplit3Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GPLIT4: {
            const gplit4::AmapConf *gplit4Conf = &conf->gplit4;
            gplit4::transPadr2RBC(gplit4Conf, &amap);
            gplit4::debugAmap(gplit4Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GVLIT1: {
            const gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1; 
            gvlit1::transPadr2RBC(gvlit1Conf, &amap);
            gvlit1::debugAmap(gvlit1Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GVLIT5: {
            const gvlit5::AmapConf *gvlit5Conf = &conf->gvlit5;
            gvlit5::transPadr2RBC(gvlit5Conf, &amap);
            gvlit5::debugAmap(gvlit5Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_TULIT2: {
            const tulit2::AmapConf *tulit2Conf = &conf->tulit2; 
            tulit2::transPadr2RBC(tulit2Conf, &amap);
            tulit2::debugAmap(tulit2Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GALIT1: {
            const galit1::AmapConf *litterConf = &conf->galit1;
            galit1::transPadr2RBC(litterConf, &amap);
            galit1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GALIT2: {
            const galit2::AmapConf *litterConf = &conf->galit2;
            galit2::transPadr2RBC(litterConf, &amap);
            galit2::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
		case LITTER_GALIT5: {
			const galit5::AmapConf *litterConf = &conf->galit5;
			galit5::transPadr2RBC(litterConf, &amap);
			galit5::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
		case LITTER_ADLIT5: {
			const adlit5::AmapConf *litterConf = &conf->adlit5;
			adlit5::transPadr2RBC(litterConf, &amap);
			adlit5::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
		case LITTER_GHLIT1: {
			const ghlit1::AmapConf *litterConf = &conf->ghlit1;
			ghlit1::transPadr2RBC(litterConf, &amap);
			ghlit1::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
        case LITTER_GBLIT1: {
            const gblit1::AmapConf *litterConf = &conf->gblit1;
            gblit1::transPadr2RBC(litterConf, &amap);
            gblit1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
#ifdef USE_MEMSYS
        case LITTER_PERFSIM: {
            const tulit3::AmapConf *litterConf = &(conf->tulit3);
            tulit3::transPadr2RBC(litterConf, &amap);
            tulit3::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP0: {
            const exp0::AmapConf *litterConf = &(conf->exp0);
            exp0::transPadr2RBC(litterConf, &amap);
            exp0::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP1: {
            const exp1::AmapConf *litterConf = &(conf->exp1);
            exp1::transPadr2RBC(litterConf, &amap);
            exp1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP2: {
            const exp2::AmapConf *litterConf = &(conf->exp2);
            exp2::transPadr2RBC(litterConf, &amap);
            exp2::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
#endif
        default:
            AMAP_ASSERT(0 && "Unsupported litter!");
            return;
    }

    dramParams->row           = amap.row;
    dramParams->bank          = amap.bank;
    dramParams->column        = amap.column;
    dramParams->extBank       = amap.extBank;
    dramParams->subPartition  = amap.subPartition;
    dramParams->pseudoChannel = amap.pseudoChannel;
    dramParams->partition     = amap.partition;
}

void mapDramToXbarV1(const void *amapConf, const MemParamsV1 *memParams, const DramParamsV1 *dramParams, XbarParamsV1 *xbarParams) {

    AddressMapV1 amap;
    amap.pteKind  = (AmapPteKind)memParams->pteKind;
    amap.pageSize = (AmapPageSize)memParams->pageSize;
    amap.aperture = (AmapAperture)memParams->aperture;
    amap.swizid = memParams->remoteSwizid;

    amap.row           = dramParams->row;
    amap.bank          = dramParams->bank;
    amap.column        = dramParams->column;
    amap.extBank       = dramParams->extBank;
    amap.subPartition  = dramParams->subPartition;
    amap.pseudoChannel = dramParams->pseudoChannel;
    amap.partition     = dramParams->partition;

    const AmapConfV1 *conf  = (const AmapConfV1 *)amapConf;
    switch(conf->litter) {
        case LITTER_GMLIT4: {
            const gmlit4::AmapConf *gmlit4Conf = &conf->gmlit4;
            gmlit4::transRBC2Padr(gmlit4Conf, &amap);
            gmlit4::debugAmap(gmlit4Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GPLIT3: {
            const gplit3::AmapConf *gplit3Conf = &conf->gplit3;
            gplit3::transRBC2Padr(gplit3Conf, &amap);
            gplit3::debugAmap(gplit3Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GPLIT4: {
            const gplit4::AmapConf *gplit4Conf = &conf->gplit4;
            gplit4::transRBC2Padr(gplit4Conf, &amap);
            gplit4::debugAmap(gplit4Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GVLIT1: {
            const gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1; 
            gvlit1::transRBC2Padr(gvlit1Conf, &amap);
            gvlit1::debugAmap(gvlit1Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GVLIT5: {
            const gvlit5::AmapConf *gvlit5Conf = &conf->gvlit5;
            gvlit5::transRBC2Padr(gvlit5Conf, &amap);
            gvlit5::debugAmap(gvlit5Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_TULIT2: {
            const tulit2::AmapConf *tulit2Conf = &conf->tulit2; 
            tulit2::transRBC2Padr(tulit2Conf, &amap);
            tulit2::debugAmap(tulit2Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GALIT1: {
            const galit1::AmapConf *litterConf = &conf->galit1;
            galit1::transRBC2Padr(litterConf, &amap);
            galit1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GALIT2: {
            const galit2::AmapConf *litterConf = &conf->galit2;
            galit2::transRBC2Padr(litterConf, &amap);
            galit2::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
		case LITTER_GALIT5: {
			const galit5::AmapConf *litterConf = &conf->galit5;
			galit5::transRBC2Padr(litterConf, &amap);
			galit5::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
		case LITTER_ADLIT5: {
			const adlit5::AmapConf *litterConf = &conf->adlit5;
			adlit5::transRBC2Padr(litterConf, &amap);
			adlit5::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
		case LITTER_GHLIT1: {
			const ghlit1::AmapConf *litterConf = &conf->ghlit1;
			ghlit1::transRBC2Padr(litterConf, &amap);
			ghlit1::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
        case LITTER_GBLIT1: {
            const gblit1::AmapConf *litterConf = &conf->gblit1;
            gblit1::transRBC2Padr(litterConf, &amap);
            gblit1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
#ifdef USE_MEMSYS
        case LITTER_PERFSIM: {
            const tulit3::AmapConf *litterConf = &(conf->tulit3);
            tulit3::transRBC2Padr(litterConf, &amap);
            tulit3::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP0: {
            const exp0::AmapConf *litterConf = &(conf->exp0);
            exp0::transRBC2Padr(litterConf, &amap);
            exp0::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP1: {
            const exp1::AmapConf *litterConf = &(conf->exp1);
            exp1::transRBC2Padr(litterConf, &amap);
            exp1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP2: {
            const exp2::AmapConf *litterConf = &(conf->exp2);
            exp2::transRBC2Padr(litterConf, &amap);
            exp2::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
#endif
        default:
            AMAP_ASSERT(0 && "Unsupported litter!");
            return;
    }

    xbarParams->padr         = amap.padr;
    xbarParams->partition    = amap.partition;
    xbarParams->slice        = amap.slice;
    xbarParams->l2SectorMask = amap.l2SectorMask;
}

void mapDramToRamifV1(const void *amapConf, const MemParamsV1 *memParams, const DramParamsV1 *dramParams, uint64_t *ramif) {
    AddressMapV1 amap;
    amap.pteKind = (AmapPteKind)memParams->pteKind;
    amap.pageSize = (AmapPageSize)memParams->pageSize;
    amap.aperture = (AmapAperture)memParams->aperture;
    amap.swizid = memParams->remoteSwizid;

    amap.row = dramParams->row;
    amap.bank = dramParams->bank;
    amap.column = dramParams->column;
    amap.extBank = dramParams->extBank;
    amap.subPartition = dramParams->subPartition;
    amap.pseudoChannel = dramParams->pseudoChannel;
    amap.partition = dramParams->partition;

    const AmapConfV1 *conf = (const AmapConfV1 *)amapConf;
    switch (conf->litter) {
    case LITTER_GMLIT4: {
        const gmlit4::AmapConf *gmlit4Conf = &conf->gmlit4;
        gmlit4::computeRBSC2Ramif(gmlit4Conf, &amap);
        gmlit4::debugAmap(gmlit4Conf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_GPLIT3: {
        const gplit3::AmapConf *gplit3Conf = &conf->gplit3;
        gplit3::computeRBSC2Ramif(gplit3Conf, &amap);
        gplit3::debugAmap(gplit3Conf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_GPLIT4: {
        const gplit4::AmapConf *gplit4Conf = &conf->gplit4;
        gplit4::computeRBSC2Ramif(gplit4Conf, &amap);
        gplit4::debugAmap(gplit4Conf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_GVLIT1: {
        const gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1;
        gvlit1::computeRBSC2Ramif(gvlit1Conf, &amap);
        gvlit1::debugAmap(gvlit1Conf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_GVLIT5: {
        const gvlit5::AmapConf *gvlit5Conf = &conf->gvlit5;
        gvlit5::computeRBSC2Ramif(gvlit5Conf, &amap);
        gvlit5::debugAmap(gvlit5Conf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_TULIT2: {
        const tulit2::AmapConf *tulit2Conf = &conf->tulit2;
        tulit2::computeRBSC2Ramif(tulit2Conf, &amap);
        tulit2::debugAmap(tulit2Conf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_GALIT1: {
        const galit1::AmapConf *litterConf = &conf->galit1;
        galit1::computeRBSC2Ramif(litterConf, &amap);
        galit1::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_GALIT2: {
        const galit2::AmapConf *litterConf = &conf->galit2;
        galit2::computeRBSC2Ramif(litterConf, &amap);
        galit2::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
	case LITTER_GALIT5: {
		const galit5::AmapConf *litterConf = &conf->galit5;
		galit5::computeRBSC2Ramif(litterConf, &amap);
		galit5::debugAmap(litterConf, &amap, __FUNCTION__);
		break;
	}
	case LITTER_ADLIT5: {
		const adlit5::AmapConf *litterConf = &conf->adlit5;
		adlit5::computeRBSC2Ramif(litterConf, &amap);
		adlit5::debugAmap(litterConf, &amap, __FUNCTION__);
		break;
	}
	case LITTER_GHLIT1: {
		const ghlit1::AmapConf *litterConf = &conf->ghlit1;
		ghlit1::computeRBSC2Ramif(litterConf, &amap);
		ghlit1::debugAmap(litterConf, &amap, __FUNCTION__);
		break;
	}
    case LITTER_GBLIT1: {
        const gblit1::AmapConf *litterConf = &conf->gblit1;
        gblit1::computeRBSC2Ramif(litterConf, &amap);
        gblit1::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
#ifdef USE_MEMSYS
    case LITTER_PERFSIM: {
        const tulit3::AmapConf *litterConf = &(conf->tulit3);
        tulit3::computeRBSC2Ramif(litterConf, &amap);
        tulit3::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_EXP0: {
        const exp0::AmapConf *litterConf = &(conf->exp0);
        exp0::computeRBSC2Ramif(litterConf, &amap);
        exp0::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_EXP1: {
        const exp1::AmapConf *litterConf = &(conf->exp1);
        exp1::computeRBSC2Ramif(litterConf, &amap);
        exp1::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_EXP2: {
        const exp2::AmapConf *litterConf = &(conf->exp2);
        exp2::computeRBSC2Ramif(litterConf, &amap);
        exp2::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
#endif
    default:
        AMAP_ASSERT(0 && "Unsupported litter!");
        return;
    }

    *ramif = amap.ramif;
}

void mapPaToMmuV1(const void *amapConf, const MemParamsV1 *memParams, const uint64_t pa, MmuParamsV1 *mmuParams) {

    AddressMapV1 amap;
    amap.pteKind  = (AmapPteKind)memParams->pteKind;
    amap.pageSize = (AmapPageSize)memParams->pageSize;
    amap.aperture = (AmapAperture)memParams->aperture;
    amap.pa = pa;
    amap.swizid = memParams->remoteSwizid;

    const AmapConfV1 *conf  = (const AmapConfV1 *)amapConf;
    switch(conf->litter) {
        case LITTER_GMLIT4: {
            const gmlit4::AmapConf *gmlit4Conf = &conf->gmlit4; 
            gmlit4::transPA2Paks(gmlit4Conf, &amap);
            gmlit4::debugAmap(gmlit4Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GPLIT3: {
            const gplit3::AmapConf *gplit3Conf = &conf->gplit3; 
            gplit3::transPA2Paks(gplit3Conf, &amap);
            gplit3::debugAmap(gplit3Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GPLIT4: {
            const gplit4::AmapConf *gplit4Conf = &conf->gplit4;
            gplit4::transPA2Paks(gplit4Conf, &amap);
            gplit4::debugAmap(gplit4Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GVLIT1: {
            const gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1; 
            gvlit1::transPA2Paks(gvlit1Conf, &amap);
            gvlit1::debugAmap(gvlit1Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GVLIT5: {
            const gvlit5::AmapConf *gvlit5Conf = &conf->gvlit5;
            gvlit5::transPA2Paks(gvlit5Conf, &amap);
            gvlit5::debugAmap(gvlit5Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_TULIT2: {
            const tulit2::AmapConf *tulit2Conf = &conf->tulit2; 
            tulit2::transPA2Paks(tulit2Conf, &amap);
            tulit2::debugAmap(tulit2Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GALIT1: {
            const galit1::AmapConf *litterConf = &conf->galit1;
            galit1::transPA2Padr(litterConf, &amap);
            galit1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GALIT2: {
            const galit2::AmapConf *litterConf = &conf->galit2;
            galit2::transPA2Padr(litterConf, &amap);
            galit2::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
		case LITTER_GALIT5: {
			const galit5::AmapConf *litterConf = &conf->galit5;
			galit5::transPA2Padr(litterConf, &amap);
			galit5::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
		case LITTER_ADLIT5: {
			const adlit5::AmapConf *litterConf = &conf->adlit5;
			adlit5::transPA2Padr(litterConf, &amap);
			adlit5::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
		case LITTER_GHLIT1: {
			const ghlit1::AmapConf *litterConf = &conf->ghlit1;
			ghlit1::transPA2Padr(litterConf, &amap);
			ghlit1::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
        case LITTER_GBLIT1: {
            const gblit1::AmapConf *litterConf = &conf->gblit1;
            gblit1::transPA2Padr(litterConf, &amap);
            gblit1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
#ifdef USE_MEMSYS
        case LITTER_PERFSIM: {
            const tulit3::AmapConf *litterConf = &(conf->tulit3);
            tulit3::transPA2Padr(litterConf, &amap);
            tulit3::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP0: {
            const exp0::AmapConf *litterConf = &(conf->exp0);
            exp0::transPA2Padr(litterConf, &amap);
            exp0::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP1: {
            const exp1::AmapConf *litterConf = &(conf->exp1);
            exp1::transPA2Padr(litterConf, &amap);
            exp1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP2: {
            const exp2::AmapConf *litterConf = &(conf->exp2);
            exp2::transPA2Padr(litterConf, &amap);
            exp2::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
#endif
        default:
            AMAP_ASSERT(0 && "Unsupported litter!");
            return;
    }

    mmuParams->paks      = amap.paks;
    mmuParams->quotient  = amap.quotient;
    mmuParams->remainder = amap.remainder;
    mmuParams->offset    = amap.offset;
}

void mapXbarToMmuV1(const void *amapConf, const MemParamsV1 *memParams, const XbarParamsV1 *xbarParams, MmuParamsV1 *mmuParams) {

    AddressMapV1 amap;
    amap.pteKind  = (AmapPteKind)memParams->pteKind;
    amap.pageSize = (AmapPageSize)memParams->pageSize;
    amap.aperture = (AmapAperture)memParams->aperture;
    amap.swizid = memParams->remoteSwizid;

    amap.padr         = xbarParams->padr;
    amap.partition    = xbarParams->partition;
    amap.slice        = xbarParams->slice;
    amap.l2SectorMask = xbarParams->l2SectorMask; 

    amap.swizid = memParams->remoteSwizid;

    const AmapConfV1 *conf  = (const AmapConfV1 *)amapConf;
    switch(conf->litter) {
        case LITTER_GMLIT4: {
            const gmlit4::AmapConf *gmlit4Conf = &conf->gmlit4; 
            gmlit4::transXbar2Paks(gmlit4Conf, &amap);
            gmlit4::debugAmap(gmlit4Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GPLIT3: {
            const gplit3::AmapConf *gplit3Conf = &conf->gplit3; 
            gplit3::transXbar2Paks(gplit3Conf, &amap);
            gplit3::debugAmap(gplit3Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GPLIT4: {
            const gplit4::AmapConf *gplit4Conf = &conf->gplit4;
            gplit4::transXbar2Paks(gplit4Conf, &amap);
            gplit4::debugAmap(gplit4Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GVLIT1: {
            const gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1; 
            gvlit1::transXbar2Paks(gvlit1Conf, &amap);
            gvlit1::debugAmap(gvlit1Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GVLIT5: {
            const gvlit5::AmapConf *gvlit5Conf = &conf->gvlit5;
            gvlit5::transXbar2Paks(gvlit5Conf, &amap);
            gvlit5::debugAmap(gvlit5Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_TULIT2: {
            const tulit2::AmapConf *tulit2Conf = &conf->tulit2; 
            tulit2::transXbar2Paks(tulit2Conf, &amap);
            tulit2::debugAmap(tulit2Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GALIT1: {
            const galit1::AmapConf *litterConf = &conf->galit1;
            galit1::transXbar2Paks(litterConf, &amap);
            galit1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GALIT2: {
            const galit2::AmapConf *litterConf = &conf->galit2;
            galit2::transXbar2Paks(litterConf, &amap);
            galit2::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
		case LITTER_GALIT5: {
			const galit5::AmapConf *litterConf = &conf->galit5;
			galit5::transXbar2Paks(litterConf, &amap);
			galit5::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
		case LITTER_ADLIT5: {
			const adlit5::AmapConf *litterConf = &conf->adlit5;
			adlit5::transXbar2Paks(litterConf, &amap);
			adlit5::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
		case LITTER_GHLIT1: {
			const ghlit1::AmapConf *litterConf = &conf->ghlit1;
			ghlit1::transXbar2Paks(litterConf, &amap);
			ghlit1::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
        case LITTER_GBLIT1: {
            const gblit1::AmapConf *litterConf = &conf->gblit1;
            gblit1::transXbar2Paks(litterConf, &amap);
            gblit1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
#ifdef USE_MEMSYS
        case LITTER_PERFSIM: {
            const tulit3::AmapConf *litterConf = &(conf->tulit3);
            tulit3::transXbar2Paks(litterConf, &amap);
            tulit3::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP0: {
            const exp0::AmapConf *litterConf = &(conf->exp0);
            exp0::transXbar2Paks(litterConf, &amap);
            exp0::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP1: {
            const exp1::AmapConf *litterConf = &(conf->exp1);
            exp1::transXbar2Paks(litterConf, &amap);
            exp1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP2: {
            const exp2::AmapConf *litterConf = &(conf->exp2);
            exp2::transXbar2Paks(litterConf, &amap);
            exp2::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
#endif
        default:
            AMAP_ASSERT(0 && "Unsupported litter!");
            return;
    }

    mmuParams->paks      = amap.paks;
    mmuParams->quotient  = amap.quotient;
    mmuParams->remainder = amap.remainder;
    mmuParams->offset    = amap.offset;
}

void mapPaToL2V1(const void *amapConf, const MemParamsV1 *memParams, const uint64_t pa, L2ParamsV1 *l2Params) {

    AddressMapV1 amap;
    amap.pteKind  = (AmapPteKind)memParams->pteKind;
    amap.pageSize = (AmapPageSize)memParams->pageSize;
    amap.aperture = (AmapAperture)memParams->aperture;
    amap.swizid = memParams->remoteSwizid;
    amap.pa = pa;

    amap.swizid = memParams->remoteSwizid;

    const AmapConfV1 *conf  = (const AmapConfV1 *)amapConf;
    switch(conf->litter) {
        case LITTER_GMLIT4: {
            const gmlit4::AmapConf *gmlit4Conf = &conf->gmlit4; 
            gmlit4::transPA2Padr(gmlit4Conf, &amap);
            gmlit4::debugAmap(gmlit4Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GPLIT3: {
            const gplit3::AmapConf *gplit3Conf = &conf->gplit3; 
            gplit3::transPA2Padr(gplit3Conf, &amap);
            gplit3::debugAmap(gplit3Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GPLIT4: {
            const gplit4::AmapConf *gplit4Conf = &conf->gplit4;
            gplit4::transPA2Padr(gplit4Conf, &amap);
            gplit4::debugAmap(gplit4Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GVLIT1: {
            const gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1; 
            gvlit1::transPA2Padr(gvlit1Conf, &amap);
            gvlit1::debugAmap(gvlit1Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GVLIT5: {
            const gvlit5::AmapConf *gvlit5Conf = &conf->gvlit5;
            gvlit5::transPA2Padr(gvlit5Conf, &amap);
            gvlit5::debugAmap(gvlit5Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_TULIT2: {
            const tulit2::AmapConf *tulit2Conf = &conf->tulit2; 
            tulit2::transPA2Padr(tulit2Conf, &amap);
            tulit2::debugAmap(tulit2Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GALIT1: {
            const galit1::AmapConf *litterConf = &conf->galit1;
            galit1::transPA2Padr(litterConf, &amap);
            galit1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GALIT2: {
            const galit2::AmapConf *litterConf = &conf->galit2;
            galit2::transPA2Padr(litterConf, &amap);
            galit2::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
		case LITTER_GALIT5: {
			const galit5::AmapConf *litterConf = &conf->galit5;
			galit5::transPA2Padr(litterConf, &amap);
			galit5::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
		case LITTER_ADLIT5: {
			const adlit5::AmapConf *litterConf = &conf->adlit5;
			adlit5::transPA2Padr(litterConf, &amap);
			adlit5::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
		case LITTER_GHLIT1: {
			const ghlit1::AmapConf *litterConf = &conf->ghlit1;
			ghlit1::transPA2Padr(litterConf, &amap);
			ghlit1::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
        case LITTER_GBLIT1: {
            const gblit1::AmapConf *litterConf = &conf->gblit1;
            gblit1::transPA2Padr(litterConf, &amap);
            gblit1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
#ifdef USE_MEMSYS
        case LITTER_PERFSIM: {
            const tulit3::AmapConf *litterConf = &(conf->tulit3);
            tulit3::transPA2Padr(litterConf, &amap);
            tulit3::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP0: {
            const exp0::AmapConf *litterConf = &(conf->exp0);
            exp0::transPA2Padr(litterConf, &amap);
            exp0::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP1: {
            const exp1::AmapConf *litterConf = &(conf->exp1);
            exp1::transPA2Padr(litterConf, &amap);
            exp1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP2: {
            const exp2::AmapConf *litterConf = &(conf->exp2);
            exp2::transPA2Padr(litterConf, &amap);
            exp2::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
#endif
        default:
            AMAP_ASSERT(0 && "Unsupported litter!");
            return;
    }

    l2Params->addrin = amap.l2addrin;
    l2Params->tag    = amap.l2Tag;
    l2Params->set    = amap.l2Set;
    l2Params->bank   = amap.l2Bank;
    l2Params->offset = amap.l2Offset;
}

void mapPaToL3V1(const void *amapConf, const MemParamsV1 *memParams, const uint64_t pa, L3ParamsV1 *l3Params) {

    AddressMapV1 amap;
    amap.pteKind = (AmapPteKind)memParams->pteKind;
    amap.pageSize = (AmapPageSize)memParams->pageSize;
    amap.aperture = (AmapAperture)memParams->aperture;
    amap.swizid = memParams->remoteSwizid;
    amap.pa = pa;

    amap.swizid = memParams->remoteSwizid;

    const AmapConfV1 *conf = (const AmapConfV1 *)amapConf;
    switch (conf->litter) {
        // place holder. so we don't get compile errors
    case LITTER_GHLIT1: {
        const ghlit1::AmapConf *litterConf = &conf->ghlit1;
        ghlit1::transPA2Padr(litterConf, &amap);
        ghlit1::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_GBLIT1: {
        const gblit1::AmapConf *litterConf = &conf->gblit1;
        gblit1::transPA2Padr(litterConf, &amap);
        gblit1::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
#ifdef USE_MEMSYS
    case LITTER_EXP2: {
        const exp2::AmapConf *litterConf = &(conf->exp2);
        exp2::transPA2L3(litterConf, &amap);
        exp2::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_EXP1: {
        const exp1::AmapConf *litterConf = &(conf->exp1);
        exp1::transPA2L3(litterConf, &amap);
        exp1::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
#endif
    default:
        AMAP_ASSERT(0 && "Unsupported litter!");
        return;
    }

    l3Params->l3Partition = amap.l3Partition;
    l3Params->l3Slice = amap.l3Slice;
    l3Params->l3Padr = amap.l3Padr;
    l3Params->l3SectorMask = amap.l3SectorMask;
    l3Params->l3addrin = amap.l3addrin;
    l3Params->l3tag = amap.l3Tag;
    l3Params->l3set = amap.l3Set;
    l3Params->l3bank = amap.l3Bank;
    l3Params->l3offset = amap.l3Offset;
}

void transAnchorAddressV1(const void *amapConf, const MemParamsV1 *memParams, const AnchorParamsV1 *anchorAddress, AnchorParamsV1 *outputRaw) {
    AddressMapV1 amap;
    amap.pteKind = (AmapPteKind)memParams->pteKind;
    amap.pageSize = (AmapPageSize)memParams->pageSize;
    amap.aperture = (AmapAperture)memParams->aperture;
    amap.swizid = memParams->remoteSwizid;
    amap.padr = anchorAddress->padr;
    amap.slice = anchorAddress->slice;
    amap.offset = anchorAddress->offset;

    const AmapConfV1 *conf = (const AmapConfV1 *)amapConf;
    switch (conf->litter) {
    case LITTER_GALIT1: {
        const galit1::AmapConf *litterConf = &conf->galit1;
        galit1::transAnchor(litterConf, &amap);
        galit1::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_TULIT2: {
        const tulit2::AmapConf *litterConf = &conf->tulit2;
        tulit2::transAnchor(litterConf, &amap);
        tulit2::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_GALIT2: {
        const galit2::AmapConf *litterConf = &conf->galit2;
        galit2::transAnchor(litterConf, &amap);
        galit2::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
	case LITTER_GALIT5: {
		const galit5::AmapConf *litterConf = &conf->galit5;
		galit5::transAnchor(litterConf, &amap);
		galit5::debugAmap(litterConf, &amap, __FUNCTION__);
		break;
	}
	case LITTER_ADLIT5: {
		const adlit5::AmapConf *litterConf = &conf->adlit5;
		adlit5::transAnchor(litterConf, &amap);
		adlit5::debugAmap(litterConf, &amap, __FUNCTION__);
		break;
	}
	case LITTER_GHLIT1: {
		const ghlit1::AmapConf *litterConf = &conf->ghlit1;
		ghlit1::transAnchor(litterConf, &amap);
		ghlit1::debugAmap(litterConf, &amap, __FUNCTION__);
		break;
	}
    case LITTER_GBLIT1: {
        const gblit1::AmapConf *litterConf = &conf->gblit1;
        gblit1::transAnchor(litterConf, &amap);
        gblit1::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
#ifdef USE_MEMSYS
    case LITTER_PERFSIM: {
        const tulit3::AmapConf *litterConf = &(conf->tulit3);
        tulit3::transAnchor(litterConf, &amap);
        tulit3::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_EXP0: {
        const exp0::AmapConf *litterConf = &(conf->exp0);
        exp0::transAnchor(litterConf, &amap);
        exp0::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_EXP1: {
        const exp1::AmapConf *litterConf = &(conf->exp1);
        exp1::transAnchor(litterConf, &amap);
        exp1::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_EXP2: {
        const exp2::AmapConf *litterConf = &(conf->exp2);
        exp2::transAnchor(litterConf, &amap);
        exp2::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
#endif
    default:
        AMAP_ASSERT(0 && "Unsupported litter!");
        return;
    }

    outputRaw->padr = amap.padr;
    outputRaw->slice = amap.slice;
    outputRaw->offset = amap.offset;
}

void mapPaToRamifV1(const void *amapConf, const MemParamsV1 *memParams, const uint64_t pa, uint64_t *ramif) {

    AddressMapV1 amap;
    amap.pteKind  = (AmapPteKind)memParams->pteKind;
    amap.pageSize = (AmapPageSize)memParams->pageSize;
    amap.aperture = (AmapAperture)memParams->aperture;
    amap.swizid = memParams->remoteSwizid;
    amap.pa = pa;

    // The gmlit4 amap code does not set pseudochannel when there is only one channel
    amap.pseudoChannel = 0;

    amap.swizid = memParams->remoteSwizid;

    const AmapConfV1 *conf  = (const AmapConfV1 *)amapConf;
    switch(conf->litter) {
        case LITTER_GMLIT4: {
            const gmlit4::AmapConf *gmlit4Conf = &conf->gmlit4; 
            gmlit4::transPA2RBC(gmlit4Conf, &amap);
            gmlit4::debugAmap(gmlit4Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GPLIT3: {
            const gplit3::AmapConf *gplit3Conf = &conf->gplit3; 
            gplit3::transPA2RBC(gplit3Conf, &amap);
            gplit3::debugAmap(gplit3Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GPLIT4: {
            const gplit4::AmapConf *gplit4Conf = &conf->gplit4;
            gplit4::transPA2RBC(gplit4Conf, &amap);
            gplit4::debugAmap(gplit4Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GVLIT1: {
            const gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1; 
            gvlit1::transPA2RBC(gvlit1Conf, &amap);
            gvlit1::debugAmap(gvlit1Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GVLIT5: {
            const gvlit5::AmapConf *gvlit5Conf = &conf->gvlit5;
            gvlit5::transPA2RBC(gvlit5Conf, &amap);
            gvlit5::debugAmap(gvlit5Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_TULIT2: {
            const tulit2::AmapConf *tulit2Conf = &conf->tulit2; 
            tulit2::transPA2RBC(tulit2Conf, &amap);
            tulit2::debugAmap(tulit2Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GALIT1: {
            const galit1::AmapConf *litterConf = &conf->galit1;
            galit1::transPA2RBC(litterConf, &amap);
            galit1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GALIT2: {
            const galit2::AmapConf *litterConf = &conf->galit2;
            galit2::transPA2RBC(litterConf, &amap);
            galit2::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
		case LITTER_GALIT5: {
			const galit5::AmapConf *litterConf = &conf->galit5;
			galit5::transPA2RBC(litterConf, &amap);
			galit5::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
		case LITTER_ADLIT5: {
			const adlit5::AmapConf *litterConf = &conf->adlit5;
			adlit5::transPA2RBC(litterConf, &amap);
			adlit5::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
		case LITTER_GHLIT1: {
			const ghlit1::AmapConf *litterConf = &conf->ghlit1;
			ghlit1::transPA2RBC(litterConf, &amap);
			ghlit1::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
        case LITTER_GBLIT1: {
            const gblit1::AmapConf *litterConf = &conf->gblit1;
            gblit1::transPA2RBC(litterConf, &amap);
            gblit1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
#ifdef USE_MEMSYS
        case LITTER_PERFSIM: {
            const tulit3::AmapConf *litterConf = &(conf->tulit3);
            tulit3::transPA2RBC(litterConf, &amap);
            tulit3::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP0: {
            const exp0::AmapConf *litterConf = &(conf->exp0);
            exp0::transPA2RBC(litterConf, &amap);
            exp0::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP1: {
            const exp1::AmapConf *litterConf = &(conf->exp1);
            exp1::transPA2RBC(litterConf, &amap);
            exp1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP2: {
            const exp2::AmapConf *litterConf = &(conf->exp2);
            exp2::transPA2RBC(litterConf, &amap);
            exp2::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
#endif
        default:
            AMAP_ASSERT(0 && "Unsupported litter!");
            return;
    }

    *ramif = (amap.ramif | (pa & 0x3));
}

void mapRamifToPaV1(const void *amapConf, const MemParamsV1 *memParams, const uint64_t ramif, uint64_t* pa) {

    AddressMapV1 amap;
    amap.pteKind  = (AmapPteKind)memParams->pteKind;
    amap.pageSize = (AmapPageSize)memParams->pageSize;
    amap.aperture = (AmapAperture)memParams->aperture;
    amap.swizid = memParams->remoteSwizid;
    amap.ramif = ramif;

    const AmapConfV1 *conf  = (const AmapConfV1 *)amapConf;
    switch(conf->litter) {
        case LITTER_GMLIT4: {
            const gmlit4::AmapConf *gmlit4Conf = &conf->gmlit4; 
            gmlit4::transRamif2PA(gmlit4Conf, &amap);
            gmlit4::debugAmap(gmlit4Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GPLIT3: {
            const gplit3::AmapConf *gplit3Conf = &conf->gplit3; 
            gplit3::transRamif2PA(gplit3Conf, &amap);
            gplit3::debugAmap(gplit3Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GPLIT4: {
            const gplit4::AmapConf *gplit4Conf = &conf->gplit4;
            gplit4::transRamif2PA(gplit4Conf, &amap);
            gplit4::debugAmap(gplit4Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GVLIT1: {
            const gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1; 
            gvlit1::transRamif2PA(gvlit1Conf, &amap);
            gvlit1::debugAmap(gvlit1Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GVLIT5: {
            const gvlit5::AmapConf *gvlit5Conf = &conf->gvlit5;
            gvlit5::transRamif2PA(gvlit5Conf, &amap);
            gvlit5::debugAmap(gvlit5Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_TULIT2: {
            const tulit2::AmapConf *tulit2Conf = &conf->tulit2; 
            tulit2::transRamif2PA(tulit2Conf, &amap);
            tulit2::debugAmap(tulit2Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GALIT1: {
            const galit1::AmapConf *litterConf = &conf->galit1;
            galit1::transRamif2PA(litterConf, &amap);
            galit1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GALIT2: {
            const galit2::AmapConf *litterConf = &conf->galit2;
            galit2::transRamif2PA(litterConf, &amap);
            galit2::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
		case LITTER_GALIT5: {
			const galit5::AmapConf *litterConf = &conf->galit5;
			galit5::transRamif2PA(litterConf, &amap);
			galit5::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
		case LITTER_ADLIT5: {
			const adlit5::AmapConf *litterConf = &conf->adlit5;
			adlit5::transRamif2PA(litterConf, &amap);
			adlit5::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
		case LITTER_GHLIT1: {
			const ghlit1::AmapConf *litterConf = &conf->ghlit1;
			ghlit1::transRamif2PA(litterConf, &amap);
			ghlit1::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
        case LITTER_GBLIT1: {
            const gblit1::AmapConf *litterConf = &conf->gblit1;
            gblit1::transRamif2PA(litterConf, &amap);
            gblit1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
#ifdef USE_MEMSYS
        case LITTER_PERFSIM: {
            const tulit3::AmapConf *litterConf = &(conf->tulit3);
            tulit3::transRamif2PA(litterConf, &amap);
            tulit3::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP0: {
            const exp0::AmapConf *litterConf = &(conf->exp0);
            exp0::transRamif2PA(litterConf, &amap);
            exp0::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP1: {
            const exp1::AmapConf *litterConf = &(conf->exp1);
            exp1::transRamif2PA(litterConf, &amap);
            exp1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP2: {
            const exp2::AmapConf *litterConf = &(conf->exp2);
            exp2::transRamif2PA(litterConf, &amap);
            exp2::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
#endif
        default:
            AMAP_ASSERT(0 && "Unsupported litter!");
            return;
    }

    *pa = amap.pa;
}

void mapRamifToXbarV1(const void *amapConf, const MemParamsV1 *memParams, const uint64_t ramif, XbarParamsV1 *xbarParams) {

    AddressMapV1 amap;
    amap.pteKind = (AmapPteKind)memParams->pteKind;
    amap.pageSize = (AmapPageSize)memParams->pageSize;
    amap.aperture = (AmapAperture)memParams->aperture;
    amap.swizid = memParams->remoteSwizid;
    amap.ramif = ramif;

    const AmapConfV1 *conf = (const AmapConfV1 *)amapConf;
    switch (conf->litter) {
    case LITTER_GMLIT4: {
        const gmlit4::AmapConf *gmlit4Conf = &conf->gmlit4;
        gmlit4::transRamif2PA(gmlit4Conf, &amap);
        gmlit4::debugAmap(gmlit4Conf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_GPLIT3: {
        const gplit3::AmapConf *gplit3Conf = &conf->gplit3;
        gplit3::transRamif2PA(gplit3Conf, &amap);
        gplit3::debugAmap(gplit3Conf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_GPLIT4: {
        const gplit4::AmapConf *gplit4Conf = &conf->gplit4;
        gplit4::transRamif2PA(gplit4Conf, &amap);
        gplit4::debugAmap(gplit4Conf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_GVLIT1: {
        const gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1;
        gvlit1::transRamif2PA(gvlit1Conf, &amap);
        gvlit1::debugAmap(gvlit1Conf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_GVLIT5: {
        const gvlit5::AmapConf *gvlit5Conf = &conf->gvlit5;
        gvlit5::transRamif2PA(gvlit5Conf, &amap);
        gvlit5::debugAmap(gvlit5Conf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_TULIT2: {
        const tulit2::AmapConf *tulit2Conf = &conf->tulit2;
        tulit2::transRamif2PA(tulit2Conf, &amap);
        tulit2::debugAmap(tulit2Conf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_GALIT1: {
        const galit1::AmapConf *litterConf = &conf->galit1;
        galit1::transRamif2PA(litterConf, &amap);
        galit1::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_GALIT2: {
        const galit2::AmapConf *litterConf = &conf->galit2;
        galit2::transRamif2PA(litterConf, &amap);
        galit2::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
	case LITTER_GALIT5: {
		const galit5::AmapConf *litterConf = &conf->galit5;
		galit5::transRamif2PA(litterConf, &amap);
		galit5::debugAmap(litterConf, &amap, __FUNCTION__);
		break;
	}
	case LITTER_ADLIT5: {
		const adlit5::AmapConf *litterConf = &conf->adlit5;
		adlit5::transRamif2PA(litterConf, &amap);
		adlit5::debugAmap(litterConf, &amap, __FUNCTION__);
		break;
	}
	case LITTER_GHLIT1: {
		const ghlit1::AmapConf *litterConf = &conf->ghlit1;
		ghlit1::transRamif2PA(litterConf, &amap);
		ghlit1::debugAmap(litterConf, &amap, __FUNCTION__);
		break;
	}
    case LITTER_GBLIT1: {
        const gblit1::AmapConf *litterConf = &conf->gblit1;
        gblit1::transRamif2PA(litterConf, &amap);
        gblit1::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
#ifdef USE_MEMSYS
    case LITTER_PERFSIM: {
        const tulit3::AmapConf *litterConf = &(conf->tulit3);
        tulit3::transRamif2PA(litterConf, &amap);
        tulit3::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_EXP0: {
        const exp0::AmapConf *litterConf = &(conf->exp0);
        exp0::transRamif2PA(litterConf, &amap);
        exp0::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_EXP1: {
        const exp1::AmapConf *litterConf = &(conf->exp1);
        exp1::transRamif2PA(litterConf, &amap);
        exp1::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_EXP2: {
        const exp2::AmapConf *litterConf = &(conf->exp2);
        exp2::transRamif2PA(litterConf, &amap);
        exp2::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
#endif
    default:
        AMAP_ASSERT(0 && "Unsupported litter!");
        return;
    }

    xbarParams->l2SectorMask = amap.l2SectorMask;
    xbarParams->padr = amap.padr;
    xbarParams->partition = amap.partition;
    xbarParams->slice = amap.slice;
}

void mapXbarToRamifV1(const void *amapConf, const MemParamsV1 *memParams, const XbarParamsV1 *xbarParams, uint64_t *ramif) {

    AddressMapV1 amap;
    amap.pteKind  = (AmapPteKind)memParams->pteKind;
    amap.pageSize = (AmapPageSize)memParams->pageSize;
    amap.aperture = (AmapAperture)memParams->aperture;
    amap.swizid = memParams->remoteSwizid;

    amap.padr         = xbarParams->padr;
    amap.partition    = xbarParams->partition;
    amap.slice        = xbarParams->slice;
    amap.l2SectorMask = xbarParams->l2SectorMask; 

    amap.l2Offset = 0;
    // The gmlit4 amap code does not set pseudochannel when there is only one channel
    amap.pseudoChannel = 0;

    const AmapConfV1 *conf  = (const AmapConfV1 *)amapConf;
    switch(conf->litter) {
        case LITTER_GMLIT4: {
            const gmlit4::AmapConf *gmlit4Conf = &conf->gmlit4; 
            gmlit4::transPadr2RBC(gmlit4Conf, &amap);
            gmlit4::debugAmap(gmlit4Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GPLIT3: {
            const gplit3::AmapConf *gplit3Conf = &conf->gplit3; 
            gplit3::transPadr2RBC(gplit3Conf, &amap);
            gplit3::debugAmap(gplit3Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GPLIT4: {
            const gplit4::AmapConf *gplit4Conf = &conf->gplit4;
            gplit4::transPadr2RBC(gplit4Conf, &amap);
            gplit4::debugAmap(gplit4Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GVLIT1: {
            const gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1; 
            gvlit1::transPadr2RBC(gvlit1Conf, &amap);
            gvlit1::debugAmap(gvlit1Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GVLIT5: {
            const gvlit5::AmapConf *gvlit5Conf = &conf->gvlit5;
            gvlit5::transPadr2RBC(gvlit5Conf, &amap);
            gvlit5::debugAmap(gvlit5Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_TULIT2: {
            const tulit2::AmapConf *tulit2Conf = &conf->tulit2; 
            tulit2::transPadr2RBC(tulit2Conf, &amap);
            tulit2::debugAmap(tulit2Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GALIT1: {
            const galit1::AmapConf *litterConf = &conf->galit1;
            galit1::transPadr2PA(litterConf, &amap);
            // We need to recover the input again because with SMC the padr may get modified in the reverse mapping
            amap.padr = xbarParams->padr;
            galit1::transPadr2RBC(litterConf, &amap);
            galit1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GALIT2: {
            const galit2::AmapConf *litterConf = &conf->galit2;
            galit2::transPadr2PA(litterConf, &amap);
            // We need to recover the input again because with SMC the padr may get modified in the reverse mapping
            amap.padr = xbarParams->padr;
            galit2::transPadr2RBC(litterConf, &amap);
            galit2::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
		case LITTER_GALIT5: {
			const galit5::AmapConf *litterConf = &conf->galit5;
			galit5::transPadr2PA(litterConf, &amap);
			// We need to recover the input again because with SMC the padr may get modified in the reverse mapping
			amap.padr = xbarParams->padr;
			galit5::transPadr2RBC(litterConf, &amap);
			galit5::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
		case LITTER_ADLIT5: {
			const adlit5::AmapConf *litterConf = &conf->adlit5;
			adlit5::transPadr2PA(litterConf, &amap);
			// We need to recover the input again because with SMC the padr may get modified in the reverse mapping
			amap.padr = xbarParams->padr;
			adlit5::transPadr2RBC(litterConf, &amap);
			adlit5::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
		case LITTER_GHLIT1: {
			const ghlit1::AmapConf *litterConf = &conf->ghlit1;
			ghlit1::transPadr2PA(litterConf, &amap);
			// We need to recover the input again because with SMC the padr may get modified in the reverse mapping
			amap.padr = xbarParams->padr;
			ghlit1::transPadr2RBC(litterConf, &amap);
			ghlit1::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
        case LITTER_GBLIT1: {
            const gblit1::AmapConf *litterConf = &conf->gblit1;
            gblit1::transPadr2PA(litterConf, &amap);
            // We need to recover the input again because with SMC the padr may get modified in the reverse mapping
            amap.padr = xbarParams->padr;
            gblit1::transPadr2RBC(litterConf, &amap);
            gblit1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
#ifdef USE_MEMSYS
        case LITTER_PERFSIM: {
            const tulit3::AmapConf *litterConf = &(conf->tulit3);
            tulit3::transPadr2RBC(litterConf, &amap);
            tulit3::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP0: {
            const exp0::AmapConf *litterConf = &(conf->exp0);
            exp0::transPadr2RBC(litterConf, &amap);
            exp0::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP1: {
            const exp1::AmapConf *litterConf = &(conf->exp1);
            exp1::transPadr2RBC(litterConf, &amap);
            exp1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP2: {
            const exp2::AmapConf *litterConf = &(conf->exp2);
            exp2::transPadr2RBC(litterConf, &amap);
            exp2::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
#endif
        default:
            AMAP_ASSERT(0 && "Unsupported litter!");
            return;
    }

    *ramif = amap.ramif;
}

void transSliceToHubport(const void *amapConf, FBHubPortParamsV1 *fbHubPortParams) {
    AmapConfV1 *conf = (AmapConfV1 *)amapConf;

    AddressMapV1 amap;
    amap.slice = fbHubPortParams->slice;

    switch (conf->litter) {
        case LITTER_GPLIT3: {
            gplit3::AmapConf *gplit3Conf = &conf->gplit3;
            gplit3::transSlice2FBHubPort(gplit3Conf, &amap);
            gplit3::debugAmap(gplit3Conf, &amap);
            break;
        }
        case LITTER_GPLIT4: {
            gplit4::AmapConf *gplit4Conf = &conf->gplit4;
            gplit4::transSlice2FBHubPort(gplit4Conf, &amap);
            gplit4::debugAmap(gplit4Conf, &amap);
            break;
        }
        case LITTER_GVLIT1: {
            gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1;
            gvlit1::transSlice2FBHubPort(gvlit1Conf, &amap);
            gvlit1::debugAmap(gvlit1Conf, &amap);
            break;
        }
        case LITTER_GVLIT5: {
            gvlit5::AmapConf *gvlit5Conf = &conf->gvlit5;
            gvlit5::transSlice2FBHubPort(gvlit5Conf, &amap);
            gvlit5::debugAmap(gvlit5Conf, &amap);
            break;
        }
        case LITTER_TULIT2: {
            tulit2::AmapConf *tulit2Conf = &conf->tulit2;
            tulit2::transSlice2FBHubPort(tulit2Conf, &amap);
            tulit2::debugAmap(tulit2Conf, &amap);
            break;
        }
        case LITTER_GALIT1: {
            const galit1::AmapConf *litterConf = &conf->galit1;
            galit1::transSlice2FBHubPort(litterConf, &amap);
            galit1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GALIT2: {
            const galit2::AmapConf *litterConf = &conf->galit2;
            galit2::transSlice2FBHubPort(litterConf, &amap);
            galit2::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
		case LITTER_GALIT5: {
			const galit5::AmapConf *litterConf = &conf->galit5;
			galit5::transSlice2FBHubPort(litterConf, &amap);
			galit5::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
		case LITTER_ADLIT5: {
			const adlit5::AmapConf *litterConf = &conf->adlit5;
			adlit5::transSlice2FBHubPort(litterConf, &amap);
			adlit5::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
		case LITTER_GHLIT1: {
			const ghlit1::AmapConf *litterConf = &conf->ghlit1;
			ghlit1::transSlice2FBHubPort(litterConf, &amap);
			ghlit1::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
        case LITTER_GBLIT1: {
            const gblit1::AmapConf *litterConf = &conf->gblit1;
            gblit1::transSlice2FBHubPort(litterConf, &amap);
            gblit1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
#ifdef USE_MEMSYS
        case LITTER_PERFSIM: {
            const tulit3::AmapConf *litterConf = &(conf->tulit3);
            tulit3::transSlice2FBHubPort(litterConf, &amap);
            tulit3::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP0: {
            const exp0::AmapConf *litterConf = &(conf->exp0);
            exp0::transSlice2FBHubPort(litterConf, &amap);
            exp0::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP1: {
            const exp1::AmapConf *litterConf = &(conf->exp1);
            exp1::transSlice2FBHubPort(litterConf, &amap);
            exp1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP2: {
            const exp2::AmapConf *litterConf = &(conf->exp2);
            exp2::transSlice2FBHubPort(litterConf, &amap);
            exp2::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
#endif
        default:
            AMAP_ASSERT(0 && "Unsupported litter!");
            return;
    }

#ifndef NV_FBHUB_DEPRECATES_AMAP_HUBPORT
    fbHubPortParams->fbHubPort = amap.fbHubPort;
#endif
    fbHubPortParams->fbpId = amap.fbpId;

    return;
}

void transRawToHubport(const void *amapConf, FBHubPortParamsV1 *fbHubPortParams) {
	AmapConfV1 *conf = (AmapConfV1 *)amapConf;

	AddressMapV1 amap;
	amap.partition = fbHubPortParams->nodeId/2;
	amap.slice = fbHubPortParams->slice;

	switch (conf->litter) {
	case LITTER_GHLIT1: {
		const ghlit1::AmapConf *litterConf = &conf->ghlit1;
		ghlit1::transSlice2FBHubPort(litterConf, &amap);
		ghlit1::debugAmap(litterConf, &amap, __FUNCTION__);
		break;
	}
    case LITTER_GALIT5: {
        const galit5::AmapConf *litterConf = &conf->galit5;
        galit5::transSlice2FBHubPort(litterConf, &amap);
        galit5::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_ADLIT5: {
        const adlit5::AmapConf *litterConf = &conf->adlit5;
        adlit5::transSlice2FBHubPort(litterConf, &amap);
        adlit5::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_GBLIT1: {
        const gblit1::AmapConf *litterConf = &conf->gblit1;
        gblit1::transSlice2FBHubPort(litterConf, &amap);
        gblit1::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
#ifdef USE_MEMSYS
	case LITTER_PERFSIM: {
		const tulit3::AmapConf *litterConf = &(conf->tulit3);
		tulit3::transSlice2FBHubPort(litterConf, &amap);
		tulit3::debugAmap(litterConf, &amap, __FUNCTION__);
		break;
	}
	case LITTER_EXP0: {
		const exp0::AmapConf *litterConf = &(conf->exp0);
		exp0::transSlice2FBHubPort(litterConf, &amap);
		exp0::debugAmap(litterConf, &amap, __FUNCTION__);
		break;
	}
	case LITTER_EXP1: {
		const exp1::AmapConf *litterConf = &(conf->exp1);
		exp1::transSlice2FBHubPort(litterConf, &amap);
		exp1::debugAmap(litterConf, &amap, __FUNCTION__);
		break;
	}
	case LITTER_EXP2: {
		const exp2::AmapConf *litterConf = &(conf->exp2);
		exp2::transSlice2FBHubPort(litterConf, &amap);
		exp2::debugAmap(litterConf, &amap, __FUNCTION__);
		break;
	}
#endif
	default:
		AMAP_ASSERT(0 && "Unsupported litter!");
		return;
	}

	fbHubPortParams->fbHubPort = amap.fbHubPort;
	fbHubPortParams->fbpId = amap.fbpId;

	return;
}

void transHubportToSlice(const void *amapConf, FBHubPortParamsV1 *fbHubPortParams) {
    AmapConfV1 *conf = (AmapConfV1 *)amapConf;

    AddressMapV1 amap;
#ifndef NV_FBHUB_DEPRECATES_AMAP_HUBPORT
    amap.fbHubPort = fbHubPortParams->fbHubPort;
#endif
    amap.fbpId = fbHubPortParams->fbpId;

    switch (conf->litter) {
        case LITTER_GPLIT3: {
            gplit3::AmapConf *gplit3Conf = &conf->gplit3;
            gplit3::transFBHubPort2Slice(gplit3Conf, &amap);
            gplit3::debugAmap(gplit3Conf, &amap);
            break;
        }
        case LITTER_GPLIT4: {
            gplit4::AmapConf *gplit4Conf = &conf->gplit4;
            gplit4::transFBHubPort2Slice(gplit4Conf, &amap);
            gplit4::debugAmap(gplit4Conf, &amap);
            break;
        }
        case LITTER_GVLIT1: {
            gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1;
            gvlit1::transFBHubPort2Slice(gvlit1Conf, &amap);
            gvlit1::debugAmap(gvlit1Conf, &amap);
            break;
        }
        case LITTER_GVLIT5: {
            gvlit5::AmapConf *gvlit5Conf = &conf->gvlit5;
            gvlit5::transFBHubPort2Slice(gvlit5Conf, &amap);
            gvlit5::debugAmap(gvlit5Conf, &amap);
            break;
        }
        case LITTER_TULIT2: {
            tulit2::AmapConf *tulit2Conf = &conf->tulit2;
            tulit2::transFBHubPort2Slice(tulit2Conf, &amap);
            tulit2::debugAmap(tulit2Conf, &amap);
            break;
        }
        case LITTER_GALIT1: {
            const galit1::AmapConf *litterConf = &conf->galit1;
            galit1::transFBHubPort2Slice(litterConf, &amap);
            galit1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GALIT2: {
            const galit2::AmapConf *litterConf = &conf->galit2;
            galit2::transFBHubPort2Slice(litterConf, &amap);
            galit2::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
		case LITTER_GALIT5: {
			const galit5::AmapConf *litterConf = &conf->galit5;
			galit5::transFBHubPort2Slice(litterConf, &amap);
			galit5::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
		case LITTER_ADLIT5: {
			const adlit5::AmapConf *litterConf = &conf->adlit5;
			adlit5::transFBHubPort2Slice(litterConf, &amap);
			adlit5::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
		case LITTER_GHLIT1: {
			const ghlit1::AmapConf *litterConf = &conf->ghlit1;
			ghlit1::transFBHubPort2Slice(litterConf, &amap);
			ghlit1::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
        case LITTER_GBLIT1: {
            const gblit1::AmapConf *litterConf = &conf->gblit1;
            gblit1::transFBHubPort2Slice(litterConf, &amap);
            gblit1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
#ifdef USE_MEMSYS
        case LITTER_PERFSIM: {
            const tulit3::AmapConf *litterConf = &(conf->tulit3);
            tulit3::transFBHubPort2Slice(litterConf, &amap);
            tulit3::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP0: {
            const exp0::AmapConf *litterConf = &(conf->exp0);
            exp0::transFBHubPort2Slice(litterConf, &amap);
            exp0::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP1: {
            const exp1::AmapConf *litterConf = &(conf->exp1);
            exp1::transFBHubPort2Slice(litterConf, &amap);
            exp1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP2: {
            const exp2::AmapConf *litterConf = &(conf->exp2);
            exp2::transFBHubPort2Slice(litterConf, &amap);
            exp2::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
#endif
        default:
            AMAP_ASSERT(0 && "Unsupported litter!");
            return;
    }

    fbHubPortParams->slice = amap.slice;

    return;
}

void mapPaToRawFBHubV1(const void *amapConf, const MemParamsV1 *memParams, const uint64_t pa, FBHubPortParamsV1 *fbHubPortParams, bool throughNVLink) {
    AmapConfV1 *conf = (AmapConfV1 *)amapConf;

    AddressMapV1 amap;
    amap.pteKind = (AmapPteKind)memParams->pteKind;
    amap.pageSize = (AmapPageSize)memParams->pageSize;
    amap.aperture = (AmapAperture)memParams->aperture;
    amap.swizid = memParams->remoteSwizid;

    amap.pa = pa;

    amap.swizid = memParams->remoteSwizid;

	//fbhub does not need to 3 node function so we inicialize it to 0 node
	amap.nDest = 1;

    uint32_t l2bypassMode = 0;
    if (throughNVLink) {
        l2bypassMode = 1;
    }

    switch (conf->litter) {
        case LITTER_GPLIT3: {
            gplit3::AmapConf *gplit3Conf = &conf->gplit3;
            gplit3::transPA2RAW(gplit3Conf, &amap, throughNVLink);
            gplit3::transSlice2FBHubPort(gplit3Conf, &amap);
            gplit3::debugAmap(gplit3Conf, &amap);
            break;
        }
        case LITTER_GPLIT4: {
            gplit4::AmapConf *gplit4Conf = &conf->gplit4;
            gplit4::transPA2RAW(gplit4Conf, &amap, throughNVLink);
            gplit4::transSlice2FBHubPort(gplit4Conf, &amap);
            gplit4::debugAmap(gplit4Conf, &amap);
            break;
        }
        case LITTER_GVLIT1: {
            gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1;
            gvlit1::transPA2RAW(gvlit1Conf, &amap, throughNVLink);
            gvlit1::transSlice2FBHubPort(gvlit1Conf, &amap);
            gvlit1::debugAmap(gvlit1Conf, &amap);
            break;
        }
        case LITTER_GVLIT5: {
            gvlit5::AmapConf *gvlit5Conf = &conf->gvlit5;
            gvlit5::transPA2RAW(gvlit5Conf, &amap, throughNVLink);
            gvlit5::transSlice2FBHubPort(gvlit5Conf, &amap);
            gvlit5::debugAmap(gvlit5Conf, &amap);
            break;
        }
        case LITTER_TULIT2: {
            tulit2::AmapConf *tulit2Conf = &conf->tulit2;
            tulit2::transPA2RAW(tulit2Conf, &amap, l2bypassMode);
            tulit2::transSlice2FBHubPort(tulit2Conf, &amap);
            tulit2::debugAmap(tulit2Conf, &amap);
            break;
        }
        case LITTER_GALIT1: {
            const galit1::AmapConf *litterConf = &conf->galit1;
            galit1::transPA2RAW(litterConf, &amap, l2bypassMode);
            galit1::transSlice2FBHubPort(litterConf, &amap);
            galit1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GALIT2: {
            const galit2::AmapConf *litterConf = &conf->galit2;
            galit2::transPA2RAW(litterConf, &amap, l2bypassMode);
            galit2::transSlice2FBHubPort(litterConf, &amap);
            galit2::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
		case LITTER_GALIT5: {
			const galit5::AmapConf *litterConf = &conf->galit5;
			galit5::transPA2RAW(litterConf, &amap, l2bypassMode);
			galit5::transSlice2FBHubPort(litterConf, &amap);
			galit5::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
		case LITTER_ADLIT5: {
			const adlit5::AmapConf *litterConf = &conf->adlit5;
			adlit5::transPA2RAW(litterConf, &amap, l2bypassMode);
			adlit5::transSlice2FBHubPort(litterConf, &amap);
			adlit5::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
		case LITTER_GHLIT1: {
			const ghlit1::AmapConf *litterConf = &conf->ghlit1;
			ghlit1::transPA2RAW(litterConf, &amap, l2bypassMode);
			ghlit1::transSlice2FBHubPort(litterConf, &amap);
			ghlit1::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
        case LITTER_GBLIT1: {
            const gblit1::AmapConf *litterConf = &conf->gblit1;
            gblit1::transPA2RAW(litterConf, &amap, l2bypassMode);
            gblit1::transSlice2FBHubPort(litterConf, &amap);
            gblit1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
#ifdef USE_MEMSYS
        case LITTER_PERFSIM: {
            const tulit3::AmapConf *litterConf = &(conf->tulit3);
            tulit3::transPA2RAW(litterConf, &amap, l2bypassMode);
            tulit3::transSlice2FBHubPort(litterConf, &amap);
            tulit3::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP0: {
            const exp0::AmapConf *litterConf = &(conf->exp0);
            exp0::transPA2RAW(litterConf, &amap, l2bypassMode);
            exp0::transSlice2FBHubPort(litterConf, &amap);
            exp0::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP1: {
            const exp1::AmapConf *litterConf = &(conf->exp1);
            exp1::transPA2RAW(litterConf, &amap, l2bypassMode);
            exp1::transSlice2FBHubPort(litterConf, &amap);
            exp1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP2: {
            const exp2::AmapConf *litterConf = &(conf->exp2);
            exp2::transPA2RAW(litterConf, &amap, l2bypassMode);
            exp2::transSlice2FBHubPort(litterConf, &amap);
            exp2::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
#endif
        default:
            AMAP_ASSERT(0 && "Unsupported litter!");
            return;
    }

    fbHubPortParams->padr = amap.padr;
    fbHubPortParams->l2SectorMask = amap.l2SectorMask;
    fbHubPortParams->nodeId = amap.nodeId;
    fbHubPortParams->slice = amap.slice;
#ifndef NV_FBHUB_DEPRECATES_AMAP_HUBPORT
    fbHubPortParams->fbHubPort = amap.fbHubPort;
#endif
    fbHubPortParams->fbpId = amap.fbpId;

    fbHubPortParams->swizid = amap.swizid;

    return;
}

void mapRawToPaFBHubV1(const void *amapConf, const MemParamsV1 *memParams, const FBHubPortParamsV1 *fbHubPortParams, uint64_t *pa, bool throughNVLink) {
    AmapConfV1 *conf = (AmapConfV1 *)amapConf;

    AddressMapV1 amap;
    amap.pteKind = (AmapPteKind)memParams->pteKind;
    amap.pageSize = (AmapPageSize)memParams->pageSize;
    amap.aperture = (AmapAperture)memParams->aperture;
    amap.swizid = memParams->remoteSwizid;

    amap.padr = fbHubPortParams->padr;
    amap.l2SectorMask = fbHubPortParams->l2SectorMask;
    amap.nodeId = fbHubPortParams->nodeId;
#ifndef NV_FBHUB_DEPRECATES_AMAP_HUBPORT
    amap.fbHubPort = fbHubPortParams->fbHubPort;
#endif
    amap.fbpId = fbHubPortParams->fbpId;

    amap.l2Offset = 0;

    uint32_t l2bypassMode = 0;
    if (throughNVLink) {
        l2bypassMode = 1;
    }

    amap.swizid = memParams->remoteSwizid;

    switch (conf->litter) {
        case LITTER_GPLIT3: {
            gplit3::AmapConf *gplit3Conf = &conf->gplit3;
            gplit3::transFBHubPort2Slice(gplit3Conf, &amap);
            gplit3::transRAW2PA(gplit3Conf, &amap, throughNVLink);
            gplit3::debugAmap(gplit3Conf, &amap);
            break;
        }
        case LITTER_GPLIT4: {
            gplit4::AmapConf *gplit4Conf = &conf->gplit4;
            gplit4::transFBHubPort2Slice(gplit4Conf, &amap);
            gplit4::transRAW2PA(gplit4Conf, &amap, throughNVLink);
            gplit4::debugAmap(gplit4Conf, &amap);
            break;
        }
        case LITTER_GVLIT1: {
            gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1;
            gvlit1::transFBHubPort2Slice(gvlit1Conf, &amap);
            gvlit1::transRAW2PA(gvlit1Conf, &amap, throughNVLink);
            gvlit1::debugAmap(gvlit1Conf, &amap);
            break;
        }
        case LITTER_GVLIT5: {
            gvlit5::AmapConf *gvlit5Conf = &conf->gvlit5;
            gvlit5::transFBHubPort2Slice(gvlit5Conf, &amap);
            gvlit5::transRAW2PA(gvlit5Conf, &amap, throughNVLink);
            gvlit5::debugAmap(gvlit5Conf, &amap);
            break;
        }
        case LITTER_TULIT2: {
            tulit2::AmapConf *tulit2Conf = &conf->tulit2;
            tulit2::transFBHubPort2Slice(tulit2Conf, &amap);
            tulit2::transRAW2PA(tulit2Conf, &amap, l2bypassMode);
            tulit2::debugAmap(tulit2Conf, &amap);
            break;
        }
        case LITTER_GALIT1: {
            const galit1::AmapConf *litterConf = &conf->galit1;
            galit1::transFBHubPort2Slice(litterConf, &amap);
            galit1::transRAW2PA(litterConf, &amap, l2bypassMode);
            galit1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GALIT2: {
            const galit2::AmapConf *litterConf = &conf->galit2;
            galit2::transFBHubPort2Slice(litterConf, &amap);
            galit2::transRAW2PA(litterConf, &amap, l2bypassMode);
            galit2::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
		case LITTER_GALIT5: {
			const galit5::AmapConf *litterConf = &conf->galit5;
			galit5::transFBHubPort2Slice(litterConf, &amap);
			galit5::transRAW2PA(litterConf, &amap, l2bypassMode);
			galit5::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
		case LITTER_ADLIT5: {
			const adlit5::AmapConf *litterConf = &conf->adlit5;
			adlit5::transFBHubPort2Slice(litterConf, &amap);
			adlit5::transRAW2PA(litterConf, &amap, l2bypassMode);
			adlit5::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
		case LITTER_GHLIT1: {
			const ghlit1::AmapConf *litterConf = &conf->ghlit1;
			ghlit1::transFBHubPort2Slice(litterConf, &amap);
			ghlit1::transRAW2PA(litterConf, &amap, l2bypassMode);
			ghlit1::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
        case LITTER_GBLIT1: {
            const gblit1::AmapConf *litterConf = &conf->gblit1;
            gblit1::transFBHubPort2Slice(litterConf, &amap);
            gblit1::transRAW2PA(litterConf, &amap, l2bypassMode);
            gblit1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
#ifdef USE_MEMSYS
        case LITTER_PERFSIM: {
            const tulit3::AmapConf *litterConf = &(conf->tulit3);
            tulit3::transFBHubPort2Slice(litterConf, &amap);
            tulit3::transRAW2PA(litterConf, &amap, l2bypassMode);
            tulit3::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP0: {
            const exp0::AmapConf *litterConf = &(conf->exp0);
            exp0::transFBHubPort2Slice(litterConf, &amap);
            exp0::transRAW2PA(litterConf, &amap, l2bypassMode);
            exp0::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP1: {
            const exp1::AmapConf *litterConf = &(conf->exp1);
            exp1::transFBHubPort2Slice(litterConf, &amap);
            exp1::transRAW2PA(litterConf, &amap, l2bypassMode);
            exp1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP2: {
            const exp2::AmapConf *litterConf = &(conf->exp2);
            exp2::transFBHubPort2Slice(litterConf, &amap);
            exp2::transRAW2PA(litterConf, &amap, l2bypassMode);
            exp2::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
#endif
        default:
            AMAP_ASSERT(0 && "Unsupported litter!");
            return;
    }

    *pa = amap.pa;

    return;
}

void mapPaToRawMMUV1(const void *amapConf, const MemParamsV1 *memParams, const uint64_t pa, MMUfmodParamsV1 *mmuFmodParams, bool isHookpath) {
    AmapConfV1 *conf = (AmapConfV1 *)amapConf;

    AddressMapV1 amap;
    amap.pteKind = (AmapPteKind)memParams->pteKind;
    amap.pageSize = (AmapPageSize)memParams->pageSize;
    amap.aperture = (AmapAperture)memParams->aperture;
    amap.swizid = memParams->remoteSwizid;

    amap.pa = pa;

    uint32_t l2bypassMode = 0;
    if (isHookpath) {
        l2bypassMode = 2;
    }

	amap.nDest = 1;

    amap.swizid = memParams->remoteSwizid;

    switch (conf->litter) {
        //case LITTER_GPLIT3: {
        //    gplit3::AmapConf *gplit3Conf = &conf->gplit3;
        //    gplit3::transPA2RAW(gplit3Conf, &amap, 0);
        //    gplit3::transPadr2RBC(gplit3Conf, &amap);
        //    gplit3::debugAmap(gplit3Conf, &amap);
        //    break;
        //}
        //case LITTER_GPLIT4: {
        //    gplit4::AmapConf *gplit4Conf = &conf->gplit4;
        //    gplit4::transPA2RAW(gplit4Conf, &amap, 0);
        //    gplit4::transPadr2RBC(gplit4Conf, &amap);
        //    gplit4::debugAmap(gplit4Conf, &amap);
        //    break;
        //}
        //case LITTER_GVLIT1: {
        //    gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1;
        //    gvlit1::transPA2RAW(gvlit1Conf, &amap, 0);
        //    gvlit1::transPadr2RBC(gvlit1Conf, &amap);
        //    gvlit1::debugAmap(gvlit1Conf, &amap);
        //    break;
        //}
        //case LITTER_GVLIT5: {
        //    gvlit5::AmapConf *gvlit5Conf = &conf->gvlit5;
        //    gvlit5::transPA2RAW(gvlit5Conf, &amap, 0);
        //    gvlit5::transPadr2RBC(gvlit5Conf, &amap);
        //    gvlit5::debugAmap(gvlit5Conf, &amap);
        //    break;
        //}
        case LITTER_TULIT2: {
            tulit2::AmapConf *tulit2Conf = &conf->tulit2;
            tulit2::transPA2RAW(tulit2Conf, &amap, l2bypassMode);
			mmuFmodParams->padr = amap.padr;
			mmuFmodParams->slice = amap.slice;
            tulit2::transPadr2RBC(tulit2Conf, &amap);
            tulit2::debugAmap(tulit2Conf, &amap);
            break;
        }
        case LITTER_GALIT1: {
            const galit1::AmapConf *litterConf = &conf->galit1;
            galit1::transPA2RAW(litterConf, &amap, l2bypassMode);
			mmuFmodParams->padr = amap.padr;
			mmuFmodParams->slice = amap.slice;
            galit1::transPadr2RBC(litterConf, &amap);
            galit1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GALIT2: {
            const galit2::AmapConf *litterConf = &conf->galit2;
            galit2::transPA2RAW(litterConf, &amap, l2bypassMode);
			mmuFmodParams->padr = amap.padr;
			mmuFmodParams->slice = amap.slice;
            galit2::transPadr2RBC(litterConf, &amap);
            galit2::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
		case LITTER_GALIT5: {
			const galit5::AmapConf *litterConf = &conf->galit5;
			galit5::transPA2RAW(litterConf, &amap, l2bypassMode);
			mmuFmodParams->padr = amap.padr;
			mmuFmodParams->slice = amap.slice;
			galit5::transPadr2RBC(litterConf, &amap);
			galit5::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
		case LITTER_ADLIT5: {
			const adlit5::AmapConf *litterConf = &conf->adlit5;
			adlit5::transPA2RAW(litterConf, &amap, l2bypassMode);
			mmuFmodParams->padr = amap.padr;
			mmuFmodParams->slice = amap.slice;
			adlit5::transPadr2RBC(litterConf, &amap);
			adlit5::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
		case LITTER_GHLIT1: {
			const ghlit1::AmapConf *litterConf = &conf->ghlit1;
			ghlit1::transPA2RAW(litterConf, &amap, l2bypassMode);
			mmuFmodParams->padr = amap.padr;
			mmuFmodParams->slice = amap.slice;
			ghlit1::transPadr2RBC(litterConf, &amap);
			ghlit1::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
        case LITTER_GBLIT1: {
            const gblit1::AmapConf *litterConf = &conf->gblit1;
            gblit1::transPA2RAW(litterConf, &amap, l2bypassMode);
            mmuFmodParams->padr = amap.padr;
            mmuFmodParams->slice = amap.slice;
            gblit1::transPadr2RBC(litterConf, &amap);
            gblit1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
#ifdef USE_MEMSYS
        case LITTER_PERFSIM: {
            const tulit3::AmapConf *litterConf = &(conf->tulit3);
            tulit3::transPA2RAW(litterConf, &amap, l2bypassMode);
			mmuFmodParams->padr = amap.padr;
			mmuFmodParams->slice = amap.slice;
            tulit3::transPadr2RBC(litterConf, &amap);
            tulit3::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP0: {
            const exp0::AmapConf *litterConf = &(conf->exp0);
            exp0::transPA2RAW(litterConf, &amap, l2bypassMode);
			mmuFmodParams->padr = amap.padr;
			mmuFmodParams->slice = amap.slice;
            exp0::transPadr2RBC(litterConf, &amap);
            exp0::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP1: {
            const exp1::AmapConf *litterConf = &(conf->exp1);
            exp1::transPA2RAW(litterConf, &amap, l2bypassMode);
			mmuFmodParams->padr = amap.padr;
			mmuFmodParams->slice = amap.slice;
            exp1::transPadr2RBC(litterConf, &amap);
            exp1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP2: {
            const exp2::AmapConf *litterConf = &(conf->exp2);
            exp2::transPA2RAW(litterConf, &amap, l2bypassMode);
			mmuFmodParams->padr = amap.padr;
			mmuFmodParams->slice = amap.slice;
            exp2::transPadr2RBC(litterConf, &amap);
            exp2::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
#endif
        default:
            AMAP_ASSERT(0 && "Unsupported litter!");
            return;
    }

    //mmuFmodParams->padr = amap.padr;
    mmuFmodParams->l2SectorMask = amap.l2SectorMask;
    mmuFmodParams->nodeId = amap.nodeId;
    //mmuFmodParams->slice = amap.slice;
    mmuFmodParams->ramif = amap.ramif;
    mmuFmodParams->swizid = amap.swizid;

    return;
}

void mapPaToRawMMUV2(const void *amapConf, const MemParamsV1 *memParams, const uint64_t pa, const uint32_t num_destinations, MMUfmodParamsV2 *mmuFmodParams, bool isHookpath) {
	AmapConfV1 *conf = (AmapConfV1 *)amapConf;

	AddressMapV1 amap;
	amap.pteKind = (AmapPteKind)memParams->pteKind;
	amap.pageSize = (AmapPageSize)memParams->pageSize;
	amap.aperture = (AmapAperture)memParams->aperture;
	amap.swizid = memParams->remoteSwizid;

	amap.nDest = num_destinations;

	amap.pa = pa;

	uint32_t l2bypassMode = 0;
	if (isHookpath) {
		l2bypassMode = 2;
	}

	amap.swizid = memParams->remoteSwizid;

	switch (conf->litter) {
	case LITTER_GALIT2: {
		const galit2::AmapConf *litterConf = &conf->galit2;
		galit2::transPA2RAW(litterConf, &amap, l2bypassMode);
		mmuFmodParams->padr = amap.padr;
		mmuFmodParams->slice = amap.slice;
		galit2::transPadr2RBC(litterConf, &amap);
		mmuFmodParams->indices = 0;
		galit2::debugAmap(litterConf, &amap, __FUNCTION__);
		break;
	}
    case LITTER_GALIT5: {
        const galit5::AmapConf *litterConf = &conf->galit5;
        galit5::transPA2RAW(litterConf, &amap, l2bypassMode);
        mmuFmodParams->padr = amap.padr;
        mmuFmodParams->slice = amap.slice;
        galit5::transPadr2RBC(litterConf, &amap);
        mmuFmodParams->indices = 0;
        galit5::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_ADLIT5: {
        const adlit5::AmapConf *litterConf = &conf->adlit5;
        adlit5::transPA2RAW(litterConf, &amap, l2bypassMode);
        mmuFmodParams->padr = amap.padr;
        mmuFmodParams->slice = amap.slice;
        adlit5::transPadr2RBC(litterConf, &amap);
        mmuFmodParams->indices = 0;
        adlit5::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
	case LITTER_GHLIT1: {
		const ghlit1::AmapConf *litterConf = &conf->ghlit1;
		ghlit1::transPA2RAW(litterConf, &amap, l2bypassMode);
		mmuFmodParams->padr = amap.padr;
		mmuFmodParams->slice = amap.slice;
		ghlit1::transPadr2RBC(litterConf, &amap);
		mmuFmodParams->indices = amap.indices;
		ghlit1::debugAmap(litterConf, &amap, __FUNCTION__);
		break;
	}
    case LITTER_GBLIT1: {
        if (isHookpath && (amap.aperture == APERTURE_SYSTEM)) {
            // new addition for blackwell to have sysL2 so we need to map for it. Thus adding l2bypassMode = 3.
            //PRINTF("amaplib: gb100 calling hookpath P2R at sysmem aperture. Check if it is intentional!\n");
            l2bypassMode = 3;
        }
        const gblit1::AmapConf *litterConf = &conf->gblit1;
        gblit1::transPA2RAW(litterConf, &amap, l2bypassMode);
        mmuFmodParams->padr = amap.padr;
        mmuFmodParams->slice = amap.slice;
        gblit1::transPadr2RBC(litterConf, &amap);
        mmuFmodParams->indices = amap.indices;
        gblit1::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
#ifdef USE_MEMSYS
	case LITTER_PERFSIM: {
		const tulit3::AmapConf *litterConf = &(conf->tulit3);
		tulit3::transPA2RAW(litterConf, &amap, l2bypassMode);
		mmuFmodParams->padr = amap.padr;
		mmuFmodParams->slice = amap.slice;
		tulit3::transPadr2RBC(litterConf, &amap);
		tulit3::debugAmap(litterConf, &amap, __FUNCTION__);
		break;
	}
	case LITTER_EXP0: {
		const exp0::AmapConf *litterConf = &(conf->exp0);
		exp0::transPA2RAW(litterConf, &amap, l2bypassMode);
		mmuFmodParams->padr = amap.padr;
		mmuFmodParams->slice = amap.slice;
		exp0::transPadr2RBC(litterConf, &amap);
		exp0::debugAmap(litterConf, &amap, __FUNCTION__);
		break;
	}
	case LITTER_EXP1: {
		const exp1::AmapConf *litterConf = &(conf->exp1);
		exp1::transPA2RAW(litterConf, &amap, l2bypassMode);
		mmuFmodParams->padr = amap.padr;
		mmuFmodParams->slice = amap.slice;
		exp1::transPadr2RBC(litterConf, &amap);
		exp1::debugAmap(litterConf, &amap, __FUNCTION__);
		break;
	}
	case LITTER_EXP2: {
        if (isHookpath && (amap.aperture == APERTURE_SYSTEM)) {
            // new addition for blackwell to have sysL2 so we need to map for it. Thus adding l2bypassMode = 3.
            //PRINTF("amaplib: gb100 calling hookpath P2R at sysmem aperture. Check if it is intentional!\n");
            l2bypassMode = 3;
        }
		const exp2::AmapConf *litterConf = &(conf->exp2);
		exp2::transPA2RAW(litterConf, &amap, l2bypassMode);
		mmuFmodParams->padr = amap.padr;
		mmuFmodParams->slice = amap.slice;
		exp2::transPadr2RBC(litterConf, &amap);
		exp2::debugAmap(litterConf, &amap, __FUNCTION__);
		break;
	}
#endif
	default:
		AMAP_ASSERT(0 && "Unsupported litter!");
		return;
	}

	//mmuFmodParams->padr = amap.padr;
	mmuFmodParams->l2SectorMask = amap.l2SectorMask;
	mmuFmodParams->nodeId = amap.nodeId;
	//mmuFmodParams->slice = amap.slice;
	mmuFmodParams->ramif = amap.ramif;
	mmuFmodParams->swizid = amap.swizid;
	mmuFmodParams->alias_padr = amap.alias_padr;

	return;
}

void mapPaToNDestV1(const void *amapConf, const MemParamsV1 *memParams, const uint64_t pa, const uint32_t num_destinations, uint32_t * indices) {
	AmapConfV1 *conf = (AmapConfV1 *)amapConf;

	AddressMapV1 amap;
	amap.pteKind = (AmapPteKind)memParams->pteKind;
	amap.pageSize = (AmapPageSize)memParams->pageSize;
	amap.aperture = (AmapAperture)memParams->aperture;
	amap.swizid =  memParams->remoteSwizid;

	amap.pa = pa;
	amap.nDest = num_destinations;

	switch (conf->litter) {
	case LITTER_GALIT1: {
		const galit1::AmapConf *litterConf = &conf->galit1;
		galit1::transPA2Dest(litterConf, &amap);
		galit1::debugAmap(litterConf, &amap, __FUNCTION__);
		break;
	}
	case LITTER_GHLIT1: {
		const ghlit1::AmapConf *litterConf = &conf->ghlit1;
		ghlit1::transPA2Dest(litterConf, &amap);
		ghlit1::debugAmap(litterConf, &amap, __FUNCTION__);
		break;
	}
    case LITTER_GBLIT1: {
        const gblit1::AmapConf *litterConf = &conf->gblit1;
        gblit1::transPA2Dest(litterConf, &amap);
        gblit1::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
	default:
		AMAP_ASSERT(0 && "Unsupported litter!");
		return;
	}

	*indices = amap.indices;

	return;
}

//void mapRawToPaMMUV1(const void *amapConf, const MemParamsV1 *memParams, const uint64_t pa, MMUfmodParamsV1 *mmuFmodParams, bool isHookpath) {
//    AmapConfV1 *conf = (AmapConfV1 *)amapConf;
//
//    AddressMapV1 amap;
//    amap.pteKind = (AmapPteKind)memParams->pteKind;
//    amap.pageSize = (AmapPageSize)memParams->pageSize;
//    amap.aperture = (AmapAperture)memParams->aperture;
//
//    amap.padr = mmuFmodParams->padr;
//    amap.l2SectorMask = mmuFmodParams->l2SectorMask;
//    amap.nodeId = mmuFmodParams->nodeId;
//    amap.slice = mmuFmodParams->slice;
//
//    switch (conf->litter) {
//        //case LITTER_GPLIT3: {
//        //    gplit3::AmapConf *gplit3Conf = &conf->gplit3;
//        //    gplit3::transPA2RAW(gplit3Conf, &amap, 0);
//        //    gplit3::transPadr2RBC(gplit3Conf, &amap);
//        //    gplit3::debugAmap(gplit3Conf, &amap);
//        //    break;
//        //}
//        //case LITTER_GPLIT4: {
//        //    gplit4::AmapConf *gplit4Conf = &conf->gplit4;
//        //    gplit4::transPA2RAW(gplit4Conf, &amap, 0);
//        //    gplit4::transPadr2RBC(gplit4Conf, &amap);
//        //    gplit4::debugAmap(gplit4Conf, &amap);
//        //    break;
//        //}
//        //case LITTER_GVLIT1: {
//        //    gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1;
//        //    gvlit1::transPA2RAW(gvlit1Conf, &amap, 0);
//        //    gvlit1::transPadr2RBC(gvlit1Conf, &amap);
//        //    gvlit1::debugAmap(gvlit1Conf, &amap);
//        //    break;
//        //}
//        //case LITTER_GVLIT5: {
//        //    gvlit5::AmapConf *gvlit5Conf = &conf->gvlit5;
//        //    gvlit5::transPA2RAW(gvlit5Conf, &amap, 0);
//        //    gvlit5::transPadr2RBC(gvlit5Conf, &amap);
//        //    gvlit5::debugAmap(gvlit5Conf, &amap);
//        //    break;
//        //}
//    case LITTER_TULIT2: {
//        tulit2::AmapConf *tulit2Conf = &conf->tulit2;
//        tulit2::transPA2RAW(tulit2Conf, &amap, isHookpath);
//        tulit2::transPadr2RBC(tulit2Conf, &amap);
//        tulit2::debugAmap(tulit2Conf, &amap);
//        break;
//    }
//    case LITTER_GALIT1: {
//        const galit1::AmapConf *litterConf = &conf->galit1;
//        galit1::transPA2RAW(litterConf, &amap, isHookpath);
//        galit1::transPadr2RBC(litterConf, &amap);
//        galit1::debugAmap(litterConf, &amap, __FUNCTION__);
//        break;
//    }
//    default:
//        AMAP_ASSERT(0 && "Unsupported litter!");
//        return;
//    }
//
//    mmuFmodParams->padr = amap.padr;
//    mmuFmodParams->l2SectorMask = amap.l2SectorMask;
//    mmuFmodParams->nodeId = amap.nodeId;
//    mmuFmodParams->slice = amap.slice;
//    mmuFmodParams->ramif = amap.ramif;
//
//    return;
//}

void calcMimcBankV1(const void *amapConf, const uint64_t page_addr, bool ut, uint32_t granularity, uint32_t * bank) {
    AmapConfV1 *conf = (AmapConfV1 *)amapConf;

    switch (conf->litter) {
        case LITTER_GPLIT3: {
            gplit3::AmapConf *gplit3Conf = &conf->gplit3;
            gplit3::calcMimcBank(gplit3Conf, page_addr, ut, granularity, bank);
            break;
        }
        case LITTER_GPLIT4: {
            gplit4::AmapConf *gplit4Conf = &conf->gplit4;
            gplit4::calcMimcBank(gplit4Conf, page_addr, ut, granularity, bank);
            break;
        }
        case LITTER_GVLIT1: {
            gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1;
            gvlit1::calcMimcBank(gvlit1Conf, page_addr, ut, granularity, bank);
            break;
        }
        case LITTER_GVLIT5: {
            gvlit5::AmapConf *gvlit5Conf = &conf->gvlit5;
            gvlit5::calcMimcBank(gvlit5Conf, page_addr, ut, granularity, bank);
            break;
        }
        case LITTER_TULIT2: {
            tulit2::AmapConf *tulit2Conf = &conf->tulit2;
            tulit2::calcMimcBank(tulit2Conf, page_addr, ut, granularity, bank);
            break;
        }
        case LITTER_GALIT1: {
            const galit1::AmapConf *litterConf = &conf->galit1;
            galit1::calcMimcBank(litterConf, page_addr, ut, granularity, bank);
            break;
        }
        case LITTER_GALIT2: {
            const galit2::AmapConf *litterConf = &conf->galit2;
            galit2::calcMimcBank(litterConf, page_addr, ut, granularity, bank);
            break;
        }
		case LITTER_GALIT5: {
			const galit5::AmapConf *litterConf = &conf->galit5;
			galit5::calcMimcBank(litterConf, page_addr, ut, granularity, bank);
			break;
		}
		case LITTER_ADLIT5: {
			const adlit5::AmapConf *litterConf = &conf->adlit5;
			adlit5::calcMimcBank(litterConf, page_addr, ut, granularity, bank);
			break;
		}
		case LITTER_GHLIT1: {
			const ghlit1::AmapConf *litterConf = &conf->ghlit1;
			ghlit1::calcMimcBank(litterConf, page_addr, ut, granularity, bank);
			break;
		}
        case LITTER_GBLIT1: {
            const gblit1::AmapConf *litterConf = &conf->gblit1;
            gblit1::calcMimcBank(litterConf, page_addr, ut, granularity, bank);
            break;
        }
#ifdef USE_MEMSYS
        case LITTER_PERFSIM: {
            const tulit3::AmapConf *litterConf = &(conf->tulit3);
            tulit3::calcMimcBank(litterConf, page_addr, ut, granularity, bank);
            break;
        }
        case LITTER_EXP0: {
            const exp0::AmapConf *litterConf = &(conf->exp0);
            exp0::calcMimcBank(litterConf, page_addr, ut, granularity, bank);
            break;
        }
        case LITTER_EXP1: {
            const exp1::AmapConf *litterConf = &(conf->exp1);
            exp1::calcMimcBank(litterConf, page_addr, ut, granularity, bank);
            break;
        }
        case LITTER_EXP2: {
            const exp2::AmapConf *litterConf = &(conf->exp2);
            exp2::calcMimcBank(litterConf, page_addr, ut, granularity, bank);
            break;
        }
#endif
        default:
            AMAP_ASSERT(0 && "Unsupported litter!");
            break;
    }
}

void calcMomcBankV1(const void *amapConf, const uint64_t page_addr, uint32_t granularity, uint32_t * bank) {
    AmapConfV1 *conf = (AmapConfV1 *)amapConf;

    switch (conf->litter) {
        case LITTER_GPLIT3: {
            gplit3::AmapConf *gplit3Conf = &conf->gplit3;
            gplit3::calcMomcBank(gplit3Conf, page_addr, granularity, bank);
            break;
        }
        case LITTER_GPLIT4: {
            gplit4::AmapConf *gplit4Conf = &conf->gplit4;
            gplit4::calcMomcBank(gplit4Conf, page_addr, granularity, bank);
            break;
        }
        case LITTER_GVLIT1: {
            gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1;
            gvlit1::calcMomcBank(gvlit1Conf, page_addr, granularity, bank);
            break;
        }
        case LITTER_GVLIT5: {
            gvlit5::AmapConf *gvlit5Conf = &conf->gvlit5;
            gvlit5::calcMomcBank(gvlit5Conf, page_addr, granularity, bank);
            break;
        }
        case LITTER_TULIT2: {
            tulit2::AmapConf *tulit2Conf = &conf->tulit2;
            tulit2::calcMomcBank(tulit2Conf, page_addr, granularity, bank);
            break;
        }
        case LITTER_GALIT1: {
            const galit1::AmapConf *litterConf = &conf->galit1;
            galit1::calcMomcBank(litterConf, page_addr, granularity, bank);
            break;
        }
        case LITTER_GALIT2: {
            const galit2::AmapConf *litterConf = &conf->galit2;
            galit2::calcMomcBank(litterConf, page_addr, granularity, bank);
            break;
        }
		case LITTER_GALIT5: {
			const galit5::AmapConf *litterConf = &conf->galit5;
			galit5::calcMomcBank(litterConf, page_addr, granularity, bank);
			break;
		}
		case LITTER_ADLIT5: {
			const adlit5::AmapConf *litterConf = &conf->adlit5;
			adlit5::calcMomcBank(litterConf, page_addr, granularity, bank);
			break;
		}
		case LITTER_GHLIT1: {
			const ghlit1::AmapConf *litterConf = &conf->ghlit1;
			ghlit1::calcMomcBank(litterConf, page_addr, granularity, bank);
			break;
		}
        case LITTER_GBLIT1: {
            const gblit1::AmapConf *litterConf = &conf->gblit1;
            gblit1::calcMomcBank(litterConf, page_addr, granularity, bank);
            break;
        }
#ifdef USE_MEMSYS
        case LITTER_PERFSIM: {
            const tulit3::AmapConf *litterConf = &(conf->tulit3);
            tulit3::calcMomcBank(litterConf, page_addr, granularity, bank);
            break;
        }
        case LITTER_EXP0: {
            const exp0::AmapConf *litterConf = &(conf->exp0);
            exp0::calcMomcBank(litterConf, page_addr, granularity, bank);
            break;
        }
        case LITTER_EXP1: {
            const exp1::AmapConf *litterConf = &(conf->exp1);
            exp1::calcMomcBank(litterConf, page_addr, granularity, bank);
            break;
        }
        case LITTER_EXP2: {
            const exp2::AmapConf *litterConf = &(conf->exp2);
            exp2::calcMomcBank(litterConf, page_addr, granularity, bank);
            break;
        }
#endif
        default:
            AMAP_ASSERT(0 && "Unsupported litter!");
            break;
    }
}

void mapPaToEccErrInjectV1(const void *amapConf, const MemParamsV1 *memParams, const EccPaParamsV1 *EccPaInputParams, EccErrInjectParamsV1 *EccErrInjParams) {

    AmapConfV1 *conf = (AmapConfV1 *)amapConf;

    AddressMapV1 amap;
    amap.pteKind = (AmapPteKind)memParams->pteKind;
    amap.pageSize = (AmapPageSize)memParams->pageSize;
    amap.aperture = (AmapAperture)memParams->aperture;
    amap.swizid = memParams->remoteSwizid;
    amap.pa = EccPaInputParams->pa;
    amap.EccErrInjection4BOffset = EccPaInputParams->EccErrInjection4BOffset;

    // The gmlit4 amap code does not set pseudochannel when there is only one channel
    amap.pseudoChannel = 0;

    switch (conf->litter) {
        case LITTER_GMLIT4: {
            gmlit4::AmapConf *gmlit4Conf = &conf->gmlit4;
            gmlit4::transPA2ECCInj(gmlit4Conf, &amap);
            gmlit4::debugAmap(gmlit4Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GPLIT3: {
            gplit3::AmapConf *gplit3Conf = &conf->gplit3;
            gplit3::transPA2ECCInj(gplit3Conf, &amap);
            gplit3::debugAmap(gplit3Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GVLIT1: {
            gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1; 
            gvlit1::transPA2ECCInj(gvlit1Conf, &amap);
            gvlit1::debugAmap(gvlit1Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_TULIT2: {
            tulit2::AmapConf *tulit2Conf = &conf->tulit2; 
            tulit2::transPA2ECCInj(tulit2Conf, &amap);
            tulit2::debugAmap(tulit2Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GALIT1: {
            const galit1::AmapConf *litterConf = &conf->galit1;
            galit1::transPA2ECCInj(litterConf, &amap);
            galit1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GALIT2: {
            const galit2::AmapConf *litterConf = &conf->galit2;
            galit2::transPA2ECCInj(litterConf, &amap);
            galit2::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
		case LITTER_GHLIT1: {
			const ghlit1::AmapConf *litterConf = &conf->ghlit1;
			ghlit1::transPA2ECCInj(litterConf, &amap);
			ghlit1::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
        case LITTER_GBLIT1: {
            const gblit1::AmapConf *litterConf = &conf->gblit1;
            gblit1::transPA2ECCInj(litterConf, &amap);
            gblit1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
#ifdef USE_MEMSYS
        case LITTER_PERFSIM: {
            const tulit3::AmapConf *litterConf = &conf->tulit3;
            tulit3::transPA2ECCInj(litterConf, &amap);
            tulit3::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP0: {
            const exp0::AmapConf *litterConf = &conf->exp0;
            exp0::transPA2ECCInj(litterConf, &amap);
            exp0::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP1: {
            const exp1::AmapConf *litterConf = &conf->exp1;
            exp1::transPA2ECCInj(litterConf, &amap);
            exp1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP2: {
            const exp2::AmapConf *litterConf = &conf->exp2;
            exp2::transPA2ECCInj(litterConf, &amap);
            exp2::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
#endif
    default:
            AMAP_ASSERT(0 && "Unsupported litter!");
            return;
    }

    EccErrInjParams->ECC_ERR_INJECTION_ADDR = amap.ECC_ERR_INJECTION_ADDR;
    EccErrInjParams->ECC_CONTROL_WRITE_KILL_PTR0 = amap.ECC_CONTROL_WRITE_KILL_PTR0;
    EccErrInjParams->partition = amap.partition;
    EccErrInjParams->subPartition = amap.subPartition;

    return;
}

void mapPaToEccErrInjectV2(const void *amapConf, const MemParamsV1 *memParams, const EccPaParamsV1 *EccPaInputParams, EccErrInjectParamsV2 *EccErrInjParams) {

	AmapConfV1 *conf = (AmapConfV1 *)amapConf;

	AddressMapV1 amap;
	amap.pteKind = (AmapPteKind)memParams->pteKind;
	amap.pageSize = (AmapPageSize)memParams->pageSize;
	amap.aperture = (AmapAperture)memParams->aperture;
	amap.swizid = memParams->remoteSwizid;
	amap.pa = EccPaInputParams->pa;
	amap.EccErrInjection4BOffset = EccPaInputParams->EccErrInjection4BOffset;

	// The gmlit4 amap code does not set pseudochannel when there is only one channel
	amap.pseudoChannel = 0;

	switch (conf->litter) {
	case LITTER_GHLIT1: {
		const ghlit1::AmapConf *litterConf = &conf->ghlit1;
		ghlit1::transPA2ECCInj(litterConf, &amap);
		ghlit1::debugAmap(litterConf, &amap, __FUNCTION__);
		break;
	}
    case LITTER_GBLIT1: {
        const gblit1::AmapConf *litterConf = &conf->gblit1;
        gblit1::transPA2ECCInj(litterConf, &amap);
        gblit1::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
	default:
		AMAP_ASSERT(0 && "Unsupported litter!");
		return;
	}

	EccErrInjParams->ECC_ERR_INJECTION_ADDR = amap.ECC_ERR_INJECTION_ADDR;
	EccErrInjParams->ECC_ERR_INJECTION_ADDR_EXT = amap.ECC_ERR_INJECTION_ADDR_EXT;
	EccErrInjParams->ECC_CONTROL_WRITE_KILL_PTR0 = amap.ECC_CONTROL_WRITE_KILL_PTR0;
	EccErrInjParams->partition = amap.partition;
	EccErrInjParams->subPartition = amap.subPartition;
	EccErrInjParams->channel = amap.channel;

	return;
}

void mapEccAddrToPaV1(const void *amapConf, const MemParamsV1 *memParams, const EccAddrParamsV1 *EccAddrParams, EccPaParamsV1 *EccPaOutputParams) {

    AddressMapV1 amap;
    amap.pteKind = (AmapPteKind)memParams->pteKind;
    amap.pageSize = (AmapPageSize)memParams->pageSize;
    amap.aperture = (AmapAperture)memParams->aperture;
    amap.swizid = memParams->remoteSwizid;

    amap.ECC_ADDR = EccAddrParams->ECC_ADDR;
    amap.ECC_ADDR_EXT = EccAddrParams->ECC_ADDR_EXT;
    amap.extBank = EccAddrParams->extBank;
    amap.partition = EccAddrParams->partition;
    amap.subPartition = EccAddrParams->subPartition;

    AmapConfV1 *conf = (AmapConfV1 *)amapConf;
    switch (conf->litter) {
        case LITTER_GMLIT4: {
            gmlit4::AmapConf *gmlit4Conf = &conf->gmlit4;
            gmlit4::transECCAddr2PA(gmlit4Conf, &amap);
            gmlit4::debugAmap(gmlit4Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GPLIT3: {
            gplit3::AmapConf *gplit3Conf = &conf->gplit3;
            gplit3::transECCAddr2PA(gplit3Conf, &amap);
            gplit3::debugAmap(gplit3Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GVLIT1: {
            gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1; 
            gvlit1::transECCAddr2PA(gvlit1Conf, &amap);
            gvlit1::debugAmap(gvlit1Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_TULIT2: {
            tulit2::AmapConf *tulit2Conf = &conf->tulit2; 
            tulit2::transECCAddr2PA(tulit2Conf, &amap);
            tulit2::debugAmap(tulit2Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GALIT1: {
            const galit1::AmapConf *litterConf = &conf->galit1;
            galit1::transECCAddr2PA(litterConf, &amap);
            galit1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GALIT2: {
            const galit2::AmapConf *litterConf = &conf->galit2;
            galit2::transECCAddr2PA(litterConf, &amap);
            galit2::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
		case LITTER_GHLIT1: {
			const ghlit1::AmapConf *litterConf = &conf->ghlit1;
			ghlit1::transECCAddr2PA(litterConf, &amap);
			ghlit1::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
        case LITTER_GBLIT1: {
            const gblit1::AmapConf *litterConf = &conf->gblit1;
            gblit1::transECCAddr2PA(litterConf, &amap);
            gblit1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
#ifdef USE_MEMSYS
        case LITTER_PERFSIM: {
            const tulit3::AmapConf *litterConf = &(conf->tulit3);
            tulit3::transECCAddr2PA(litterConf, &amap);
            tulit3::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP0: {
            const exp0::AmapConf *litterConf = &(conf->exp0);
            exp0::transECCAddr2PA(litterConf, &amap);
            exp0::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP1: {
            const exp1::AmapConf *litterConf = &(conf->exp1);
            exp1::transECCAddr2PA(litterConf, &amap);
            exp1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP2: {
            const exp2::AmapConf *litterConf = &(conf->exp2);
            exp2::transECCAddr2PA(litterConf, &amap);
            exp2::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
#endif
        default:
            AMAP_ASSERT(0 && "Unsupported litter!");
            return;
    }

    EccPaOutputParams->pa = amap.pa;
    EccPaOutputParams->EccErrInjection4BOffset = amap.EccErrInjection4BOffset;

    return;
}

void mapPaToEccAddrV1(const void *amapConf, const MemParamsV1 *memParams, const EccPaParamsV1 *EccPaInputParams, EccAddrParamsV1 *EccAddrParams) {

    AmapConfV1 *conf = (AmapConfV1 *)amapConf;

    AddressMapV1 amap;
    amap.pteKind = (AmapPteKind)memParams->pteKind;
    amap.pageSize = (AmapPageSize)memParams->pageSize;
    amap.aperture = (AmapAperture)memParams->aperture;
    amap.swizid = memParams->remoteSwizid;
    amap.pa = EccPaInputParams->pa;
    amap.EccErrInjection4BOffset = EccPaInputParams->EccErrInjection4BOffset;

    // The gmlit4 amap code does not set pseudochannel when there is only one channel
    amap.pseudoChannel = 0;

    switch (conf->litter) {
        case LITTER_GMLIT4: {
            gmlit4::AmapConf *gmlit4Conf = &conf->gmlit4;
            gmlit4::transPA2ECCAddr(gmlit4Conf, &amap);
            gmlit4::debugAmap(gmlit4Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GPLIT3: {
            gplit3::AmapConf *gplit3Conf = &conf->gplit3;
            gplit3::transPA2ECCAddr(gplit3Conf, &amap);
            gplit3::debugAmap(gplit3Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GVLIT1: {
            gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1;
            gvlit1::transPA2ECCAddr(gvlit1Conf, &amap);
            gvlit1::debugAmap(gvlit1Conf, &amap, __FUNCTION__);
            break;
        }

        case LITTER_TULIT2: {
            tulit2::AmapConf *tulit2Conf = &conf->tulit2;
            tulit2::transPA2ECCAddr(tulit2Conf, &amap);
            tulit2::debugAmap(tulit2Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GALIT1: {
            const galit1::AmapConf *litterConf = &conf->galit1;
            galit1::transPA2ECCAddr(litterConf, &amap);
            galit1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GALIT2: {
            const galit2::AmapConf *litterConf = &conf->galit2;
            galit2::transPA2ECCAddr(litterConf, &amap);
            galit2::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
		case LITTER_GHLIT1: {
			const ghlit1::AmapConf *litterConf = &conf->ghlit1;
			ghlit1::transPA2ECCAddr(litterConf, &amap);
			ghlit1::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
        case LITTER_GBLIT1: {
            const gblit1::AmapConf *litterConf = &conf->gblit1;
            gblit1::transPA2ECCAddr(litterConf, &amap);
            gblit1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
#ifdef USE_MEMSYS
        case LITTER_PERFSIM: {
            const tulit3::AmapConf *litterConf = &(conf->tulit3);
            tulit3::transPA2ECCAddr(litterConf, &amap);
            tulit3::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP0: {
            const exp0::AmapConf *litterConf = &(conf->exp0);
            exp0::transPA2ECCAddr(litterConf, &amap);
            exp0::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP1: {
            const exp1::AmapConf *litterConf = &(conf->exp1);
            exp1::transPA2ECCAddr(litterConf, &amap);
            exp1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP2: {
            const exp2::AmapConf *litterConf = &(conf->exp2);
            exp2::transPA2ECCAddr(litterConf, &amap);
            exp2::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
#endif
        default:
            AMAP_ASSERT(0 && "Unsupported litter!");
            return;
    }
    EccAddrParams->ECC_ADDR = amap.ECC_ADDR;
    EccAddrParams->ECC_ADDR_EXT = amap.ECC_ADDR_EXT;
    EccAddrParams->partition = amap.partition;
    EccAddrParams->subPartition = amap.subPartition;

    return;
}

void mapEccAddrToPaV2(const void *amapConf, const MemParamsV1 *memParams, const EccAddrParamsV2 *EccAddrParams, EccPaParamsV1 *EccPaOutputParams) {

	AddressMapV1 amap;
	amap.pteKind = (AmapPteKind)memParams->pteKind;
	amap.pageSize = (AmapPageSize)memParams->pageSize;
	amap.aperture = (AmapAperture)memParams->aperture;
	amap.swizid = memParams->remoteSwizid;

	amap.ECC_ADDR = EccAddrParams->ECC_ADDR;
	amap.ECC_ADDR_EXT = EccAddrParams->ECC_ADDR_EXT;
	amap.ECC_ADDR_EXT2 = EccAddrParams->ECC_ADDR_EXT2;
	amap.extBank = EccAddrParams->extBank;
	amap.partition = EccAddrParams->partition;
	amap.subPartition = EccAddrParams->subPartition;
	amap.pseudoChannel = EccAddrParams->channel;

	AmapConfV1 *conf = (AmapConfV1 *)amapConf;
	switch (conf->litter) {
	case LITTER_GHLIT1: {
		const ghlit1::AmapConf *litterConf = &conf->ghlit1;
		ghlit1::transECCAddr2PA(litterConf, &amap);
		ghlit1::debugAmap(litterConf, &amap, __FUNCTION__);
		break;
	}
    case LITTER_GBLIT1: {
        const gblit1::AmapConf *litterConf = &conf->gblit1;
        gblit1::transECCAddr2PA(litterConf, &amap);
        gblit1::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
	default:
		AMAP_ASSERT(0 && "Unsupported litter!");
		return;
	}

	EccPaOutputParams->pa = amap.pa;
	EccPaOutputParams->EccErrInjection4BOffset = amap.EccErrInjection4BOffset;

	return;
}

void mapPaToEccAddrV2(const void *amapConf, const MemParamsV1 *memParams, const EccPaParamsV1 *EccPaInputParams, EccAddrParamsV2 *EccAddrParams) {

	AmapConfV1 *conf = (AmapConfV1 *)amapConf;

	AddressMapV1 amap;
	amap.pteKind = (AmapPteKind)memParams->pteKind;
	amap.pageSize = (AmapPageSize)memParams->pageSize;
	amap.aperture = (AmapAperture)memParams->aperture;
	amap.swizid = memParams->remoteSwizid;
	amap.pa = EccPaInputParams->pa;
	amap.EccErrInjection4BOffset = EccPaInputParams->EccErrInjection4BOffset;

	// The gmlit4 amap code does not set pseudochannel when there is only one channel
	amap.pseudoChannel = 0;

	switch (conf->litter) {
	case LITTER_GHLIT1: {
		const ghlit1::AmapConf *litterConf = &conf->ghlit1;
		ghlit1::transPA2ECCAddr(litterConf, &amap);
		ghlit1::debugAmap(litterConf, &amap, __FUNCTION__);
		break;
	}
    case LITTER_GBLIT1: {
        const gblit1::AmapConf *litterConf = &conf->gblit1;
        gblit1::transPA2ECCAddr(litterConf, &amap);
        gblit1::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
	default:
		AMAP_ASSERT(0 && "Unsupported litter!");
		return;
	}
	EccAddrParams->ECC_ADDR = amap.ECC_ADDR;
	EccAddrParams->ECC_ADDR_EXT = amap.ECC_ADDR_EXT;
	EccAddrParams->ECC_ADDR_EXT2 = amap.ECC_ADDR_EXT2;
	EccAddrParams->partition = amap.partition;
	EccAddrParams->subPartition = amap.subPartition;
	EccAddrParams->channel = amap.pseudoChannel;

	return;
}

void mapFBinToPAV1(const void *amapConf, const MemParamsV1 *memParams, const FBInputParamsV1 *fbin, uint64_t* pa) {
    AmapConfV1 *conf = (AmapConfV1 *)amapConf;

    AddressMapV1 amap;
    amap.pteKind = (AmapPteKind)memParams->pteKind;
    amap.pageSize = (AmapPageSize)memParams->pageSize;
    amap.aperture = (AmapAperture)memParams->aperture;
    amap.swizid = memParams->remoteSwizid;

    amap.fbPadr = fbin->fb_padr;
    amap.partition = fbin->partition;
    amap.subPartition = fbin->subp;
    amap.l2SectorMask = fbin->sectorMask;
    amap.l2Offset = 0;

    switch (conf->litter) {
    case LITTER_GMLIT4: {
        gmlit4::AmapConf *gmlit4Conf = &conf->gmlit4;
        gmlit4::transFBin2PA(gmlit4Conf, &amap);
        gmlit4::debugAmap(gmlit4Conf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_GPLIT3: {
        gplit3::AmapConf *gplit3Conf = &conf->gplit3;
        gplit3::transFBin2PA(gplit3Conf, &amap);
        gplit3::debugAmap(gplit3Conf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_GPLIT4: {
        gplit4::AmapConf *gplit4Conf = &conf->gplit4;
        gplit4::transFBin2PA(gplit4Conf, &amap);
        gplit4::debugAmap(gplit4Conf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_GVLIT1: {
        gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1;
        gvlit1::transFBin2PA(gvlit1Conf, &amap);
        gvlit1::debugAmap(gvlit1Conf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_TULIT2: {
        const tulit2::AmapConf *litterConf = &conf->tulit2;
        tulit2::transFBin2PA(litterConf, &amap);
        tulit2::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_GALIT1: {
        const galit1::AmapConf *litterConf = &conf->galit1;
        galit1::transFBin2PA(litterConf, &amap);
        galit1::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_GALIT2: {
        const galit2::AmapConf *litterConf = &conf->galit2;
        galit2::transFBin2PA(litterConf, &amap);
        galit2::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
	case LITTER_GHLIT1: {
		const ghlit1::AmapConf *litterConf = &conf->ghlit1;
		ghlit1::transFBin2PA(litterConf, &amap);
		ghlit1::debugAmap(litterConf, &amap, __FUNCTION__);
		break;
	}
    case LITTER_GBLIT1: {
        const gblit1::AmapConf *litterConf = &conf->gblit1;
        gblit1::transFBin2PA(litterConf, &amap);
        gblit1::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
#ifdef USE_MEMSYS
    case LITTER_PERFSIM: {
        const tulit3::AmapConf *litterConf = &(conf->tulit3);
        tulit3::transFBin2PA(litterConf, &amap);
        tulit3::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_EXP0: {
        const exp0::AmapConf *litterConf = &(conf->exp0);
        exp0::transFBin2PA(litterConf, &amap);
        exp0::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_EXP1: {
        const exp1::AmapConf *litterConf = &(conf->exp1);
        exp1::transFBin2PA(litterConf, &amap);
        exp1::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_EXP2: {
        const exp2::AmapConf *litterConf = &(conf->exp2);
        exp2::transFBin2PA(litterConf, &amap);
        exp2::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
#endif
    default:
        AMAP_ASSERT(0 && "Unsupported litter!");
        break;
    }

    *pa = amap.pa;
}

void addFBRawInToDRAMV1(const void *amapConf, const MemParamsV1 *memParams, DramParamsV1 *dram) {
    AddressMapV1 amap;
    amap.pteKind = (AmapPteKind)memParams->pteKind;
    amap.pageSize = (AmapPageSize)memParams->pageSize;
    amap.aperture = (AmapAperture)memParams->aperture;
    amap.swizid = memParams->remoteSwizid;

    amap.row = dram->row;
    amap.bank = dram->bank;
    amap.column = dram->column;
    amap.extBank = dram->extBank;
    amap.subPartition = dram->subPartition;
    amap.pseudoChannel = dram->pseudoChannel;
    amap.partition = dram->partition;

    const AmapConfV1 *conf = (const AmapConfV1 *)amapConf;
    switch (conf->litter) {
    case LITTER_GMLIT4: {
        const gmlit4::AmapConf *gmlit4Conf = &conf->gmlit4;
        gmlit4::addFBRawInToDRAM(gmlit4Conf, &amap);
        gmlit4::debugAmap(gmlit4Conf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_GPLIT3: {
        const gplit3::AmapConf *gplit3Conf = &conf->gplit3;
        gplit3::addFBRawInToDRAM(gplit3Conf, &amap);
        gplit3::debugAmap(gplit3Conf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_GPLIT4: {
        const gplit4::AmapConf *gplit4Conf = &conf->gplit4;
        gplit4::addFBRawInToDRAM(gplit4Conf, &amap);
        gplit4::debugAmap(gplit4Conf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_GVLIT1: {
        const gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1;
        gvlit1::addFBRawInToDRAM(gvlit1Conf, &amap);
        gvlit1::debugAmap(gvlit1Conf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_TULIT2: {
        const tulit2::AmapConf *tulit2Conf = &conf->tulit2;
        tulit2::addFBRawInToDRAM(tulit2Conf, &amap);
        tulit2::debugAmap(tulit2Conf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_GALIT1: {
        const galit1::AmapConf *litterConf = &conf->galit1;
        galit1::addFBRawInToDRAM(litterConf, &amap);
        galit1::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_GALIT2: {
        const galit2::AmapConf *litterConf = &conf->galit2;
        galit2::addFBRawInToDRAM(litterConf, &amap);
        galit2::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
	case LITTER_GHLIT1: {
		const ghlit1::AmapConf *litterConf = &conf->ghlit1;
		ghlit1::addFBRawInToDRAM(litterConf, &amap);
		ghlit1::debugAmap(litterConf, &amap, __FUNCTION__);
		break;
	}
    case LITTER_GBLIT1: {
        const gblit1::AmapConf *litterConf = &conf->gblit1;
        gblit1::addFBRawInToDRAM(litterConf, &amap);
        gblit1::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    default:
        AMAP_ASSERT(0 && "Unsupported litter!");
        return;
    }

    // We should only see col and pc change
    dram->column = amap.column;
    dram->pseudoChannel = amap.pseudoChannel;
}

void removeFBRawFromDRAMV1(const void *amapConf, const MemParamsV1 *memParams, DramParamsV1 *dram) {
    AddressMapV1 amap;
    amap.pteKind = (AmapPteKind)memParams->pteKind;
    amap.pageSize = (AmapPageSize)memParams->pageSize;
    amap.aperture = (AmapAperture)memParams->aperture;
    amap.swizid = memParams->remoteSwizid;

    amap.row = dram->row;
    amap.bank = dram->bank;
    amap.column = dram->column;
    amap.extBank = dram->extBank;
    amap.subPartition = dram->subPartition;
    amap.pseudoChannel = dram->pseudoChannel;
    amap.partition = dram->partition;

    const AmapConfV1 *conf = (const AmapConfV1 *)amapConf;
    switch (conf->litter) {
    case LITTER_GMLIT4: {
        const gmlit4::AmapConf *gmlit4Conf = &conf->gmlit4;
        gmlit4::removeFBRawFromDRAM(gmlit4Conf, &amap);
        gmlit4::debugAmap(gmlit4Conf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_GPLIT3: {
        const gplit3::AmapConf *gplit3Conf = &conf->gplit3;
        gplit3::removeFBRawFromDRAM(gplit3Conf, &amap);
        gplit3::debugAmap(gplit3Conf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_GPLIT4: {
        const gplit4::AmapConf *gplit4Conf = &conf->gplit4;
        gplit4::removeFBRawFromDRAM(gplit4Conf, &amap);
        gplit4::debugAmap(gplit4Conf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_GVLIT1: {
        const gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1;
        gvlit1::removeFBRawFromDRAM(gvlit1Conf, &amap);
        gvlit1::debugAmap(gvlit1Conf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_TULIT2: {
        const tulit2::AmapConf *tulit2Conf = &conf->tulit2;
        tulit2::removeFBRawFromDRAM(tulit2Conf, &amap);
        tulit2::debugAmap(tulit2Conf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_GALIT1: {
        const galit1::AmapConf *litterConf = &conf->galit1;
        galit1::removeFBRawFromDRAM(litterConf, &amap);
        galit1::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_GALIT2: {
        const galit2::AmapConf *litterConf = &conf->galit2;
        galit2::removeFBRawFromDRAM(litterConf, &amap);
        galit2::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
	case LITTER_GHLIT1: {
		const ghlit1::AmapConf *litterConf = &conf->ghlit1;
		ghlit1::removeFBRawFromDRAM(litterConf, &amap);
		ghlit1::debugAmap(litterConf, &amap, __FUNCTION__);
		break;
	}
    case LITTER_GBLIT1: {
        const gblit1::AmapConf *litterConf = &conf->gblit1;
        gblit1::removeFBRawFromDRAM(litterConf, &amap);
        gblit1::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    default:
        AMAP_ASSERT(0 && "Unsupported litter!");
        return;
    }

    // We should only see col and pc change
    dram->column = amap.column;
    dram->pseudoChannel = amap.pseudoChannel;
}

void configCbcV1(uint32_t cbcBase, uint32_t cbcLineSize, void *amapConf) {

    AmapConfV1 *conf  = (AmapConfV1 *)amapConf;
    switch(conf->litter) {
        case LITTER_GMLIT4: {
            gmlit4::AmapConf *gmlit4Conf = &conf->gmlit4; 
            gmlit4::configCBC(cbcBase, cbcLineSize, gmlit4Conf);
            break;
        }
        case LITTER_GPLIT3: {
            gplit3::AmapConf *gplit3Conf = &conf->gplit3; 
            gplit3::configCBC(cbcBase, cbcLineSize, gplit3Conf);
            break;
        }
        case LITTER_GPLIT4: {
            gplit4::AmapConf *gplit4Conf = &conf->gplit4;
            gplit4::configCBC(cbcBase, cbcLineSize, gplit4Conf);
            break;
        }
        case LITTER_GVLIT1: {
            gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1; 
            gvlit1::configCBC(cbcBase, cbcLineSize, gvlit1Conf);
            break;
        }
        case LITTER_GVLIT5: {
            gvlit5::AmapConf *gvlit5Conf = &conf->gvlit5;
            gvlit5::configCBC(cbcBase, cbcLineSize, gvlit5Conf);
            break;
        }
        case LITTER_TULIT2: {
            tulit2::AmapConf *tulit2Conf = &conf->tulit2; 
            tulit2::configCBC(cbcBase, cbcLineSize, tulit2Conf);
            break;
        }
        case LITTER_GALIT1: {
            galit1::AmapConf *litterConf = &conf->galit1;
            galit1::configCBC(cbcBase, cbcLineSize, litterConf);
            break;
        }
        case LITTER_GALIT2: {
            galit2::AmapConf *litterConf = &conf->galit2;
            galit2::configCBC(cbcBase, cbcLineSize, litterConf);
            break;
        }
		case LITTER_GALIT5: {
			galit5::AmapConf *litterConf = &conf->galit5;
			galit5::configCBC(cbcBase, cbcLineSize, litterConf);
			break;
		}
		case LITTER_ADLIT5: {
			adlit5::AmapConf *litterConf = &conf->adlit5;
			adlit5::configCBC(cbcBase, cbcLineSize, litterConf);
			break;
		}
		case LITTER_GHLIT1: {
			ghlit1::AmapConf *litterConf = &conf->ghlit1;
			ghlit1::configCBC(cbcBase, cbcLineSize, litterConf);
			break;
		}
        case LITTER_GBLIT1: {
            gblit1::AmapConf *litterConf = &conf->gblit1;
            gblit1::configCBC(cbcBase, cbcLineSize, litterConf);
            break;
        }
#ifdef USE_MEMSYS
        case LITTER_PERFSIM: {
            tulit3::AmapConf *litterConf = &(conf->tulit3);
            tulit3::configCBC(cbcBase, cbcLineSize, litterConf);
            break;
        }
        case LITTER_EXP0: {
            exp0::AmapConf *litterConf = &(conf->exp0);
            exp0::configCBC(cbcBase, cbcLineSize, litterConf);
            break;
        }
        case LITTER_EXP1: {
            exp1::AmapConf *litterConf = &(conf->exp1);
            exp1::configCBC(cbcBase, cbcLineSize, litterConf);
            break;
        }
        case LITTER_EXP2: {
            exp2::AmapConf *litterConf = &(conf->exp2);
            exp2::configCBC(cbcBase, cbcLineSize, litterConf);
            break;
        }
#endif
        default:
            AMAP_ASSERT(0 && "Unsupported litter!");
            break;
    }
    return;
}

void configRawModeCBCV1(bool isRaw, void *amapConf) {

    AmapConfV1 *conf = (AmapConfV1 *)amapConf;
    switch (conf->litter) {
    case LITTER_GALIT1: {
        galit1::AmapConf *litterConf = &conf->galit1;
        galit1::configRawMode(isRaw, litterConf);
        break;
    }
    case LITTER_GALIT2: {
        galit2::AmapConf *litterConf = &conf->galit2;
        galit2::configRawMode(isRaw, litterConf);
        break;
    }
	case LITTER_GALIT5: {
		galit5::AmapConf *litterConf = &conf->galit5;
		galit5::configRawMode(isRaw, litterConf);
		break;
	}
	case LITTER_ADLIT5: {
		adlit5::AmapConf *litterConf = &conf->adlit5;
		adlit5::configRawMode(isRaw, litterConf);
		break;
	}
	case LITTER_GHLIT1: {
		ghlit1::AmapConf *litterConf = &conf->ghlit1;
		ghlit1::configRawMode(isRaw, litterConf);
		break;
	}
    case LITTER_GBLIT1: {
        gblit1::AmapConf *litterConf = &conf->gblit1;
        gblit1::configRawMode(isRaw, litterConf);
        break;
    }
#ifdef USE_MEMSYS
        case LITTER_PERFSIM: {
            tulit3::AmapConf *litterConf = &conf->tulit3;
            tulit3::configRawMode(isRaw, litterConf);
            break;
        }
        case LITTER_EXP0: {
            exp0::AmapConf *litterConf = &conf->exp0;
            exp0::configRawMode(isRaw, litterConf);
            break;
        }
        case LITTER_EXP1: {
            exp1::AmapConf *litterConf = &conf->exp1;
            exp1::configRawMode(isRaw, litterConf);
            break;
        }
        case LITTER_EXP2: {
            exp2::AmapConf *litterConf = &conf->exp2;
            exp2::configRawMode(isRaw, litterConf);
            break;
        }
#endif
    default:
        AMAP_ASSERT(0 && "Unsupported litter!");
        break;
    }
    return;
}

void calcCbcV1 (const void *amapConf, const MemParamsV1 *memParams, const CbcInputParamsV1 *cbcInputParams, CbcOutputParamsV1 *cbcOutputParams) {
    AddressMapV1 amap;
    amap.pteKind  = (AmapPteKind)memParams->pteKind;
    amap.pageSize = (AmapPageSize)memParams->pageSize;
    amap.aperture = (AmapAperture)memParams->aperture;
    amap.swizid = memParams->remoteSwizid;

    amap.compTagLine  = cbcInputParams->compTagLine;
    amap.padr         = cbcInputParams->GOBPadr;
    amap.partition    = cbcInputParams->partition;
    amap.slice        = cbcInputParams->slice;

    const AmapConfV1 *conf  = (const AmapConfV1 *)amapConf;
    switch(conf->litter) {
        case LITTER_GMLIT4: {
            const gmlit4::AmapConf *gmlit4Conf = &conf->gmlit4; 
            gmlit4::transCBC(gmlit4Conf, &amap);
            gmlit4::debugAmap(gmlit4Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GPLIT3: {
            const gplit3::AmapConf *gplit3Conf = &conf->gplit3; 
            gplit3::transCBC(gplit3Conf, &amap);
            gplit3::debugAmap(gplit3Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GPLIT4: {
            const gplit4::AmapConf *gplit4Conf = &conf->gplit4;
            gplit4::transCBC(gplit4Conf, &amap);
            gplit4::debugAmap(gplit4Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GVLIT1: {
            const gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1; 
            gvlit1::transCBC(gvlit1Conf, &amap);
            gvlit1::debugAmap(gvlit1Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GVLIT5: {
            const gvlit5::AmapConf *gvlit5Conf = &conf->gvlit5;
            gvlit5::transCBC(gvlit5Conf, &amap);
            gvlit5::debugAmap(gvlit5Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_TULIT2: {
            const tulit2::AmapConf *tulit2Conf = &conf->tulit2; 
            tulit2::transCBC(tulit2Conf, &amap);
            tulit2::debugAmap(tulit2Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GALIT1: {
            const galit1::AmapConf *litterConf = &conf->galit1;
            galit1::transCBC(litterConf, &amap);
            galit1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GALIT2: {
            const galit2::AmapConf *litterConf = &conf->galit2;
            galit2::transCBC(litterConf, &amap);
            galit2::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
		case LITTER_GALIT5: {
			const galit5::AmapConf *litterConf = &conf->galit5;
			galit5::transCBC(litterConf, &amap);
			galit5::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
		case LITTER_ADLIT5: {
			const adlit5::AmapConf *litterConf = &conf->adlit5;
			adlit5::transCBC(litterConf, &amap);
			adlit5::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
		case LITTER_GHLIT1: {
			const ghlit1::AmapConf *litterConf = &conf->ghlit1;
			ghlit1::transCBC(litterConf, &amap);
			ghlit1::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
        case LITTER_GBLIT1: {
            const gblit1::AmapConf *litterConf = &conf->gblit1;
            gblit1::transCBC(litterConf, &amap);
            gblit1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
#ifdef USE_MEMSYS
        case LITTER_PERFSIM: {
            const tulit3::AmapConf *litterConf = &(conf->tulit3);
            tulit3::transCBC(litterConf, &amap);
            tulit3::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP0: {
            const exp0::AmapConf *litterConf = &(conf->exp0);
            exp0::transCBC(litterConf, &amap);
            exp0::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP1: {
            const exp1::AmapConf *litterConf = &(conf->exp1);
            exp1::transCBC(litterConf, &amap);
            exp1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_EXP2: {
            const exp2::AmapConf *litterConf = &(conf->exp2);
            exp2::transCBC(litterConf, &amap);
            exp2::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
#endif
        default:
            AMAP_ASSERT(0 && "Unsupported litter!");
            return;
    }

    cbcOutputParams->cbcPa                          = amap.cbcPa;
    cbcOutputParams->cbcRamif                       = amap.cbcRamif;
    cbcOutputParams->cbcTag                         = amap.cbcTag;
    cbcOutputParams->cbcPadr                        = amap.cbcPadr;
    cbcOutputParams->cbcSector                      = amap.cbcSector;
    cbcOutputParams->cbcWord                        = amap.cbcWord;
    cbcOutputParams->cbcByte                        = amap.cbcByte;
    cbcOutputParams->ComptaglinesPerCacheline       = amap.ComptaglinesPerCacheline;
    cbcOutputParams->GOBs_per_comptagline_per_slice = amap.GOBs_per_comptagline_per_slice;
}

void calcCbcTrcV1 (const void *amapConf, const MemParamsV1 *memParams, const CbcInputParamsV1 *cbcInputParams, CbcOutputParamsV1 *cbcOutputParams) {
    AddressMapV1 amap;
    amap.pteKind  = (AmapPteKind)memParams->pteKind;
    amap.pageSize = (AmapPageSize)memParams->pageSize;
    amap.aperture = (AmapAperture)memParams->aperture;
    amap.swizid = memParams->remoteSwizid;
    
    amap.compTagLine  = cbcInputParams->compTagLine;
    amap.padr         = cbcInputParams->GOBPadr;
    amap.partition    = cbcInputParams->partition;
    amap.slice        = cbcInputParams->slice;
    
    const AmapConfV1 *conf  = (const AmapConfV1 *)amapConf;
    switch(conf->litter) {
        case LITTER_GMLIT4: {
            const gmlit4::AmapConf *gmlit4Conf = &conf->gmlit4; 
            gmlit4::transCBCTrc(gmlit4Conf, &amap);
            gmlit4::debugAmap(gmlit4Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GPLIT3: {
            const gplit3::AmapConf *gplit3Conf = &conf->gplit3; 
            gplit3::transCBCTrc(gplit3Conf, &amap);
            gplit3::debugAmap(gplit3Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GPLIT4: {
            const gplit4::AmapConf *gplit4Conf = &conf->gplit4;
            gplit4::transCBCTrc(gplit4Conf, &amap);
            gplit4::debugAmap(gplit4Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GVLIT1: {
            const gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1; 
            gvlit1::transCBCTrc(gvlit1Conf, &amap);
            gvlit1::debugAmap(gvlit1Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GVLIT5: {
            const gvlit5::AmapConf *gvlit5Conf = &conf->gvlit5;
            gvlit5::transCBCTrc(gvlit5Conf, &amap);
            gvlit5::debugAmap(gvlit5Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_TULIT2: {
            const tulit2::AmapConf *tulit2Conf = &conf->tulit2; 
            tulit2::transCBCTrc(tulit2Conf, &amap);
            tulit2::debugAmap(tulit2Conf, &amap, __FUNCTION__);
            break;
        }
        //case LITTER_GALIT1: {
        //    const galit1::AmapConf *galit1Conf = &conf->galit1;
        //    galit1::transCBC(galit1Conf, &amap);
        //    galit1::debugAmap(galit1Conf, &amap, __FUNCTION__);
        //    break;
        //}
        default:
            AMAP_ASSERT(0 && "Unsupported litter!");
            return;
    }
    
    cbcOutputParams->cbcPadr                        = amap.cbcPadr;    
    cbcOutputParams->ComptaglinesPerCacheline       = amap.ComptaglinesPerCacheline;
    cbcOutputParams->GOBs_per_comptagline_per_slice = amap.GOBs_per_comptagline_per_slice;
}


void calcBackingStoreSize(const void *amapConf, const uint32_t maxNumCompTagLines, uint32_t *BackingStoreSize) {
    AddressMapV1 amap;
    amap.maxNumCompTagLines = maxNumCompTagLines;

    AmapConfV1 *conf  = (AmapConfV1 *)amapConf;
    switch(conf->litter) {
        case LITTER_GPLIT3: {
            gplit3::AmapConf *gplit3Conf = &conf->gplit3;
            gplit3::calcBackingStore(gplit3Conf, &amap);
            gplit3::debugAmap(gplit3Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GPLIT4: {
            gplit4::AmapConf *gplit4Conf = &conf->gplit4;
            gplit4::calcBackingStore(gplit4Conf, &amap);
            gplit4::debugAmap(gplit4Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GVLIT1: {
            gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1; 
            gvlit1::calcBackingStore(gvlit1Conf, &amap);
            gvlit1::debugAmap(gvlit1Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GVLIT5: {
            gvlit5::AmapConf *gvlit5Conf = &conf->gvlit5;
            gvlit5::calcBackingStore(gvlit5Conf, &amap);
            gvlit5::debugAmap(gvlit5Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_TULIT2: {
            tulit2::AmapConf *tulit2Conf = &conf->tulit2; 
            tulit2::calcBackingStore(tulit2Conf, &amap);
            tulit2::debugAmap(tulit2Conf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GALIT1: {
            const galit1::AmapConf *litterConf = &conf->galit1;
            galit1::calcBackingStore(litterConf, &amap);
            galit1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        case LITTER_GALIT2: {
            const galit2::AmapConf *litterConf = &conf->galit2;
            galit2::calcBackingStore(litterConf, &amap);
            galit2::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
		case LITTER_GALIT5: {
			const galit5::AmapConf *litterConf = &conf->galit5;
			galit5::calcBackingStore(litterConf, &amap);
			galit5::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
		case LITTER_ADLIT5: {
			const adlit5::AmapConf *litterConf = &conf->adlit5;
			adlit5::calcBackingStore(litterConf, &amap);
			adlit5::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
		case LITTER_GHLIT1: {
			const ghlit1::AmapConf *litterConf = &conf->ghlit1;
			ghlit1::calcBackingStore(litterConf, &amap);
			ghlit1::debugAmap(litterConf, &amap, __FUNCTION__);
			break;
		}
        case LITTER_GBLIT1: {
            const gblit1::AmapConf *litterConf = &conf->gblit1;
            gblit1::calcBackingStore(litterConf, &amap);
            gblit1::debugAmap(litterConf, &amap, __FUNCTION__);
            break;
        }
        default:
            AMAP_ASSERT(0 && "Unsupported litter!");
            return;
    }

    *BackingStoreSize = amap.BackingStoreSize;
    return;
}

void calcComptaglineLimitFromBS(const void *amapConf, const uint32_t BackingStoreSize, uint32_t *maxNumCompTagLines) {
    AddressMapV1 amap;
    amap.BackingStoreSize = BackingStoreSize;

    AmapConfV1 *conf = (AmapConfV1 *)amapConf;
    switch (conf->litter) {
    case LITTER_GPLIT3: {
        gplit3::AmapConf *gplit3Conf = &conf->gplit3;
        gplit3::calcComptaglineLimitFromBS(gplit3Conf, &amap);
        gplit3::debugAmap(gplit3Conf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_GPLIT4: {
        gplit4::AmapConf *gplit4Conf = &conf->gplit4;
        gplit4::calcComptaglineLimitFromBS(gplit4Conf, &amap);
        gplit4::debugAmap(gplit4Conf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_GVLIT1: {
        gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1; 
        gvlit1::calcComptaglineLimitFromBS(gvlit1Conf, &amap);
        gvlit1::debugAmap(gvlit1Conf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_GVLIT5: {
        gvlit5::AmapConf *gvlit5Conf = &conf->gvlit5;
        gvlit5::calcComptaglineLimitFromBS(gvlit5Conf, &amap);
        gvlit5::debugAmap(gvlit5Conf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_TULIT2: {
        tulit2::AmapConf *tulit2Conf = &conf->tulit2; 
        tulit2::calcComptaglineLimitFromBS(tulit2Conf, &amap);
        tulit2::debugAmap(tulit2Conf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_GALIT1: {
        const galit1::AmapConf *litterConf = &conf->galit1;
        galit1::calcComptaglineLimitFromBS(litterConf, &amap);
        galit1::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_GALIT2: {
        const galit2::AmapConf *litterConf = &conf->galit2;
        galit2::calcComptaglineLimitFromBS(litterConf, &amap);
        galit2::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
	case LITTER_GALIT5: {
		const galit5::AmapConf *litterConf = &conf->galit5;
		galit5::calcComptaglineLimitFromBS(litterConf, &amap);
		galit5::debugAmap(litterConf, &amap, __FUNCTION__);
		break;
	}
	case LITTER_ADLIT5: {
		const adlit5::AmapConf *litterConf = &conf->adlit5;
		adlit5::calcComptaglineLimitFromBS(litterConf, &amap);
		adlit5::debugAmap(litterConf, &amap, __FUNCTION__);
		break;
	}
	case LITTER_GHLIT1: {
		const ghlit1::AmapConf *litterConf = &conf->ghlit1;
		ghlit1::calcComptaglineLimitFromBS(litterConf, &amap);
		ghlit1::debugAmap(litterConf, &amap, __FUNCTION__);
		break;
	}
    case LITTER_GBLIT1: {
        const gblit1::AmapConf *litterConf = &conf->gblit1;
        gblit1::calcComptaglineLimitFromBS(litterConf, &amap);
        gblit1::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    default:
        AMAP_ASSERT(0 && "Unsupported litter!");
        return;
    }

    *maxNumCompTagLines = amap.maxNumCompTagLines;
    return;
}

void configProbeFilterV1(void *amapConf, uint32_t numSets, uint32_t numL2LinesPerPFLine) {
    AmapConfV1 *conf = (AmapConfV1 *)amapConf;
    switch (conf->litter) {
        case LITTER_GPLIT3: {
            gplit3::AmapConf *gplit3Conf = &conf->gplit3;
            gplit3::configPF(numSets, numL2LinesPerPFLine, gplit3Conf);
            break;
        }
        case LITTER_GPLIT4: {
            gplit4::AmapConf *gplit4Conf = &conf->gplit4;
            gplit4::configPF(numSets, numL2LinesPerPFLine, gplit4Conf);
            break;
        }
        case LITTER_GVLIT1: {
            gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1;
            gvlit1::configPF(numSets, numL2LinesPerPFLine, gvlit1Conf);
            break;
        }
        case LITTER_TULIT2: {
            tulit2::AmapConf *litterConf = &conf->tulit2;
            tulit2::configPF(numSets, numL2LinesPerPFLine, litterConf);
            break;
        }
        case LITTER_GALIT1: {
            galit1::AmapConf *litterConf = &conf->galit1;
            galit1::configPF(numSets, numL2LinesPerPFLine, litterConf);
            break;
        }
        case LITTER_GALIT2: {
            galit2::AmapConf *litterConf = &conf->galit2;
            galit2::configPF(numSets, numL2LinesPerPFLine, litterConf);
            break;
        }
		case LITTER_GALIT5: {
			galit5::AmapConf *litterConf = &conf->galit5;
			galit5::configPF(numSets, numL2LinesPerPFLine, litterConf);
			break;
		}
		case LITTER_ADLIT5: {
			adlit5::AmapConf *litterConf = &conf->adlit5;
			adlit5::configPF(numSets, numL2LinesPerPFLine, litterConf);
			break;
		}
		case LITTER_GHLIT1: {
			ghlit1::AmapConf *litterConf = &conf->ghlit1;
			ghlit1::configPF(numSets, numL2LinesPerPFLine, litterConf);
			break;
		}
        case LITTER_GBLIT1: {
            gblit1::AmapConf *litterConf = &conf->gblit1;
            gblit1::configPF(numSets, numL2LinesPerPFLine, litterConf);
            break;
        }
        default:
            AMAP_ASSERT(0 && "Unsupported litter!");
            break;
    }
    return;
}

void calcProbeFilterV1(const void *amapConf, const PFInputParamsV1 *pfInputParams, PFOutputParamsV1 *pfOutputParams) {
    AddressMapV1 amap;
    amap.padr = pfInputParams->padr;

    AmapConfV1 *conf = (AmapConfV1 *)amapConf;
    switch (conf->litter) {
    case LITTER_GPLIT3: {
        gplit3::AmapConf *gplit3Conf = &conf->gplit3;
        gplit3::transPFSet(gplit3Conf, &amap);
        gplit3::debugAmap(gplit3Conf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_GPLIT4: {
        gplit4::AmapConf *gplit4Conf = &conf->gplit4;
        gplit4::transPFSet(gplit4Conf, &amap);
        gplit4::debugAmap(gplit4Conf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_GVLIT1: {
        gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1;
        gvlit1::transPFSet(gvlit1Conf, &amap);
        gvlit1::debugAmap(gvlit1Conf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_TULIT2: {
        const tulit2::AmapConf *litterConf = &conf->tulit2;
        tulit2::transPFSet(litterConf, &amap);
        tulit2::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_GALIT1: {
        const galit1::AmapConf *litterConf = &conf->galit1;
        galit1::transPFSet(litterConf, &amap);
        galit1::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_GALIT2: {
        const galit2::AmapConf *litterConf = &conf->galit2;
        galit2::transPFSet(litterConf, &amap);
        galit2::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
	case LITTER_GALIT5: {
		const galit5::AmapConf *litterConf = &conf->galit5;
		galit5::transPFSet(litterConf, &amap);
		galit5::debugAmap(litterConf, &amap, __FUNCTION__);
		break;
	}
	case LITTER_ADLIT5: {
		const adlit5::AmapConf *litterConf = &conf->adlit5;
		adlit5::transPFSet(litterConf, &amap);
		adlit5::debugAmap(litterConf, &amap, __FUNCTION__);
		break;
	}
	case LITTER_GHLIT1: {
		const ghlit1::AmapConf *litterConf = &conf->ghlit1;
		ghlit1::transPFSet(litterConf, &amap);
		ghlit1::debugAmap(litterConf, &amap, __FUNCTION__);
		break;
	}
    case LITTER_GBLIT1: {
        const gblit1::AmapConf *litterConf = &conf->gblit1;
        gblit1::transPFSet(litterConf, &amap);
        gblit1::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    default:
        AMAP_ASSERT(0 && "Unsupported litter!");
        return;
    }

    pfOutputParams->tag = amap.PFTag;
    pfOutputParams->set = amap.PFSet;
    return;
}

void reverseProbeFilterV1(const void *amapConf, const PFOutputParamsV1 *pfOutputParams, PFInputParamsV1 *pfInputParams) {
    AddressMapV1 amap;
    amap.PFSet = pfOutputParams->set;
    amap.PFTag = pfOutputParams->tag;

    AmapConfV1 *conf = (AmapConfV1 *)amapConf;
    switch (conf->litter) {
    case LITTER_GVLIT1: {
        gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1;
        gvlit1::reversePFSet(gvlit1Conf, &amap);
        gvlit1::debugAmap(gvlit1Conf, &amap);
        break;
    }
    case LITTER_TULIT2: {
        const tulit2::AmapConf *litterConf = &conf->tulit2;
        tulit2::reversePFSet(litterConf, &amap);
        tulit2::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_GALIT1: {
        const galit1::AmapConf *litterConf = &conf->galit1;
        galit1::reversePFSet(litterConf, &amap);
        galit1::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_GALIT2: {
        const galit2::AmapConf *litterConf = &conf->galit2;
        galit2::reversePFSet(litterConf, &amap);
        galit2::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
	case LITTER_GALIT5: {
		const galit5::AmapConf *litterConf = &conf->galit5;
		galit5::reversePFSet(litterConf, &amap);
		galit5::debugAmap(litterConf, &amap, __FUNCTION__);
		break;
	}
	case LITTER_ADLIT5: {
		const adlit5::AmapConf *litterConf = &conf->adlit5;
		adlit5::reversePFSet(litterConf, &amap);
		adlit5::debugAmap(litterConf, &amap, __FUNCTION__);
		break;
	}
	case LITTER_GHLIT1: {
		const ghlit1::AmapConf *litterConf = &conf->ghlit1;
		ghlit1::reversePFSet(litterConf, &amap);
		ghlit1::debugAmap(litterConf, &amap, __FUNCTION__);
		break;
	}
    case LITTER_GBLIT1: {
        const gblit1::AmapConf *litterConf = &conf->gblit1;
        gblit1::reversePFSet(litterConf, &amap);
        gblit1::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    default:
        AMAP_ASSERT(0 && "Unsupported litter!");
        break;
    }

    pfInputParams->padr = amap.padr;
    return;
}

uint32_t reverseL2SetsV1(const void *amapConf, const PFOutputParamsV1 *pfOutputParams, PFInputParamsV1 *pfInputParams) {
    AddressMapV1 amap;
    amap.l2Set = pfOutputParams->set;
    amap.l2Tag = pfOutputParams->tag;

    AmapConfV1 *conf = (AmapConfV1 *)amapConf;

    uint32_t rval = 0;
    switch (conf->litter) {
    case LITTER_GVLIT1: {
        gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1;
        rval = gvlit1::reverseL2Set(gvlit1Conf, &amap);
        gvlit1::debugAmap(gvlit1Conf, &amap);
        break;
    }
    case LITTER_GALIT1: {
        const galit1::AmapConf *litterConf = &conf->galit1;
        rval = galit1::reverseL2Set(litterConf, &amap);
        galit1::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_GALIT2: {
        const galit2::AmapConf *litterConf = &conf->galit2;
        rval = galit2::reverseL2Set(litterConf, &amap);
        galit2::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
	case LITTER_GALIT5: {
		const galit5::AmapConf *litterConf = &conf->galit5;
		rval = galit5::reverseL2Set(litterConf, &amap);
		galit5::debugAmap(litterConf, &amap, __FUNCTION__);
		break;
	}
	case LITTER_ADLIT5: {
		const adlit5::AmapConf *litterConf = &conf->adlit5;
		rval = adlit5::reverseL2Set(litterConf, &amap);
		adlit5::debugAmap(litterConf, &amap, __FUNCTION__);
		break;
	}
	case LITTER_GHLIT1: {
		const ghlit1::AmapConf *litterConf = &conf->ghlit1;
		rval = ghlit1::reverseL2Set(litterConf, &amap);
		ghlit1::debugAmap(litterConf, &amap, __FUNCTION__);
		break;
	}
    case LITTER_GBLIT1: {
        const gblit1::AmapConf *litterConf = &conf->gblit1;
        rval = gblit1::reverseL2Set(litterConf, &amap);
        gblit1::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
#ifdef USE_MEMSYS
    case LITTER_PERFSIM: {
        const tulit3::AmapConf *litterConf = &conf->tulit3;
        rval = tulit3::reverseL2Set(litterConf, &amap);
        tulit3::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_EXP0: {
        const exp0::AmapConf *litterConf = &conf->exp0;
        rval = exp0::reverseL2Set(litterConf, &amap);
        exp0::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_EXP1: {
        const exp1::AmapConf *litterConf = &conf->exp1;
        rval = exp1::reverseL2Set(litterConf, &amap);
        exp1::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_EXP2: {
        const exp2::AmapConf *litterConf = &conf->exp2;
        rval = exp2::reverseL2Set(litterConf, &amap);
        exp2::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
#endif
    default:
        AMAP_ASSERT(0 && "Unsupported litter!");
        break;
    }

    pfInputParams->padr = amap.padr;
    return rval;
}

void calcTLBV1(const void *amapConf, const MemParamsV1 *memParams, const uint32_t numTLBSets, const uint32_t numL2TLBs, const uint64_t addr, uint32_t *TLBSet, uint32_t *L2TLB) {
    AddressMapV1 amap;
    amap.pteKind = (AmapPteKind)memParams->pteKind;
    amap.pageSize = (AmapPageSize)memParams->pageSize;
    amap.aperture = (AmapAperture)memParams->aperture;
    amap.swizid = memParams->remoteSwizid;

    // reuse the pa field though TLB input is VA
    amap.pa = addr;

    const AmapConfV1 *conf = (const AmapConfV1 *)amapConf;
    switch (conf->litter) {
    case LITTER_GBLIT1: {
        const gblit1::AmapConf *litterConf = &conf->gblit1;
        gblit1::calcTLB(litterConf, &amap, numTLBSets, numL2TLBs);
        break;
    }
    default:
        AMAP_ASSERT(0 && "Unsupported litter!");
        return;
    }

    *TLBSet = amap.TLBSet;
    *L2TLB = amap.l2TLB;

}

int32_t nvlink_idV1(const void *amapConf, const MemParamsV1 *memParams, const NVlinkParamsV1 *nvlinkParams) {
	AddressMapV1 amap;
	amap.pteKind = (AmapPteKind)memParams->pteKind;
	amap.pageSize = (AmapPageSize)memParams->pageSize;
	amap.aperture = (AmapAperture)memParams->aperture;
	amap.swizid = 0;

	amap.pa = nvlinkParams->pa;
	amap.padr = nvlinkParams->padr;
	amap.partition = nvlinkParams->partition;
	amap.slice = nvlinkParams->slice;
	amap.l2SectorMask = nvlinkParams->l2SectorMask;
	amap.nDest = nvlinkParams->numHUBs;

	int32_t rval = -1;
	const AmapConfV1 *conf = (const AmapConfV1 *)amapConf;
	switch (conf->litter) {
	case LITTER_GHLIT1: {
		const ghlit1::AmapConf *litterConf = &conf->ghlit1;
		rval = ghlit1::nvlink_id_V1(litterConf, &amap, nvlinkParams->nvlinkCnt, nvlinkParams->data);
		ghlit1::debugAmap(litterConf, &amap, __FUNCTION__);
		break;
	}
    case LITTER_GBLIT1: {
        const gblit1::AmapConf *litterConf = &conf->gblit1;
        rval = gblit1::nvlink_id_V1(litterConf, &amap, nvlinkParams->nvlinkCnt, nvlinkParams->data);
        gblit1::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
	default:
		AMAP_ASSERT(0 && "Unsupported litter!");
		return rval;
	}
	
	return rval;
}

int32_t nvlink_id(const void *amapConf, uint64_t addr, uint32_t nvlink_cnt, uint32_t data) {
    AmapConfV1 *conf = (AmapConfV1 *)amapConf;

    int32_t rval = -1;
    switch (conf->litter) {
    case LITTER_TULIT2: {
        rval = tulit2::nvlink_id(addr, nvlink_cnt, data);
        break;
    }
    case LITTER_GALIT1: {
        rval = galit1::nvlink_id(addr, nvlink_cnt, data);
        break;
    }
    case LITTER_GALIT2: {
        rval = galit2::nvlink_id(addr, nvlink_cnt, data);
        break;
    }
	case LITTER_GALIT5: {
		rval = galit5::nvlink_id(addr, nvlink_cnt, data);
		break;
	}
	case LITTER_ADLIT5: {
		rval = adlit5::nvlink_id(addr, nvlink_cnt, data);
		break;
	}
	case LITTER_GHLIT1: {
		rval = ghlit1::nvlink_id(addr, nvlink_cnt, data);
		break;
	}
    case LITTER_GBLIT1: {
        rval = gblit1::nvlink_id(addr, nvlink_cnt, data);
        break;
    }
#ifdef USE_MEMSYS
    case LITTER_PERFSIM: {
        rval = tulit3::nvlink_id(addr, nvlink_cnt, data);
        break;
    }
    case LITTER_EXP0: {
        rval = exp0::nvlink_id(addr, nvlink_cnt, data);
        break;
    }
    case LITTER_EXP1: {
        rval = exp1::nvlink_id(addr, nvlink_cnt, data);
        break;
    }
    case LITTER_EXP2: {
        rval = exp2::nvlink_id(addr, nvlink_cnt, data);
        break;
    }
#endif
    default:
        AMAP_ASSERT(0 && "Unsupported litter!");
        break;
    }

    return rval;
}

/** Conf code for Fmodel **/

void configAmapLitterV1(void *amapConf, AmapLitter litter) {
    if(amapConf) {
        AmapConfV1 *conf = (AmapConfV1 *)amapConf;
        conf->litter = litter;
    }
    else {
        AMAP_ASSERT(0 && "amaplib: conf pointer is NULL!");
    }
}

void configAmapPartitionsV1(void *amapConf, uint32_t numPartitions) {

    if(!amapConf) {
        AMAP_ASSERT(0 && "amaplib: conf pointer is NULL!");
    }

    //KF: Fmodel mmu can pass in some higher bits to set amap mod which is obsolete
    // We need to mask out the higher bits
    bool pitch_as_blocklinear = false;
#ifdef USE_LOCAL_AMAPLIB
#ifdef HYBRID_FB_ADDRESS_MAPPING_NEW_PITCH_SWIZZLE
    pitch_as_blocklinear = 1 & (numPartitions >> HYBRID_FB_ADDRESS_MAPPING_NEW_PITCH_SWIZZLE);
#endif
    numPartitions &= 0x3F; //FIXME need to associate this value to max_partitions which doesn't exist in amaplib for now.
#endif
    
    if (partition_change_count > 0) {
        PRINTF("amaplib: Number of partitions will change to 0x%x\n", numPartitions);
        partition_change_count--;
        if (partition_change_count == 0) {
            PRINTF("amaplib: Suppressing this print for it has been over 100 times.\n");
            partition_change_count--;
        }
    }

    AmapConfV1 *conf = (AmapConfV1 *)amapConf;
    switch (conf->litter) {
    case LITTER_GMLIT4: {
        gmlit4::AmapConf *gmlit4Conf = &conf->gmlit4;
        gmlit4::configAmapPartitions(gmlit4Conf, numPartitions);
        break;
    }
    case LITTER_GPLIT3: {
        gplit3::AmapConf *gplit3Conf = &conf->gplit3;
        gplit3::configAmapPartitions(gplit3Conf, numPartitions);
        gplit3::configAmapPitchAsBlocklinear(gplit3Conf, pitch_as_blocklinear);
        break;
    }
    case LITTER_GPLIT4: {
        gplit4::AmapConf *gplit4Conf = &conf->gplit4;
        gplit4::configAmapPartitions(gplit4Conf, numPartitions);
        break;
    }
    case LITTER_GVLIT1: {
        gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1;
        gvlit1::configAmapPartitions(gvlit1Conf, numPartitions);
        break;
    }
    case LITTER_GVLIT5: {
        gvlit5::AmapConf *gvlit5Conf = &conf->gvlit5;
        gvlit5::configAmapPartitions(gvlit5Conf, numPartitions);
        break;
    }
    case LITTER_TULIT2: {
        tulit2::AmapConf *tulit2Conf = &conf->tulit2;
        tulit2::configAmapPartitions(tulit2Conf, numPartitions);
        break;
    }
    case LITTER_GALIT1: {
        galit1::AmapConf *litterConf = &conf->galit1;
        galit1::configAmapPartitions(litterConf, numPartitions);
        break;
    }
    case LITTER_GALIT2: {
        galit2::AmapConf *litterConf = &conf->galit2;
        galit2::configAmapPartitions(litterConf, numPartitions);
        break;
    }
	case LITTER_GALIT5: {
		galit5::AmapConf *litterConf = &conf->galit5;
		galit5::configAmapPartitions(litterConf, numPartitions);
		break;
	}
	case LITTER_ADLIT5: {
		adlit5::AmapConf *litterConf = &conf->adlit5;
		adlit5::configAmapPartitions(litterConf, numPartitions);
		break;
	}
	case LITTER_GHLIT1: {
		ghlit1::AmapConf *litterConf = &conf->ghlit1;
		ghlit1::configAmapPartitions(litterConf, numPartitions);
		break;
	}
    case LITTER_GBLIT1: {
        gblit1::AmapConf *litterConf = &conf->gblit1;
        gblit1::configAmapPartitions(litterConf, numPartitions);
        break;
    }
#ifdef USE_MEMSYS
        case LITTER_PERFSIM: {
        tulit3::AmapConf *litterConf = &conf->tulit3;
        tulit3::configAmapPartitions(litterConf, numPartitions);
        break;
        }
        case LITTER_EXP0: {
        exp0::AmapConf *litterConf = &conf->exp0;
        exp0::configAmapPartitions(litterConf, numPartitions);
        break;
        }
        case LITTER_EXP1: {
        exp1::AmapConf *litterConf = &conf->exp1;
        exp1::configAmapPartitions(litterConf, numPartitions);
        break;
        }
        case LITTER_EXP2: {
        exp2::AmapConf *litterConf = &conf->exp2;
        exp2::configAmapPartitions(litterConf, numPartitions);
        break;
        }
#endif
    default:
        AMAP_ASSERT(0 && "Unsupported litter!");
        break;
    }
}


void configAmapSlicesFSV1(void *amapConf, uint32_t numSlicesFS) {

    if (partition_change_count > 0) {
        PRINTF("amaplib: Number of floorswept slices will change to 0x%x\n", numSlicesFS);
        partition_change_count--;
        if (partition_change_count == 0) {
            PRINTF("amaplib: Suppressing this print for it has been over 100 times.\n");
            partition_change_count--;
        }
    }

    if(!amapConf) {
        AMAP_ASSERT(0 && "amaplib: conf pointer is NULL!");
    }
    
    AmapConfV1 *conf  = (AmapConfV1 *)amapConf;
    switch(conf->litter) {
        case LITTER_GMLIT4: {
            //gmlit4::AmapConf *gmlit4Conf = &conf->gmlit4; 
            //gmlit4::configAmapSlicesFS(gmlit4Conf, numSlicesFS);
            ;
            break;
        }
        case LITTER_GPLIT3: {
            //gplit3::AmapConf *gplit3Conf = &conf->gplit3; 
            //gplit3::configAmapSlicesFS(gplit3Conf, numSlicesFS);
            ;
            break;
        }
        case LITTER_GPLIT4: {
            // gplit4::AmapConf *gplit4Conf = &conf->gplit4;
            //gplit4::configAmapSlicesFS(gplit4Conf, numSlicesFS);
            ;
            break;
        }
        case LITTER_GVLIT1: {
            //gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1; 
            //gvlit1::configAmapSlicesFS(gvlit1Conf, numSlicesFS);
            ;
            break;
        }
        case LITTER_GVLIT5: {
            //gvlit5::AmapConf *gvlit5Conf = &conf->gvlit5;
            //gvlit5::configAmapSlicesFS(gvlit5Conf, numSlicesFS);
            ;
            break;
        }
        case LITTER_TULIT2: {
            //tulit2::AmapConf *tulit2Conf = &conf->tulit2; 
            //tulit2::configAmapSlicesFS(tulit2Conf, numSlicesFS);
            ;
            break;
        }
        case LITTER_GALIT1: {
            //galit1::AmapConf *litterConf = &conf->galit1;
            // galit1::configAmapSlicesFS(litterConf, numSlicesFS);
            ;
            break;
        }
        case LITTER_GALIT2: {
            //galit2::AmapConf *litterConf = &conf->galit2;
            //galit2::configAmapSlicesFS(litterConf, numSlicesFS);
            ;
            break;
        }
		case LITTER_GALIT5: {
			//galit5::AmapConf *litterConf = &conf->galit5;
			//galit5::configAmapSlicesFS(litterConf, numSlicesFS);
            ;
			break;
		}
		case LITTER_ADLIT5: {
			//adlit5::AmapConf *litterConf = &conf->adlit5;
			//adlit5::configAmapSlicesFS(litterConf, numSlicesFS);
            ;
			break;
		}
		case LITTER_GHLIT1: {
			ghlit1::AmapConf *litterConf = &conf->ghlit1;
			ghlit1::configAmapSlicesFS(litterConf, numSlicesFS);
			break;
		}
        case LITTER_GBLIT1: {
            gblit1::AmapConf *litterConf = &conf->gblit1;
            gblit1::configAmapSlicesFS(litterConf, numSlicesFS);
            break;
        }
#ifdef USE_MEMSYS
        case LITTER_PERFSIM: {
        tulit3::AmapConf *litterConf = &conf->tulit3;
        tulit3::configAmapSlicesFS(litterConf, numSlicesFS);
        break;
        }
        case LITTER_EXP0: {
        exp0::AmapConf *litterConf = &conf->exp0;
        exp0::configAmapSlicesFS(litterConf, numSlicesFS);
        break;
        }
        case LITTER_EXP1: {
        exp1::AmapConf *litterConf = &conf->exp1;
        exp1::configAmapSlicesFS(litterConf, numSlicesFS);
        break;
        }
        case LITTER_EXP2: {
        exp2::AmapConf *litterConf = &conf->exp2;
        exp2::configAmapSlicesFS(litterConf, numSlicesFS);
        break;
        }
#endif
        default:
            AMAP_ASSERT(0 && "Unsupported litter!");
            break;
    }
}


    
void configAmapL2SlicesV1(void *amapConf, uint32_t numL2Slices) {

    if (partition_change_count > 0) {
        PRINTF("amaplib: Number of slices will change to 0x%x\n", numL2Slices);
        partition_change_count--;
        if (partition_change_count == 0) {
            PRINTF("amaplib: Suppressing this print for it has been over 100 times.\n");
            partition_change_count--;
        }
    }

    if(!amapConf) {
        AMAP_ASSERT(0 && "amaplib: conf pointer is NULL!");
    }
    
    AmapConfV1 *conf  = (AmapConfV1 *)amapConf;
    switch(conf->litter) {
        case LITTER_GMLIT4: {
            gmlit4::AmapConf *gmlit4Conf = &conf->gmlit4; 
            gmlit4::configAmapL2Slices(gmlit4Conf, numL2Slices);
            break;
        }
        case LITTER_GPLIT3: {
            gplit3::AmapConf *gplit3Conf = &conf->gplit3; 
            gplit3::configAmapL2Slices(gplit3Conf, numL2Slices);
            break;
        }
        case LITTER_GPLIT4: {
            gplit4::AmapConf *gplit4Conf = &conf->gplit4;
            gplit4::configAmapL2Slices(gplit4Conf, numL2Slices);
            break;
        }
        case LITTER_GVLIT1: {
            gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1; 
            gvlit1::configAmapL2Slices(gvlit1Conf, numL2Slices);
            break;
        }
        case LITTER_GVLIT5: {
            gvlit5::AmapConf *gvlit5Conf = &conf->gvlit5;
            gvlit5::configAmapL2Slices(gvlit5Conf, numL2Slices);
            break;
        }
        case LITTER_TULIT2: {
            tulit2::AmapConf *tulit2Conf = &conf->tulit2; 
            tulit2::configAmapL2Slices(tulit2Conf, numL2Slices);
            break;
        }
        case LITTER_GALIT1: {
            galit1::AmapConf *litterConf = &conf->galit1;
            galit1::configAmapL2Slices(litterConf, numL2Slices);
            break;
        }
        case LITTER_GALIT2: {
            galit2::AmapConf *litterConf = &conf->galit2;
            galit2::configAmapL2Slices(litterConf, numL2Slices);
            break;
        }
		case LITTER_GALIT5: {
			galit5::AmapConf *litterConf = &conf->galit5;
			galit5::configAmapL2Slices(litterConf, numL2Slices);
			break;
		}
		case LITTER_ADLIT5: {
			adlit5::AmapConf *litterConf = &conf->adlit5;
			adlit5::configAmapL2Slices(litterConf, numL2Slices);
			break;
		}
		case LITTER_GHLIT1: {
			ghlit1::AmapConf *litterConf = &conf->ghlit1;
			ghlit1::configAmapL2Slices(litterConf, numL2Slices);
			break;
		}
        case LITTER_GBLIT1: {
            gblit1::AmapConf *litterConf = &conf->gblit1;
            gblit1::configAmapL2Slices(litterConf, numL2Slices);
            break;
        }
#ifdef USE_MEMSYS
		case LITTER_PERFSIM: {
			tulit3::AmapConf *litterConf = &conf->tulit3;
			tulit3::configAmapL2Slices(litterConf, numL2Slices);
			break;
		}
		case LITTER_EXP0: {
			exp0::AmapConf *litterConf = &conf->exp0;
			exp0::configAmapL2Slices(litterConf, numL2Slices);
			break;
		}
		case LITTER_EXP1: {
			exp1::AmapConf *litterConf = &conf->exp1;
			exp1::configAmapL2Slices(litterConf, numL2Slices);
			break;
		}
		case LITTER_EXP2: {
			exp2::AmapConf *litterConf = &conf->exp2;
			exp2::configAmapL2Slices(litterConf, numL2Slices);
			break;
		}
#endif
        default:
            AMAP_ASSERT(0 && "Unsupported litter!");
            break;
    }
}

void configAmapL2SectorsV1(void *amapConf, uint32_t numL2Sectors) {
    if (!amapConf) {
        AMAP_ASSERT(0 && "amaplib: conf pointer is NULL!");
    }

    AmapConfV1 *conf = (AmapConfV1 *)amapConf;
    switch (conf->litter) {
    case LITTER_GPLIT3: {
        gplit3::AmapConf *gplit3Conf = &conf->gplit3;
        gplit3::configAmapL2Sectors(gplit3Conf, numL2Sectors);
        break;
    }
    case LITTER_GVLIT1: {
        gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1;
        gvlit1::configAmapL2Sectors(gvlit1Conf, numL2Sectors);
        break;
    }
    case LITTER_GVLIT5: {
        gvlit5::AmapConf *gvlit5Conf = &conf->gvlit5;
        gvlit5::configAmapL2Sectors(gvlit5Conf, numL2Sectors);
        break;
    }
    case LITTER_TULIT2: {
        tulit2::AmapConf *tulit2Conf = &conf->tulit2;
        tulit2::configAmapL2Sectors(tulit2Conf, numL2Sectors);
        break;
    }
    case LITTER_GALIT1: {
        galit1::AmapConf *litterConf = &conf->galit1;
        galit1::configAmapL2Sectors(litterConf, numL2Sectors);
        break;
    }
    case LITTER_GALIT2: {
        galit2::AmapConf *litterConf = &conf->galit2;
        galit2::configAmapL2Sectors(litterConf, numL2Sectors);
        break;
    }
	case LITTER_GALIT5: {
		galit5::AmapConf *litterConf = &conf->galit5;
		galit5::configAmapL2Sectors(litterConf, numL2Sectors);
		break;
	}
	case LITTER_ADLIT5: {
		adlit5::AmapConf *litterConf = &conf->adlit5;
		adlit5::configAmapL2Sectors(litterConf, numL2Sectors);
		break;
	}
	case LITTER_GHLIT1: {
		ghlit1::AmapConf *litterConf = &conf->ghlit1;
		ghlit1::configAmapL2Sectors(litterConf, numL2Sectors);
		break;
	}
    case LITTER_GBLIT1: {
        gblit1::AmapConf *litterConf = &conf->gblit1;
        gblit1::configAmapL2Sectors(litterConf, numL2Sectors);
        break;
    }
#ifdef USE_MEMSYS
    case LITTER_PERFSIM: {
        tulit3::AmapConf *litterConf = &conf->tulit3;
        tulit3::configAmapL2Sectors(litterConf, numL2Sectors);
        break;
    }
    case LITTER_EXP0: {
        exp0::AmapConf *litterConf = &conf->exp0;
        exp0::configAmapL2Sectors(litterConf, numL2Sectors);
        break;
    }
    case LITTER_EXP1: {
        exp1::AmapConf *litterConf = &conf->exp1;
        exp1::configAmapL2Sectors(litterConf, numL2Sectors);
        break;
    }
    case LITTER_EXP2: {
        exp2::AmapConf *litterConf = &conf->exp2;
        exp2::configAmapL2Sectors(litterConf, numL2Sectors);
        break;
    }
#endif
    default:
        AMAP_ASSERT(0 && "Unsupported litter!");
        break;
    }
}

void configAmapL2SetsV1(void *amapConf, uint32_t numL2Sets) {
    if (!amapConf) {
        AMAP_ASSERT(0 && "amaplib: conf pointer is NULL!");
    }

    AmapConfV1 *conf = (AmapConfV1 *)amapConf;
    switch (conf->litter) {
    case LITTER_TULIT2: {
        tulit2::AmapConf *litterConf = &conf->tulit2;
        tulit2::configAmapL2Sets(litterConf, numL2Sets);
        break;
    }
    case LITTER_GALIT1: {
        galit1::AmapConf *litterConf = &conf->galit1;
        galit1::configAmapL2Sets(litterConf, numL2Sets);
        break;
    }
    case LITTER_GALIT2: {
        galit2::AmapConf *litterConf = &conf->galit2;
        galit2::configAmapL2Sets(litterConf, numL2Sets);
        break;
    }
	case LITTER_GALIT5: {
		galit5::AmapConf *litterConf = &conf->galit5;
		galit5::configAmapL2Sets(litterConf, numL2Sets);
		break;
	}
	case LITTER_ADLIT5: {
		adlit5::AmapConf *litterConf = &conf->adlit5;
		adlit5::configAmapL2Sets(litterConf, numL2Sets);
		break;
	}
	case LITTER_GHLIT1: {
		ghlit1::AmapConf *litterConf = &conf->ghlit1;
		ghlit1::configAmapL2Sets(litterConf, numL2Sets);
		break;
	}
    case LITTER_GBLIT1: {
        gblit1::AmapConf *litterConf = &conf->gblit1;
        gblit1::configAmapL2Sets(litterConf, numL2Sets);
        break;
    }
#ifdef USE_MEMSYS
    case LITTER_PERFSIM: {
        tulit3::AmapConf *litterConf = &conf->tulit3;
        tulit3::configAmapL2Sets(litterConf, numL2Sets);
        break;
    }
    case LITTER_EXP0: {
        exp0::AmapConf *litterConf = &conf->exp0;
        exp0::configAmapL2Sets(litterConf, numL2Sets);
        break;
    }
    case LITTER_EXP1: {
        exp1::AmapConf *litterConf = &conf->exp1;
        exp1::configAmapL2Sets(litterConf, numL2Sets);
        break;
    }
    case LITTER_EXP2: {
        exp2::AmapConf *litterConf = &conf->exp2;
        exp2::configAmapL2Sets(litterConf, numL2Sets);
        break;
    }
#endif
    default:
        AMAP_ASSERT(0 && "Unsupported litter!");
        break;
    }
}


void configAmapL3PartitionsV1(void *amapConf, uint32_t numL3s) {

    if (partition_change_count > 0) {
        PRINTF("amaplib: Number of L3s will change to 0x%x\n", numL3s);
        partition_change_count--;
        if (partition_change_count == 0) {
            PRINTF("amaplib: Suppressing this print for it has been over 100 times.\n");
            partition_change_count--;
        }
    }

    if (!amapConf) {
        AMAP_ASSERT(0 && "amaplib: conf pointer is NULL!");
    }

    AmapConfV1 *conf = (AmapConfV1 *)amapConf;
    PRINTF("amaplib: Configuring L3 slices to 0x%x, %d\n", numL3s, conf->litter);
    switch (conf->litter) {
    // place holder to avoid compile issues
    case LITTER_GHLIT1: {
        ghlit1::AmapConf *litterConf = &conf->ghlit1;
        ghlit1::configAmapL2Slices(litterConf, numL3s);
        break;
    }
    case LITTER_GBLIT1: {
        gblit1::AmapConf *litterConf = &conf->gblit1;
        gblit1::configAmapL2Slices(litterConf, numL3s);
        break;
    }
#ifdef USE_MEMSYS
    case LITTER_EXP2: {
        exp2::AmapConf *litterConf = &conf->exp2;
        exp2::configAmapL3s(litterConf, numL3s);
        break;
    }
    case LITTER_EXP1: {
        PRINTF("amaplib: AT EXP1 0x%x, %d\n", numL3s, conf->litter);
        exp1::AmapConf *litterConf = &conf->exp1;
        exp1::configAmapL3s(litterConf, numL3s);
        break;
    }
#endif
    default:
        AMAP_ASSERT(0 && "Unsupported litter!");
        break;
    }
}

void configAmapL3SlicesV1(void *amapConf, uint32_t numL3Slices) {

    if (partition_change_count > 0) {
        PRINTF("amaplib: Number of L3Slices will change to 0x%x\n", numL3Slices);
        partition_change_count--;
        if (partition_change_count == 0) {
            PRINTF("amaplib: Suppressing this print for it has been over 100 times.\n");
            partition_change_count--;
        }
    }

    if (!amapConf) {
        AMAP_ASSERT(0 && "amaplib: conf pointer is NULL!");
    }

    AmapConfV1 *conf = (AmapConfV1 *)amapConf;
    switch (conf->litter) {
        // place holder to avoid compile issues
    case LITTER_GHLIT1: {
        ghlit1::AmapConf *litterConf = &conf->ghlit1;
        ghlit1::configAmapL2Slices(litterConf, numL3Slices);
        break;
    }
    case LITTER_GBLIT1: {
        gblit1::AmapConf *litterConf = &conf->gblit1;
        gblit1::configAmapL2Slices(litterConf, numL3Slices);
        break;
    }
#ifdef USE_MEMSYS
    case LITTER_EXP2: {
        exp2::AmapConf *litterConf = &conf->exp2;
        exp2::configAmapL3Slices(litterConf, numL3Slices);
        break;
    }
    case LITTER_EXP1: {
        exp1::AmapConf *litterConf = &conf->exp1;
        exp1::configAmapL3Slices(litterConf, numL3Slices);
        break;
    }
#endif
    default:
        AMAP_ASSERT(0 && "Unsupported litter!");
        break;
    }
}

void configAmapL3SetsV1(void *amapConf, uint32_t numL3Sets) {

    if (!amapConf) {
        AMAP_ASSERT(0 && "amaplib: conf pointer is NULL!");
    }

    AmapConfV1 *conf = (AmapConfV1 *)amapConf;
    switch (conf->litter) {
        // place holder to avoid compile issues
    case LITTER_GHLIT1: {
        ghlit1::AmapConf *litterConf = &conf->ghlit1;
        ghlit1::configAmapL2Slices(litterConf, numL3Sets);
        break;
    }
    case LITTER_GBLIT1: {
        gblit1::AmapConf *litterConf = &conf->gblit1;
        gblit1::configAmapL2Slices(litterConf, numL3Sets);
        break;
    }
#ifdef USE_MEMSYS
    case LITTER_EXP2: {
        exp2::AmapConf *litterConf = &conf->exp2;
        exp2::configAmapL3Sets(litterConf, numL3Sets);
        break;
    }
    case LITTER_EXP1: {
        exp1::AmapConf *litterConf = &conf->exp1;
        exp1::configAmapL3Sets(litterConf, numL3Sets);
        break;
    }
#endif
    default:
        AMAP_ASSERT(0 && "Unsupported litter!");
        break;
    }
}

void configAmapSysl2PartitionsV1(void *amapConf, uint32_t numSysl2s) {

    if (partition_change_count > 0) {
        PRINTF("amaplib: Number of Sysl2s will change to 0x%x\n", numSysl2s);
        partition_change_count--;
        if (partition_change_count == 0) {
            PRINTF("amaplib: Suppressing this print for it has been over 100 times.\n");
            partition_change_count--;
        }
    }

    if (!amapConf) {
        AMAP_ASSERT(0 && "amaplib: conf pointer is NULL!");
    }

    AmapConfV1 *conf = (AmapConfV1 *)amapConf;
    PRINTF("amaplib: Configuring Sysl2 to 0x%x, %d\n", numSysl2s, conf->litter);
    switch (conf->litter) {
    case LITTER_GBLIT1: {
        gblit1::AmapConf *litterConf = &conf->gblit1;
        gblit1::configAmapSysl2s(litterConf, numSysl2s);
        break;
    }
#ifdef USE_MEMSYS
    case LITTER_EXP2: {
        exp2::AmapConf *litterConf = &conf->exp2;
        exp2::configAmapSysl2s(litterConf, numSysl2s);
        break;
    }
#endif
    default:
        AMAP_ASSERT(0 && "Unsupported litter!");
        break;
    }
}

void configAmapSysl2SlicesV1(void *amapConf, uint32_t numSysl2Slices) {

    if (partition_change_count > 0) {
        PRINTF("amaplib: Number of Sysl2 Slices will change to 0x%x\n", numSysl2Slices);
        partition_change_count--;
        if (partition_change_count == 0) {
            PRINTF("amaplib: Suppressing this print for it has been over 100 times.\n");
            partition_change_count--;
        }
    }

    if (!amapConf) {
        AMAP_ASSERT(0 && "amaplib: conf pointer is NULL!");
    }

    AmapConfV1 *conf = (AmapConfV1 *)amapConf;
    switch (conf->litter) {
    case LITTER_GBLIT1: {
        gblit1::AmapConf *litterConf = &conf->gblit1;
        gblit1::configAmapSysl2Slices(litterConf, numSysl2Slices);
        break;
    }
#ifdef USE_MEMSYS
    case LITTER_EXP2: {
        exp2::AmapConf *litterConf = &conf->exp2;
        exp2::configAmapSysl2Slices(litterConf, numSysl2Slices);
        break;
    }
#endif
    default:
        AMAP_ASSERT(0 && "Unsupported litter!");
        break;
    }
}

// Only for perfsim
void configAmapL2BanksV1(void *amapConf, uint32_t numL2Banks) {
    if (!amapConf) {
        AMAP_ASSERT(0 && "amaplib: conf pointer is NULL!");
    }

    AmapConfV1 *conf = (AmapConfV1 *)amapConf;
    switch (conf->litter) {
#ifdef USE_MEMSYS
    case LITTER_PERFSIM: {
        tulit3::AmapConf *litterConf = &conf->tulit3;
        tulit3::configAmapL2Banks(litterConf, numL2Banks);
        break;
    }
#endif
    case LITTER_TULIT2: { // dummy case
        break;
    }
    default:
        AMAP_ASSERT(0 && "L2 banks cannot be set in this litter!");
        break;
    }
}

void configAmapDramBanksV1(void *amapConf, uint32_t numDramBanks) {

    if(!amapConf) {
        AMAP_ASSERT(0 && "amaplib: conf pointer is NULL!");
    }
    
    AmapConfV1 *conf  = (AmapConfV1 *)amapConf;
    switch(conf->litter) {
        case LITTER_GMLIT4: {
            gmlit4::AmapConf *gmlit4Conf = &conf->gmlit4; 
            gmlit4::configAmapDramBanks(gmlit4Conf, numDramBanks);
            break;
        }
        case LITTER_GPLIT3: {
            gplit3::AmapConf *gplit3Conf = &conf->gplit3; 
            gplit3::configAmapDramBanks(gplit3Conf, numDramBanks);
            break;
        }
        case LITTER_GPLIT4: {
            gplit4::AmapConf *gplit4Conf = &conf->gplit4;
            gplit4::configAmapDramBanks(gplit4Conf, numDramBanks);
            break;
        }
        case LITTER_GVLIT1: {
            gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1; 
            gvlit1::configAmapDramBanks(gvlit1Conf, numDramBanks);
            break;
        }
        case LITTER_GVLIT5: {
            gvlit5::AmapConf *gvlit5Conf = &conf->gvlit5;
            gvlit5::configAmapDramBanks(gvlit5Conf, numDramBanks);
            break;
        }
        case LITTER_TULIT2: {
            tulit2::AmapConf *tulit2Conf = &conf->tulit2; 
            tulit2::configAmapDramBanks(tulit2Conf, numDramBanks);
            break;
        }
        case LITTER_GALIT1: {
            galit1::AmapConf *litterConf = &conf->galit1;
            galit1::configAmapDramBanks(litterConf, numDramBanks);
            break;
        }
        case LITTER_GALIT2: {
            galit2::AmapConf *litterConf = &conf->galit2;
            galit2::configAmapDramBanks(litterConf, numDramBanks);
            break;
        }
		case LITTER_GALIT5: {
			galit5::AmapConf *litterConf = &conf->galit5;
			galit5::configAmapDramBanks(litterConf, numDramBanks);
			break;
		}
		case LITTER_ADLIT5: {
			adlit5::AmapConf *litterConf = &conf->adlit5;
			adlit5::configAmapDramBanks(litterConf, numDramBanks);
			break;
		}
		case LITTER_GHLIT1: {
			ghlit1::AmapConf *litterConf = &conf->ghlit1;
			ghlit1::configAmapDramBanks(litterConf, numDramBanks);
			break;
		}
        case LITTER_GBLIT1: {
            gblit1::AmapConf *litterConf = &conf->gblit1;
            gblit1::configAmapDramBanks(litterConf, numDramBanks);
            break;
        }
        default:
            AMAP_ASSERT(0 && "Unsupported litter!");
            break;
    }
}

void configAmapExtDramBanksV1(void *amapConf, uint32_t numExtDramBanks) {

    if(!amapConf) {
        AMAP_ASSERT(0 && "amaplib: conf pointer is NULL!");
    }
    
    AmapConfV1 *conf  = (AmapConfV1 *)amapConf;
    switch(conf->litter) {
        case LITTER_GMLIT4: {
            gmlit4::AmapConf *gmlit4Conf = &conf->gmlit4; 
            gmlit4::configAmapExtDramBanks(gmlit4Conf, numExtDramBanks);
            break;
        }
        case LITTER_GPLIT3: {
            gplit3::AmapConf *gplit3Conf = &conf->gplit3; 
            gplit3::configAmapExtDramBanks(gplit3Conf, numExtDramBanks);
            break;
        }
        case LITTER_GPLIT4: {
            gplit4::AmapConf *gplit4Conf = &conf->gplit4;
            gplit4::configAmapExtDramBanks(gplit4Conf, numExtDramBanks);
            break;
        }
        case LITTER_GVLIT1: {
            gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1; 
            gvlit1::configAmapExtDramBanks(gvlit1Conf, numExtDramBanks);
            break;
        }
        case LITTER_GVLIT5: {
            gvlit5::AmapConf *gvlit5Conf = &conf->gvlit5;
            gvlit5::configAmapExtDramBanks(gvlit5Conf, numExtDramBanks);
            break;
        }
        case LITTER_TULIT2: {
            tulit2::AmapConf *tulit2Conf = &conf->tulit2; 
            tulit2::configAmapExtDramBanks(tulit2Conf, numExtDramBanks);
            break;
        }
        case LITTER_GALIT1: {
            galit1::AmapConf *litterConf = &conf->galit1;
            galit1::configAmapExtDramBanks(litterConf, numExtDramBanks);
            break;
        }
        case LITTER_GALIT2: {
            galit2::AmapConf *litterConf = &conf->galit2;
            galit2::configAmapExtDramBanks(litterConf, numExtDramBanks);
            break;
        }
		case LITTER_GALIT5: {
			galit5::AmapConf *litterConf = &conf->galit5;
			galit5::configAmapExtDramBanks(litterConf, numExtDramBanks);
			break;
		}
		case LITTER_ADLIT5: {
			adlit5::AmapConf *litterConf = &conf->adlit5;
			adlit5::configAmapExtDramBanks(litterConf, numExtDramBanks);
			break;
		}
		case LITTER_GHLIT1: {
			ghlit1::AmapConf *litterConf = &conf->ghlit1;
			ghlit1::configAmapExtDramBanks(litterConf, numExtDramBanks);
			break;
		}
        case LITTER_GBLIT1: {
            gblit1::AmapConf *litterConf = &conf->gblit1;
            gblit1::configAmapExtDramBanks(litterConf, numExtDramBanks);
            break;
        }
        default:
            AMAP_ASSERT(0 && "Unsupported litter!");
            break;
    }
}

void configAmapDramPageSizeV1(void *amapConf, uint32_t dramPageSize) {

    if(!amapConf) {
        AMAP_ASSERT(0 && "amaplib: conf pointer is NULL!");
    }
    
    AmapConfV1 *conf  = (AmapConfV1 *)amapConf;
    switch(conf->litter) {
        case LITTER_GMLIT4: {
            gmlit4::AmapConf *gmlit4Conf = &conf->gmlit4; 
            gmlit4::configAmapDramPageSize(gmlit4Conf, dramPageSize);
            break;
        }
        case LITTER_GPLIT3: {
            gplit3::AmapConf *gplit3Conf = &conf->gplit3; 
            gplit3::configAmapDramPageSize(gplit3Conf, dramPageSize);
            break;
        }
        case LITTER_GPLIT4: {
            gplit4::AmapConf *gplit4Conf = &conf->gplit4;
            gplit4::configAmapDramPageSize(gplit4Conf, dramPageSize);
            break;
        }
        case LITTER_GVLIT1: {
            gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1; 
            gvlit1::configAmapDramPageSize(gvlit1Conf, dramPageSize);
            break;
        }
        case LITTER_GVLIT5: {
            gvlit5::AmapConf *gvlit5Conf = &conf->gvlit5;
            gvlit5::configAmapDramPageSize(gvlit5Conf, dramPageSize);
            break;
        }
        case LITTER_TULIT2: {
            tulit2::AmapConf *tulit2Conf = &conf->tulit2; 
            tulit2::configAmapDramPageSize(tulit2Conf, dramPageSize);
            break;
        }
        case LITTER_GALIT1: {
            galit1::AmapConf *litterConf = &conf->galit1;
            galit1::configAmapDramPageSize(litterConf, dramPageSize);
            break;
        }
        case LITTER_GALIT2: {
            galit2::AmapConf *litterConf = &conf->galit2;
            galit2::configAmapDramPageSize(litterConf, dramPageSize);
            break;
        }
		case LITTER_GALIT5: {
			galit5::AmapConf *litterConf = &conf->galit5;
			galit5::configAmapDramPageSize(litterConf, dramPageSize);
			break;
		}
		case LITTER_ADLIT5: {
			adlit5::AmapConf *litterConf = &conf->adlit5;
			adlit5::configAmapDramPageSize(litterConf, dramPageSize);
			break;
		}
		case LITTER_GHLIT1: {
			ghlit1::AmapConf *litterConf = &conf->ghlit1;
			ghlit1::configAmapDramPageSize(litterConf, dramPageSize);
			break;
		}
        case LITTER_GBLIT1: {
            gblit1::AmapConf *litterConf = &conf->gblit1;
            gblit1::configAmapDramPageSize(litterConf, dramPageSize);
            break;
        }
        default:
            AMAP_ASSERT(0 && "Unsupported litter!");
            break;
    }
}

void configAmapPseudoChannelsV1(void *amapConf, uint32_t numPseudoChannels) {

    if(!amapConf) {
        AMAP_ASSERT(0 && "amaplib: conf pointer is NULL!");
    }
    
    AmapConfV1 *conf  = (AmapConfV1 *)amapConf;
    switch(conf->litter) {
        case LITTER_GMLIT4: {
            gmlit4::AmapConf *gmlit4Conf = &conf->gmlit4; 
            gmlit4::configAmapPseudoChannels(gmlit4Conf, numPseudoChannels);
            break;
        }
        case LITTER_GPLIT3: {
            gplit3::AmapConf *gplit3Conf = &conf->gplit3; 
            gplit3::configAmapPseudoChannels(gplit3Conf, numPseudoChannels);
            break;
        }
        case LITTER_GPLIT4: {
            gplit4::AmapConf *gplit4Conf = &conf->gplit4;
            gplit4::configAmapPseudoChannels(gplit4Conf, numPseudoChannels);
            break;
        }
        case LITTER_GVLIT1: {
            gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1; 
            gvlit1::configAmapPseudoChannels(gvlit1Conf, numPseudoChannels);
            break;
        }
        case LITTER_GVLIT5: {
            gvlit5::AmapConf *gvlit5Conf = &conf->gvlit5;
            gvlit5::configAmapPseudoChannels(gvlit5Conf, numPseudoChannels);
            break;
        }
        case LITTER_TULIT2: {
            tulit2::AmapConf *tulit2Conf = &conf->tulit2; 
            tulit2::configAmapPseudoChannels(tulit2Conf, numPseudoChannels);
            break;
        }
        case LITTER_GALIT1: {
            galit1::AmapConf *litterConf = &conf->galit1;
            galit1::configAmapPseudoChannels(litterConf, numPseudoChannels);
            break;
        }
        case LITTER_GALIT2: {
            galit2::AmapConf *litterConf = &conf->galit2;
            galit2::configAmapPseudoChannels(litterConf, numPseudoChannels);
            break;
        }
		case LITTER_GALIT5: {
			galit5::AmapConf *litterConf = &conf->galit5;
			galit5::configAmapPseudoChannels(litterConf, numPseudoChannels);
			break;
		}
		case LITTER_ADLIT5: {
			adlit5::AmapConf *litterConf = &conf->adlit5;
			adlit5::configAmapPseudoChannels(litterConf, numPseudoChannels);
			break;
		}
		case LITTER_GHLIT1: {
			ghlit1::AmapConf *litterConf = &conf->ghlit1;
			ghlit1::configAmapPseudoChannels(litterConf, numPseudoChannels);
			break;
		}
        case LITTER_GBLIT1: {
            gblit1::AmapConf *litterConf = &conf->gblit1;
            gblit1::configAmapPseudoChannels(litterConf, numPseudoChannels);
            break;
        }
        default:
            AMAP_ASSERT(0 && "Unsupported litter!");
            break;
    }
}

void configAmap2PasPerFbV1(void *amapConf, bool b2PAsPerFb) {
    
    if(!amapConf) {
        AMAP_ASSERT(0 && "amaplib: conf pointer is NULL!");
    }
    
    AmapConfV1 *conf  = (AmapConfV1 *)amapConf;
    switch(conf->litter) {
        case LITTER_GMLIT4: {
            gmlit4::AmapConf *gmlit4Conf = &conf->gmlit4; 
            gmlit4::configAmap2PasPerFb(gmlit4Conf, b2PAsPerFb);
            break;
        }
        case LITTER_GPLIT3: {
            gplit3::AmapConf *gplit3Conf = &conf->gplit3; 
            gplit3::configAmap2PasPerFb(gplit3Conf, b2PAsPerFb);
            break;
        }
        case LITTER_GPLIT4: {
            gplit4::AmapConf *gplit4Conf = &conf->gplit4;
            gplit4::configAmap2PasPerFb(gplit4Conf, b2PAsPerFb);
            break;
        }
        case LITTER_GVLIT1: {
            gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1; 
            gvlit1::configAmap2PasPerFb(gvlit1Conf, b2PAsPerFb);
            break;
        }
        case LITTER_TULIT2: {
            tulit2::AmapConf *tulit2Conf = &conf->tulit2; 
            tulit2::configAmap2PasPerFb(tulit2Conf, b2PAsPerFb);
            break;
        }
        case LITTER_GALIT1: {
            galit1::AmapConf *litterConf = &conf->galit1;
            galit1::configAmap2PasPerFb(litterConf, b2PAsPerFb);
            break;
        }
        case LITTER_GALIT2: {
            galit2::AmapConf *litterConf = &conf->galit2;
            galit2::configAmap2PasPerFb(litterConf, b2PAsPerFb);
            break;
        }
		case LITTER_GHLIT1: {
			ghlit1::AmapConf *litterConf = &conf->ghlit1;
			ghlit1::configAmap2PasPerFb(litterConf, b2PAsPerFb);
			break;
		}
        case LITTER_GBLIT1: {
            gblit1::AmapConf *litterConf = &conf->gblit1;
            gblit1::configAmap2PasPerFb(litterConf, b2PAsPerFb);
            break;
        }
        default:
            AMAP_ASSERT(0 && "Unsupported litter!");
            break;
    }
}

void configAmapBalancedLTCFS(void *amapConf, bool bBalancedLTCFS) {
    if (!amapConf) {
        AMAP_ASSERT(0 && "amaplib: conf pointer is NULL!");
    }

    AmapConfV1 *conf = (AmapConfV1 *)amapConf;
    switch (conf->litter) {
    case LITTER_TULIT2: {
        tulit2::AmapConf *tulit2Conf = &conf->tulit2;
        tulit2::configBalancedLTCFS(tulit2Conf, bBalancedLTCFS);
        break;
    }
	case LITTER_GMLIT4:
	case LITTER_GPLIT3:
	case LITTER_GPLIT4:
	case LITTER_GVLIT1:
	case LITTER_GVLIT5:
	case LITTER_GALIT1:
	case LITTER_GALIT5:
	case LITTER_ADLIT5:
	case LITTER_GHLIT1:
    case LITTER_GBLIT1: {
		break;
	}
    case LITTER_GALIT2: {
        galit2::AmapConf *tulit2Conf = &conf->galit2;
        galit2::configBalancedLTCFS(tulit2Conf, bBalancedLTCFS);
        break;
    }
    default:
        AMAP_ASSERT(0 && "Unsupported litter!");
        break;
    }
}

void configAmapDualRanksV1(void *amapConf, bool bDualRank, uint32_t numBanksPerRank) {
    if (!amapConf) {
        AMAP_ASSERT(0 && "amaplib: conf pointer is NULL!");
    }

    AmapConfV1 *conf = (AmapConfV1 *)amapConf;
    switch (conf->litter) {
    case LITTER_GMLIT4: {
        gmlit4::AmapConf *gmlit4Conf = &conf->gmlit4;
        gmlit4::configAmapDramRanks(gmlit4Conf, bDualRank, numBanksPerRank);
        break;
    }
    case LITTER_GPLIT3: {
        gplit3::AmapConf *gplit3Conf = &conf->gplit3;
        gplit3::configAmapDramRanks(gplit3Conf, bDualRank, numBanksPerRank);
        break;
    }
    case LITTER_GVLIT1: {
        gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1;
        gvlit1::configAmapDramRanks(gvlit1Conf, bDualRank, numBanksPerRank);
        break;
    }
    case LITTER_TULIT2: {
        tulit2::AmapConf *tulit2Conf = &conf->tulit2;
        tulit2::configAmapDramRanks(tulit2Conf, bDualRank, numBanksPerRank);
        break;
    }
    case LITTER_GALIT1: {
        galit1::AmapConf *litterConf = &conf->galit1;
        galit1::configAmapDramRanks(litterConf, bDualRank, numBanksPerRank);
        break;
    }
    case LITTER_GALIT2: {
        galit2::AmapConf *litterConf = &conf->galit2;
        galit2::configAmapDramRanks(litterConf, bDualRank, numBanksPerRank);
        break;
    }
    case LITTER_GALIT5: {
        galit5::AmapConf *litterConf = &conf->galit5;
        galit5::configAmapDramRanks(litterConf, bDualRank, numBanksPerRank);
        break;
    }
    case LITTER_ADLIT5: {
        adlit5::AmapConf *litterConf = &conf->adlit5;
        adlit5::configAmapDramRanks(litterConf, bDualRank, numBanksPerRank);
        break;
    }
	case LITTER_GHLIT1: {
		ghlit1::AmapConf *litterConf = &conf->ghlit1;
		ghlit1::configAmapDramRanks(litterConf, bDualRank, numBanksPerRank);
		break;
	}
    case LITTER_GBLIT1: {
        gblit1::AmapConf *litterConf = &conf->gblit1;
        gblit1::configAmapDramRanks(litterConf, bDualRank, numBanksPerRank);
        break;
    }
#ifdef USE_MEMSYS
    case LITTER_PERFSIM: {
        tulit3::AmapConf *litterConf = &conf->tulit3;
        tulit3::configAmapDramRanks(litterConf, bDualRank, numBanksPerRank);
        break;
    }
    case LITTER_EXP0: {
        exp0::AmapConf *litterConf = &conf->exp0;
        exp0::configAmapDramRanks(litterConf, bDualRank, numBanksPerRank);
        break;
    }
    case LITTER_EXP1: {
        exp1::AmapConf *litterConf = &conf->exp1;
        exp1::configAmapDramRanks(litterConf, bDualRank, numBanksPerRank);
        break;
    }
    case LITTER_EXP2: {
        exp2::AmapConf *litterConf = &conf->exp2;
        exp2::configAmapDramRanks(litterConf, bDualRank, numBanksPerRank);
        break;
    }
#endif
    default:
        AMAP_ASSERT(0 && "configAmapDualRanksV1: Unsupported litter!");
        break;
    }
}

void configAmapEccOnV1(void *amapConf, bool bEccOn) {

    if(!amapConf) {
        AMAP_ASSERT(0 && "amaplib: conf pointer is NULL!");
    }
    
    AmapConfV1 *conf  = (AmapConfV1 *)amapConf;
    switch(conf->litter) {
        case LITTER_GPLIT3: {
            gplit3::AmapConf *gplit3Conf = &conf->gplit3; 
            gplit3::configAmapEccOn(gplit3Conf, bEccOn);
            break;
        }
        case LITTER_GPLIT4: {
            gplit4::AmapConf *gplit4Conf = &conf->gplit4;
            gplit4::configAmapEccOn(gplit4Conf, bEccOn);
            break;
        }
        case LITTER_GVLIT1: {
            gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1; 
            gvlit1::configAmapEccOn(gvlit1Conf, bEccOn);
            break;
        }
        case LITTER_TULIT2: {
            tulit2::AmapConf *tulit2Conf = &conf->tulit2; 
            tulit2::configAmapEccOn(tulit2Conf, bEccOn);
            break;
        }
        case LITTER_GALIT1: {
            galit1::AmapConf *litterConf = &conf->galit1;
            galit1::configAmapEccOn(litterConf, bEccOn);
            break;
        }
        case LITTER_GALIT2: {
            galit2::AmapConf *litterConf = &conf->galit2;
            galit2::configAmapEccOn(litterConf, bEccOn);
            break;
        }
        case LITTER_GALIT5: {
            galit5::AmapConf *litterConf = &conf->galit5;
            galit5::configAmapEccOn(litterConf, bEccOn);
            break;
        }
        case LITTER_ADLIT5: {
            adlit5::AmapConf *litterConf = &conf->adlit5;
            adlit5::configAmapEccOn(litterConf, bEccOn);
            break;
        }
		case LITTER_GHLIT1: {
			ghlit1::AmapConf *litterConf = &conf->ghlit1;
			ghlit1::configAmapEccOn(litterConf, bEccOn);
			break;
		}
        case LITTER_GBLIT1: {
            gblit1::AmapConf *litterConf = &conf->gblit1;
            gblit1::configAmapEccOn(litterConf, bEccOn);
            break;
        }
        default:
            AMAP_ASSERT(0 && "configAmapEccOn: Unsupported litter!");
            break;
    }
}

void configAmapEccPageSizeV1(void *amapConf, uint32_t eccPageSize) {

    if(!amapConf) {
        AMAP_ASSERT(0 && "amaplib: conf pointer is NULL!");
    }

    AmapConfV1 *conf  = (AmapConfV1 *)amapConf;
    switch(conf->litter) {
        case LITTER_GPLIT3: {
            gplit3::AmapConf *gplit3Conf = &conf->gplit3;
            gplit3::configAmapEccPageSize(gplit3Conf, eccPageSize);
            break;
        }
        case LITTER_GPLIT4: {
            gplit4::AmapConf *gplit4Conf = &conf->gplit4;
            gplit4::configAmapEccPageSize(gplit4Conf, eccPageSize);
            break;
        }
        case LITTER_GVLIT1: {
            gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1; 
            gvlit1::configAmapEccPageSize(gvlit1Conf, eccPageSize);
            break;
        }
        case LITTER_GVLIT5: {
            gvlit5::AmapConf *gvlit5Conf = &conf->gvlit5; 
            gvlit5::configAmapEccPageSize(gvlit5Conf, eccPageSize);
            break;
        }
        case LITTER_TULIT2: {
            tulit2::AmapConf *tulit2Conf = &conf->tulit2; 
            tulit2::configAmapEccPageSize(tulit2Conf, eccPageSize);
            break;
        }
        case LITTER_GALIT1: {
            galit1::AmapConf *litterConf = &conf->galit1;
            galit1::configAmapEccPageSize(litterConf, eccPageSize);
            break;
        }
        case LITTER_GALIT2: {
            galit2::AmapConf *litterConf = &conf->galit2;
            galit2::configAmapEccPageSize(litterConf, eccPageSize);
            break;
        }
        case LITTER_GALIT5: {
            galit5::AmapConf *litterConf = &conf->galit5;
            galit5::configAmapEccPageSize(litterConf, eccPageSize);
            break;
        }
        case LITTER_ADLIT5: {
            adlit5::AmapConf *litterConf = &conf->adlit5;
            adlit5::configAmapEccPageSize(litterConf, eccPageSize);
            break;
        }
		case LITTER_GHLIT1: {
			ghlit1::AmapConf *litterConf = &conf->ghlit1;
			ghlit1::configAmapEccPageSize(litterConf, eccPageSize);
			break;
		}
        case LITTER_GBLIT1: {
            gblit1::AmapConf *litterConf = &conf->gblit1;
            gblit1::configAmapEccPageSize(litterConf, eccPageSize);
            break;
        }
        default:
            AMAP_ASSERT(0 && "configAmapEccPageSizeV1: Unsupported litter!");
            break;
    }
}

//======================================================For Row Remapping=====================================================
void configAmapRowRemappingV1(void *amapConf, uint32_t numRowBits, RowRemappingInputParamsV1* rowRemapInput) {
	if (!amapConf) {
		AMAP_ASSERT(0 && "amaplib: conf pointer is NULL!");
	}

	AmapConfV1 *conf = (AmapConfV1 *)amapConf;

	switch (conf->litter) {
	case LITTER_GALIT1: {
		galit1::AmapConf *litterConf = &conf->galit1;
		galit1::configAmapRowRemapping(litterConf, numRowBits, rowRemapInput);
		break;
	}
	case LITTER_GHLIT1: {
		ghlit1::AmapConf *litterConf = &conf->ghlit1;
		ghlit1::configAmapRowRemapping(litterConf, numRowBits, rowRemapInput);
		break;
	}
    case LITTER_GBLIT1: {
        gblit1::AmapConf *litterConf = &conf->gblit1;
        gblit1::configAmapRowRemapping(litterConf, numRowBits, rowRemapInput);
        break;
    }
	default:
		AMAP_ASSERT(0 && "configAmapEccPageSizeV1: Unsupported litter!");
		break;
	}
}

void translateLogicalToPhysicalRowV1(void *amapConf, RowRemappingInputParamsV1* rowRemapInput, uint32_t * physicalRow) {
	if (!amapConf) {
		AMAP_ASSERT(0 && "amaplib: conf pointer is NULL!");
	}

	AmapConfV1 *conf = (AmapConfV1 *)amapConf;

	switch (conf->litter) {
	case LITTER_GALIT1: {
		galit1::AmapConf *litterConf = &conf->galit1;
		galit1::translateLogicalToPhysicalRow(litterConf, rowRemapInput, physicalRow);
		break;
	}
	case LITTER_GHLIT1: {
		ghlit1::AmapConf *litterConf = &conf->ghlit1;
		ghlit1::translateLogicalToPhysicalRow(litterConf, rowRemapInput, physicalRow);
		break;
	}
    case LITTER_GBLIT1: {
        gblit1::AmapConf *litterConf = &conf->gblit1;
        gblit1::translateLogicalToPhysicalRow(litterConf, rowRemapInput, physicalRow);
        break;
    }
	default:
		AMAP_ASSERT(0 && "configAmapEccPageSizeV1: Unsupported litter!");
		break;
	}
}

//============================================Following is TRC related code====================================================
//====================================================SW use only==============================================================

uint64_t getPAOffset(const void* amapConf, const uint64_t dataPhysicalStart, uint64_t surfaceOffset, uint32_t comptagLine){
    uint32_t part, slice;
    uint64_t gobPadr;
    uint32_t num_slices = 0;
    const AmapConfV1 *conf  = (const AmapConfV1 *)amapConf;
    uint32_t cbcLineSize = 0, cbcBase = 0;
    switch(conf->litter) {        
        case LITTER_GMLIT4: {
          const gmlit4::AmapConf *gmlit4Conf = &(conf->gmlit4); 
          cbcLineSize = gmlit4Conf->cbcLineSize;   
          cbcBase = gmlit4Conf->cbcBase;
          num_slices = gmlit4Conf->numXbarL2Slices;
          break;
        }
        case LITTER_GPLIT3: {
          const gplit3::AmapConf *gplit3Conf = &(conf->gplit3);
          cbcLineSize = gplit3Conf->cbcLineSize;   
          cbcBase = gplit3Conf->cbcBase;
          num_slices = gplit3Conf->numXbarL2Slices;
          break;
        }
        case LITTER_GPLIT4: {
            const gplit4::AmapConf *gplit4Conf = &(conf->gplit4);
            cbcLineSize = gplit4Conf->cbcLineSize;
            cbcBase = gplit4Conf->cbcBase;
            num_slices = gplit4Conf->numXbarL2Slices;
            break;
        }
        case LITTER_GVLIT1: {
          const gvlit1::AmapConf *gvlit1Conf = &(conf->gvlit1);
          cbcLineSize = gvlit1Conf->cbcLineSize;   
          cbcBase = gvlit1Conf->cbcBase;
          num_slices = gvlit1Conf->numXbarL2Slices;
          break;
        }
        default:
          AMAP_ASSERT(0 && "Unsupported litter!");
          return false;        
    }
    getPartSliceOffset(amapConf, &part, &slice, &gobPadr, dataPhysicalStart, surfaceOffset);
    MemParamsV1  memParams  = {PTE_KIND_PITCH, PAGESIZE_64K, APERTURE_LOCAL, 0};
    CbcInputParamsV1 cbcInputParams = {comptagLine, 0, 0, 0};
    
    CbcOutputParamsV1 cbcOutputParams = {0,0,0,0,0,0,0,0,0};
    calcCbcTrcV1 (conf, &memParams, &cbcInputParams, &cbcOutputParams);
    uint64_t compCacheLineXbar =0, revPA = 0;
    if (num_slices == 2) {
        if ((cbcBase & 0x1) == 1)
        {
            uint64_t compCacheLineXbarTemp = cbcOutputParams.cbcPadr - 0x8;
            compCacheLineXbar = (compCacheLineXbarTemp & ~(((uint64_t)cbcLineSize / 128) - 1)) + 0x8;
        }
        else{
            compCacheLineXbar = cbcOutputParams.cbcPadr & ~(((uint64_t)cbcLineSize / 128) - 1);
        }
    }
    else if (num_slices == 4) {
        if ((cbcBase & 0x3) == 1) {
            uint64_t compCacheLineXbarTemp = cbcOutputParams.cbcPadr - 0x4;
            compCacheLineXbar = (compCacheLineXbarTemp & ~(((uint64_t)cbcLineSize / 128) - 1)) + 0x4;
        }
        else if ((cbcBase & 0x3) == 2)
        {
            uint64_t compCacheLineXbarTemp = cbcOutputParams.cbcPadr - 0x8;
            compCacheLineXbar = (compCacheLineXbarTemp & ~(((uint64_t)cbcLineSize / 128) - 1)) + 0x8;
        }
        else if ((cbcBase & 0x3) == 3)
        {
            uint64_t compCacheLineXbarTemp = cbcOutputParams.cbcPadr - 0xc;
            compCacheLineXbar = (compCacheLineXbarTemp & ~(((uint64_t)cbcLineSize / 128) - 1)) + 0xc;
        }
        else{
            compCacheLineXbar = cbcOutputParams.cbcPadr & ~(((uint64_t)cbcLineSize / 128) - 1);
        }
    }
    else {
        AMAP_ASSERT(0 && "Unsupported num_slice in TRC!");
        return false;
    }

    PRINTF("TRC.CBC: getPAOffset: partSrc=%d, sliceSrc=%d, comptagLine = %d, compCacheLineXbar=0x%llx\n",
        part, slice, comptagLine,(unsigned long long)compCacheLineXbar);

    XbarParamsV1 xbar = {0,0,0,0};
    xbar.partition = part;
    xbar.slice = slice;
    xbar.padr = compCacheLineXbar;
    xbar.l2SectorMask = 1;

    mapXbarToPaV1(conf, &memParams, &xbar, &revPA);
    PRINTF("TRC.CBC: getPAOffset: part %d, slice %d  -> compbitPadr 0x%016llx, paOffset 0x%016llx\n",
            part, slice, (unsigned long long)compCacheLineXbar, (unsigned long long)revPA);
    return revPA;

}

void getPartSliceOffset(const void* amapConf, uint32_t *part, uint32_t *slice, uint64_t *gobPadr, uint64_t dataPhysicalStart, uint64_t surfaceOffset)
{
    PRINTF("TRC.CBC: getPartSliceOffset:  dataPhysicalStart=0x%llx, surfaceOffset=0x%llx\n",
        (unsigned long long)dataPhysicalStart, (unsigned long long)surfaceOffset);
    
    const AmapConfV1 *conf  = (const AmapConfV1 *)amapConf;
    // 2 slices
    uint64_t pa_src = dataPhysicalStart + surfaceOffset;

    // not needed but the AMAP API has them as argument.
    MemParamsV1  memParams  = { PTE_KIND_BLOCKLINEAR_GENERIC, PAGESIZE_64K, APERTURE_LOCAL, 0};
    XbarParamsV1 xbar = {0,0,0,0};

    mapPaToXbarTrcV1(conf, &memParams, pa_src, &xbar);

    *part = xbar.partition;
    *slice = xbar.slice;
   
    *gobPadr = xbar.padr;

    PRINTF("TRC.CBC: getPartSliceOffset:  partition=%u, slice=%u, gobPadr=0x%llx\n",
        *part, *slice, (unsigned long long)*gobPadr);
}

void getPAKSSwizzle(void* amapConf, uint64_t dataPhysicalStart){

    AmapConfV1 *conf  = (AmapConfV1 *)amapConf;
    AddressMapV1 amap;
    MemParamsV1  memParams  = { PTE_KIND_BLOCKLINEAR_GENERIC, PAGESIZE_64K, APERTURE_LOCAL, 0};
    amap.pteKind  = (AmapPteKind)memParams.pteKind;
    amap.pageSize = (AmapPageSize)memParams.pageSize;
    amap.aperture = (AmapAperture)memParams.aperture;

    amap.pa = dataPhysicalStart;
    switch(conf->litter) {
        case LITTER_GMLIT4: {
            gmlit4::AmapConf *gmlit4Conf = &conf->gmlit4; 
            gmlit4::transSwizzleTrc(gmlit4Conf, &amap);            
            break;
        }
        case LITTER_GPLIT3: {
            gplit3::AmapConf *gplit3Conf = &conf->gplit3; 
            gplit3::transSwizzleTrc(gplit3Conf, &amap);  
            break;
        }
        case LITTER_GPLIT4: {
            gplit4::AmapConf *gplit4Conf = &conf->gplit4;
            gplit4::transSwizzleTrc(gplit4Conf, &amap);
            break;
        }
        case LITTER_GVLIT1: {
            gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1; 
            gvlit1::transSwizzleTrc(gvlit1Conf, &amap);  
            break;
        }
        default:
            AMAP_ASSERT(0 && "Unsupported litter!");
            break;
    }
}

bool readCompCacheLine(const void* amapConf, uint32_t compCacheLine[], uint32_t comptagLine, uint32_t partition, uint32_t slice, AmapLibFBRead32 fbrd32,const CbcChunkParamsV1 *chunkParams)
{
    // Translate source physical address to get part and slice
    const AmapConfV1 *conf  = (const AmapConfV1 *)amapConf;

    uint32_t cbcLineSize = 0, cbcBase = 0, num_slices = 0;
    CbcSwizzleParamsV1 cbcParams;
    switch(conf->litter) {        
      case LITTER_GMLIT4: {
        const gmlit4::AmapConf *gmlit4Conf = &(conf->gmlit4); 
        cbcLineSize = gmlit4Conf->cbcLineSize;   
        cbcBase = gmlit4Conf->cbcBase;
        num_slices = gmlit4Conf->numXbarL2Slices;
        cbcParams.backingStoreStartPA = gmlit4Conf->backingStoreStartPA;
        cbcParams.backingStoreAllocPA = gmlit4Conf->backingStoreAllocPA;
        cbcParams.backingStoreVA = gmlit4Conf->backingStoreVA;
        cbcParams.backingStoreChunkOverfetch = gmlit4Conf->backingStoreChunkOverfetch; 
        break;
      }
      case LITTER_GPLIT3: {
        const gplit3::AmapConf *gplit3Conf = &(conf->gplit3);
        cbcLineSize = gplit3Conf->cbcLineSize;   
        cbcBase = gplit3Conf->cbcBase;
        num_slices = gplit3Conf->numXbarL2Slices;
        cbcParams.backingStoreStartPA = gplit3Conf->backingStoreStartPA;
        cbcParams.backingStoreAllocPA = gplit3Conf->backingStoreAllocPA;
        cbcParams.backingStoreVA = gplit3Conf->backingStoreVA;
        cbcParams.backingStoreChunkOverfetch = gplit3Conf->backingStoreChunkOverfetch;  
        break;
      }
      case LITTER_GPLIT4: {
          const gplit4::AmapConf *gplit4Conf = &(conf->gplit4);
          cbcLineSize = gplit4Conf->cbcLineSize;
          cbcBase = gplit4Conf->cbcBase;
          num_slices = gplit4Conf->numXbarL2Slices;
          cbcParams.backingStoreStartPA = gplit4Conf->backingStoreStartPA;
          cbcParams.backingStoreAllocPA = gplit4Conf->backingStoreAllocPA;
          cbcParams.backingStoreVA = gplit4Conf->backingStoreVA;
          cbcParams.backingStoreChunkOverfetch = gplit4Conf->backingStoreChunkOverfetch;
          break;
      }
      case LITTER_GVLIT1: {
        const gvlit1::AmapConf *gvlit1Conf = &(conf->gvlit1);
        cbcLineSize = gvlit1Conf->cbcLineSize;   
        cbcBase = gvlit1Conf->cbcBase;
        num_slices = gvlit1Conf->numXbarL2Slices;
        cbcParams.backingStoreStartPA = gvlit1Conf->backingStoreStartPA;
        cbcParams.backingStoreAllocPA = gvlit1Conf->backingStoreAllocPA;
        cbcParams.backingStoreVA = gvlit1Conf->backingStoreVA;
        cbcParams.backingStoreChunkOverfetch = gvlit1Conf->backingStoreChunkOverfetch;  
        break;
      }
      default:
        AMAP_ASSERT(0 && "Unsupported litter!");
        return false;        
    }
    uint32_t partSrc = partition;
    uint32_t sliceSrc = slice;
    MemParamsV1  memParams  = {PTE_KIND_PITCH, PAGESIZE_64K, APERTURE_LOCAL, 0};
    CbcInputParamsV1 cbcInputParams = {comptagLine, 0, 0, 0};
    
    CbcOutputParamsV1 cbcOutputParams = {0,0,0,0,0,0,0,0,0};
    calcCbcTrcV1 (conf, &memParams, &cbcInputParams, &cbcOutputParams);
    uint64_t compCacheLineXbar =0;
    /*
    compCacheLineXbar denotes the start of the compcache line for the given compTagLine.
    For 2 slices per partition cbcBase is 1K aligned per slice so compcacheline start can 
    be in the middle of a 2K cache line (if lower bit of cbcBase is 1).
    With 4 slices, cbcBase will be 512B per slice we should do similar change but the we have 512B offset now.
    */
    if (num_slices == 2) {
        if ((cbcBase & 0x1) == 1)
        {
            uint64_t compCacheLineXbarTemp = cbcOutputParams.cbcPadr - 0x8;
            compCacheLineXbar = (compCacheLineXbarTemp & ~(((uint64_t)cbcLineSize / 128) - 1)) + 0x8;
        }
        else{
            compCacheLineXbar = cbcOutputParams.cbcPadr & ~(((uint64_t)cbcLineSize / 128) - 1);
        }
    }
    else if (num_slices == 4) {
        if ((cbcBase & 0x3) == 1) {
            uint64_t compCacheLineXbarTemp = cbcOutputParams.cbcPadr - 0x4;
            compCacheLineXbar = (compCacheLineXbarTemp & ~(((uint64_t)cbcLineSize / 128) - 1)) + 0x4;
        }
        else if ((cbcBase & 0x3) == 2)
        {
            uint64_t compCacheLineXbarTemp = cbcOutputParams.cbcPadr - 0x8;
            compCacheLineXbar = (compCacheLineXbarTemp & ~(((uint64_t)cbcLineSize / 128) - 1)) + 0x8;
        }
        else if ((cbcBase & 0x3) == 3)
        {
            uint64_t compCacheLineXbarTemp = cbcOutputParams.cbcPadr - 0xc;
            compCacheLineXbar = (compCacheLineXbarTemp & ~(((uint64_t)cbcLineSize / 128) - 1)) + 0xc;
        }
        else{
            compCacheLineXbar = cbcOutputParams.cbcPadr & ~(((uint64_t)cbcLineSize / 128) - 1);
        }
    }
    else {
        AMAP_ASSERT(0 && "Unsupported num_slice in TRC!");
        return false;
    }

    PRINTF("TRC.CBC: readCompCacheLine: partSrc=%d, sliceSrc=%d, comptagLine = %d, compCacheLineXbar=0x%llx\n",
        partSrc, sliceSrc, comptagLine,(unsigned long long)compCacheLineXbar);
    
    // Step through by 128B and reverse map to get cache line physical Addresses
    // FermiAddressMapping.cpp: void FermiReverseMap::reverseXbarToPA(uint64 _padr, uint32 _partition, uint32 _gf108partition, uint32 _slice, uint32 _sector_msk)
    uint64_t compBitXbarPadr, revPA = 0;
    uint64_t paOffset;
    uint32_t index;
   
    for (uint32_t cLine512=0; cLine512 < (uint64_t)cbcLineSize/512; cLine512=cLine512+1) { // step through 512B segments of CompCacheLine           
      for (uint32_t line128=0; line128 < 4; line128 = line128+1) { // pitch are 128B translations        
        compBitXbarPadr = (compCacheLineXbar + (cLine512 << 2)) | line128;        
        
        // Get PA
        XbarParamsV1 xbar = {0,0,0,0};
        xbar.partition = partSrc;
        xbar.slice = sliceSrc;
        xbar.padr = compBitXbarPadr;
        xbar.l2SectorMask = 1;

        mapXbarToPaV1(conf, &memParams, &xbar, &revPA);
        for (int sector=0; sector < 4; sector=sector+1) { // each mask bit is 32B
          // Build compcacheline
          for (uint32_t suffer=0; suffer<8; ++suffer) {
            // Borrow reversible PA->PAKS from forward mapping since it doesn't exist in reverse map class

            paOffset = ((revPA + suffer * 4 + sector * 0x20) & ~3);
            index = (cLine512*512 + line128*128 + sector*32 + suffer*4)/4;

            PRINTF("TRC.CBC: readCompCacheLine: part %d, slice %d, sector %d, ->compbitPadr 0x%016llx, index %u paOffset 0x%016llx\n",
                partSrc, sliceSrc, sector,(unsigned long long)compBitXbarPadr, index, (unsigned long long)paOffset);
            compCacheLine[index] = fbrd32(paOffset, &cbcParams, chunkParams);

            PRINTF("TRC.CBC: readCompCacheLine: compBitXbarPadr=0x%llx, cLine512=%d, line128=%d, sector=%d, revPA=0x%llx, suffer=%d, paOffset=0x%llx, compCacheLine[%d]=0x%x\n",
                (unsigned long long)compBitXbarPadr, cLine512, line128, sector, (unsigned long long)revPA, suffer, (unsigned long long)paOffset, index, compCacheLine[index]);
          }
        }
      }
    }
    return true;
}

bool writeCompCacheLine(const void* amapConf, uint32_t compCacheLine[], uint32_t comptagLine, uint32_t partition,uint32_t slice, AmapLibFBWrite32 fbwr32, CbcChunkParamsV1 *chunkParams)                              
{
    PRINTF("TRC.CBC: writeCompCacheLine: comptagLine=0x%x, partition=%u, slice=%u\n",
        comptagLine, partition, slice);
    
    // Translate source physical address to get part and slice
    const AmapConfV1 *conf  = (const AmapConfV1 *)amapConf;
    uint32_t cbcLineSize = 0, cbcBase = 0, num_slices = 0;
    CbcSwizzleParamsV1 cbcParams;
    switch(conf->litter) {  
      case LITTER_GMLIT4: {
        const gmlit4::AmapConf *gmlit4Conf = &conf->gmlit4; 
        cbcLineSize = gmlit4Conf->cbcLineSize;   
        cbcBase = gmlit4Conf->cbcBase;
        num_slices = gmlit4Conf->numXbarL2Slices;
        cbcParams.backingStoreStartPA = gmlit4Conf->backingStoreStartPA;
        cbcParams.backingStoreAllocPA = gmlit4Conf->backingStoreAllocPA;      
        cbcParams.backingStoreVA = gmlit4Conf->backingStoreVA;
        cbcParams.backingStoreChunkOverfetch = gmlit4Conf->backingStoreChunkOverfetch;    
        break;
      }
      case LITTER_GPLIT3: {
        const gplit3::AmapConf *gplit3Conf = &(conf->gplit3);
        cbcLineSize = gplit3Conf->cbcLineSize;   
        cbcBase = gplit3Conf->cbcBase;
        num_slices = gplit3Conf->numXbarL2Slices;
        cbcParams.backingStoreStartPA = gplit3Conf->backingStoreStartPA;
        cbcParams.backingStoreAllocPA = gplit3Conf->backingStoreAllocPA;    
        cbcParams.backingStoreVA = gplit3Conf->backingStoreVA;       
        cbcParams.backingStoreChunkOverfetch = gplit3Conf->backingStoreChunkOverfetch;        
        break;
      }
      case LITTER_GPLIT4: {
          const gplit4::AmapConf *gplit4Conf = &(conf->gplit4);
          cbcLineSize = gplit4Conf->cbcLineSize;
          cbcBase = gplit4Conf->cbcBase;
          num_slices = gplit4Conf->numXbarL2Slices;
          cbcParams.backingStoreStartPA = gplit4Conf->backingStoreStartPA;
          cbcParams.backingStoreAllocPA = gplit4Conf->backingStoreAllocPA;
          cbcParams.backingStoreVA = gplit4Conf->backingStoreVA;
          cbcParams.backingStoreChunkOverfetch = gplit4Conf->backingStoreChunkOverfetch;
          break;
      }
      case LITTER_GVLIT1: {
        const gvlit1::AmapConf *gvlit1Conf = &(conf->gvlit1);
        cbcLineSize = gvlit1Conf->cbcLineSize;   
        cbcBase = gvlit1Conf->cbcBase;
        num_slices = gvlit1Conf->numXbarL2Slices;
        cbcParams.backingStoreStartPA = gvlit1Conf->backingStoreStartPA;
        cbcParams.backingStoreAllocPA = gvlit1Conf->backingStoreAllocPA;    
        cbcParams.backingStoreVA = gvlit1Conf->backingStoreVA;       
        cbcParams.backingStoreChunkOverfetch = gvlit1Conf->backingStoreChunkOverfetch;        
        break;
      }
      default:
          AMAP_ASSERT(0 && "Unsupported litter!");
          return false;
    }
    
    uint32_t partSrc = partition;
    uint32_t sliceSrc = slice;
    MemParamsV1  memParams  = { PTE_KIND_PITCH, PAGESIZE_64K, APERTURE_LOCAL, 0};
    CbcInputParamsV1 cbcInputParams = {comptagLine, 0, 0, 0};
    
    CbcOutputParamsV1 cbcOutputParams = {0,0,0,0,0,0,0,0,0};
    calcCbcTrcV1 (conf, &memParams, &cbcInputParams, &cbcOutputParams);
    uint64_t compCacheLineXbar =0;
    if (num_slices == 2) {
        if ((cbcBase & 0x1) == 1)
        {
            uint64_t compCacheLineXbarTemp = cbcOutputParams.cbcPadr - 0x8;
            compCacheLineXbar = (compCacheLineXbarTemp & ~(((uint64_t)cbcLineSize / 128) - 1)) + 0x8;
        }
        else{
            compCacheLineXbar = cbcOutputParams.cbcPadr & ~(((uint64_t)cbcLineSize / 128) - 1);
        }
    }
    else if (num_slices == 4) {
        if ((cbcBase & 0x3) == 1) {
            uint64_t compCacheLineXbarTemp = cbcOutputParams.cbcPadr - 0x4;
            compCacheLineXbar = (compCacheLineXbarTemp & ~(((uint64_t)cbcLineSize / 128) - 1)) + 0x4;
        }
        else if ((cbcBase & 0x3) == 2)
        {
            uint64_t compCacheLineXbarTemp = cbcOutputParams.cbcPadr - 0x8;
            compCacheLineXbar = (compCacheLineXbarTemp & ~(((uint64_t)cbcLineSize / 128) - 1)) + 0x8;
        }
        else if ((cbcBase & 0x3) == 3)
        {
            uint64_t compCacheLineXbarTemp = cbcOutputParams.cbcPadr - 0xc;
            compCacheLineXbar = (compCacheLineXbarTemp & ~(((uint64_t)cbcLineSize / 128) - 1)) + 0xc;
        }
        else{
            compCacheLineXbar = cbcOutputParams.cbcPadr & ~(((uint64_t)cbcLineSize / 128) - 1);
        }
    }
    else {
        AMAP_ASSERT(0 && "Unsupported num_slice in TRC!");
        return false;
    }

    uint64_t compBitXbarPadr, revPA = 0;
    uint64_t paOffset;
    uint32_t index;

    //uint64_t PDS_cbc_padr, PDS_cbc_padr_step, cbc_padr_step;
    for (uint32_t cLine512=0; cLine512 < cbcLineSize/512; cLine512=cLine512+1) { // step through 512B segments of CompCacheLine        
      for (int line128=0; line128 < 4; line128=line128+1) { // pitch are 128B translations          
          compBitXbarPadr = (compCacheLineXbar + (cLine512 << 2)) | line128;
         
          // Get PA
          XbarParamsV1 xbar = {0,0,0,0};
          xbar.partition = partSrc;
          xbar.slice = sliceSrc;
          xbar.padr = compBitXbarPadr;
          xbar.l2SectorMask = 1;

          mapXbarToPaV1(conf, &memParams, &xbar, &revPA);
          PRINTF("TRC.CBC: writeCompCacheLine: revPA=0x%016llx\n", (unsigned long long)revPA);
      
          for (int sector=0; sector < 4; sector=sector+1) { // each mask bit is 32B
              // Build compcacheline
              for (uint32_t suffer=0; suffer<8; ++suffer) {
                  // Borrow reversible PA->PAKS from forward mapping since it doesn't exist in reverse map class

                  paOffset = ((revPA + suffer * 4 + sector * 0x20) & ~3);
                  index = (cLine512*512 + line128*128 + sector*32 + suffer*4)/4;

                  fbwr32(paOffset, compCacheLine[index], &cbcParams, chunkParams);
              }
          }
      }
    }
    return true;
}

bool getCompBits(const void* amapConf, uint32_t *compbits, uint32_t compCacheLine[],  uint64_t gobPadr, uint32_t comptagLine)
{
    const AmapConfV1 *conf  = (const AmapConfV1 *)amapConf;
    uint32_t  GOBs_per_comptagline_per_slice = 0;
    uint32_t ComptaglinesPerCacheline;    
    uint32_t compCacheLineSize = 0;
    switch(conf->litter) {       
        case LITTER_GMLIT4: {
            const gmlit4::AmapConf *gmlit4Conf = &conf->gmlit4; 
            compCacheLineSize = gmlit4Conf->cbcLineSize;
            break;
        }
        case LITTER_GPLIT3: {
            const gplit3::AmapConf *gplit3Conf = &(conf->gplit3);
            compCacheLineSize = gplit3Conf->cbcLineSize;
            break;
        }
        case LITTER_GVLIT1: {
            const gvlit1::AmapConf *gvlit1Conf = &(conf->gvlit1);
            compCacheLineSize = gvlit1Conf->cbcLineSize;
            break;
        }
        case LITTER_TULIT2: {
            const tulit2::AmapConf *tulit2Conf = &(conf->tulit2);
            compCacheLineSize = tulit2Conf->cbcLineSize;
            break;
        }
        case LITTER_GALIT1: {
            const galit1::AmapConf *galit1Conf = &(conf->galit1);
            compCacheLineSize = galit1Conf->cbcLineSize;
            break;
        }
        default:
            AMAP_ASSERT(0 && "Unsupported litter!");
            break;
    }
    ComptaglinesPerCacheline = getComptagLinesPerCacheLine(conf, &GOBs_per_comptagline_per_slice);
    if(!ComptaglinesPerCacheline){
      AMAP_ASSERT(0 && "comptaglines per cacheline is 0");
      return false;
    }
    //uint32_t byteOffset = ((comptagLine % ComptaglinesPerCacheline) * GOBs_per_comptagline_per_slice) + ((gobPadr >> 2) % GOBs_per_comptagline_per_slice);
    uint32_t byteOffset = (comptagLine * GOBs_per_comptagline_per_slice)%compCacheLineSize + ((gobPadr >> 2) % GOBs_per_comptagline_per_slice); // right shift 2 because m_padr is 128B aligned
        
    uint32_t compbit_offset_in_bits = byteOffset * 8;

  // Now Finally!  We can pluck out the compbits!
    *compbits = (compCacheLine[compbit_offset_in_bits / 32] >> (compbit_offset_in_bits % 32)) & 0xFF;
 
    PRINTF("TRC.CBC: getCompBits: gobPadr 0x%016llx, comptagLine %d, byteOffset %d cacheline index %d/0x%x, cacheline 0x%08x, compbits 0x%08x\n",
        (unsigned long long)gobPadr, comptagLine, byteOffset,
        compbit_offset_in_bits / 32, 
        compbit_offset_in_bits / 32, 
        compCacheLine[compbit_offset_in_bits / 32], 
        *compbits
        );
    return true;
}

bool putCompBits(const void* amapConf, uint32_t compbits, uint32_t compCacheLine[], uint64_t gobPadr, uint32_t comptagLine)
{
    const AmapConfV1 *conf  = (const AmapConfV1 *)amapConf;
    uint32_t  GOBs_per_comptagline_per_slice = 0;
    uint32_t ComptaglinesPerCacheline;
    uint32_t compCacheLineSize = 0;
    switch(conf->litter) {       
        case LITTER_GMLIT4: {
            const gmlit4::AmapConf *gmlit4Conf = &conf->gmlit4; 
            compCacheLineSize = gmlit4Conf->cbcLineSize;
            break;
        }
        case LITTER_GPLIT3: {
            const gplit3::AmapConf *gplit3Conf = &(conf->gplit3);
            compCacheLineSize = gplit3Conf->cbcLineSize;
            break;
        }
        case LITTER_GVLIT1: {
            const gvlit1::AmapConf *gvlit1Conf = &(conf->gvlit1);
            compCacheLineSize = gvlit1Conf->cbcLineSize;
            break;
        }
        case LITTER_TULIT2: {
            const tulit2::AmapConf *tulit2Conf = &(conf->tulit2);
            compCacheLineSize = tulit2Conf->cbcLineSize;
            break;
        }
        case LITTER_GALIT1: {
            const galit1::AmapConf *galit1Conf = &(conf->galit1);
            compCacheLineSize = galit1Conf->cbcLineSize;
            break;
        }
        default:
            AMAP_ASSERT(0 && "Unsupported litter!");
            break;
    }
    ComptaglinesPerCacheline = getComptagLinesPerCacheLine(conf, &GOBs_per_comptagline_per_slice);
    if(!ComptaglinesPerCacheline){
      AMAP_ASSERT(0 && "comptaglines per cacheline is 0");
      return false;
    }    
    uint32_t byteOffset = (comptagLine * GOBs_per_comptagline_per_slice)%compCacheLineSize + ((gobPadr >> 2) % GOBs_per_comptagline_per_slice); // right shift 2 because m_padr is 128B aligned
    uint32_t compbit_offset_in_bits = byteOffset * 8;
    uint32_t bit_shift      = compbit_offset_in_bits % 32;
    uint32_t &compbit_dword = compCacheLine[compbit_offset_in_bits / 32];
    compbit_dword = (~(0xFF << bit_shift) & compbit_dword) | ((0xFF & compbits) << bit_shift);

    PRINTF("TRC.CBC: putCompBits: gobPadr 0x%016llx, comptagLine %d, cacheline index %d/0x%x, compbits 0x%08x, new cachline 0x%08x\n",
        (unsigned long long)gobPadr, comptagLine, 
        compbit_offset_in_bits / 32, 
        compbit_offset_in_bits / 32,   
        compbits,
        compbit_dword
        );
    return true;
}

uint32_t getComptagLinesPerCacheLine(const void* amapConf, uint32_t * GOBs_per_comptagline_per_slice)
{
    const AmapConfV1 *conf  = (const AmapConfV1 *)amapConf;
    uint32_t ComptaglinesPerCacheline = 0;
    switch(conf->litter) {       
        case LITTER_GMLIT4: {
            const gmlit4::AmapConf *gmlit4Conf = &conf->gmlit4; 
            ComptaglinesPerCacheline = gmlit4Conf->comptagLinesPerCacheLine;
            *GOBs_per_comptagline_per_slice = gmlit4Conf->GOBsPerComptagLinePerSlice;
            break;
        }
        case LITTER_GPLIT3: {
            const gplit3::AmapConf *gplit3Conf = &(conf->gplit3);
            ComptaglinesPerCacheline = gplit3Conf->comptagLinesPerCacheLine;
            *GOBs_per_comptagline_per_slice = gplit3Conf->GOBsPerComptagLinePerSlice; 
            break;
        }
        case LITTER_GPLIT4: {
            const gplit4::AmapConf *gplit4Conf = &(conf->gplit4);
            ComptaglinesPerCacheline = gplit4Conf->comptagLinesPerCacheLine;
            *GOBs_per_comptagline_per_slice = gplit4Conf->GOBsPerComptagLinePerSlice;
            break;
        }
        case LITTER_GVLIT1: {
            const gvlit1::AmapConf *gvlit1Conf = &(conf->gvlit1);
            ComptaglinesPerCacheline = gvlit1Conf->comptagLinesPerCacheLine;
            *GOBs_per_comptagline_per_slice = gvlit1Conf->GOBsPerComptagLinePerSlice; 
            break;
        }
        default:
            AMAP_ASSERT(0 && "Unsupported litter!");
            break;
    }
    PRINTF("TRC.CBC: getCompTagLinesPerCL: GOBs_per_CTL_per_slice %d CTL_per_cacheline %d\n", *GOBs_per_comptagline_per_slice, ComptaglinesPerCacheline);
   
    return ComptaglinesPerCacheline;
}

uint64_t getTotCompCacheLineSize(const void *amapConf)
{
    const AmapConfV1 *conf  = (const AmapConfV1 *)amapConf;
    uint32_t compCacheLineSize = 0;
    uint32_t fbPartitions = 0;
    uint32_t l2Slices = 0;
    switch(conf->litter) {       
        case LITTER_GMLIT4: {
            const gmlit4::AmapConf *gmlit4Conf = &conf->gmlit4; 
            fbPartitions = gmlit4Conf->numPartitions;
            l2Slices = gmlit4Conf->numXbarL2Slices;
            compCacheLineSize = gmlit4Conf->cbcLineSize;
            break;
        }
        case LITTER_GPLIT3: {
            const gplit3::AmapConf *gplit3Conf = &(conf->gplit3);
            fbPartitions = gplit3Conf->numPartitions;
            l2Slices = gplit3Conf->numXbarL2Slices;
            compCacheLineSize = gplit3Conf->cbcLineSize;
            break;
        }
        case LITTER_GPLIT4: {
            const gplit4::AmapConf *gplit4Conf = &(conf->gplit4);
            fbPartitions = gplit4Conf->numPartitions;
            l2Slices = gplit4Conf->numXbarL2Slices;
            compCacheLineSize = gplit4Conf->cbcLineSize;
            break;
        }
        case LITTER_GVLIT1: {
            const gvlit1::AmapConf *gvlit1Conf = &(conf->gvlit1);
            fbPartitions = gvlit1Conf->numPartitions;
            l2Slices = gvlit1Conf->numXbarL2Slices;
            compCacheLineSize = gvlit1Conf->cbcLineSize;
            break;
        }
        default:
            AMAP_ASSERT(0 && "Unsupported litter!");
            break;
    }
    return ((uint64_t) compCacheLineSize * fbPartitions * l2Slices);
}

uint32_t* getPartSliceCacheLine(uint8_t* pBase, uint8_t id, uint64_t CompCacheLineSize) { return (uint32_t*) (pBase + (id)*CompCacheLineSize);}

uint8_t getPartSliceId(uint32_t part, uint32_t slice, uint64_t maxSlices) 
{ 
    uint32_t id = (part* (uint32_t)maxSlices + slice);

    if ((id&~0xFF) != 0)
    {
#ifdef DEBUG
      AMAP_ASSERT(0 && "amaplib: ID is more than 8 bits");
#endif
    }
    return uint8_t(id);
}

uint64_t getCompCacheLineId(const void *amapConf, uint32_t comptagLine, uint32_t compCacheLineSize)
{
    uint32_t comptagLineCalc = comptagLine;
 
    uint32_t  GOBs_per_comptagline_per_slice = 0;
    uint32_t ComptaglinesPerCacheline = getComptagLinesPerCacheLine(amapConf, &GOBs_per_comptagline_per_slice);
    if(!ComptaglinesPerCacheline){
      AMAP_ASSERT(0 && "comptaglines per cacheline is 0");
    }
    uint32_t lineID = (comptagLineCalc*GOBs_per_comptagline_per_slice)/compCacheLineSize;
    return lineID;
}
uint8_t srcForwardMapIds[NUMGOBS];
uint8_t dstForwardMapIds[NUMGOBS];
uint8_t srcGobPadr[NUMGOBS];
uint8_t dstGobPadr[NUMGOBS];
uint32_t compbits[NUMGOBS];

bool swizzleCompbitsTRC(void *amapConf, const CompTagInfoV1 *pComptagInfo, CbcChunkParamsV1 *chunkParams)
{
    if(!amapConf) {
        AMAP_ASSERT(0 && "amaplib: conf pointer is NULL!");
    }
    bool status = true;    
    //const uint64_t totCompCacheLineSize = getTotCompCacheLineSize(amapConf);
    uint32_t gobs_per_ctag_per_slice = 0; 
    //initialize the swizzle params in the amap object  

    const AmapConfV1 *conf  = (const AmapConfV1 *)amapConf;
    uint32_t compcachelineSize = 0, numPartitions = 0, numSlices = 0, cbcBase = 0;
    uint64_t backingStoreAllocPA = 0, backingStoreChunkOverfetch = 0;
    switch(conf->litter) {       
        case LITTER_GMLIT4: {
            const gmlit4::AmapConf *gmlit4Conf = &conf->gmlit4; 
            numPartitions = gmlit4Conf->numPartitions;
            numSlices = gmlit4Conf->numXbarL2Slices;
            compcachelineSize = gmlit4Conf->cbcLineSize;
            backingStoreAllocPA = gmlit4Conf->backingStoreAllocPA;
            backingStoreChunkOverfetch = gmlit4Conf->backingStoreChunkOverfetch;
            break;
        }
        case LITTER_GPLIT3: {
            const gplit3::AmapConf *gplit3Conf = &(conf->gplit3);
            numPartitions = gplit3Conf->numPartitions;
            numSlices = gplit3Conf->numXbarL2Slices;
            compcachelineSize = gplit3Conf->cbcLineSize;
            backingStoreAllocPA = gplit3Conf->backingStoreAllocPA;
            backingStoreChunkOverfetch = gplit3Conf->backingStoreChunkOverfetch;
            break;
        }
        case LITTER_GPLIT4: {
            const gplit4::AmapConf *gplit4Conf = &(conf->gplit4);
            numPartitions = gplit4Conf->numPartitions;
            numSlices = gplit4Conf->numXbarL2Slices;
            compcachelineSize = gplit4Conf->cbcLineSize;
            backingStoreAllocPA = gplit4Conf->backingStoreAllocPA;
            backingStoreChunkOverfetch = gplit4Conf->backingStoreChunkOverfetch;
            break;
        }
        case LITTER_GVLIT1: {
            const gvlit1::AmapConf *gvlit1Conf = &(conf->gvlit1);
            numPartitions = gvlit1Conf->numPartitions;
            numSlices = gvlit1Conf->numXbarL2Slices;
            compcachelineSize = gvlit1Conf->cbcLineSize;
            backingStoreAllocPA = gvlit1Conf->backingStoreAllocPA;
            backingStoreChunkOverfetch = gvlit1Conf->backingStoreChunkOverfetch;
            cbcBase = gvlit1Conf->cbcBase;
            break;
        }
        default:
            AMAP_ASSERT(0 && "Unsupported litter!");
            break;
    }
    const uint64_t totCompCacheLineSize = (uint64_t) numPartitions* numSlices * compcachelineSize;
    uint32_t comptaglinesPerCacheline = getComptagLinesPerCacheLine(amapConf, &gobs_per_ctag_per_slice);
    if(comptaglinesPerCacheline == 0 || gobs_per_ctag_per_slice == 0){
      AMAP_ASSERT(0 && "comptaglines per cacheline/gobs_per_ctag_per_slice is 0");
      return false;
    }

    uint64_t chunkBeg = 0;

    if (conf->litter == LITTER_GVLIT1) {
        uint32_t basePadr = cbcBase << 2; // cbc base for gvlit1 is 2KB aligned address in partition so it is 512B aligned in slice
        uint32_t cbclineStartingCtag = ((pComptagInfo->startComptagIndex * gobs_per_ctag_per_slice) / compcachelineSize) * (compcachelineSize / gobs_per_ctag_per_slice);
        chunkBeg = (uint64_t)(((basePadr + ((cbclineStartingCtag * gobs_per_ctag_per_slice) >> 7)) >> 3) * numPartitions) << 12;
    }
    else {
        chunkBeg = backingStoreAllocPA +
            (((pComptagInfo->startComptagIndex * gobs_per_ctag_per_slice) / compcachelineSize)
            * totCompCacheLineSize);
    }
    const uint64_t chunkEnd = chunkBeg + totCompCacheLineSize - 1;

    const uint64_t chunkBegA = NV_ALIGN_DOWN(chunkBeg, (uint64_t)backingStoreChunkOverfetch);
    const uint64_t chunkEndA = NV_ALIGN_UP(chunkEnd + 1, (uint64_t)backingStoreChunkOverfetch) - 1;
    chunkParams->backingStoreChunkPA = chunkBegA;
    chunkParams->backingStoreChunkVA = (uint8_t*)pComptagInfo->pCompCacheLine;
    chunkParams->backingStoreChunkSize = (uint32_t)(chunkEndA - chunkBegA + 1);
    chunkParams->cacheWriteBitMap = pComptagInfo->pCacheWriteBitMap;
    const uint32_t numEntries = pComptagInfo->updateCount;    
        
    // This is where we temporary store the compbits fetched for a 512kb, 1k compcacheline for a given part slice
    uint8_t* pCacheLine = 0;
    if (!pComptagInfo->pCompCacheLineTemp) {
        AMAP_ASSERT(0 && "pCompCacheLineTemp Not Initialized");
        return false;
    } else {
        pCacheLine = (uint8_t*)pComptagInfo->pCompCacheLineTemp;
    }
    if (!pCacheLine) {
        PRINTF("NVRM: *** Can not allocate  pCacheLine \n");
        return false;//NV_ERR_NO_MEMORY;
    }

    // Initialize to zero
    for (uint32_t i = 0; i < totCompCacheLineSize; ++i) {
        pCacheLine[i] = 0;
    }

    bool bReuseThesameCacheLine = false;
    uint32_t tileIndex;
    for (tileIndex = 0; tileIndex < numEntries; tileIndex++) {
        uint32_t comptagIndex = pComptagInfo->startComptagIndex + pComptagInfo->pTileInfo[tileIndex].relComptagIndex;
        uint32_t dstComptagIndex = comptagIndex;
        uint64_t srcAddr      = (uint64_t)pComptagInfo->pTileInfo[tileIndex].srcAddr << 16;
        uint64_t dstAddr      = (uint64_t)pComptagInfo->pTileInfo[tileIndex].dstAddr << 16;
        if(pComptagInfo->useDstComptagIdx == 1){ 
            dstComptagIndex = pComptagInfo->startDstComptagIndex + pComptagInfo->pTileInfo[tileIndex].relComptagIndex;
            if(getCompCacheLineId(amapConf, comptagIndex,compcachelineSize) != getCompCacheLineId(amapConf, dstComptagIndex,compcachelineSize)){
                AMAP_ASSERT(0 && "SRC and DST comptag index should belong to same compcacheLine\n");
            }
        }

        // *** copy compcache line in ***
        // skip copy if the previous iteration was using the same cacheline
        if (!bReuseThesameCacheLine) {
            // read cache line which contain this page into per-part/slice array
            for (uint32_t part=0; part<numPartitions; part++) {
                for (uint32_t slice=0; slice<numSlices; slice++) {
                    status = readCompCacheLine(amapConf, getPartSliceCacheLine(pCacheLine, getPartSliceId(part, slice, numSlices), compcachelineSize), comptagIndex, part, slice, pComptagInfo->fbrd32, chunkParams);
                    if(!status){
                        PRINTF("NVRM: *** error in ReadCompCacheLine \n"); 
                        return false;
                    }
                }
            }
        } else {
            PRINTF("NVRM: Skipping ReadCompCacheLinePS, resuing same cacheline\n");

        }

       
        uint64_t surfaceOffset;
        //uint32_t *compbits = 0;      

        // *** precompute forward map for GOBs in this page *** 
        // precalculate part/slice and compbit_offset
        uint32_t part, slice;
        uint64_t gobPadr;
        getPAKSSwizzle(amapConf, srcAddr);
        for (uint32_t i = 0; i<NUMGOBS; i = i + 1) {
            surfaceOffset = i * GOBSIZE;      
            PRINTF("NVRM: Calling GetPartSliceOffset: srcAddr=0x%016llx, surfaceOffset=0x%016llx\n",(unsigned long long)srcAddr, (unsigned long long)surfaceOffset);

            getPartSliceOffset(amapConf, &part, &slice, &gobPadr, srcAddr, surfaceOffset);
            srcForwardMapIds[i] = getPartSliceId((uint32_t)part, (uint32_t)slice, numSlices);
            gobPadr = gobPadr >> 1;
            srcGobPadr[i] = uint8_t(gobPadr);
        }
        getPAKSSwizzle(amapConf, dstAddr);
        for (uint32_t i = 0; i<NUMGOBS; i = i + 1) {
            surfaceOffset = i * GOBSIZE;
            PRINTF("NVRM: Calling GetPartSliceOffset: dstAddr=0x%016llx, surfaceOffset=0x%016llx\n",(unsigned long long)dstAddr, (unsigned long long)surfaceOffset);

            getPartSliceOffset(amapConf, &part, &slice, &gobPadr, dstAddr, surfaceOffset);
            dstForwardMapIds[i] = getPartSliceId((uint32_t)part, (uint32_t)slice, numSlices);
            gobPadr = gobPadr >> 1;
            dstGobPadr[i] = uint8_t(gobPadr);
       }

       // *** reswizzling part *** 

      
        for (uint32_t i = 0; i<NUMGOBS; ++i) {
            //surfaceOffset = i * GOBSIZE;         
            // get compbits from compcacheline
            uint32_t* srcLine = getPartSliceCacheLine(pCacheLine, srcForwardMapIds[i], compcachelineSize);                
            //GP100 is really simple, one GOB maps to 1B in CBC
            uint64_t tmpGobPadr = uint64_t(srcGobPadr[i]) << 1;
            status = getCompBits(amapConf, &compbits[i], srcLine, tmpGobPadr, comptagIndex);
            if(!status){
              PRINTF("NVRM: *** error in getCompBits \n");    
              return false;
            }
          
        }
        for (uint32_t i = 0; i < NUMGOBS; ++i) {
            //surfaceOffset = i * GOBSIZE;
            // put compbits in compcacheline
            uint32_t* dstLine = getPartSliceCacheLine(pCacheLine, dstForwardMapIds[i], compcachelineSize);                
            //GP100 is really simple, one GOB maps to 1B in CBC
            uint64_t tmpGobPadr = uint64_t(dstGobPadr[i]) << 1;
            status = putCompBits(amapConf, compbits[i] & 0xFF, dstLine, tmpGobPadr, dstComptagIndex);
            if(!status){
              PRINTF("NVRM: *** error in putCompBits \n");  
              return false;
            }
        }

//       // *** copy compcache line out ***
//       // check if the last itereation or if the next iteration is going to use the same cacheline.  Skip the write to backing store if so.
        bReuseThesameCacheLine = (tileIndex+1 < numEntries) && (getCompCacheLineId(amapConf, comptagIndex,compcachelineSize) == getCompCacheLineId(amapConf, comptagIndex+1,compcachelineSize));
        if (!bReuseThesameCacheLine) {

            for (uint32_t part=0;part<numPartitions;part++) {
                for (uint32_t slice=0; slice<numSlices; slice++) {
                    uint32_t* dstLine = getPartSliceCacheLine(pCacheLine, getPartSliceId(part,slice,numSlices), compcachelineSize);
                    // write the cache line chunk back
                    status = writeCompCacheLine(amapConf, dstLine, dstComptagIndex, part, slice, pComptagInfo->fbwr32, chunkParams);
                    if(!status){
                        PRINTF("NVRM: *** error in WriteCompCacheLine \n");      
                        return false;
                    }
                }
            }
        } else {
            PRINTF("NVRM: Skipping WriteCompCacheLinePS, resuing same cacheline\n");
        }
    }
        
    return status;
    //TODO: Use a status similar to NV_STATUS if necessary
}

//=============================================================================End of TRC code=======================================================================

uint32_t getPagePLCable(const void * amapConf, const uint32_t pageSize, const uint64_t baseAddressOfPage, bool * isPLCable) {
	if (!amapConf) {
		AMAP_ASSERT(0 && "amaplib: conf pointer is NULL!");
	}
	AmapConfV1 *conf = (AmapConfV1 *)amapConf;

	AddressMapV1 amap;
	if (pageSize == 2048) {
		amap.pageSize = PAGESIZE_2M;
	}
	else if (pageSize == 128 || pageSize == 64 || pageSize == 4) {
		// because we alias 64K and 2M in common.h, we need to hack here so the real code that only looks at if 2M or not can work.
		amap.pageSize = PAGESIZE_4K;
	}
	else {
		AMAP_ASSERT(0 && "amaplib: unsupported page size.");
	}

	amap.pa = baseAddressOfPage;

	switch (conf->litter) {
	case LITTER_GALIT1: {
		galit1::AmapConf *litterConf = &conf->galit1;
		return galit1::isPagePLCable(litterConf, &amap, isPLCable);
	}
	case LITTER_GALIT2: {
		galit2::AmapConf *litterConf = &conf->galit2;
		return galit2::isPagePLCable(litterConf, &amap, isPLCable);
	}
	default:
		return 1;
	}
}

void configAmapFBHubPortsV1(void *amapConf, uint32_t numFBHubPorts, uint32_t numAccCounterBanks) {

    if (!amapConf) {
        AMAP_ASSERT(0 && "amaplib: conf pointer is NULL!");
    }

    PRINTF(AMAP_INFO_TAG "numFBHubPorts to be programmed is = %d\n", numFBHubPorts);
    AmapConfV1 *conf = (AmapConfV1 *)amapConf;
    switch (conf->litter) {
    case LITTER_GPLIT3: {
        gplit3::AmapConf *gplit3Conf = &conf->gplit3;
        gplit3::configAmapFBHubPorts(gplit3Conf, numFBHubPorts, numAccCounterBanks);
        break;
    }
    case LITTER_GVLIT1: {
        gvlit1::AmapConf *gvlit1Conf = &conf->gvlit1;
        gvlit1::configAmapFBHubPorts(gvlit1Conf, numFBHubPorts, numAccCounterBanks);
        break;
    }
    case LITTER_GVLIT5: {
        gvlit5::AmapConf *gvlit5Conf = &conf->gvlit5;
        gvlit5::configAmapFBHubPorts(gvlit5Conf, numFBHubPorts, numAccCounterBanks);
        break;
    }
    case LITTER_TULIT2: {
        tulit2::AmapConf *tulit2Conf = &conf->tulit2;
        tulit2::configAmapFBHubPorts(tulit2Conf, numFBHubPorts, numAccCounterBanks);
        break;
    }
    case LITTER_GALIT1: {
        galit1::AmapConf *litterConf = &conf->galit1;
        galit1::configAmapFBHubPorts(litterConf, numFBHubPorts, numAccCounterBanks);
        break;
    }
    case LITTER_GALIT2: {
        galit2::AmapConf *litterConf = &conf->galit2;
        galit2::configAmapFBHubPorts(litterConf, numFBHubPorts, numAccCounterBanks);
        break;
    }
	case LITTER_GALIT5: {
		galit5::AmapConf *litterConf = &conf->galit5;
		galit5::configAmapFBHubPorts(litterConf, numFBHubPorts, numAccCounterBanks);
		break;
	}
	case LITTER_ADLIT5: {
		adlit5::AmapConf *litterConf = &conf->adlit5;
		adlit5::configAmapFBHubPorts(litterConf, numFBHubPorts, numAccCounterBanks);
		break;
	}
	case LITTER_GHLIT1: {
		ghlit1::AmapConf *litterConf = &conf->ghlit1;
		ghlit1::configAmapFBHubPorts(litterConf, numFBHubPorts, numAccCounterBanks);
		break;
	}
    case LITTER_GBLIT1: {
        gblit1::AmapConf *litterConf = &conf->gblit1;
        gblit1::configAmapFBHubPorts(litterConf, numFBHubPorts, numAccCounterBanks);
        break;
    }
#ifdef USE_MEMSYS
    case LITTER_PERFSIM: {
        tulit3::AmapConf *litterConf = &conf->tulit3;
        tulit3::configAmapFBHubPorts(litterConf, numFBHubPorts, numAccCounterBanks);
        break;
    }
    case LITTER_EXP0: {
        exp0::AmapConf *litterConf = &conf->exp0;
        exp0::configAmapFBHubPorts(litterConf, numFBHubPorts, numAccCounterBanks);
        break;
    }
    case LITTER_EXP1: {
        exp1::AmapConf *litterConf = &conf->exp1;
        exp1::configAmapFBHubPorts(litterConf, numFBHubPorts, numAccCounterBanks);
        break;
    }
    case LITTER_EXP2: {
        exp2::AmapConf *litterConf = &conf->exp2;
        exp2::configAmapFBHubPorts(litterConf, numFBHubPorts, numAccCounterBanks);
        break;
    }
#endif
    default:
        AMAP_ASSERT(0 && "configAmapFBHubPorts: Unsupported litter!");
        break;
    }
}

uint32_t commoncalc_fb_padr_pseudo_channel_V1(void* amapConf, AmapLitter litter, uint64_t fb_padr, uint32_t sector) {
    if (!amapConf) {
        AMAP_ASSERT(0 && "amaplib: conf pointer is NULL!");
    }
    AmapConfV1 *conf = (AmapConfV1 *)amapConf;

    switch (litter) {
    case LITTER_GMLIT4: {
        return gmlit4::commoncalc_fb_padr_pseudo_channel(fb_padr, sector);
    }
    case LITTER_GPLIT3: {
        return gplit3::commoncalc_fb_padr_pseudo_channel(fb_padr, sector);
    }
    case LITTER_GVLIT1: {
        return gvlit1::commoncalc_fb_padr_pseudo_channel(fb_padr, sector);
    }
    case LITTER_GVLIT5: {
        return gvlit5::commoncalc_fb_padr_pseudo_channel(fb_padr, sector);
    }
    case LITTER_TULIT2: {
        return tulit2::commoncalc_fb_padr_pseudo_channel(fb_padr, sector);
    }
    case LITTER_GALIT1: {
        return galit1::commoncalc_fb_padr_pseudo_channel(fb_padr, sector);
    }
    case LITTER_GALIT2: {
        return galit2::commoncalc_fb_padr_pseudo_channel(fb_padr, sector);
    }
	case LITTER_GALIT5: {
		return galit5::commoncalc_fb_padr_pseudo_channel(fb_padr, sector);
	}
	case LITTER_ADLIT5: {
		return adlit5::commoncalc_fb_padr_pseudo_channel(fb_padr, sector);
	}
	case LITTER_GHLIT1: {
		ghlit1::AmapConf *litterConf = &conf->ghlit1;
		return ghlit1::commoncalc_fb_padr_pseudo_channel(litterConf, fb_padr, sector);
	}
    case LITTER_GBLIT1: {
        gblit1::AmapConf *litterConf = &conf->gblit1;
        return gblit1::commoncalc_fb_padr_pseudo_channel(litterConf, fb_padr, sector);
    }
#ifdef USE_MEMSYS
    case LITTER_PERFSIM: {
        tulit3::AmapConf *litterConf = &conf->tulit3;
        return tulit3::commoncalc_fb_padr_pseudo_channel(litterConf, fb_padr, sector);
    }
    case LITTER_EXP0: {
        exp0::AmapConf *litterConf = &conf->exp0;
        return exp0::commoncalc_fb_padr_pseudo_channel(litterConf, fb_padr, sector);
    }
    case LITTER_EXP1: {
        exp1::AmapConf *litterConf = &conf->exp1;
        return exp1::commoncalc_fb_padr_pseudo_channel(litterConf, fb_padr, sector);
    }
    case LITTER_EXP2: {
        exp2::AmapConf *litterConf = &conf->exp2;
        return exp2::commoncalc_fb_padr_pseudo_channel(litterConf, fb_padr, sector);
    }
#endif
    default:
        AMAP_ASSERT(0 && "commoncalc_fb_padr_pseudo_channel: Unsupported litter!");
        return 0;
    }
}

void getLTCPartSlice(void* amapConf, uint32_t fbpa_id, uint32_t fbpa_port, uint32_t * ltc, uint32_t * slice) {
    if (!amapConf) {
        AMAP_ASSERT(0 && "amaplib: conf pointer is NULL!");
    }
    AmapConfV1 *conf = (AmapConfV1 *)amapConf;
    switch (conf->litter) {
    case LITTER_GALIT1: {
        galit1::AmapConf *litterConf = &conf->galit1;
        galit1::getLTCPartSlice(litterConf, fbpa_id, fbpa_port, ltc, slice);
        break;
    }
    case LITTER_GALIT2: {
        galit2::AmapConf *litterConf = &conf->galit2;
        galit2::getLTCPartSlice(litterConf, fbpa_id, fbpa_port, ltc, slice);
        break;
    }
	case LITTER_GHLIT1: {
		ghlit1::AmapConf *litterConf = &conf->ghlit1;
		ghlit1::getLTCPartSlice(litterConf, fbpa_id, fbpa_port, ltc, slice);
		break;
	}
    case LITTER_GBLIT1: {
        gblit1::AmapConf *litterConf = &conf->gblit1;
        gblit1::getLTCPartSlice(litterConf, fbpa_id, fbpa_port, ltc, slice);
        break;
    }
    default:
        AMAP_ASSERT(0 && "getLTCPartSlice: Unsupported litter!");
        break;
    }
}

uint32_t getLTCPartForDRAM(void* amapConf, uint32_t fbpa_id, uint32_t subp) {
    if (!amapConf) {
        AMAP_ASSERT(0 && "amaplib: conf pointer is NULL!");
    }
    AmapConfV1 *conf = (AmapConfV1 *)amapConf;
    switch (conf->litter) {
    case LITTER_GALIT1: {
        galit1::AmapConf *litterConf = &conf->galit1;
        return galit1::getLTCPartForDRAM(litterConf, fbpa_id, subp);
        break;
    }
    case LITTER_GALIT2: {
        galit2::AmapConf *litterConf = &conf->galit2;
        return galit2::getLTCPartForDRAM(litterConf, fbpa_id, subp);
        break;
    }
	case LITTER_GHLIT1: {
		ghlit1::AmapConf *litterConf = &conf->ghlit1;
		return ghlit1::getLTCPartForDRAM(litterConf, fbpa_id, subp);
		break;
	}
    case LITTER_GBLIT1: {
        gblit1::AmapConf *litterConf = &conf->gblit1;
        return gblit1::getLTCPartForDRAM(litterConf, fbpa_id, subp);
        break;
    }
    default:
        AMAP_ASSERT(0 && "getLTCPartSlice: Unsupported litter!");
        break;
    }
    return 0;
}

// perfsim knob
// This layer allows knob to not exist in all chips
void configAmapExperiment(void *amapConf, int value) {
    if (!amapConf) {
        AMAP_ASSERT(0 && "amaplib: conf pointer is NULL!");
    }
    AmapConfV1 *conf = (AmapConfV1 *)amapConf;
    switch (conf->litter) {
    case LITTER_GALIT2: {
        galit2::AmapConf *litterConf = &conf->galit2;
        galit2::configAmapExperiment(litterConf, value);
        break;
    }
    case LITTER_GALIT5: {
        galit5::AmapConf *litterConf = &conf->galit5;
        galit5::configAmapExperiment(litterConf, value);
        break;
    }
    case LITTER_ADLIT5: {
        adlit5::AmapConf *litterConf = &conf->adlit5;
        adlit5::configAmapExperiment(litterConf, value);
        break;
    }
    case LITTER_TULIT2: {
        break;
    }
	case LITTER_GALIT1: {
		break;
	}

#ifdef USE_MEMSYS
    case LITTER_PERFSIM: {
        tulit3::AmapConf *litterConf = &conf->tulit3;
        tulit3::configAmapExperiment(litterConf, value);
        break;
    }
    case LITTER_EXP0: {
        exp0::AmapConf *litterConf = &conf->exp0;
        exp0::configAmapExperiment(litterConf, value);
        break;
    }
    case LITTER_EXP1: {
        exp1::AmapConf *litterConf = &conf->exp1;
        exp1::configAmapExperiment(litterConf, value);
        break;
    }
    case LITTER_EXP2: {
        exp2::AmapConf *litterConf = &conf->exp2;
        exp2::configAmapExperiment(litterConf, value);
        break;
    }
#endif
    default:
        AMAP_ASSERT(0 && "configtrueSliceStrideForCompute: Unsupported litter!");
        break;
    }
}

#ifdef USE_MEMSYS
void configAmapExperiment2(void *amapConf, int value) {
    if (!amapConf) {
        AMAP_ASSERT(0 && "amaplib: conf pointer is NULL!");
    }
    AmapConfV1 *conf = (AmapConfV1 *)amapConf;
    switch (conf->litter) {
    case LITTER_GALIT1: {
        galit1::AmapConf *litterConf = &conf->galit1;
        break;
    }
    case LITTER_GALIT2: {
        galit2::AmapConf *litterConf = &conf->galit2;
        break;
    }
    case LITTER_GALIT5: {
        galit5::AmapConf *litterConf = &conf->galit5;
        break;
    }
    case LITTER_ADLIT5: {
        adlit5::AmapConf *litterConf = &conf->adlit5;
        break;
    }
    case LITTER_TULIT2: {
        break;
    }
#ifdef USE_MEMSYS
    case LITTER_PERFSIM: {
        tulit3::AmapConf *litterConf = &conf->tulit3;
        tulit3::configAmapExperiment2(litterConf, value);
        break;
    }
    case LITTER_EXP0: {
        exp0::AmapConf *litterConf = &conf->exp0;
        exp0::configAmapExperiment2(litterConf, value);
        break;
    }
    case LITTER_EXP1: {
        exp1::AmapConf *litterConf = &conf->exp1;
        exp1::configAmapExperiment2(litterConf, value);
        break;
    }
    case LITTER_EXP2: {
        exp2::AmapConf *litterConf = &conf->exp2;
        exp2::configAmapExperiment2(litterConf, value);
        break;
    }
#endif
    default:
        AMAP_ASSERT(0 && "configtrueSliceStrideForCompute: Unsupported litter!");
        break;
    }
}

void configAmapExperiment3(void *amapConf, int value) {
    if (!amapConf) {
        AMAP_ASSERT(0 && "amaplib: conf pointer is NULL!");
    }
    AmapConfV1 *conf = (AmapConfV1 *)amapConf;
    switch (conf->litter) {
    case LITTER_GALIT1: {
        galit1::AmapConf *litterConf = &conf->galit1;
        break;
    }
    case LITTER_GALIT2: {
        galit2::AmapConf *litterConf = &conf->galit2;
        break;
    }
    case LITTER_GALIT5: {
        galit5::AmapConf *litterConf = &conf->galit5;
        break;
    }
    case LITTER_ADLIT5: {
        adlit5::AmapConf *litterConf = &conf->adlit5;
        break;
    }
    case LITTER_TULIT2: {
        break;
    }
#ifdef USE_MEMSYS
    case LITTER_PERFSIM: {
        tulit3::AmapConf *litterConf = &conf->tulit3;
        tulit3::configAmapExperiment3(litterConf, value);
        break;
    }
    case LITTER_EXP0: {
        exp0::AmapConf *litterConf = &conf->exp0;
        exp0::configAmapExperiment3(litterConf, value);
        break;
    }
    case LITTER_EXP1: {
        exp1::AmapConf *litterConf = &conf->exp1;
        exp1::configAmapExperiment3(litterConf, value);
        break;
    }
    case LITTER_EXP2: {
        exp2::AmapConf *litterConf = &conf->exp2;
        exp2::configAmapExperiment3(litterConf, value);
        break;
    }
#endif
    default:
        AMAP_ASSERT(0 && "configtrueSliceStrideForCompute: Unsupported litter!");
        break;
    }
}

void configAmapExperiment4(void *amapConf, int value) {
    if (!amapConf) {
        AMAP_ASSERT(0 && "amaplib: conf pointer is NULL!");
    }
    AmapConfV1 *conf = (AmapConfV1 *)amapConf;
    switch (conf->litter) {
    case LITTER_GALIT1: {
        galit1::AmapConf *litterConf = &conf->galit1;
        break;
    }
    case LITTER_GALIT2: {
        galit2::AmapConf *litterConf = &conf->galit2;
        break;
    }
    case LITTER_GALIT5: {
        galit5::AmapConf *litterConf = &conf->galit5;
        break;
    }
    case LITTER_ADLIT5: {
        adlit5::AmapConf *litterConf = &conf->adlit5;
        break;
    }
    case LITTER_TULIT2: {
        break;
    }
#ifdef USE_MEMSYS
    case LITTER_PERFSIM: {
        tulit3::AmapConf *litterConf = &conf->tulit3;
        tulit3::configAmapExperiment4(litterConf, value);
        break;
    }
    case LITTER_EXP0: {
        exp0::AmapConf *litterConf = &conf->exp0;
        exp0::configAmapExperiment4(litterConf, value);
        break;
    }
    case LITTER_EXP1: {
        exp1::AmapConf *litterConf = &conf->exp1;
        exp1::configAmapExperiment4(litterConf, value);
        break;
    }
    case LITTER_EXP2: {
        exp2::AmapConf *litterConf = &conf->exp2;
        exp2::configAmapExperiment4(litterConf, value);
        break;
    }
#endif
    default:
        AMAP_ASSERT(0 && "configtrueSliceStrideForCompute: Unsupported litter!");
        break;
    }
}

#endif

//============================================================================ For SMC swizid mapping =========================================================================
uint32_t legalizeBoundaries(uint32_t rawPBE) {
  uint32_t legalPBE = rawPBE;
  legalPBE |= (legalPBE & 0x1fc) ? 0x20 : 0x0;  // if any bit [8:2] set, set bit 5
  legalPBE |= (legalPBE & 0x01c) ? 0x08 : 0x0;  // if any bit [4:2] set, set bit 3
  legalPBE |= (legalPBE & 0x1c0) ? 0x80 : 0x0;  // if any bit [8:6] set, set bit 7
  legalPBE |= 0x603;  // these bits must always be set
  return legalPBE;
}

// A helper function to convert client kind to amap kind. Is expected to be use in nvgpu tree.
// Define comes from /hw/nvgpu/manuals/mmu/dev_mmu.ref this needs to be in sync or function will be wrong.
#define NV_MMU_CLIENT_KIND_Z16                                0x1 /* R---V */
#define NV_MMU_CLIENT_KIND_S8                                 0x2 /* R---V */
#define NV_MMU_CLIENT_KIND_S8Z24                              0x3 /* R---V */
#define NV_MMU_CLIENT_KIND_ZF32_X24S8                         0x4 /* R---V */
#define NV_MMU_CLIENT_KIND_Z24S8                              0x5 /* R---V */
#define NV_MMU_CLIENT_KIND_GENERIC_MEMORY                     0x6 /* R---V */
#define NV_MMU_CLIENT_KIND_INVALID                            0x7 /* R---V */
AmapPteKind getAMAPKindFromClientKind(void *amapConf, uint32_t clientKind) {
	// we don't need amapConf for now.
	switch (clientKind) {
	case NV_MMU_CLIENT_KIND_INVALID:
		return PTE_KIND_INVALID;
	case NV_MMU_CLIENT_KIND_ZF32_X24S8:
		return PTE_KIND_BLOCKLINEAR_Z64;
	default:
		return PTE_KIND_BLOCKLINEAR_GENERIC;
	}
}

void configAmapSwizidTableV1(void *amapConf, const SMCSwizidTableParamsV1 * SMCSwizidParams) {
    if (!amapConf) {
        AMAP_ASSERT(0 && "amaplib: conf pointer is NULL!");
    }

    if (SMC_change_count > 0) {
        PRINTF("amaplib: SMC config will change to B = 0x%x, M = 0x%x, PBE = 0x%x, SecT = 0x%x\n", SMCSwizidParams->MEM_PARTITION_BOTTOM, SMCSwizidParams->MEM_PARTITION_MIDDLE, SMCSwizidParams->MEM_PARTITION_BOUNDARY_CFG0, SMCSwizidParams->MEM_PARTITION_SECURE_TOP_ADDR);
        SMC_change_count--;
        if (SMC_change_count == 0) {
            PRINTF("amaplib: Suppressing this print for it has been over 100 times.\n");
            SMC_change_count--;
        }
    }

    AmapConfV1 *conf = (AmapConfV1 *)amapConf;
    switch (conf->litter) {
    case LITTER_GALIT1: {
        galit1::AmapConf *litterConf = &conf->galit1;
        galit1::configAmapSwizidTable(litterConf, SMCSwizidParams);
        break;
    }
    case LITTER_GALIT2: {
        galit2::AmapConf *litterConf = &conf->galit2;
        galit2::configAmapSwizidTable(litterConf, SMCSwizidParams);
        break;
    }
	case LITTER_GALIT5: {
		galit5::AmapConf *litterConf = &conf->galit5;
		galit5::configAmapSwizidTable(litterConf, SMCSwizidParams);
		break;
	}
	case LITTER_ADLIT5: {
		adlit5::AmapConf *litterConf = &conf->adlit5;
		adlit5::configAmapSwizidTable(litterConf, SMCSwizidParams);
		break;
	}
    case LITTER_TULIT2: {
        break;
    }
	case LITTER_GHLIT1: {
		ghlit1::AmapConf *litterConf = &conf->ghlit1;
		ghlit1::configAmapSwizidTable(litterConf, SMCSwizidParams);
		break;
	}
    case LITTER_GBLIT1: {
        gblit1::AmapConf *litterConf = &conf->gblit1;
        gblit1::configAmapSwizidTable(litterConf, SMCSwizidParams);
        break;
    }
#ifdef USE_MEMSYS
    case LITTER_PERFSIM: {
        tulit3::AmapConf *litterConf = &conf->tulit3;
        tulit3::configAmapSwizidTable(litterConf, SMCSwizidParams);
        break;
    }
    case LITTER_EXP0: {
        exp0::AmapConf *litterConf = &conf->exp0;
        exp0::configAmapSwizidTable(litterConf, SMCSwizidParams);
        break;
    }
    case LITTER_EXP1: {
        exp1::AmapConf *litterConf = &conf->exp1;
        exp1::configAmapSwizidTable(litterConf, SMCSwizidParams);
        break;
    }
    case LITTER_EXP2: {
        exp2::AmapConf *litterConf = &conf->exp2;
        exp2::configAmapSwizidTable(litterConf, SMCSwizidParams);
        break;
    }
#endif
    default:
        AMAP_ASSERT(0 && "configAmapSwizidTableV1: Unsupported litter!");
        break;
    }
}

void getAmapSwizidTableV1(void *amapConf, SMCSwizidTableParamsV1 * SMCSwizidParams) {
    if (!amapConf) {
        AMAP_ASSERT(0 && "amaplib: conf pointer is NULL!");
    }

    AmapConfV1 *conf = (AmapConfV1 *)amapConf;
    switch (conf->litter) {
    case LITTER_GALIT1: {
        galit1::AmapConf *litterConf = &conf->galit1;
        galit1::getAmapSwizidTable(litterConf, SMCSwizidParams);
        break;
    }
    case LITTER_GALIT2: {
        galit2::AmapConf *litterConf = &conf->galit2;
        galit2::getAmapSwizidTable(litterConf, SMCSwizidParams);
        break;
    }
	case LITTER_GALIT5: {
		galit5::AmapConf *litterConf = &conf->galit5;
		galit5::getAmapSwizidTable(litterConf, SMCSwizidParams);
		break;
	}
	case LITTER_ADLIT5: {
		adlit5::AmapConf *litterConf = &conf->adlit5;
		adlit5::getAmapSwizidTable(litterConf, SMCSwizidParams);
		break;
	}
	case LITTER_GHLIT1: {
		ghlit1::AmapConf *litterConf = &conf->ghlit1;
		ghlit1::getAmapSwizidTable(litterConf, SMCSwizidParams);
		break;
	}
    case LITTER_GBLIT1: {
        gblit1::AmapConf *litterConf = &conf->gblit1;
        gblit1::getAmapSwizidTable(litterConf, SMCSwizidParams);
        break;
    }
    default:
        AMAP_ASSERT(0 && "getAmapSwizidTableV1: Unsupported litter!");
        break;
    }
}

void getAmapSMCPartitionTableV1(void *amapConf, uint32_t *SMCPartitionTable, uint32_t size) {
    if (!amapConf) {
        AMAP_ASSERT(0 && "amaplib: conf pointer is NULL!");
    }
    AmapConfV1 *conf = (AmapConfV1 *)amapConf;
    switch (conf->litter) {
    case LITTER_GALIT1: {
        galit1::AmapConf *litterConf = &conf->galit1;
        galit1::getAmapSMCPartitionTable(litterConf, SMCPartitionTable, size);
        break;
    }
    default:
        AMAP_ASSERT(0 && "getAmapSMCPartitionTableV1: Unsupported litter!");
        break;
    }
}

void getLtcMaskFromSwizidV1(void *amapConf, const uint32_t swizid, uint64_t * ltcMask) {
    if (!amapConf) {
        AMAP_ASSERT(0 && "amaplib: conf pointer is NULL!");
    }

    AmapConfV1 *conf = (AmapConfV1 *)amapConf;
    switch (conf->litter) {
    case LITTER_GALIT1: {
        galit1::AmapConf *litterConf = &conf->galit1;
        galit1::getLtcMaskFromSwizid(litterConf, swizid, ltcMask);
        break;
    }
	case LITTER_GALIT2: {
		galit2::AmapConf *litterConf = &conf->galit2;
		galit2::getLtcMaskFromSwizid(litterConf, swizid, ltcMask);
		break;
	}
	case LITTER_GALIT5: {
		galit5::AmapConf *litterConf = &conf->galit5;
		galit5::getLtcMaskFromSwizid(litterConf, swizid, ltcMask);
		break;
	}
	case LITTER_ADLIT5: {
		adlit5::AmapConf *litterConf = &conf->adlit5;
		adlit5::getLtcMaskFromSwizid(litterConf, swizid, ltcMask);
		break;
	}
	case LITTER_GHLIT1: {
		ghlit1::AmapConf *litterConf = &conf->ghlit1;
		ghlit1::getLtcMaskFromSwizid(litterConf, swizid, ltcMask);
		break;
	}
    case LITTER_GBLIT1: {
        gblit1::AmapConf *litterConf = &conf->gblit1;
        gblit1::getLtcMaskFromSwizid(litterConf, swizid, ltcMask);
        break;
    }
    default:
        AMAP_ASSERT(0 && "getLtcMaskFromSwizidV1: Unsupported litter!");
        break;
    }
}
void getSliceMaskFromSwizidV1(void *amapConf, const uint32_t swizid, uint64_t * sliceMask) {
    if (!amapConf) {
        AMAP_ASSERT(0 && "amaplib: conf pointer is NULL!");
    }

    AmapConfV1 *conf = (AmapConfV1 *)amapConf;
    switch (conf->litter) {
    case LITTER_GALIT1: {
        galit1::AmapConf *litterConf = &conf->galit1;
        galit1::getSliceMaskFromSwizid(litterConf, swizid, sliceMask);
        break;
    }
	case LITTER_GALIT2: {
		galit2::AmapConf *litterConf = &conf->galit2;
		galit2::getSliceMaskFromSwizid(litterConf, swizid, sliceMask);
		break;
	}
	case LITTER_GALIT5: {
		galit5::AmapConf *litterConf = &conf->galit5;
		galit5::getSliceMaskFromSwizid(litterConf, swizid, sliceMask);
		break;
	}
	case LITTER_ADLIT5: {
		adlit5::AmapConf *litterConf = &conf->adlit5;
		adlit5::getSliceMaskFromSwizid(litterConf, swizid, sliceMask);
		break;
	}
	case LITTER_GHLIT1: {
		ghlit1::AmapConf *litterConf = &conf->ghlit1;
		ghlit1::getSliceMaskFromSwizid(litterConf, swizid, sliceMask);
		break;
	}
    case LITTER_GBLIT1: {
        gblit1::AmapConf *litterConf = &conf->gblit1;
        gblit1::getSliceMaskFromSwizid(litterConf, swizid, sliceMask);
        break;
    }
    default:
        AMAP_ASSERT(0 && "getSliceMaskFromSwizidV1: Unsupported litter!");
        break;
    }
}

void getSliceMaskFromSwizidPerLTCV1(void *amapConf, const uint32_t swizid, const uint32_t ltc, uint64_t * sliceMask) {
    if (!amapConf) {
        AMAP_ASSERT(0 && "amaplib: conf pointer is NULL!");
    }

    AmapConfV1 *conf = (AmapConfV1 *)amapConf;
    switch (conf->litter) {
    case LITTER_GALIT1: {
        galit1::AmapConf *litterConf = &conf->galit1;
        galit1::getSliceMaskFromSwizid(litterConf, swizid, sliceMask);
        break;
    }
    case LITTER_GALIT2: {
        galit2::AmapConf *litterConf = &conf->galit2;
        galit2::getSliceMaskFromSwizid(litterConf, swizid, sliceMask);
        break;
    }
    case LITTER_GALIT5: {
        galit5::AmapConf *litterConf = &conf->galit5;
        galit5::getSliceMaskFromSwizid(litterConf, swizid, sliceMask);
        break;
    }
    case LITTER_ADLIT5: {
        adlit5::AmapConf *litterConf = &conf->adlit5;
        adlit5::getSliceMaskFromSwizid(litterConf, swizid, sliceMask);
        break;
    }
    case LITTER_GHLIT1: {
        ghlit1::AmapConf *litterConf = &conf->ghlit1;
        ghlit1::getSliceMaskFromSwizidPerLTC(litterConf, swizid, ltc, sliceMask);
        break;
    }
    case LITTER_GBLIT1: {
        gblit1::AmapConf *litterConf = &conf->gblit1;
        gblit1::getSliceMaskFromSwizidPerLTC(litterConf, swizid, ltc, sliceMask);
        break;
    }
    default:
        AMAP_ASSERT(0 && "getSliceMaskFromSwizidPerLTCV1: Unsupported litter!");
        break;
    }
}

uint32_t getSwizidFromL2Location(void *amapConf, const MemParamsV1 *memParams, const XbarParamsV1 *xbarParams) {
    AddressMapV1 amap;
    amap.pteKind = (AmapPteKind)memParams->pteKind;
    amap.pageSize = (AmapPageSize)memParams->pageSize;
    amap.aperture = APERTURE_SYSTEM; // hard code so we can skip the vidmem top and botton check.

    amap.padr = xbarParams->padr;
    amap.partition = xbarParams->partition;
    amap.slice = xbarParams->slice;
    amap.l2SectorMask = xbarParams->l2SectorMask;

    const AmapConfV1 *conf = (const AmapConfV1 *)amapConf;
    switch (conf->litter) {
    case LITTER_GALIT1: {
        const galit1::AmapConf *litterConf = &conf->galit1;
        // Please refer to galit1.cpp we need to set the padr to have remote swizid. Note: see define PADR_BITWIDTH
        amap.padr |= (0x1ll << 31);
        galit1::getSwizidFromL2Location(litterConf, &amap);
        galit1::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_GALIT5: {
        const galit5::AmapConf *litterConf = &conf->galit5;
        galit5::getSwizidFromL2Location(litterConf, &amap);
        galit5::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_ADLIT5: {
        const adlit5::AmapConf *litterConf = &conf->adlit5;
        adlit5::getSwizidFromL2Location(litterConf, &amap);
        adlit5::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
	case LITTER_GHLIT1: {
		const ghlit1::AmapConf *litterConf = &conf->ghlit1;
		// Please refer to galit1.cpp we need to set the padr to have remote swizid. Note: see define PADR_BITWIDTH
		amap.padr |= (0x1ll << 31);
		ghlit1::getSwizidFromL2Location(litterConf, &amap);
		ghlit1::debugAmap(litterConf, &amap, __FUNCTION__);
		break;
	}
    case LITTER_GBLIT1: {
        const gblit1::AmapConf *litterConf = &conf->gblit1;
        // Please refer to galit1.cpp we need to set the padr to have remote swizid. Note: see define PADR_BITWIDTH
        amap.padr |= (0x1ll << 31);
        gblit1::getSwizidFromL2Location(litterConf, &amap);
        gblit1::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    default:
        AMAP_ASSERT(0 && "Unsupported litter!");
        return 0;
    }

    return amap.swizid;
}

void getvMMUPageIDVectorForSMCV1(void *amapConf, const uint64_t vMMUPageSizeKB, uint32_t * vMMUPageIDVector) {
	if (!amapConf) {
		AMAP_ASSERT(0 && "amaplib: conf pointer is NULL!");
	}

	AmapConfV1 *conf = (AmapConfV1 *)amapConf;
	switch (conf->litter) {
	case LITTER_GHLIT1: {
		ghlit1::AmapConf *litterConf = &conf->ghlit1;
		ghlit1::getvMMUPageIDVectorForSMC(litterConf, vMMUPageSizeKB, vMMUPageIDVector, 0, NULL);
		break;
	}
    case LITTER_GBLIT1: {
        gblit1::AmapConf *litterConf = &conf->gblit1;
        gblit1::getvMMUPageIDVectorForSMC(litterConf, vMMUPageSizeKB, vMMUPageIDVector, 0, NULL);
        break;
    }
	default:
		AMAP_ASSERT(0 && "getvMMUPageIDVectorForSMCV1: Unsupported litter!");
		break;
	}
}

void getvMMUPageIDPerSwizidForSMCV1(void *amapConf, const uint64_t vMMUPageSizeKB, uint32_t swizid, uint32_t * vMMUPageIDVector) {
    if (!amapConf) {
        AMAP_ASSERT(0 && "amaplib: conf pointer is NULL!");
    }

    // for this per swizid function, we don't need to return the full vector for all smc partitions.
    uint32_t dummyVector[19];

    AmapConfV1 *conf = (AmapConfV1 *)amapConf;
    switch (conf->litter) {
    case LITTER_GHLIT1: {
        ghlit1::AmapConf *litterConf = &conf->ghlit1;
        ghlit1::getvMMUPageIDVectorForSMC(litterConf, vMMUPageSizeKB, dummyVector, swizid, vMMUPageIDVector);
        break;
    }
    case LITTER_GBLIT1: {
        gblit1::AmapConf *litterConf = &conf->gblit1;
        gblit1::getvMMUPageIDVectorForSMC(litterConf, vMMUPageSizeKB, dummyVector, swizid, vMMUPageIDVector);
        break;
    }
    default:
        AMAP_ASSERT(0 && "getvMMUPageIDVectorForSMCV1: Unsupported litter!");
        break;
    }
}

void getAliasStartSPAForSwizidV1(void *amapConf, const MemParamsV1 *memParams, uint32_t swizid, uint64_t * aliasPA, uint64_t *endOfswizid) {
    if (!amapConf) {
        AMAP_ASSERT(0 && "amaplib: conf pointer is NULL!");
    }

    AddressMapV1 amap;
    amap.pteKind = (AmapPteKind)memParams->pteKind;
    amap.pageSize = (AmapPageSize)memParams->pageSize;
    amap.aperture = (AmapAperture)memParams->aperture;
    amap.swizid = swizid;

    AmapConfV1 *conf = (AmapConfV1 *)amapConf;
    switch (conf->litter) {
    case LITTER_GHLIT1: {
        ghlit1::AmapConf *litterConf = &conf->ghlit1;
       *aliasPA = ghlit1::getStartingPAForAliasing(litterConf, &amap, endOfswizid);
        break;
    }
    case LITTER_GBLIT1: {
        gblit1::AmapConf *litterConf = &conf->gblit1;
        *aliasPA = gblit1::getStartingPAForAliasing(litterConf, &amap, endOfswizid);
        break;
    }
    default:
        AMAP_ASSERT(0 && "getAliasStartSPAForSwizidV1: Unsupported litter!");
        break;
    }
}

uint64_t getSMCBottomAddrV1(void *amapConf) {
    if (!amapConf) {
        AMAP_ASSERT(0 && "amaplib: conf pointer is NULL!");
    }
    AmapConfV1 *conf = (AmapConfV1 *)amapConf;
    switch (conf->litter) {
    case LITTER_GHLIT1: {
        ghlit1::AmapConf *litterConf = &conf->ghlit1;
        return ghlit1::getBottomOfPartitionedMemory(litterConf);
        break;
    }
    case LITTER_GBLIT1: {
        gblit1::AmapConf *litterConf = &conf->gblit1;
        return gblit1::getBottomOfPartitionedMemory(litterConf);
        break;
    }
    default:
        AMAP_ASSERT(0 && "getSMCEnabled: Unsupported litter!");
        break;
    }
    return 0;
}
    
uint64_t getSMCSizeV1(void *amapConf) {
    if (!amapConf) {
        AMAP_ASSERT(0 && "amaplib: conf pointer is NULL!");
    }
    AmapConfV1 *conf = (AmapConfV1 *)amapConf;
    switch (conf->litter) {
    case LITTER_GHLIT1: {
        ghlit1::AmapConf *litterConf = &conf->ghlit1;
        return ghlit1::getSizeOfPartitionedMemory(litterConf);
        break;
    }
    case LITTER_GBLIT1: {
        gblit1::AmapConf *litterConf = &conf->gblit1;
        return gblit1::getSizeOfPartitionedMemory(litterConf);
        break;
    }
    default:
        AMAP_ASSERT(0 && "getSMCEnabled: Unsupported litter!");
        break;
    }
    return 0;
}
    


bool getSMCEnabled(void * amapConf) {
    if (!amapConf) {
        AMAP_ASSERT(0 && "amaplib: conf pointer is NULL!");
    }

    AmapConfV1 *conf = (AmapConfV1 *)amapConf;
    switch (conf->litter) {
    case LITTER_GHLIT1: {
        ghlit1::AmapConf *litterConf = &conf->ghlit1;
        return ghlit1::memoryPartitioiningEnabled(litterConf);
        break;
    }
    case LITTER_GBLIT1: {
        gblit1::AmapConf *litterConf = &conf->gblit1;
        return gblit1::memoryPartitioiningEnabled(litterConf);
        break;
    }
    default:
        AMAP_ASSERT(0 && "getSMCEnabled: Unsupported litter!");
        break;
    }
    return 0;
}

void getCBCParamsForL2(void *amapConf, const MemParamsV1 *memParams, const XbarParamsV1 *xbarParams, CBCParamsV1 * cbcParams) {
    AddressMapV1 amap;
    amap.pteKind = (AmapPteKind)memParams->pteKind;
    amap.pageSize = (AmapPageSize)memParams->pageSize;
    amap.aperture = (AmapAperture)memParams->aperture;

    amap.padr = xbarParams->padr;
    amap.partition = xbarParams->partition;
    amap.slice = xbarParams->slice;
    amap.l2SectorMask = xbarParams->l2SectorMask;

    const AmapConfV1 *conf = (const AmapConfV1 *)amapConf;
    switch (conf->litter) {
    case LITTER_GALIT1: {
        const galit1::AmapConf *litterConf = &conf->galit1;
        galit1::transCBC(litterConf, &amap);
        cbcParams->GOBs_per_comptagline_per_slice = litterConf->GOBsPerComptagLinePerSlice;
        galit1::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    case LITTER_GALIT2: {
        const galit2::AmapConf *litterConf = &conf->galit2;
        galit2::transCBC(litterConf, &amap);
        cbcParams->GOBs_per_comptagline_per_slice = litterConf->GOBsPerComptagLinePerSlice;
        galit2::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
	case LITTER_GALIT5: {
		const galit5::AmapConf *litterConf = &conf->galit5;
		galit5::transCBC(litterConf, &amap);
		cbcParams->GOBs_per_comptagline_per_slice = litterConf->GOBsPerComptagLinePerSlice;
		galit5::debugAmap(litterConf, &amap, __FUNCTION__);
		break;
	}
	case LITTER_ADLIT5: {
		const adlit5::AmapConf *litterConf = &conf->adlit5;
		adlit5::transCBC(litterConf, &amap);
		cbcParams->GOBs_per_comptagline_per_slice = litterConf->GOBsPerComptagLinePerSlice;
		adlit5::debugAmap(litterConf, &amap, __FUNCTION__);
		break;
	}
	case LITTER_GHLIT1: {
		const ghlit1::AmapConf *litterConf = &conf->ghlit1;
		ghlit1::transCBC(litterConf, &amap);
		cbcParams->GOBs_per_comptagline_per_slice = litterConf->GOBsPerComptagLinePerSlice;
		ghlit1::debugAmap(litterConf, &amap, __FUNCTION__);
		break;
	}
    case LITTER_GBLIT1: {
        const gblit1::AmapConf *litterConf = &conf->gblit1;
        gblit1::transCBC(litterConf, &amap);
        cbcParams->GOBs_per_comptagline_per_slice = litterConf->GOBsPerComptagLinePerSlice;
        gblit1::debugAmap(litterConf, &amap, __FUNCTION__);
        break;
    }
    default:
        AMAP_ASSERT(0 && "Unsupported litter!");
        return;
    }

    cbcParams->SMC_GOBs_per_comptagline_per_slice = amap.GOBs_per_comptagline_per_slice;
    switch (amap.swizid) {
    case 0:
        cbcParams->SMC_partition_size = SIZE_FULL_GPU;
        break;
    case 1:
    case 2:
        cbcParams->SMC_partition_size = SIZE_HALF_GPU;
        break;
    case 3:
    case 4:
    case 5:
    case 6:
        cbcParams->SMC_partition_size = SIZE_QUARTER_GPU;
        break;
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
        cbcParams->SMC_partition_size = SIZE_ONE_EIGHTH_GPU;
        break;
    default:
        AMAP_ASSERT(0 && "Wrong swizid!");
        return;
    }
}

#ifdef USE_LOCAL_AMAPLIB
}
#endif

