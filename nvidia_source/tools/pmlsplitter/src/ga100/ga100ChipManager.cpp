#include "ga100ChipManager.h"
#include "ga100/dev_perf.h"
#include "ga100/smpc_perf.h"
#include "ga100/dev_graphics_nobundle.h"
#include "pmlobjects.h"
#include <assert.h>
#include <cmath>

#define CREATEPMCOMMAND(name,reg,type,exp,mask,val) pm_command(name,pm_##type,getPMRegisterAddress((exp).GetPhysicalDomainName(),reg,(exp).GetChiplet(),0,(exp).GetPhysicalChiplet()),mask,val)
#define CREATEPMCOMMAND2(name,reg,type,exp,mask,val,regtype) pm_command(name,pm_##type,getPMRegisterAddress(exp.GetPhysicalDomainName(),reg,exp.GetChiplet(),0,(exp).GetPhysicalChiplet()),mask,val,regtype)
#define CREATESMPCCOMMAND(name,reg,type,mask,val) pm_command(name,pm_##type,getPMRegisterAddress("pma",reg,0),mask,val)
#define DRF_SHIFT(drf)    ((0?drf) % 32)
#define DRF_MASK(drf)   (((1ULL << ((1?drf) + 1)) - 1) ^ ((1ULL << (0?drf)) - 1))

#define DRF_DEF(d,r,f,c)  ((d ## r ## f ## c)<<DRF_SHIFT( d ## r ## f))

#define NV_GPC_PRI_BASE                     0x00500000
#define NV_GPC_PRI_STRIDE                   0x00008000
#define NV_TPC_IN_GPC_BASE                  0x00004000
#define NV_TPC_IN_GPC_STRIDE                0x00000800
#define NV_SMPC_SM_PRI_STRIDE               0x100     // NV_SMPC_SM_PRI_STRIDE is 0x100 for extended PRI space and NV_SMPC_SM_PRI_STRIDE is 0x80 for gpc0-15, From Volta the SMPC PRI has been moved to extended space.
#define NV_SMPC_SUBP_STRIDE                 (NV_PGRAPH_PRI_EGPC0_ETPC0_SM0_DSM_PERF_COUNTER_SNAPSHOT0_S1 - NV_PGRAPH_PRI_EGPC0_ETPC0_SM0_DSM_PERF_COUNTER_SNAPSHOT0_S0)
#define NV_SMPC_COUNTER_STRIDE              (NV_PGRAPH_PRI_EGPC0_ETPC0_SM0_DSM_PERF_COUNTER_SNAPSHOT1_S0 - NV_PGRAPH_PRI_EGPC0_ETPC0_SM0_DSM_PERF_COUNTER_SNAPSHOT0_S0)
#define NV_SMPC_OVERFLOW_VALUE_SUBP_STRIDE  (NV_PGRAPH_PRI_EGPC0_ETPC0_SM0_DSM_PERF_COUNTER_SNAPSHOT_STATUS_S1 - NV_PGRAPH_PRI_EGPC0_ETPC0_SM0_DSM_PERF_COUNTER_SNAPSHOT_STATUS_S0)

GA100ChipManager::GA100ChipManager(const string chip_name):TU101ChipManager(chip_name)
{
}

GA100ChipManager::~GA100ChipManager()
{
}

//Because there are any number of values its easiest to use macros to create a function 
// to access all this information
#define GETPMVAL(d,r,f,c) case r ## f ## c: \
    return DRF_DEF(d,r,f,c)

#define GETPMREGSHIFT(d,r,f) case r ## f : \
    return DRF_SHIFT(d##r##f)

#define GETPMMASK(d,r,f) case r ## f : \
    return DRF_MASK(d##r##f);


#define GETPMVALFORDFD(d) case CONTROL_DRIVE_DFD_TRIGGER_DEBUG: \
    return ((d ## CONTROL_DRIVE_DFD_TRIGGER_DEBUG)<< DRF_SHIFT(d ## CONTROL_DRIVE_DFD_TRIGGER)) 

#define CREATEREGVALSWITCHSTATEMENT(d)  if(regprefix == #d) \
     { \
        switch(regval){ \
            GETPMVAL(d,CONTROL,_ADDTOCTR,_TRIG4); \
            GETPMVAL(d,CONTROL,_ADDTOCTR,_TRIG6); \
            GETPMVAL(d,CONTROL,_ADDTOCTR,_EVENT4); \
            GETPMVAL(d,CONTROL,_ADDTOCTR,_EVENT6); \
            GETPMVAL(d,CONTROL,_ADDTOCTR,_VIVEK); \
            GETPMVAL(d,CONTROL,_ADDTOCTR,_4444); \
            GETPMVAL(d,CONTROL,_ADDTOCTR,_2X4B4I); \
            GETPMVAL(d,CONTROL,_ADDTOCTR,_INCR); \
            GETPMVAL(d,CONTROL,_CLEAR_EVENT_ONCE,_ENABLE); \
            GETPMVAL(d,CONTROL,_CLEAR_EVENT_ONCE,_DISABLE); \
            GETPMVAL(d,CONTROL,_MODE,_A); \
            GETPMVAL(d,CONTROL,_MODE,_B); \
            GETPMVAL(d,CONTROL,_MODE,_C); \
            GETPMVAL(d,CONTROL,_MODE,_E); \
            GETPMVAL(d,CONTROL,_CTXSW_MODE,_DISABLED); \
            GETPMVAL(d,CONTROL,_TIMEBASE_CYCLES,_DISABLED); \
            GETPMVAL(d,CONTROL,_TIMEBASE_CYCLES,_1K); \
            GETPMVAL(d,CONTROL,_TIMEBASE_CYCLES,_2K); \
            GETPMVAL(d,CONTROL,_TIMEBASE_CYCLES,_4K); \
            GETPMVAL(d,CONTROL,_TIMEBASE_CYCLES,_8K); \
            GETPMVAL(d,CONTROL,_TIMEBASE_CYCLES,_16K); \
            GETPMVAL(d,CONTROL,_TIMEBASE_CYCLES,_32K); \
            GETPMVAL(d,CONTROL,_TIMEBASE_CYCLES,_64K); \
            GETPMVAL(d,STARTEXPERIMENT,_START,_DOIT); \
            GETPMVAL(d,CONTROLB,_PTIMER,_ENABLED); \
            GETPMVAL(d,CONTROLB,_DFDTRIGMODE,_NORMAL); \
            GETPMVAL(d,CONTROLB,_DFDTRIGMODE,_BACKPRESSURE); \
            GETPMVAL(d,CONTROLB, _EXT_FLAG_BIT_ENABLE,_TRUE); \
            GETPMVAL(d,CONTROLB, _DFD_FLAG_BIT_ENABLE,_TRUE); \
            GETPMVALFORDFD(d); \
            GETPMVAL(d,ENGINESTATUS,_ENABLE,_OUT); \
            GETPMVAL(d,ENGINESTATUS,_STATUS,_EMPTY); \
            GETPMVAL(d,CONTROL,_MODEC_4X16_4X32,_DISABLE); \
            GETPMVAL(d,CONTROLB,_TRIGRCV_IN_MODEC,_ENABLE); \
            GETPMVAL(d,CONTROLB,_DROP_OVERFLOW_RECORDS,_ENABLE); \
            GETPMVAL(d,CLAMP_CYA_CONTROL,_ENABLECYA,_DISABLE);\
            GETPMVAL(d,CONTROLB,_DRIVE_DFD_TRIGGER_EVENT_LESS_THAN_THRESH,_ENABLED);\
            GETPMREGSHIFT(d,FLAG_BIT_TIMER,_ASSERTION); \
            GETPMREGSHIFT(d,FLAG_BIT_TIMER,_DEASSERTION); \
            GETPMVAL(d,CONTROLB,_HISTOGRAMMING,_ENABLE);\
            GETPMVAL(d,CONTROLB,_HISTOGRAMMINGMODE,_LATENCY);\
            GETPMVAL(d,CONTROLB,_HISTOGRAMMINGMODE,_ACCUMULATOR);\
            GETPMVAL(d,CONTROLB,_HISTOGRAMMINGLINEARSIZE,_OFF);\
            GETPMVAL(d,CONTROLB,_HISTOGRAMMINGLINEARSIZE,_1);\
            GETPMVAL(d,CONTROLB,_HISTOGRAMMINGLINEARSIZE,_4);\
            GETPMVAL(d,CONTROLB,_HISTOGRAMMINGLINEARSIZE,_8);\
            GETPMVAL(d,CONTROLB,_HISTOGRAMMINGLINEARSIZE,_16);\
            GETPMVAL(d,CONTROLB,_HISTOGRAMMINGLINEARSIZE,_32);\
            GETPMVAL(d,CONTROLB,_HISTOGRAMMINGLINEARSIZE,_64);\
            GETPMVAL(d,CONTROLB,_HISTOGRAMMINGLINEARSIZE,_128);\
            GETPMVAL(d,CONTROLB,_MODEE_USERDATA,_DISABLED);\
            GETPMVAL(d,CONTROLB,_MODEE_USERDATA,_ENABLED);\
            GETPMREGSHIFT(d,CONTROLC,_HISTOGRAMMINGBUCKETOFFSET); \
            GETPMVAL(d,CONTROLC,_HISTOGRAMMINGBUCKETOFFSET, _VALX8);\
            default: \
                     std::cout<<"Couldn't find RegVal for " << regval<<endl; \
        }; \
    }

#define CREATEPMAREGMASKSWITCHSTATEMENT(d) if(regprefix == #d) \
{ \
    switch(regval){ \
        GETPMMASK(d,CHANNEL_CONTROL,_UPDATE_BYTES); \
        GETPMMASK(d,ENGINESTATUS,_STATUS); \
        GETPMMASK(d,CHANNEL_CONTROL_USER,_UPDATE_BYTES); \
        default: \
                 std::cout<<"Couldn't find PmaRegMask for " << regval<<endl; \
    }; \
}


#define CREATEPMAREGVALSWITCHSTATEMENT(d)  if(regprefix == #d) \
{ \
    switch(regval){ \
    GETPMVAL(d,CONTROL,_PMA_PULSE_ENABLE,_ENABLE); \
    GETPMVAL(d,CONTROL,_PMA_PULSE_ENABLE,_DISABLE); \
    GETPMVAL(d,CHANNEL_CONTROL,_STREAM,_ENABLE); \
    GETPMVAL(d,CHANNEL_CONTROL,_PMACTXSW_MODE,_DISABLE); \
    GETPMVAL(d,CHANNEL_CONTROL,_MEMBUF_CLEAR_STATUS,_DOIT); \
    GETPMVAL(d,CONTROL,_PMA_PULSE_WINDOW,_FREERUN); \
    GETPMVAL(d,CHANNEL_CONTROL,_UPDATE_BYTES,_DOIT); \
    GETPMVAL(d,ENGINESTATUS,_STATUS,_EMPTY); \
    GETPMVAL(d,CHANNEL_CONTROL,_PMA_RECORD_STREAM,_DISABLE); \
    GETPMVAL(d,CHANNEL_CONTROL,_PMA_RECORD_STREAM,_ENABLE); \
    GETPMVAL(d,CONTROL,_PMA_RECORD_TRIGGER_SELECT,_GR); \
    GETPMREGSHIFT(d,CONTROL,_PMA_RECORD_PMA_PULSE_CNTR); \
    GETPMREGSHIFT(d,CONTROL,_PMA_RECORD_TRIGGER_SELECT); \
    GETPMVAL(d,TRIGGER_CONFIG_USER,_PMA_PULSE,_ENABLE); \
    GETPMVAL(d,CHANNEL_CONTROL_USER,_STREAM,_ENABLE); \
    GETPMVAL(d,CHANNEL_CONFIG_SECURE,_PMA_RECORD_TRIGGER_SELECT,_GR); \
    GETPMVAL(d,CHANNEL_CONTROL_USER,_MEMBUF_CLEAR_STATUS,_DOIT); \
    GETPMVAL(d,TRIGGER_CONFIG_USER,_PMA_PULSE_WINDOW,_FREERUN); \
    GETPMVAL(d,TRIGGER_CONFIG_USER,_RECORD_STREAM,_ENABLE); \
    GETPMREGSHIFT(d,TRIGGER_CONFIG_USER,_PMA_PULSE_CNTR); \
    GETPMVAL(d,CTXSW_CONFIG_SECURE,_PMACTXSW_MODE,_DISABLE); \
    GETPMREGSHIFT(d,CHANNEL_CONFIG_SECURE,_PMA_RECORD_TRIGGER_SELECT);\
    GETPMVAL(d,CHANNEL_CONTROL_USER,_UPDATE_BYTES,_DOIT); \
    GETPMVAL(d,TRIGGER_CONFIG_USER,_PMA_PULSE_SOURCE,_RES_1); \
    GETPMVAL(d,CONTROLREG,_LEGACY_MODE,_ENABLE); \
    GETPMVAL(d,CONTROLREG,_LEGACY_MODE,_DISABLE); \
    default: \
         std::cout<<"Couldn't find PmaRegVal for " << regval << endl; \
    }; \
}

UINT32 GA100ChipManager::getPMARegisterValue(PMREGISTER regval) const
{
    string regprefix = "NV_PERF_PMASYS_";
    CREATEPMAREGVALSWITCHSTATEMENT(NV_PERF_PMASYS_);
    std::cout<<"******* ERROR: GA100ChipManager::getPMARegisterValue regval= "<<regval<<endl;
    exit(1);

    return 0;
}

UINT32 GA100ChipManager::getPMARegisterMask(PMREGISTER regval) const
{
    string regprefix = "NV_PERF_PMASYS_";
    CREATEPMAREGMASKSWITCHSTATEMENT(NV_PERF_PMASYS_);
    std::cout<<"******* ERROR: GA100ChipManager::getPMARegisterMask regval= "<<regval<<endl;
    exit(1);
}

///Since the CG registers don't use the same offset from PMMSYS, they have to be done slightly differently

UINT32 GA100ChipManager::getRouterRegisterAddress(PMREGISTER RegisterID, const std::string &domain, const int chiplet) const{
    int coffset = 0x200 * chiplet; ///Note this is currently not available anywhere directly, and could change in future variants
    string perfmonChiplet = convertDomain2PerfMonChipletName(domain);
    switch(RegisterID)
    {
        case CG2_SLCG:
            if(perfmonChiplet == "gpc"){
                return NV_PERF_PMMGPCROUTER_CG2 + coffset;
            }else if(perfmonChiplet == "fbp"){
                return NV_PERF_PMMFBPROUTER_CG2 + coffset;
            }else if(perfmonChiplet == "sys"){ ///This handles the SYS case and the default so that we at least attempt to disable the CG
                return NV_PERF_PMMSYSROUTER_CG2;
            }
        case ROUTER_GLOBAL_CNTRL :
            if(perfmonChiplet == "gpc"){
                return NV_PERF_PMMGPCROUTER_GLOBAL_CNTRL + coffset;
            }else if(perfmonChiplet == "fbp"){
                return NV_PERF_PMMFBPROUTER_GLOBAL_CNTRL + coffset;
            }else if(perfmonChiplet == "sys"){ ///This handles the SYS case and the default so that we at least attempt to disable the CG
                return NV_PERF_PMMSYSROUTER_GLOBAL_CNTRL;
            }
        case ROUTER_ENGINESTATUS :
            if(perfmonChiplet == "gpc"){
                return NV_PERF_PMMGPCROUTER_ENGINESTATUS + coffset;
            }else if(perfmonChiplet == "fbp"){
                return NV_PERF_PMMFBPROUTER_ENGINESTATUS + coffset;
            }else if(perfmonChiplet == "sys"){ ///This handles the SYS case and the default so that we at least attempt to disable the CG
                return NV_PERF_PMMSYSROUTER_ENGINESTATUS;
            }
        default:
            break;
    }
    std::cout<<"******* ERROR: GA100ChipManager::getRouterRegisterAddress regval= "<<RegisterID<<endl;
    exit(1);
}

UINT32 GA100ChipManager::getSMPCRegisterAddress(const string &name, PMREGISTER RegisterID, int GPC, int TPC, int SM) const
{

    int offset = 0;
    if(IsSMPCUnicastEnabled() && ! (name == "cntrl"))
    {
        if(name == "smpc")
        {
            offset  += getSMPCRegisterAddress("cntrl", PRI_EGPC0_ETPC0_SM_DSM_PERF_COUNTER_CONTROL, 0,0) - getSMPCRegisterAddress("cntrl", PRI_EGPC_ETPC_SM_DSM_PERF_COUNTER_CONTROL,0,0);
        }
        else if(name == "pm_enable")
        {
            offset  += getSMPCRegisterAddress("cntrl", PRI_GPC0_TPC0_SM_PM_CTRL, 0,0) - getSMPCRegisterAddress("cntrl", PRI_GPC_TPC_SM_PM_CTRL, 0,0);
        }
        else if(name == "cau")
        {
            offset  +=  getSMPCRegisterAddress("cntrl", PRI_GPC0_TPC0_CAU_CONTROL, 0,0) - getSMPCRegisterAddress("cntrl", PRI_GPC_TPC_CAU_CONTROL, 0,0);
        }
    }

    int tpc_offset = (GPC * NV_GPC_PRI_STRIDE) + (TPC *NV_TPC_IN_GPC_STRIDE);
    int sm_offset = SM*NV_SMPC_SM_PRI_STRIDE;
    offset += tpc_offset;
    switch(RegisterID)
    {
        case PRI_GPC_TPC_SM_PM_CTRL:
            return NV_PGRAPH_PRI_GPCS_TPCS_SM_PM_CTRL + offset;
        case PRI_GPC0_TPC0_SM_PM_CTRL:
            return NV_PGRAPH_PRI_GPC0_TPC0_SM_PM_CTRL + tpc_offset;
        case PRI_EGPC_ETPC_SM_DSM_PERF_COUNTER_CONTROL_SEL0:
            return NV_PGRAPH_PRI_EGPCS_ETPCS_SM_DSM_PERF_COUNTER_CONTROL_SEL0 + offset;
        case PRI_EGPC_ETPC_SM_DSM_PERF_COUNTER_CONTROL_SEL1:
            return NV_PGRAPH_PRI_EGPCS_ETPCS_SM_DSM_PERF_COUNTER_CONTROL_SEL1 + offset;
        case PRI_EGPC_ETPC_SM_DSM_PERF_COUNTER0_CONTROL:
            return NV_PGRAPH_PRI_EGPCS_ETPCS_SM_DSM_PERF_COUNTER0_CONTROL + offset;
        case PRI_EGPC_ETPC_SM_DSM_PERF_COUNTER4_CONTROL:
            return NV_PGRAPH_PRI_EGPCS_ETPCS_SM_DSM_PERF_COUNTER4_CONTROL + offset;
        case PRI_EGPC_ETPC_SM_DSM_PERF_COUNTER1_CONTROL:
            return NV_PGRAPH_PRI_EGPCS_ETPCS_SM_DSM_PERF_COUNTER1_CONTROL + offset;
        case PRI_EGPC_ETPC_SM_DSM_PERF_COUNTER5_CONTROL:
            return NV_PGRAPH_PRI_EGPCS_ETPCS_SM_DSM_PERF_COUNTER5_CONTROL + offset;
        case PRI_EGPC_ETPC_SM_DSM_PERF_COUNTER2_CONTROL:
            return NV_PGRAPH_PRI_EGPCS_ETPCS_SM_DSM_PERF_COUNTER2_CONTROL + offset;
        case PRI_EGPC_ETPC_SM_DSM_PERF_COUNTER6_CONTROL:
            return NV_PGRAPH_PRI_EGPCS_ETPCS_SM_DSM_PERF_COUNTER6_CONTROL + offset;
        case PRI_EGPC_ETPC_SM_DSM_PERF_COUNTER3_CONTROL:
            return NV_PGRAPH_PRI_EGPCS_ETPCS_SM_DSM_PERF_COUNTER3_CONTROL + offset;
        case PRI_EGPC_ETPC_SM_DSM_PERF_COUNTER7_CONTROL:
            return NV_PGRAPH_PRI_EGPCS_ETPCS_SM_DSM_PERF_COUNTER7_CONTROL + offset;
        case PRI_EGPC_ETPC_SM_DSM_PERF_COUNTER_CONTROL0:
            return NV_PGRAPH_PRI_EGPCS_ETPCS_SM_DSM_PERF_COUNTER_CONTROL0 + offset;
        case PRI_EGPC_ETPC_SM_DSM_PERF_COUNTER_CONTROL5:
            return NV_PGRAPH_PRI_EGPCS_ETPCS_SM_DSM_PERF_COUNTER_CONTROL5 + offset;
        case PRI_EGPC_ETPC_SM_DSM_PERF_COUNTER_CONTROL1:
            return NV_PGRAPH_PRI_EGPCS_ETPCS_SM_DSM_PERF_COUNTER_CONTROL1 + offset;
        case PRI_EGPC_ETPC_SM_DSM_PERF_COUNTER_CONTROL2:
            return NV_PGRAPH_PRI_EGPCS_ETPCS_SM_DSM_PERF_COUNTER_CONTROL2 + offset;
        case PRI_EGPC_ETPC_SM_DSM_PERF_COUNTER_CONTROL3:
            return NV_PGRAPH_PRI_EGPCS_ETPCS_SM_DSM_PERF_COUNTER_CONTROL3 + offset;
        case PRI_EGPC_ETPC_SM_DSM_PERF_COUNTER_CONTROL4:
            return NV_PGRAPH_PRI_EGPCS_ETPCS_SM_DSM_PERF_COUNTER_CONTROL4 + offset;
        case PRI_EGPC_ETPC_SM_DSM_PERF_COUNTER_FILTER0_CONTROL:
            return NV_PGRAPH_PRI_EGPCS_ETPCS_SM_DSM_PERF_COUNTER_FILTER0_CONTROL + offset;
        case PRI_EGPC_ETPC_SM_DSM_PERF_COUNTER_FILTER4_CONTROL:
            return NV_PGRAPH_PRI_EGPCS_ETPCS_SM_DSM_PERF_COUNTER_FILTER4_CONTROL + offset;
        case PRI_EGPC_ETPC_SM_DSM_PERF_COUNTER_CONTROL:
            return NV_PGRAPH_PRI_EGPCS_ETPCS_SM_DSM_PERF_COUNTER_CONTROL + offset;
        case PRI_EGPC0_ETPC0_SM_DSM_PERF_COUNTER_CONTROL:
            return NV_PGRAPH_PRI_EGPC0_ETPC0_SM_DSM_PERF_COUNTER_CONTROL + tpc_offset;
        case PRI_EGPC0_ETPC0_SM0_DSM_PERF_COUNTER_SNAPSHOT0_S0:
            return NV_PGRAPH_PRI_EGPC0_ETPC0_SM0_DSM_PERF_COUNTER_SNAPSHOT0_S0 + tpc_offset + sm_offset;
        case PRI_EGPC0_ETPC0_SM0_DSM_PERF_COUNTER_SNAPSHOT4:
            return NV_PGRAPH_PRI_EGPC0_ETPC0_SM0_DSM_PERF_COUNTER_SNAPSHOT4 + tpc_offset + sm_offset;
        case PRI_GPC_TPC_CAU_CG2_SLCG:
            return NV_PGRAPH_PRI_GPCS_TPCS_CAU_CG2_SLCG(SM) + offset;
        case PRI_GPC_TPC_CAU_CONTROL:
            return NV_PGRAPH_PRI_GPCS_TPCS_CAU_CONTROL(SM) + offset;
        case PRI_GPC0_TPC0_CAU_CONTROL:
            return NV_PGRAPH_PRI_GPC0_TPC0_CAU_CONTROL(SM) + tpc_offset;
        case PRI_GPC_TPC_CAU_TOTAL_TRIG_RCV:
            return NV_PGRAPH_PRI_GPCS_TPCS_CAU_TOTAL_TRIG_RCV(SM) + offset;
        case PRI_GPC_TPC_CAU_CTXSW:
            return NV_PGRAPH_PRI_GPCS_TPCS_CAU_CTXSW(SM)+ offset;
        case PRI_GPC0_TPC0_CAU_PERFMONID:
            return NV_PGRAPH_PRI_GPC0_TPC0_CAU_PERFMONID(SM) + tpc_offset;
        case PRI_GPC0_TPC0_CAU_ENGINESTATUS:
            return NV_PGRAPH_PRI_GPC0_TPC0_CAU_ENGINESTATUS(SM) + tpc_offset;
        default:
            std::cout<<"Couldn't find register address for " << RegisterID << endl;
    }
    exit(1);
}



UINT32 GA100ChipManager::getPMRegisterAddress(const std::string &domain, PMREGISTER RegisterID,const int chiplet, const int index, const int pchiplet) const
{
    UNUSED(index);

    int offset = 0, domain_index = 0, coffset = 0;

    int chipletInfo = chiplet;
    if ((domain.find("ltc") != std::string::npos) && (-1 != pchiplet)) {
        chipletInfo = pchiplet;
    }
    if ((domain.find("gpc") != std::string::npos) && (-1 != pchiplet)) {
        chipletInfo = pchiplet;
    }

    if (!(domain == "pma" || domain == "router" ) )
    {
        const PerfMon* pm = m_prog->GetPerfMon(domain);
        offset = pm->getIntVariable("offsetfromPMMSYS");
        domain_index  = pm->getIntVariable("index");
        coffset = pm->getIntVariable("chipletoffset") * chipletInfo;
        offset = coffset + offset;
    }
    else if(domain == "router")
    {
        offset = 0x200 * chiplet;
    }

    switch(RegisterID){
        case TRIG0_OP:
            return NV_PERF_PMMSYS_TRIG0_OP(domain_index)+offset;
        case TRIG0_SEL:
            return NV_PERF_PMMSYS_TRIG0_SEL(domain_index)+offset;
        case TRIG1_OP:
            return NV_PERF_PMMSYS_TRIG1_OP(domain_index)+offset;
        case TRIG1_SEL:
            return NV_PERF_PMMSYS_TRIG1_SEL(domain_index)+offset;
        case EVENT_OP:
            return NV_PERF_PMMSYS_EVENT_OP(domain_index)+offset;
        case EVENT_SEL:
            return NV_PERF_PMMSYS_EVENT_SEL(domain_index)+offset;
        case SAMPLE_OP:
            return NV_PERF_PMMSYS_SAMPLE_OP(domain_index)+offset;
        case SAMPLE_SEL:
            return NV_PERF_PMMSYS_SAMPLE_SEL(domain_index)+offset;
        case CLRFLAG_OP:
            return NV_PERF_PMMSYS_CLRFLAG_OP(domain_index)+offset;
        case SETFLAG_OP:
            return NV_PERF_PMMSYS_SETFLAG_OP(domain_index)+offset;
        case EVENTCNT:
            return NV_PERF_PMMSYS_EVENTCNT(domain_index)+offset;
        case TRIGGERCNT:
            return NV_PERF_PMMSYS_TRIGGERCNT(domain_index)+offset;
        case SAMPLECNT:
            return NV_PERF_PMMSYS_SAMPLECNT(domain_index)+offset;
        case THRESHOLD:
            return NV_PERF_PMMSYS_THRESHOLD(domain_index)+offset;
        case THRESHCNT:
            return NV_PERF_PMMSYS_THRESHCNT(domain_index)+offset;
        case CYCLECNT:
            return NV_PERF_PMMSYS_CYCLECNT(domain_index)+offset;
        case ELAPSED:
            return NV_PERF_PMMSYS_ELAPSED(domain_index)+offset;
        case RELEASE:
            return NV_PERF_PMMSYS_RELEASE(domain_index)+offset;
        case CONTROL:
            return NV_PERF_PMMSYS_CONTROL(domain_index)+offset;
        case PERFMONID:
            return NV_PERF_PMMSYS_PERFMONID(domain_index)+offset;
        case ENGINE_SEL:
            return NV_PERF_PMMSYS_ENGINE_SEL(domain_index)+offset;
        case SELECTMUX:
            return NV_PERF_PMMSYS_SELECTMUX(domain_index)+offset;
        case CLAMP_CYA_CONTROL:
            return NV_PERF_PMMSYS_CLAMP_CYA_CONTROL(domain_index)+offset;
        case STARTEXPERIMENT:
            return NV_PERF_PMMSYS_STARTEXPERIMENT(domain_index)+offset;
        case DFD_CNT_UPPER:
            return NV_PERF_PMMSYS_DFD_CNT_UPPER(domain_index)+offset;
        case WBSKEW0:
            return NV_PERF_PMMSYS_WBSKEW0(domain_index)+offset;
        case WBSKEW1:
            return NV_PERF_PMMSYS_WBSKEW1(domain_index)+offset;
        case WBSKEW2:
            return NV_PERF_PMMSYS_WBSKEW2(domain_index)+offset;
        case WBSKEW_CHAIN0:
            return NV_PERF_PMMSYS_WBSKEW_CHAIN0(domain_index)+offset;
        case WBSKEW_CHAIN1:
            return NV_PERF_PMMSYS_WBSKEW_CHAIN1(domain_index)+offset;
        case TRIGGER_GLOBAL:
            return NV_PERF_PMASYS_TRIGGER_GLOBAL;
        case PMMTRIGGERCNT:
            return NV_PERF_PMMSYSROUTER_GLOBAL_PMMTRIGGERCNT;
        case GPC_TRIGGER_START_MASK:
            return NV_PERF_PMASYS_GPC_TRIGGER_START_MASK;
        case GPC_TRIGGER_STOP_MASK:
            return NV_PERF_PMASYS_GPC_TRIGGER_STOP_MASK;
        case SYS_TRIGGER_START_MASK:
            return NV_PERF_PMASYS_SYS_TRIGGER_START_MASK;
        case SYS_TRIGGER_STOP_MASK:
            return NV_PERF_PMASYS_SYS_TRIGGER_STOP_MASK;
        case FBP_TRIGGER_START_MASK:
            return NV_PERF_PMASYS_FBP_TRIGGER_START_MASK;
        case GPC_TRIGGER_START_MASKB:
            return NV_PERF_PMASYS_GPC_TRIGGER_START_MASKB;
        case SYS_TRIGGER_START_MASKB:
            return NV_PERF_PMASYS_SYS_TRIGGER_START_MASKB;
        case FBP_TRIGGER_START_MASKB:
            return NV_PERF_PMASYS_FBP_TRIGGER_START_MASKB;
        case GPC_TRIGGER_STOP_MASKB:
            return NV_PERF_PMASYS_GPC_TRIGGER_STOP_MASKB;
        case FBP_TRIGGER_STOP_MASKB:
            return NV_PERF_PMASYS_FBP_TRIGGER_STOP_MASKB;
        case SYS_TRIGGER_STOP_MASKB:
            return NV_PERF_PMASYS_SYS_TRIGGER_STOP_MASKB;    
        case SYS_TRIGGER_STOPB:
            return NV_PERF_PMASYS_SYS_TRIGGER_STOPB;      
        case GPC_TRIGGER_STOPB:
            return NV_PERF_PMASYS_GPC_TRIGGER_STOPB;
        case FBP_TRIGGER_STOPB:
            return NV_PERF_PMASYS_FBP_TRIGGER_STOPB;                    
        case GPC_TRIGGER_STARTB:
            return NV_PERF_PMASYS_GPC_TRIGGER_STARTB;
        case FBP_TRIGGER_STARTB:
            return NV_PERF_PMASYS_FBP_TRIGGER_STARTB;    
        case SYS_TRIGGER_STARTB:
            return NV_PERF_PMASYS_SYS_TRIGGER_STARTB;
        case FBP_TRIGGER_STOP_MASK:
            return NV_PERF_PMASYS_FBP_TRIGGER_STOP_MASK;
        case GPC_TRIGGER_CONFIG_MIXED_MODE:
            return NV_PERF_PMASYS_GPC_TRIGGER_CONFIG_MIXED_MODE;
        case SYS_TRIGGER_CONFIG_MIXED_MODE:
            return NV_PERF_PMASYS_SYS_TRIGGER_CONFIG_MIXED_MODE;
        case FBP_TRIGGER_CONFIG_MIXED_MODE:
            return NV_PERF_PMASYS_FBP_TRIGGER_CONFIG_MIXED_MODE;
        case GPC_TRIGGER_CONFIG_MIXED_MODEB:
            return NV_PERF_PMASYS_GPC_TRIGGER_CONFIG_MIXED_MODEB;
        case SYS_TRIGGER_CONFIG_MIXED_MODEB:
            return NV_PERF_PMASYS_SYS_TRIGGER_CONFIG_MIXED_MODEB;
        case FBP_TRIGGER_CONFIG_MIXED_MODEB:
            return NV_PERF_PMASYS_FBP_TRIGGER_CONFIG_MIXED_MODEB;
        case PMA_PULSE_TIMEBASESET:
            return NV_PERF_PMASYS_PULSE_TIMEBASESET;
        case PMA_PULSE_TIMEBASECNT:
            return NV_PERF_PMASYS_PULSE_TIMEBASECNT;
        case CG2_SLCG:
            return getRouterRegisterAddress(CG2_SLCG,domain, chipletInfo);
        case ENGINE_STATUS: 
            return NV_PERF_PMMSYS_ENGINESTATUS(domain_index) + offset;
        case ROUTER_GLOBAL_CNTRL:
            return getRouterRegisterAddress(ROUTER_GLOBAL_CNTRL,domain, chipletInfo);
        case ROUTER_ENGINESTATUS:
            return getRouterRegisterAddress(ROUTER_ENGINESTATUS,domain, chipletInfo);
        case PMACONTROL:
            return NV_PERF_PMASYS_CHANNEL_CONTROL(0);    // Bug 200430422
        case PMACONTROLGLOBAL:
            return NV_PERF_PMASYS_CONTROL;
        case CONTROLB:
            return NV_PERF_PMMSYS_CONTROLB(domain_index)+offset;
        case PMA_ENGINESTATUS:
            return NV_PERF_PMASYS_ENGINESTATUS;
        case TOTAL_TRIG_RCV:
            return NV_PERF_PMMSYS_TOTAL_TRIG_RCV(domain_index) + offset;
        case PMAUSERCONTROL:
            return NV_PERF_PMASYS_CHANNEL_CONTROL_USER(0);
        case PMACTXSW:
            return NV_PERF_PMASYS_CTXSW_CONFIG_SECURE(0);
        case PMACONTROL_TRIGGER:
            return NV_PERF_PMASYS_TRIGGER_CONFIG_USER(0); 
        case PMACONTROL_CHANNEL:
            return NV_PERF_PMASYS_CHANNEL_CONFIG_SECURE(0);
        case FLAG_BIT_TIMER:
            return NV_PERF_PMMSYS_FLAG_BIT_TIMER(domain_index) + offset;
        case FT_INPUTSEL:
            return NV_PERF_PMMSYS_FT0_INPUTSEL(domain_index) + offset;
        case CNTR_INC:
            return NV_PERF_PMMSYS_CNTR0_INC(domain_index) + offset;
        case TRIG0_SKEW:
            return NV_PERF_PMMSYS_WBSKEW0(domain_index)+offset;
        case TRIG1_SKEW:
            return NV_PERF_PMMSYS_WBSKEW0(domain_index)+offset;
        case EVENT_SKEW:
            return NV_PERF_PMMSYS_WBSKEW1(domain_index)+offset;
        case SAMPLE_SKEW:
            return NV_PERF_PMMSYS_WBSKEW1(domain_index)+offset;
        case PMMSYSROUTER_CG2:
            return NV_PERF_PMMSYSROUTER_CG2;
        case PMMFBPROUTER_CG2:
            return NV_PERF_PMMFBPROUTER_CG2;
        case PMMGPCROUTER_CG2:
            return NV_PERF_PMMGPCROUTER_CG2;
        case PMASYS_CG2:
            return NV_PERF_PMASYS_CG2;
        case PMMFBP_FBPSROUTER_GLOBAL_CNTRL:
            return NV_PERF_PMMFBP_FBPSROUTER_GLOBAL_CNTRL;
        case PMMGPC_GPCSROUTER_GLOBAL_CNTRL:
            return NV_PERF_PMMGPC_GPCSROUTER_GLOBAL_CNTRL;
        case PMMSYSROUTER_GLOBAL_CNTRL:
            return NV_PERF_PMMSYSROUTER_GLOBAL_CNTRL;
        case PMMSYSROUTER_HS_CONFIG:
            return NV_PERF_PMMSYSROUTER_HS_CONFIG;
        case PMMGPC_GPCSROUTER_HS_CONFIG:
            return NV_PERF_PMMGPC_GPCSROUTER_HS_CONFIG;
        case PMMGPC_GPCROUTER_HS_CONFIG:
            return NV_PERF_PMMGPC_GPC0ROUTER_HS_CONFIG + offset;
        case PMMFBP_FBPSROUTER_HS_CONFIG:
            return NV_PERF_PMMFBP_FBPSROUTER_HS_CONFIG;
        case PMMFBP_FBPROUTER_HS_CONFIG:
            return NV_PERF_PMMFBP_FBP0ROUTER_HS_CONFIG + offset;
        case PMMGPC_GPC0ROUTER_ENGINESTATUS:
            return NV_PERF_PMMGPC_GPC0ROUTER_ENGINESTATUS;
        case PMMGPC_GPC1ROUTER_ENGINESTATUS:
            return NV_PERF_PMMGPC_GPC1ROUTER_ENGINESTATUS;
        case PMASYS_ENGINESTATUS:
            return NV_PERF_PMASYS_ENGINESTATUS;
        case PMASYS_MEM_BYTES:
            return NV_PERF_PMASYS_CHANNEL_MEM_BYTES(0);
        case PMASYS_MEM_BUMP:
            return NV_PERF_PMASYS_CHANNEL_MEM_BUMP(0);
        case CONTROLC:
            return NV_PERF_PMMSYS_CONTROLC(domain_index)+offset;
        case CONTROLREG:
            return NV_PERF_PMASYS_CONTROLREG;
        case PMA_RECORD_TOTAL_TRIGGERCNT:
            return NV_PERF_PMASYS_RECORD_TOTAL_TRIGGERCNT;
        default:
            std::cout<<"Couldn't find register address for " << RegisterID << endl; \
    };
    exit(1);
}


#define CREATEROUTERREGVALSWITCHSTATEMENT(d)  if(regprefix == #d) \
{ \
    switch(regval){ \
        GETPMVAL(d,GLOBAL_CNTRL,_HOLD_MODEC,_TRUE); \
        GETPMVAL(d,GLOBAL_CNTRL,_HOLD_TIMEBASES,_TRUE); \
        GETPMVAL(d,GLOBAL_CNTRL,_HOLD_ALL_COUNTERS,_TRUE); \
        GETPMVAL(d,ENGINESTATUS,_STATUS,_EMPTY); \
        default: \
                 std::cout<<"Couldn't find router regval for " << regval<<endl; \
    }; \
}

#define CREATEROUTERREGMASKSWITCHSTATEMENT(d) if(regprefix == #d) \
{ \
    switch(regval){ \
        GETPMMASK(d,ENGINESTATUS,_STATUS); \
        GETPMMASK(d,GLOBAL_CNTRL,_HOLD_MODEC); \
        GETPMMASK(d,GLOBAL_CNTRL,_HOLD_TIMEBASES); \
        default: \
                 std::cout<<"Couldn't find router regmask for " << regval<<endl; \
    }; \
}

#define CREATEPMREGMASKSWITCHSTATEMENT(d) if(regprefix == #d) \
{ \
    switch(regval){ \
        GETPMMASK(d,ENGINESTATUS,_STATUS); \
        GETPMMASK(d,ENGINESTATUS,_ENABLE); \
        default: \
                 std::cout<<"Couldn't find PMM regmask for " << regval<<endl; \
    }; \
}

UINT32 GA100ChipManager::getPMRegisterValue(const std::string &domain, PMREGISTER regval,const bool isRouter) const
{
    string regprefix;
    if(m_prog->GetPerfMon(domain) == NULL) //programming guide is not passed, this could be SMPC only flow 
    {
        regprefix = "NV_PERF_PMMGPC_";
    }
    else
        regprefix = m_prog->GetPerfMon(domain)->getStringVariable("regprefix");
    if(isRouter)
    {
        regprefix.erase(regprefix.size()-1,1); //remove last character
        regprefix.append("ROUTER_");
    }

    CREATEREGVALSWITCHSTATEMENT(NV_PERF_PMMSYS_);
    CREATEREGVALSWITCHSTATEMENT(NV_PERF_PMMFBP_);
    CREATEREGVALSWITCHSTATEMENT(NV_PERF_PMMGPC_);
    CREATEROUTERREGVALSWITCHSTATEMENT(NV_PERF_PMMSYSROUTER_);
    CREATEROUTERREGVALSWITCHSTATEMENT(NV_PERF_PMMFBPROUTER_);
    CREATEROUTERREGVALSWITCHSTATEMENT(NV_PERF_PMMGPCROUTER_);

    std::cout<<"******* ERROR: GA100ChipManager::getPMRegisterValue could not parse domain="<<domain<<", regval="<<regval<<endl;
    exit(1);
}

UINT32 GA100ChipManager::getPMRegisterMask(const std::string &domain, PMREGISTER regval,const bool isRouter) const
{
    string regprefix = m_prog->GetPerfMon(domain)->getStringVariable("regprefix");
    if(isRouter)
    {
        regprefix.erase(regprefix.size()-1,1); //remove last character
        regprefix.append("ROUTER_");
    }

    CREATEPMREGMASKSWITCHSTATEMENT(NV_PERF_PMMSYS_);
    CREATEPMREGMASKSWITCHSTATEMENT(NV_PERF_PMMFBP_);
    CREATEPMREGMASKSWITCHSTATEMENT(NV_PERF_PMMGPC_);

    CREATEROUTERREGMASKSWITCHSTATEMENT(NV_PERF_PMMSYSROUTER_);
    CREATEROUTERREGMASKSWITCHSTATEMENT(NV_PERF_PMMFBPROUTER_);
    CREATEROUTERREGMASKSWITCHSTATEMENT(NV_PERF_PMMGPCROUTER_);

    std::cout<<"******* ERROR: GA100ChipManager::getPMRegisterMask regval="<<regval<<endl;
    exit(1);
}


template<class T>
void GA100ChipManager::setUpRouter(T exp) {

	if (!IsSkipSLCGEnabled()) {
		UINT32 cg2_slcg_disable = 0;
		if (m_config->getChipEnum() >= PMCS_CHIP_GA102) {
			cg2_slcg_disable |= getPMRegisterValue("gpc0", CG2_SLCG_ROUTER_DISABLED, true); //true for router
			cg2_slcg_disable |= getPMRegisterValue("gpc0", CG2_SLCG_PERFMON_DISABLED, true);
		}

		exp->AddPMCommand(pm_command("HOLD_CAPTURE_CG2_SLCG_DISABLED_SYS", pm_set, getPMRegisterAddress("router", PMMSYSROUTER_CG2, 0), 0xffffffff, cg2_slcg_disable));
		exp->AddPMCommand(pm_command("HOLD_CAPTURE_CG2_SLCG_DISABLED_FBP", pm_set, getPMRegisterAddress("router", PMMFBPROUTER_CG2, 0), 0xffffffff, cg2_slcg_disable));
		exp->AddPMCommand(pm_command("HOLD_CAPTURE_CG2_SLCG_DISABLED_GPC", pm_set, getPMRegisterAddress("router", PMMGPCROUTER_CG2, 0), 0xffffffff, cg2_slcg_disable));


		UINT32 pma_cg2_slcg_disable = 0;
		if (m_config->getChipEnum() >= PMCS_CHIP_GA102)
			pma_cg2_slcg_disable = getPMARegisterValue(CG2_SLCG_DISABLED);
		exp->AddPMCommand(pm_command("HOLD_CAPTURE_PMA_CG2", pm_set, getPMRegisterAddress("pma", PMASYS_CG2, 0), 0xffffffff, pma_cg2_slcg_disable));
	}

    UINT32 holdCtrl = 0;
    UINT32 sysrouterCtrl = 0x000, fbprouterCtrl = 0x000, gpcrouterCtrl = 0x000;
    UINT32 routerMask = 0x113;
    if (IsHsEnabled()) {

        UINT32 totalCredit = m_config->getChipletCount("pma_fifo_depth");
        UINT32 creditPerRouter = 0;
        //User defined credir per router
        if (GetHsCreditPerRouter()) {
            creditPerRouter = GetHsCreditPerRouter();
        }
        //Router per credit calculation using FS config if available
        else if (GetTotalActiveRouter()) {
            creditPerRouter = totalCredit/GetTotalActiveRouter();
        }
        //Router per credit calculation using default config.
        else {
            UINT32 routerCount = (IsHsEnabled("gpc") || IsHsEnabled("all")) ? m_config->getChipletCount("gpc"): 0;
            routerCount += (IsHsEnabled("fbp") || IsHsEnabled("all")) ? m_config->getChipletCount("fbp") : 0;
            routerCount += (IsHsEnabled("sys") || IsHsEnabled("all")) ? m_config->getChipletCount("sys") :0;
            
            if (routerCount) {
                creditPerRouter = totalCredit / routerCount;
            }
        }
        if (creditPerRouter) {
            if (IsHsEnabled("sys") || IsHsEnabled("all")) {
                exp->AddPMCommand(pm_command("START_CAPTURE_SYSROUTER_HS_CONFIG", pm_set, getPMRegisterAddress("router", PMMSYSROUTER_HS_CONFIG, 0), 0x1ff, creditPerRouter));
                sysrouterCtrl = 0x100;
            }
            if (IsHsEnabled("gpc") || IsHsEnabled("all")) {
                //exp->AddPMCommand(pm_command("START_CAPTURE_GPC_GPCSROUTER_HS_CONFIG", pm_set, getPMRegisterAddress("router", PMMGPC_GPCSROUTER_HS_CONFIG, 0), 0x1ff, creditPerRouter));
                for (unsigned i = 0; i < m_config->getChipletCount("gpc"); i++) {
                    if (s_fsConfig->isUsed() && !s_fsConfig->isValid("gpc0", i, 0)) continue;
                    exp->AddPMCommand(pm_command("START_CAPTURE_GPCROUTER_HS_CONFIG", pm_set, getPMRegisterAddress("router", PMMGPC_GPCROUTER_HS_CONFIG, i), 0x1ff, creditPerRouter));
                }
                gpcrouterCtrl = 0x100;
            }
            if (IsHsEnabled("fbp") || IsHsEnabled("all")) {
                //exp->AddPMCommand(pm_command("START_CAPTURE_FBP_FBPSROUTER_HS_CONFIG", pm_set, getPMRegisterAddress("router", PMMFBP_FBPSROUTER_HS_CONFIG, 0), 0x1ff, creditPerRouter));
                for (unsigned i = 0; i < m_config->getChipletCount("fbp"); i++) {
                    if (s_fsConfig->isUsed() && !s_fsConfig->isValid("fbp0", i, 0)) continue;
                    exp->AddPMCommand(pm_command("START_CAPTURE_FBPROUTER_HS_CONFIG", pm_set, getPMRegisterAddress("router", PMMFBP_FBPROUTER_HS_CONFIG, i), 0x1ff, creditPerRouter));
                }
                fbprouterCtrl = 0x100;
            }
        }
    }
   
    holdCtrl =  getPMRegisterValue("gpc0", GLOBAL_CNTRL_HOLD_MODEC_TRUE, true)  //HOLD_MODEC
        | getPMRegisterValue("gpc0", GLOBAL_CNTRL_HOLD_TIMEBASES_TRUE, true); //HOLD_TIMEBASES
    if(s_pmm_hold_all_counters){
        holdCtrl |= getPMRegisterValue("gpc0",GLOBAL_CNTRL_HOLD_ALL_COUNTERS_TRUE, true);    //HOLD ALL_COUNTERS
    }

    UINT32 gpcrouterHoldCtrl = gpcrouterCtrl | holdCtrl;
    UINT32 fbprouterHoldCtrl = fbprouterCtrl | holdCtrl;
    UINT32 sysrouterHoldCtrl = sysrouterCtrl | holdCtrl;

    //holdCtrl = 0x11; //HOLD MODEC and TIMEBASES
    //if(s_pmm_hold_all_counters){
    //    holdCtrl |= 0x2;    //HOLD ALL_COUNTERS  
    //}

    exp->AddPMCommand(pm_command("HOLD_CAPTURE_ROUTER_GLOBAL_CNTRL_FBPS", pm_set, getPMRegisterAddress("router", PMMFBP_FBPSROUTER_GLOBAL_CNTRL, 0), routerMask, gpcrouterHoldCtrl)); //HOLD MODEC and TIMEBASES
    exp->AddPMCommand(pm_command("HOLD_CAPTURE_ROUTER_GLOBAL_CNTRL_GPCS", pm_set, getPMRegisterAddress("router", PMMGPC_GPCSROUTER_GLOBAL_CNTRL, 0), routerMask, fbprouterHoldCtrl)); //HOLD MODEC and TIMEBASES
    exp->AddPMCommand(pm_command("HOLD_CAPTURE_ROUTER_GLOBAL_CNTRL_SYS", pm_set, getPMRegisterAddress("router", PMMSYSROUTER_GLOBAL_CNTRL, 0), routerMask, sysrouterHoldCtrl)); //HOLD MODEC and TIMEBASES
    exp->AddPMCommand(pm_command("START_CAPTURE_ROUTER_GLOBAL_CNTRL_FBPS", pm_set, getPMRegisterAddress("router", PMMFBP_FBPSROUTER_GLOBAL_CNTRL, 0), routerMask, fbprouterCtrl));
    exp->AddPMCommand(pm_command("START_CAPTURE_ROUTER_GLOBAL_CNTRL_GPCS", pm_set, getPMRegisterAddress("router", PMMGPC_GPCSROUTER_GLOBAL_CNTRL, 0), routerMask, gpcrouterCtrl));
    exp->AddPMCommand(pm_command("START_CAPTURE_ROUTER_GLOBAL_CNTRL_SYS", pm_set, getPMRegisterAddress("router", PMMSYSROUTER_GLOBAL_CNTRL, 0), routerMask, sysrouterCtrl));

}


void GA100ChipManager::SetUpPMAControl(Experiment *firstExp, SMPCExperiment *firstSmpcExp, Experiment *lastExp, SMPCExperiment* lastSmpcExp, bool isTemporal)
{
    UINT32 pmaControlBasic = 0, pmaControl = 0, pmaChannelControl = 0, pmaCtxsw = 0, pmaTrigger = 0, pmaChannel = 0;// Hard coded
    UINT32 legacy_mode = 0;
    bool add_legacy_mode_reg = true;
    ConfigManager* config_mgr = ConfigManager::getInstance();
    if(!config_mgr->isADAChip(m_config->getChipEnum()) && m_config->getChipEnum() >= PMCS_CHIP_GH100)
    {
        add_legacy_mode_reg = false;
        s_use_new_pma_reg = true;  //overriding the option
    }
    if(isTemporal)
    {
        if(add_legacy_mode_reg) {
            if (s_use_new_pma_reg) {
                legacy_mode = getPMARegisterValue(CONTROLREG_LEGACY_MODE_DISABLE);
            }
            else {
                legacy_mode = getPMARegisterValue(CONTROLREG_LEGACY_MODE_ENABLE);
            }
        }

        if(!s_use_new_pma_reg){
            pmaControlBasic |= getPMARegisterValue(CHANNEL_CONTROL_STREAM_ENABLE);
            pmaControlBasic |= getPMARegisterValue(CHANNEL_CONTROL_PMACTXSW_MODE_DISABLE);
            pmaControlBasic |= getPMARegisterValue(CHANNEL_CONTROL_MEMBUF_CLEAR_STATUS_DOIT);
            if (firstSmpcExp)
            {
                if(add_legacy_mode_reg)
                    firstSmpcExp->AddPMCommand(CREATESMPCCOMMAND("CONTROLREG", CONTROLREG, set, 0xffffffff, legacy_mode));
                firstSmpcExp->AddPMCommand(CREATESMPCCOMMAND("PMAPULSE_STOP", PMACONTROL, readback_write, 0xffffffff, pmaControlBasic));
            }
            else if (firstExp)
            {
                if(add_legacy_mode_reg)
                    firstExp->AddPMCommand(CREATEPMCOMMAND("CONTROLREG", CONTROLREG, set, *firstExp, 0xffffffff, legacy_mode));
                firstExp->AddPMCommand(CREATEPMCOMMAND("PMAPULSE_STOP", PMACONTROL, readback_write, *firstExp, 0xffffffff, pmaControlBasic));
            }
        }
        else
        {
            pmaControlBasic |= getPMARegisterValue(CHANNEL_CONTROL_USER_STREAM_ENABLE);
            pmaControlBasic |= getPMARegisterValue(CHANNEL_CONTROL_USER_MEMBUF_CLEAR_STATUS_DOIT);
            if(config_mgr->isADAChip(m_config->getChipEnum()) || m_config->getChipEnum() < PMCS_CHIP_GH100)
                pmaCtxsw |= getPMARegisterValue(CTXSW_CONFIG_SECURE_PMACTXSW_MODE_DISABLE);
            if (firstSmpcExp)
            {   
                if(add_legacy_mode_reg)
                    firstSmpcExp->AddPMCommand(CREATESMPCCOMMAND("CONTROLREG", CONTROLREG, set, 0xffffffff, legacy_mode));
                if(m_config->getChipEnum() > PMCS_CHIP_GA102)
                    firstSmpcExp->AddPMCommand(CREATESMPCCOMMAND("PMAPULSE_STOP", PMACONTROL_TRIGGER, set, 0x1, 0));
                else
                    firstSmpcExp->AddPMCommand(CREATESMPCCOMMAND("PMAPULSE_STOP", PMACONTROL_TRIGGER, readback_write, 0xffffffff, 0));
            }
            else if (firstExp)
            {
                if(add_legacy_mode_reg)
                    firstExp->AddPMCommand(CREATEPMCOMMAND("CONTROLREG", CONTROLREG, set, *firstExp, 0xffffffff, legacy_mode));
                if(m_config->getChipEnum() > PMCS_CHIP_GA102)
                    firstExp->AddPMCommand(CREATEPMCOMMAND("PMAPULSE_STOP", PMACONTROL_TRIGGER, set, *firstExp, 0x1, 0));
                else
                    firstExp->AddPMCommand(CREATEPMCOMMAND("PMAPULSE_STOP", PMACONTROL_TRIGGER, readback_write, *firstExp, 0xffffffff, 0));
            }
        }
        
    }

    pmaChannelControl |= pmaControlBasic;
    if (GetPmapulseEnable())
    {   
        if(!s_use_new_pma_reg)
            pmaControl |= getPMARegisterValue(CONTROL_PMA_PULSE_ENABLE_ENABLE);
        else
            pmaTrigger |= getPMARegisterValue(TRIGGER_CONFIG_USER_PMA_PULSE_ENABLE);

        if (m_config->getChipEnum() >= PMCS_CHIP_GA102) {
            if (s_use_new_pma_reg && IsFixedFreqPMAPulseEn())
                pmaTrigger |= getPMARegisterValue(TRIGGER_CONFIG_USER_PMA_PULSE_SOURCE_REFCLK);
        }

        if (lastSmpcExp)
            lastSmpcExp->AddPMCommand(CREATESMPCCOMMAND("PMA_PULSE_TIMEBASECNT", PMA_PULSE_TIMEBASECNT, set, 0xffffffff, 0)); //set TIMEBASECNT to zero. bug  http://nvbugs/200291003/58
        else if (lastExp)
            lastExp->AddPMCommand(CREATEPMCOMMAND("PMA_PULSE_TIMEBASECNT", PMA_PULSE_TIMEBASECNT, set, *lastExp, 0xffffffff, 0));

        if (!GetPmapulseWindowInsideEnable()){
            if(!s_use_new_pma_reg)
                pmaControl |= getPMARegisterValue(CONTROL_PMA_PULSE_WINDOW_FREERUN);
            else
                pmaTrigger |= getPMARegisterValue(TRIGGER_CONFIG_USER_PMA_PULSE_WINDOW_FREERUN);
        }
        if (lastSmpcExp)
            lastSmpcExp->AddPMCommand(CREATESMPCCOMMAND("PMA_PULSE_TIMEBASESET", PMA_PULSE_TIMEBASESET, set, 0xffffffff, GetPmapulseFreq()));
        else if (lastExp)
            lastExp->AddPMCommand(CREATEPMCOMMAND("PMA_PULSE_TIMEBASESET", PMA_PULSE_TIMEBASESET, set, *lastExp, 0xffffffff, GetPmapulseFreq()));
    }

    if (GetPmaRecordEnable())
    {
        if(!s_use_new_pma_reg)
            pmaChannelControl |= getPMARegisterValue(CHANNEL_CONTROL_PMA_RECORD_STREAM_ENABLE);
        else
            pmaTrigger |= getPMARegisterValue(TRIGGER_CONFIG_USER_RECORD_STREAM_ENABLE);

        if(s_use_new_pma_reg) {
             if (!config_mgr->isADAChip(m_config->getChipEnum()) && m_config->getChipEnum() >= PMCS_CHIP_GH100) {
                 pmaChannel |= getPMARegisterValue(CHANNEL_CONFIG_SECURE_PMA_RECORD_STREAM_ENABLE);
             }
        }

        if (GetPmaRecordEngine() == -1)
        {
            if(!s_use_new_pma_reg)
                pmaControl |= getPMARegisterValue(CONTROL_PMA_RECORD_TRIGGER_SELECT_GR);
            else
                pmaChannel |= getPMARegisterValue(CHANNEL_CONFIG_SECURE_PMA_RECORD_TRIGGER_SELECT_GR);
        }
        else {
            //#define NV_PERF_PMA_CONTROL_PMA_RECORD_TRIGGER_SELECT                  13:9 /* RWEUF */
            int shift = 0;
            if(!s_use_new_pma_reg){
                shift = getPMARegisterValue(CONTROL_PMA_RECORD_TRIGGER_SELECT);
                pmaControl |= GetPmaRecordEngine() << shift;
            }
            else{
                shift = getPMARegisterValue(CHANNEL_CONFIG_SECURE_PMA_RECORD_TRIGGER_SELECT);
                pmaChannel |= GetPmaRecordEngine() << shift;
            }

        }

        if (GetPmaRecordPulseCounterPeriod() != -1)
        {
            int period = GetPmaRecordPulseCounterPeriod();
            int shift = 0;
            if(!s_use_new_pma_reg) 
                shift = getPMARegisterValue(CONTROL_PMA_RECORD_PMA_PULSE_CNTR);
            else 
                shift = getPMARegisterValue(TRIGGER_CONFIG_USER_PMA_PULSE_CNTR);
            switch (period)
            {
            case 1:
                if(!s_use_new_pma_reg)
                    pmaControl |= NV_PERF_PMASYS_CONTROL_PMA_RECORD_PMA_PULSE_CNTR_ONE << shift;
                else
                    pmaTrigger |= NV_PERF_PMASYS_TRIGGER_CONFIG_USER_PMA_PULSE_CNTR_ONE << shift;
                break;
            case 8:
                if(!s_use_new_pma_reg)
                    pmaControl |= NV_PERF_PMASYS_CONTROL_PMA_RECORD_PMA_PULSE_CNTR_EIGHT << shift;
                else               
                    pmaTrigger |= NV_PERF_PMASYS_TRIGGER_CONFIG_USER_PMA_PULSE_CNTR_EIGHT << shift;
                break;
            case 16:
                if(!s_use_new_pma_reg)
                    pmaControl |= NV_PERF_PMASYS_CONTROL_PMA_RECORD_PMA_PULSE_CNTR_SIXTEEN << shift;
                else              
                    pmaTrigger |= NV_PERF_PMASYS_TRIGGER_CONFIG_USER_PMA_PULSE_CNTR_SIXTEEN << shift;
                break;
            case 32:
                if(!s_use_new_pma_reg)
                    pmaControl |= NV_PERF_PMASYS_CONTROL_PMA_RECORD_PMA_PULSE_CNTR_THIRTYTWO << shift;
                else             
                    pmaTrigger |= NV_PERF_PMASYS_TRIGGER_CONFIG_USER_PMA_PULSE_CNTR_THIRTYTWO << shift;
                break;
            default:
                printf("Error: PMA Record pulse cntr period can not have value = %d\n", period);
                break;
            }
        }
    }
    
    if (!s_use_new_pma_reg)
    {
        if(pmaControl){
            if (lastSmpcExp)
                lastSmpcExp->AddPMCommand(CREATESMPCCOMMAND("PMACONTROLGLOBAL", PMACONTROLGLOBAL, set, 0xffffffff, pmaControl));
            else if (lastExp)
                lastExp->AddPMCommand(CREATEPMCOMMAND("PMACONTROLGLOBAL", PMACONTROLGLOBAL, set, *lastExp, 0xffffffff, pmaControl));
        }
    }
    else{
        if(pmaTrigger)
        { 
            if (lastSmpcExp){
                lastSmpcExp->AddPMCommand(CREATESMPCCOMMAND("PMACONTROL_TRIGGER", PMACONTROL_TRIGGER, set, 0xffffffff, pmaTrigger));
            }
            else if (lastExp){
                lastExp->AddPMCommand(CREATEPMCOMMAND("PMACONTROL_TRIGGER", PMACONTROL_TRIGGER, set, *lastExp, 0xffffffff, pmaTrigger));
            }
        }
        if(pmaChannel ||(GetPmaRecordEngine() == 0)) //For pma_record_engine 0 we should set "PMACONTROL_CHANNEL" register otherwise it will set to default value GR engine
        {
            if (lastSmpcExp){
                lastSmpcExp->AddPMCommand(CREATESMPCCOMMAND("PMACONTROL_CHANNEL", PMACONTROL_CHANNEL, set, 0xffffffff, pmaChannel));
            }
            else if (lastExp){
                lastExp->AddPMCommand(CREATEPMCOMMAND("PMACONTROL_CHANNEL", PMACONTROL_CHANNEL, set, *lastExp, 0xffffffff, pmaChannel));
            }    
        }
    }
   
    if (GetPmaRecordEnable())
    {
        if (lastSmpcExp) {
            lastSmpcExp->AddPMCommand(CREATESMPCCOMMAND("PMA_TOTAL_TRIG_RCV", PMA_RECORD_TOTAL_TRIGGERCNT, set, 0xffffffff, 0));
        }
        else if (lastExp) {
            lastExp->AddPMCommand(CREATEPMCOMMAND("PMA_TOTAL_TRIG_RCV", PMA_RECORD_TOTAL_TRIGGERCNT, set, *lastExp, 0xffffffff, 0));
        }
    }

    if(!s_use_new_pma_reg){
        if (pmaChannelControl){
            if (lastSmpcExp)
                lastSmpcExp->AddPMCommand(CREATESMPCCOMMAND("PMACONTROL", PMACONTROL, set, 0xffffffff, pmaChannelControl));
            else if (lastExp)
                lastExp->AddPMCommand(CREATEPMCOMMAND("PMACONTROL", PMACONTROL, set, *lastExp, 0xffffffff, pmaChannelControl));
        }
    }
    else{
        if (pmaControlBasic){
            if (lastSmpcExp){
                if(config_mgr->isADAChip(m_config->getChipEnum()) || m_config->getChipEnum() < PMCS_CHIP_GH100)
                    lastSmpcExp->AddPMCommand(CREATESMPCCOMMAND("PMACONTROL_CTXSW", PMACTXSW, set, 0xffffffff, pmaCtxsw));
                lastSmpcExp->AddPMCommand(CREATESMPCCOMMAND("PMACONTROL", PMAUSERCONTROL, set, 0xffffffff, pmaControlBasic));
            }
            else if (lastExp){
                if(config_mgr->isADAChip(m_config->getChipEnum()) || m_config->getChipEnum() < PMCS_CHIP_GH100)
                    lastExp->AddPMCommand(CREATEPMCOMMAND("PMACONTROL_CTXSW", PMACTXSW, set, *lastExp, 0xffffffff, pmaCtxsw));
                lastExp->AddPMCommand(CREATEPMCOMMAND("PMACONTROL", PMAUSERCONTROL, set, *lastExp, 0xffffffff, pmaControlBasic));
            }
        }
    }
    assert(lastSmpcExp!= NULL || lastExp!=NULL);
    if(m_format == PMCS_OUTPUT_TYPE_CUDA_CYCLESTATS || IsPerfalyzeStreamEnabled() || GetPmaInsertTrigger() || !s_primarychip.empty()) //for user_data mode use-case
    {
        vector<UINT32> PmaEnableValues = GetPmaEnableValues();
        assert(PmaEnableValues.size()==2);
        UINT32 PmaEnableValue = PmaEnableValues.at(0), PmaEnableValueB = PmaEnableValues.at(1);

        if(lastSmpcExp)
        {
            lastSmpcExp->AddPMCommand(CREATESMPCCOMMAND("NV_PERF_PMASYS_GPC_TRIGGER_START_MASK",GPC_TRIGGER_START_MASK,set_global,0xffffffff,PmaEnableValue));
            lastSmpcExp->AddPMCommand(CREATESMPCCOMMAND("NV_PERF_PMASYS_GPC_TRIGGER_START_MASKB",GPC_TRIGGER_START_MASKB,set_global,0xffffffff,PmaEnableValueB));
            lastSmpcExp->AddPMCommand(CREATESMPCCOMMAND("NV_PERF_PMASYS_GPC_TRIGGER_STOP_MASK",GPC_TRIGGER_STOP_MASK,set_global,0xffffffff,PmaEnableValue));
            lastSmpcExp->AddPMCommand(CREATESMPCCOMMAND("NV_PERF_PMASYS_GPC_TRIGGER_STOP_MASKB",GPC_TRIGGER_STOP_MASKB,set_global,0xffffffff,PmaEnableValueB));

            lastSmpcExp->AddPMCommand(CREATESMPCCOMMAND("NV_PERF_PMASYS_FBP_TRIGGER_START_MASK",FBP_TRIGGER_START_MASK,set_global,0xffffffff,PmaEnableValue));
            lastSmpcExp->AddPMCommand(CREATESMPCCOMMAND("NV_PERF_PMASYS_FBP_TRIGGER_START_MASKB",FBP_TRIGGER_START_MASKB,set_global,0xffffffff,PmaEnableValueB));
            lastSmpcExp->AddPMCommand(CREATESMPCCOMMAND("NV_PERF_PMASYS_FBP_TRIGGER_STOP_MASK",FBP_TRIGGER_STOP_MASK,set_global,0xffffffff,PmaEnableValue));
            lastSmpcExp->AddPMCommand(CREATESMPCCOMMAND("NV_PERF_PMASYS_FBP_TRIGGER_STOP_MASKB",FBP_TRIGGER_STOP_MASKB,set_global,0xffffffff,PmaEnableValueB));

            lastSmpcExp->AddPMCommand(CREATESMPCCOMMAND("NV_PERF_PMASYS_SYS_TRIGGER_START_MASK",SYS_TRIGGER_START_MASK,set_global,0xffffffff,PmaEnableValue));
            lastSmpcExp->AddPMCommand(CREATESMPCCOMMAND("NV_PERF_PMASYS_SYS_TRIGGER_START_MASKB",SYS_TRIGGER_START_MASKB,set_global,0xffffffff,PmaEnableValueB));
            lastSmpcExp->AddPMCommand(CREATESMPCCOMMAND("NV_PERF_PMASYS_SYS_TRIGGER_STOP_MASK",SYS_TRIGGER_STOP_MASK,set_global,0xffffffff,PmaEnableValue));
            lastSmpcExp->AddPMCommand(CREATESMPCCOMMAND("NV_PERF_PMASYS_SYS_TRIGGER_STOP_MASKB",SYS_TRIGGER_STOP_MASKB,set_global,0xffffffff,PmaEnableValueB));
        
            if(GetPmaInsertTrigger()) {
                lastSmpcExp->AddPMCommand(CREATESMPCCOMMAND("NV_PERF_PMASYS_GPC_TRIGGER_STARTB",GPC_TRIGGER_STARTB,set_global,0x80000000,0x80000000));
                lastSmpcExp->AddPMCommand(CREATESMPCCOMMAND("NV_PERF_PMASYS_FBP_TRIGGER_STARTB",FBP_TRIGGER_STARTB,set_global,0x80000000,0x80000000));
                lastSmpcExp->AddPMCommand(CREATESMPCCOMMAND("NV_PERF_PMASYS_SYS_TRIGGER_STARTB",SYS_TRIGGER_STARTB,set_global,0x80000000,0x80000000));
            }
        }

        if(GetPmaInsertTrigger() && firstSmpcExp)
        {
            firstSmpcExp->AddPMCommand(CREATESMPCCOMMAND("NV_PERF_PMASYS_GPC_TRIGGER_STOPB",GPC_TRIGGER_STOPB,readback_write,0x80000000,0x80000000));
            firstSmpcExp->AddPMCommand(CREATESMPCCOMMAND("NV_PERF_PMASYS_FBP_TRIGGER_STOPB",FBP_TRIGGER_STOPB,readback_write,0x80000000,0x80000000));
            firstSmpcExp->AddPMCommand(CREATESMPCCOMMAND("NV_PERF_PMASYS_SYS_TRIGGER_STOPB",SYS_TRIGGER_STOPB,readback_write,0x80000000,0x80000000));
        }

        if(firstExp)
        {
            lastExp->AddPMCommand(CREATEPMCOMMAND("NV_PERF_PMASYS_GPC_TRIGGER_START_MASK",GPC_TRIGGER_START_MASK,set_global,*lastExp,0xffffffff,PmaEnableValue));
            lastExp->AddPMCommand(CREATEPMCOMMAND("NV_PERF_PMASYS_GPC_TRIGGER_START_MASKB",GPC_TRIGGER_START_MASKB,set_global,*lastExp,0xffffffff,PmaEnableValueB));
            lastExp->AddPMCommand(CREATEPMCOMMAND("NV_PERF_PMASYS_GPC_TRIGGER_STOP_MASK",GPC_TRIGGER_STOP_MASK,set_global,*lastExp,0xffffffff,PmaEnableValue));
            lastExp->AddPMCommand(CREATEPMCOMMAND("NV_PERF_PMASYS_GPC_TRIGGER_STOP_MASKB",GPC_TRIGGER_STOP_MASKB,set_global,*lastExp,0xffffffff,PmaEnableValueB));
            
            lastExp->AddPMCommand(CREATEPMCOMMAND("NV_PERF_PMASYS_FBP_TRIGGER_START_MASK",FBP_TRIGGER_START_MASK,set_global,*lastExp,0xffffffff,PmaEnableValue));
            lastExp->AddPMCommand(CREATEPMCOMMAND("NV_PERF_PMASYS_FBP_TRIGGER_START_MASKB",FBP_TRIGGER_START_MASKB,set_global,*lastExp,0xffffffff,PmaEnableValueB));
            lastExp->AddPMCommand(CREATEPMCOMMAND("NV_PERF_PMASYS_FBP_TRIGGER_STOP_MASK",FBP_TRIGGER_STOP_MASK,set_global,*lastExp,0xffffffff,PmaEnableValue));
            lastExp->AddPMCommand(CREATEPMCOMMAND("NV_PERF_PMASYS_FBP_TRIGGER_STOP_MASKB",FBP_TRIGGER_STOP_MASKB,set_global,*lastExp,0xffffffff,PmaEnableValueB));
            
            lastExp->AddPMCommand(CREATEPMCOMMAND("NV_PERF_PMASYS_SYS_TRIGGER_START_MASK",SYS_TRIGGER_START_MASK,set_global,*lastExp,0xffffffff,PmaEnableValue));
            lastExp->AddPMCommand(CREATEPMCOMMAND("NV_PERF_PMASYS_SYS_TRIGGER_START_MASKB",SYS_TRIGGER_START_MASKB,set_global,*lastExp,0xffffffff,PmaEnableValueB));
            lastExp->AddPMCommand(CREATEPMCOMMAND("NV_PERF_PMASYS_SYS_TRIGGER_STOP_MASK",SYS_TRIGGER_STOP_MASK,set_global,*lastExp,0xffffffff,PmaEnableValue));
            lastExp->AddPMCommand(CREATEPMCOMMAND("NV_PERF_PMASYS_SYS_TRIGGER_STOP_MASKB",SYS_TRIGGER_STOP_MASKB,set_global,*lastExp,0xffffffff,PmaEnableValueB));

            if(GetPmaInsertTrigger()) {
                lastExp->AddPMCommand(CREATEPMCOMMAND("NV_PERF_PMASYS_GPC_TRIGGER_STARTB",GPC_TRIGGER_STARTB,set_global,*lastExp,0x80000000,0x80000000));
                lastExp->AddPMCommand(CREATEPMCOMMAND("NV_PERF_PMASYS_FBP_TRIGGER_STARTB",FBP_TRIGGER_STARTB,set_global,*lastExp,0x80000000,0x80000000));
                lastExp->AddPMCommand(CREATEPMCOMMAND("NV_PERF_PMASYS_SYS_TRIGGER_STARTB",SYS_TRIGGER_STARTB,set_global,*lastExp,0x80000000,0x80000000));
            }
        }

        if(GetPmaInsertTrigger() && firstExp)
        {
            firstExp->AddPMCommand(CREATEPMCOMMAND("NV_PERF_PMASYS_GPC_TRIGGER_STOPB",GPC_TRIGGER_STOPB,readback_write,*firstExp,0x80000000,0x80000000));
            firstExp->AddPMCommand(CREATEPMCOMMAND("NV_PERF_PMASYS_FBP_TRIGGER_STOPB",FBP_TRIGGER_STOPB,readback_write,*firstExp,0x80000000,0x80000000));
            firstExp->AddPMCommand(CREATEPMCOMMAND("NV_PERF_PMASYS_SYS_TRIGGER_STOPB",SYS_TRIGGER_STOPB,readback_write,*firstExp,0x80000000,0x80000000));
        }
   }

}

bool GA100ChipManager::SetUpPMAAndRouter(ExperimentGroup *expgroup)
{
    if (expgroup->GetNumExps() == 0 && expgroup->GetNumSmpcExps() == 0) return true;
    Experiment *firstExp = NULL, *lastExp = NULL;
    SMPCExperiment *firstSmpcExp = NULL, *lastSmpcExp = NULL;

    if (IsSmpcEnabled() && expgroup->GetNumSmpcExps()>0)
    {
        firstSmpcExp = expgroup->GetSmpcExperimentAt(0);
        lastSmpcExp = expgroup->GetSmpcExperimentAt(expgroup->GetNumSmpcExps() - 1);
    }

    if (IsHwpmEnabled() && (expgroup->GetNumExps()>0 || expgroup->hasHistogramExp()))
    {
        firstExp = expgroup->GetExperimentAt(0);
        lastExp = expgroup->GetExperimentAt(expgroup->GetNumExps() - 1);
    }

    if (IsSmpcEnabled() && expgroup->GetNumSmpcExps()>0 && IsHwpmEnabled() && expgroup->GetNumExps()>0)
    {
        lastSmpcExp = NULL;
        firstExp = NULL;
    }

    bool isTemporal = GetRunModeEOnly() || GetRunModeCOnly() || IsSmpcStreamoutEnabled() || expgroup->hasHistogramExp();

    if (isTemporal)
    {
        if (firstSmpcExp)
        {
            setUpRouter(firstSmpcExp);
        }
        else if (firstExp) {
            setUpRouter(firstExp);
        }
    }

    SetUpPMAControl(firstExp, firstSmpcExp, lastExp, lastSmpcExp, isTemporal);
    return true;
}

bool GA100ChipManager::isTemporalEnable() {
    return ((GetPmapulseEnable() || GetTpulseEnable()) && (GetRunModeCOnly() || GetRunModeEOnly() || GetRunMixMode()));
}

bool GA100ChipManager::SetRegisterWrites(Experiment& exp)
{
    if(exp.GetUsesGraphicsTrigger()){
        //Add NV_PGRAPH_PRI_FE_PERFMON_ENABLE for graphics experiments
        setPerfmonEnableWrite(true);
    }

    bool isTemporal = GetRunModeCOnly() || GetRunModeEOnly() || exp.GetMode() == PMCS_MODE_C_LATENCY_HISTOGRAM || exp.GetMode() == PMCS_MODE_C_PM_HISTOGRAM;
    bool isModeC = GetRunModeCOnly() || exp.GetMode() == PMCS_MODE_C_LATENCY_HISTOGRAM || exp.GetMode() == PMCS_MODE_C_PM_HISTOGRAM;

    if(!IsSkipSLCGEnabled() && !(isTemporal) ) {
			if (m_config->getChipEnum() < PMCS_CHIP_GA102)
            {
                if(m_config->getChipEnum() == PMCS_CHIP_LS10)
                    exp.AddPMCommand(CREATEPMCOMMAND("CG2_SLCG_DISABLE", CG2_SLCG, set, exp, 0xFFFFFFFF, 1));
                else
                    exp.AddPMCommand(CREATEPMCOMMAND("CG2_SLCG_DISABLE", CG2_SLCG, set, exp, 0xFFFFFFFF, 0));
            }
			else
			{
				UINT32 slcg_disable = getPMRegisterValue(exp.GetPhysicalDomainName(), CG2_SLCG_PERFMON_DISABLED, true); //true for router
				exp.AddPMCommand(CREATEPMCOMMAND("CG2_SLCG_DISABLE", CG2_SLCG, set, exp, 0xFFFFFFFF, slcg_disable));
			}
    }

   //PM_CTRL_ENABLE in creating issue in PI capture on GA102, Sigdump flow Bug 2819282  and Perfalyze  Bug 2847193 
   //Skipping the register till root cause identified 
    
   /*   if (m_format == PMCS_OUTPUT_TYPE_CUDA_CYCLESTATS && isTemporalEnable()) {
        if (exp.GetDomainName().find("gpctpca") == 0 || exp.GetDomainName().find("gpctpcb") == 0)
        {
            exp.AddPMCommand(pm_command("PM_CTRL_ENABLE", pm_set, NV_PGRAPH_PRI_GPCS_TPCS_SM_PM_CTRL, 0x808080, 0x808080));
        }
    }*/

    bool controlBActive = false;
    UINT32 controlB = 0, controlC = 0;
    string pdomainname = exp.GetPhysicalDomainName();
    
    if(s_event_lt_thresh && exp.GetMode() == PMCS_MODE_A ){
        controlB |= getPMRegisterValue(pdomainname, CONTROLB_DRIVE_DFD_TRIGGER_EVENT_LESS_THAN_THRESH_ENABLED);
        controlBActive = true;
    }
   
    if(m_enable_histogram){ 
        if(exp.GetMode() == PMCS_MODE_C_LATENCY_HISTOGRAM || exp.GetMode() == PMCS_MODE_C_PM_HISTOGRAM){ 
            controlB |= getPMRegisterValue(pdomainname, CONTROLB_HISTOGRAMMING_ENABLE);
            switch (exp.GetHistLinearBucketSize()){
                case 1:
                    controlB |= getPMRegisterValue(pdomainname, CONTROLB_HISTOGRAMMINGLINEARSIZE_1);    
                    break; 
                case 4:
                    controlB |= getPMRegisterValue(pdomainname, CONTROLB_HISTOGRAMMINGLINEARSIZE_4);    
                    break;
                case 8:
                    controlB |= getPMRegisterValue(pdomainname, CONTROLB_HISTOGRAMMINGLINEARSIZE_8);    
                    break;
                case 16:
                    controlB |= getPMRegisterValue(pdomainname, CONTROLB_HISTOGRAMMINGLINEARSIZE_16);    
                    break;
                case 32:
                    controlB |= getPMRegisterValue(pdomainname, CONTROLB_HISTOGRAMMINGLINEARSIZE_32);    
                    break;
                case 64:
                    controlB |= getPMRegisterValue(pdomainname, CONTROLB_HISTOGRAMMINGLINEARSIZE_64);    
                    break;
                case 128:
                    controlB |= getPMRegisterValue(pdomainname, CONTROLB_HISTOGRAMMINGLINEARSIZE_128);    
                    break;
                default: //Exponential Bucket  
                    controlB |= getPMRegisterValue(pdomainname, CONTROLB_HISTOGRAMMINGLINEARSIZE_OFF);    
                    break; 
            };
            if(exp.GetMode() == PMCS_MODE_C_LATENCY_HISTOGRAM)
                controlB |= getPMRegisterValue(pdomainname, CONTROLB_HISTOGRAMMINGMODE_LATENCY);
            else
                controlB |= getPMRegisterValue(pdomainname, CONTROLB_HISTOGRAMMINGMODE_ACCUMULATOR);

            if(exp.GetHistBucketOffset()) //Bucket Offset
                controlC |= exp.GetHistBucketOffset()<< getPMRegisterValue(pdomainname,CONTROLC_HISTOGRAMMINGBUCKETOFFSET);
            else
                controlC |= getPMRegisterValue(pdomainname, CONTROLC_HISTOGRAMMINGBUCKETOFFSET_VALX8);
            controlBActive = true;
        }
    }
    if (exp.GetMode() == PMCS_MODE_U) {
        controlB |= getPMRegisterValue(pdomainname, CONTROLB_MODEE_USERDATA_ENABLED);
        controlBActive = true;
    }
    
    if( GetPtimerEnable() && IsDomainPtimerEnabled(exp.GetFullDomainName()))
    {
        controlB |= getPMRegisterValue(pdomainname,CONTROLB_PTIMER_ENABLED);
        controlBActive = true;
    }

    if((s_cross_domain || s_dfd_trig_from_flag) && exp.GetSetFlag() != NULL && !exp.HasSsel3()){
        controlB |= getPMRegisterValue(pdomainname, CONTROLB_EXT_FLAG_BIT_ENABLE_TRUE);
        controlBActive = true;
    }
    if(IsDfdTrace())
    {
        if(GetTraceType() == TRACE_DFD_NORMAL )
        {
            controlB |= getPMRegisterValue(pdomainname, CONTROLB_DFDTRIGMODE_NORMAL);
        }
        else if( GetTraceType() == TRACE_DFD_BACKPRESSURE )
        {
            controlB |= getPMRegisterValue(pdomainname, CONTROLB_DFDTRIGMODE_BACKPRESSURE);
        }
        if(exp.GetSetFlag() != NULL )
        {
            if(s_dfd_trig_from_flag){
                controlB |= getPMRegisterValue(pdomainname, CONTROLB_DFD_FLAG_BIT_ENABLE_TRUE);
            }
        }
        controlBActive = true;
    }

    if(isModeC && GetPmmTrigRcvModeCEnable())
    {
        controlB |= getPMRegisterValue(pdomainname,CONTROLB_TRIGRCV_IN_MODEC_ENABLE);
        controlBActive = true;
    }

    if(isTemporal)
    {
        exp.AddPMCommand(CREATEPMCOMMAND("TOTAL_TRIG_RCV", TOTAL_TRIG_RCV, set, exp, 0xffffffff, 0)); // INIT with 0 , see bug 1960805

        if (GetPmmDropOverflowRecords())
        {
            controlB |= getPMRegisterValue(pdomainname, CONTROLB_DROP_OVERFLOW_RECORDS_ENABLE);
            controlBActive = true;
        }
    }

    if(GetDomainLocalTrigTypeMap().size()){
        map<string, string>& domain_trigType = GetDomainLocalTrigTypeMap();
        if(domain_trigType.find(pdomainname) != domain_trigType.end()){
            if(domain_trigType[pdomainname].compare("a") == 0 || domain_trigType[pdomainname].compare("both") == 0 )
                controlB |= getPMRegisterValue(pdomainname, CONTROLB_PMLOCALTRIGA_EN_ENABLE);
            if(domain_trigType[pdomainname].compare("b") == 0 || domain_trigType[pdomainname].compare("both") == 0)
                controlB |= getPMRegisterValue(pdomainname, CONTROLB_PMLOCALTRIGB_EN_ENABLE);
            controlBActive = true;
        }
    }
    if(GetDomainsForLocalTrigTpulseEnable().size())
    {
        set<string>& domainList = GetDomainsForLocalTrigTpulseEnable();
        if(domainList.find(pdomainname) != domainList.end()){
            controlB |= getPMRegisterValue(pdomainname, CONTROLB_PMLOCALTRIG_TPULSE_ENABLE);
            controlBActive = true;
        }
    }
          
    if(controlBActive)
        exp.AddPMCommand(CREATEPMCOMMAND("CONTROLB", CONTROLB, set, exp, 0xffffffff, controlB));
   
    if(controlC)
        exp.AddPMCommand(CREATEPMCOMMAND("CONTROLC", CONTROLC, set, exp, 0xffffffff, controlC));


    UINT32 flag_timer = 0;
    int shift = 0;
    if(s_pmm_flag_timer > 0){

        flag_timer |= s_pmm_flag_timer;

        if(s_pmm_flag_timer_assert){
            shift = getPMRegisterValue(pdomainname, FLAG_BIT_TIMER_ASSERTION);
            flag_timer |= 1 << shift;
        }

        if(s_pmm_flag_timer_deassert){
            shift = getPMRegisterValue(pdomainname, FLAG_BIT_TIMER_DEASSERTION);
            flag_timer |= 1 << shift;
        }

        exp.AddPMCommand(CREATEPMCOMMAND("FLAG_BIT_TIMER", FLAG_BIT_TIMER, set, exp, 0xffffffff, flag_timer));
    }

    if(exp.isGCMEnabled())
    {
        return SetRegisterWritesGCM(&exp);
    }

    return GF100ChipManager::SetRegisterWrites(exp);
}

bool GA100ChipManager::SetRegisterWritesForTemporalFlow(Experiment& exp, UINT32& control)
{

     string domainname = exp.GetDomainName();
     string pdomainname = exp.GetPhysicalDomainName();

     if(exp.GetMode() == PMCS_MODE_C || exp.GetMode() == PMCS_MODE_C_LATENCY_HISTOGRAM || exp.GetMode() == PMCS_MODE_C_PM_HISTOGRAM || exp.GetMode() == PMCS_MODE_E || exp.GetMode() == PMCS_MODE_U)
     {
         if(GetTpulseEnable()) //enabling t_pulse
         {
             switch(GetTpulseFreq())
             {
                case(1):
                    control |= getPMRegisterValue(pdomainname,CONTROL_TIMEBASE_CYCLES_1K);
                    break;
                case(2):
                    control |= getPMRegisterValue(pdomainname,CONTROL_TIMEBASE_CYCLES_2K);
                    break;
                case(4):
                    control |= getPMRegisterValue(pdomainname,CONTROL_TIMEBASE_CYCLES_4K);
                    break;
                case(8):
                    control |= getPMRegisterValue(pdomainname,CONTROL_TIMEBASE_CYCLES_8K);
                    break;
                case(16):
                    control |= getPMRegisterValue(pdomainname,CONTROL_TIMEBASE_CYCLES_16K);
                    break;
                case(32):
                    control |= getPMRegisterValue(pdomainname,CONTROL_TIMEBASE_CYCLES_32K);
                    break;
                case(64):
                    control |= getPMRegisterValue(pdomainname,CONTROL_TIMEBASE_CYCLES_64K);
                    break;
                default:
                    control |= getPMRegisterValue(pdomainname,CONTROL_TIMEBASE_CYCLES_DISABLED);
                    break;
             }
         }

         UINT32 perfmonId = 0;
         perfmonId |= GetUniquePerfmonID(&exp);
         exp.AddPMCommand(CREATEPMCOMMAND("PERFMONID",PERFMONID,set,exp,0xffffffff,perfmonId));

         if(m_format == PMCS_OUTPUT_TYPE_MODS)
         {
             UINT32 engineStatusValue = getPMRegisterValue(pdomainname,ENGINESTATUS_ENABLE_OUT);
             UINT32 engineStatusMask = getPMRegisterMask(pdomainname,ENGINESTATUS_ENABLE);
             exp.AddPMCommand(CREATEPMCOMMAND("PMM_ENGINESTATUS_ENABLE_OUT",ENGINE_STATUS,set,exp,engineStatusMask,engineStatusValue));
             UINT32 engineStatusPollValue = getPMRegisterValue(pdomainname,ENGINESTATUS_STATUS_EMPTY);
             UINT32 engineStatusPollMask = getPMRegisterMask(pdomainname,ENGINESTATUS_STATUS);
             exp.AddPMCommand(CREATEPMCOMMAND("PMM_ENGINESTATUS",ENGINE_STATUS,poll,exp,engineStatusPollMask,engineStatusPollValue));
             UINT32 routerEngineStatusPollValue = getPMRegisterValue(pdomainname,ENGINESTATUS_STATUS_EMPTY,true);
             UINT32 routerEngineStatusPollMask = getPMRegisterMask(pdomainname,ENGINESTATUS_STATUS,true);
             exp.AddPMCommand(CREATEPMCOMMAND("ROUTER_ENGINESTATUS",ROUTER_ENGINESTATUS,poll,exp,routerEngineStatusPollMask,routerEngineStatusPollValue));
             UINT32 pmaEngineStatusPollValue = getPMARegisterValue(ENGINESTATUS_STATUS_EMPTY);
             UINT32 pmaEngineStatusPollMask = getPMARegisterMask(ENGINESTATUS_STATUS);
             exp.AddPMCommand(CREATEPMCOMMAND("PMA_ENGINESTATUS",PMA_ENGINESTATUS,poll,exp,pmaEngineStatusPollMask,pmaEngineStatusPollValue)); 
         }

         if(IsDfdTrace()) {
             printf("******* ERROR: GA100ChipManager::SetRegisterWrites modeE/C does not support DFD\n");
             exit(1);
         }
     }

     return true;
}

void GA100ChipManager::PrintSignalRegWritesMods(vector <vector<pmcsRegOp> >& unique_regOps, const PMSignal *sig, const std::string &domain_name, std::string &result, int pchiplet, int pinstance, int chiplet, int instance, int routeid)
{
    if (sig == NULL || sig->getStringVariable("name") == "false")
        return;
    char temp_buf[1024];
    sprintf(temp_buf, "%s_chiplet%d", domain_name.c_str(), chiplet);
    string perfmux_name = temp_buf; 
    //Some signals on certain domains are physical and some are virtual-
    //  here we look for these special domains and then investigate if the signal needs special handling.
    bool mixedSignalFloorsweeping = false;
    if (domain_name.find("fbp")==0 || domain_name.find("gpc") == 0) {
        mixedSignalFloorsweeping = true;
    }

    std::string sysPipe = "";
  
    if (!getSmcConfig().empty()) {
        std::map <std::string, std::string>::const_iterator it = _smcDomainSysMap.find(domain_name);

        if (it == _smcDomainSysMap.end()) {
            if (domain_name.find("gpc") != std::string::npos) {
                sysPipe = "legacy";
            }
        }
        else {
            sysPipe = it->second;
        }
    }
    //Domain= is used for cuda cyclestats and if changed, the injection DLL will need to be updated as well
    m_xml_writer->XMLBegin(result, "\t", "RegWriteList", "", "Group=\"Init\" Description=\"Mux Settings for domain=" + perfmux_name + " " + sig->getStringVariable("name") + "\"");
    PrintRouteMods(unique_regOps, sig->getRoute(routeid), result, pchiplet, pinstance, chiplet, instance, domain_name, mixedSignalFloorsweeping, sysPipe);
    m_xml_writer->XMLEnd(result, "\t", "RegWriteList");

}

UINT32 GA100ChipManager::getPerfmonEnableAddress() { return NV_PGRAPH_PRI_FE_PERFMON; }

int GA100ChipManager::GetUniquePerfmonID(const Experiment *exp)
{
    string pdomainname = exp->GetPhysicalDomainName();
    std::ostringstream oss;
    int domain_id = exp->GetChiplet();

    if ((exp->GetDomainName().find("ltc") != std::string::npos) && (-1 != exp->GetPhysicalChiplet())) {
        domain_id = exp->GetPhysicalChiplet();
    }

    oss << pdomainname << "_chiplet" << domain_id;
    string fullDomain = oss.str();
    map<string, unsigned>::iterator itr;
    if ((itr = m_domainToIdMap.find(fullDomain)) != m_domainToIdMap.end())
    {
        return itr->second;
    }
    else
    {
        if (m_uniqueIdCounter > 1023)
        {
            printf("Unique ID limit reached for PERFMON_ID. Exiting.\n");
            exit(1);
        }
        m_domainToIdMap[fullDomain] = m_uniqueIdCounter++;
    }
    return m_domainToIdMap[fullDomain];
}

//define NV_PERF_PMASYS_CONTROL_PMA_RECORD_TRIGGER_SELECT_CE0         0x00000000 /* RW--V */
//define NV_PERF_PMASYS_CONTROL_PMA_RECORD_TRIGGER_SELECT_CE1         0x00000001 /* RW--V */
//define NV_PERF_PMASYS_CONTROL_PMA_RECORD_TRIGGER_SELECT_CE10        0x00000002 /* RW--V */
//define NV_PERF_PMASYS_CONTROL_PMA_RECORD_TRIGGER_SELECT_CE11        0x00000003 /* RW--V */
//define NV_PERF_PMASYS_CONTROL_PMA_RECORD_TRIGGER_SELECT_CE12        0x00000004 /* RW--V */
//define NV_PERF_PMASYS_CONTROL_PMA_RECORD_TRIGGER_SELECT_CE13        0x00000005 /* RW--V */
//define NV_PERF_PMASYS_CONTROL_PMA_RECORD_TRIGGER_SELECT_CE14        0x00000006 /* RW--V */
//define NV_PERF_PMASYS_CONTROL_PMA_RECORD_TRIGGER_SELECT_CE15        0x00000007 /* RW--V */
//define NV_PERF_PMASYS_CONTROL_PMA_RECORD_TRIGGER_SELECT_CE16        0x00000008 /* RW--V */
//define NV_PERF_PMASYS_CONTROL_PMA_RECORD_TRIGGER_SELECT_CE17        0x00000009 /* RW--V */
//define NV_PERF_PMASYS_CONTROL_PMA_RECORD_TRIGGER_SELECT_CE2         0x0000000A /* RW--V */
//define NV_PERF_PMASYS_CONTROL_PMA_RECORD_TRIGGER_SELECT_CE3         0x0000000B /* RW--V */
//define NV_PERF_PMASYS_CONTROL_PMA_RECORD_TRIGGER_SELECT_CE4         0x0000000C /* RW--V */
//define NV_PERF_PMASYS_CONTROL_PMA_RECORD_TRIGGER_SELECT_CE5         0x0000000D /* RW--V */
//define NV_PERF_PMASYS_CONTROL_PMA_RECORD_TRIGGER_SELECT_CE6         0x0000000E /* RW--V */
//define NV_PERF_PMASYS_CONTROL_PMA_RECORD_TRIGGER_SELECT_CE7         0x0000000F /* RW--V */
//define NV_PERF_PMASYS_CONTROL_PMA_RECORD_TRIGGER_SELECT_CE8         0x00000010 /* RW--V */
//define NV_PERF_PMASYS_CONTROL_PMA_RECORD_TRIGGER_SELECT_CE9         0x00000011 /* RW--V */
//define NV_PERF_PMASYS_CONTROL_PMA_RECORD_TRIGGER_SELECT_CESHIM      0x00000012 /* RW--V */
//define NV_PERF_PMASYS_CONTROL_PMA_RECORD_TRIGGER_SELECT_GR          0x00000013 /* RWE-V */
//define NV_PERF_PMASYS_CONTROL_PMA_RECORD_TRIGGER_SELECT_GR1         0x00000014 /* RW--V */
//define NV_PERF_PMASYS_CONTROL_PMA_RECORD_TRIGGER_SELECT_GR2         0x00000015 /* RW--V */
//define NV_PERF_PMASYS_CONTROL_PMA_RECORD_TRIGGER_SELECT_GR3         0x00000016 /* RW--V */
//define NV_PERF_PMASYS_CONTROL_PMA_RECORD_TRIGGER_SELECT_GR4         0x00000017 /* RW--V */
//define NV_PERF_PMASYS_CONTROL_PMA_RECORD_TRIGGER_SELECT_GR5         0x00000018 /* RW--V */
//define NV_PERF_PMASYS_CONTROL_PMA_RECORD_TRIGGER_SELECT_GR6         0x00000019 /* RW--V */
//define NV_PERF_PMASYS_CONTROL_PMA_RECORD_TRIGGER_SELECT_GR7         0x0000001A /* RW--V */
//define NV_PERF_PMASYS_CONTROL_PMA_RECORD_TRIGGER_SELECT_GSP         0x0000001B /* RW--V */
//define NV_PERF_PMASYS_CONTROL_PMA_RECORD_TRIGGER_SELECT_NVDEC0      0x0000001C /* RW--V */
//define NV_PERF_PMASYS_CONTROL_PMA_RECORD_TRIGGER_SELECT_NVDEC1      0x0000001D /* RW--V */
//define NV_PERF_PMASYS_CONTROL_PMA_RECORD_TRIGGER_SELECT_NVDEC2      0x0000001E /* RW--V */
//define NV_PERF_PMASYS_CONTROL_PMA_RECORD_TRIGGER_SELECT_NVDEC3      0x0000001F /* RW--V */
//define NV_PERF_PMASYS_CONTROL_PMA_RECORD_TRIGGER_SELECT_NVDEC4      0x00000020 /* RW--V */
//define NV_PERF_PMASYS_CONTROL_PMA_RECORD_TRIGGER_SELECT_NVJPG       0x00000021 /* RW--V */
//define NV_PERF_PMASYS_CONTROL_PMA_RECORD_TRIGGER_SELECT_OFA         0x00000022 /* RW--V */
//define NV_PERF_PMASYS_CONTROL_PMA_RECORD_TRIGGER_SELECT_PMA         0x00000023 /* RW--V */
//define NV_PERF_PMASYS_CONTROL_PMA_RECORD_TRIGGER_SELECT_PWR         0x00000024 /* RW--V */
//define NV_PERF_PMASYS_CONTROL_PMA_RECORD_TRIGGER_SELECT_SEC         0x00000025 /* RW--V */

bool GA100ChipManager::validatePmaRecordEngine(int engine)
{
    if(engine == -1)
        return true;

    if (engine < 0 || engine>37) {
        printf("GA100ChipManager::Error: Invalid pma_record_engine = %d passed. For Ampere, engine value should be in the range 0-37\n",engine);
        return false;
    }

    return true;
}

bool GA100ChipManager::ValidateHistogramExperiment(Experiment *exp) const{

    if(exp->GetMode() == PMCS_MODE_C_LATENCY_HISTOGRAM){
        if(exp->GetTrigger0() && exp->GetTrigger1())
            return true;
        else {
            printf("*****Error: Invalid Latency Histogram Experiment %s. Some/All fields trigger0/trigger1/sample are missing.\n Skipping this experiment...\n", exp->GetName().c_str());
            return false;
        }
    }

    if(exp->GetMode() == PMCS_MODE_C_PM_HISTOGRAM){
        if(exp->GetEvent() && exp->GetEventIncAmountSignals().size())
            return true;
        else {
            printf("*****Error: Invalid PM Histogram Experiment %s. Some/All fields event/event_inc_amount/sample are missing.\n Skipping this experiment...", exp->GetName().c_str());
            return false;
        }
    }
    return true;
}

bool GA100ChipManager::IsDefined(PMREGISTER reg) const {
    switch(reg) {
        case CHANNEL_CONFIG_SECURE_PMA_RECORD_TRIGGER_SELECT_GPMA : 
            #if defined NV_PERF_PMASYS_CHANNEL_CONFIG_SECURE_PMA_RECORD_TRIGGER_SELECT_GPMA 
                return true;
            #else
                return false;
            #endif
        case CHANNEL_CONFIG_SECURE_PMA_RECORD_TRIGGER_SELECT_SPMA : 
            #if defined NV_PERF_PMASYS_CHANNEL_CONFIG_SECURE_PMA_RECORD_TRIGGER_SELECT_SPMA 
                return true;
            #else
                return false;
            #endif
        case CHANNEL_CONFIG_SECURE_PMA_RECORD_TRIGGER_SELECT_CPMA : 
            #if defined NV_PERF_PMASYS_CHANNEL_CONFIG_SECURE_PMA_RECORD_TRIGGER_SELECT_CPMA 
                return true;
            #else
                return false;
            #endif
        default: return false;
    }
	// add if any defines need to be checked
}
