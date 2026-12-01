#include "gf100ChipManager.h"
#include <iostream>
#include <fstream>
#include <stdlib.h>
#include "Functors.h"

#define CREATEPMCOMMAND(name,reg,type,exp,mask,val) pm_command(name,pm_##type,getPMRegisterAddress(exp.GetPhysicalDomainName(),reg,exp.GetChiplet(),0,(exp).GetPhysicalChiplet()),mask,val)
#define CREATEPMCOMMAND2(name,reg,type,exp,mask,val,regtype,multiplier) pm_command(name,pm_##type,getPMRegisterAddress(exp.GetPhysicalDomainName(),reg,exp.GetChiplet(),0,(exp).GetPhysicalChiplet()),mask,val,regtype,multiplier)

#define DRF_SHIFT(drf)    ((0?drf) % 32)
#define DRF_MASK(drf)  (((1 << ((1?drf) + 1)) - 1) ^ ((1 << (0?drf)) - 1))
#define DRF_DEF(d,r,f,c)  ((d ## r ## f ## c)<<DRF_SHIFT( d ## r ## f))

#define GETPMMASK(d,r,f) case r ## f : \
            return DRF_MASK(d##r##f);

enum MultiplierField{
    EVENT_MULTIPLIER = 0,
    SAMPLE_MULTIPLIER,
    TRIG0_MULTIPLIER,
    TRIG1_MULTIPLIER
};


#include "gf100/dev_perf.h"
GF100ChipManager::GF100ChipManager(const string chip_name):ChipManager(chip_name)
{
}

GF100ChipManager::~GF100ChipManager()
{
}

bool GF100ChipManager::ValidateExperiment(Experiment *exp, const pmcsOutputType format)
{
    if(exp->GetMode() == PMCS_MODE_C)
    {
        SetSelectModeCSignalFunctor selFN;
        selFN.chipMgr = this;
        selFN.sel = 0;
        selFN.currentField=0;
        selFN.domain = exp->GetDomainName();
        selFN.delayedBits = 0;
        
        for(int i=0;i<4;i++)
        {
             if( exp->GetModeCCounter(i))
                 exp->GetModeCCounter(i)->OperateOnSignals(&selFN);
             else
                 break;
        }

        *(exp->GetTrigger0()->GetSelect()) |= selFN.sel;
        *(exp->GetTrigger0()->GetOp()) = 0xAAAA;
        exp->GetTrigger0()->m_delayedBits = selFN.delayedBits;

        selFN.sel = 0;
        selFN.currentField=0;
        selFN.delayedBits = 0;
        for(int i=4;i<8;i++)
        {
             if( exp->GetModeCCounter(i))
                 exp->GetModeCCounter(i)->OperateOnSignals(&selFN);
             else
                 break;
        }
         
        *(exp->GetTrigger1()->GetSelect()) |= selFN.sel;
        *(exp->GetTrigger1()->GetOp()) = 0xAAAA;
        exp->GetTrigger1()->m_delayedBits = selFN.delayedBits;

        selFN.sel = 0; 
        selFN.currentField=0;
        selFN.delayedBits = 0;
        for(int i=8;i<12;i++)
        {
             if( exp->GetModeCCounter(i))
                 exp->GetModeCCounter(i)->OperateOnSignals(&selFN);
             else
                 break;
        }
        *(exp->GetEvent()->GetSelect()) |= selFN.sel;
        *(exp->GetEvent()->GetOp()) = 0xAAAA;
        exp->GetEvent()->m_delayedBits = selFN.delayedBits;
       
        if (!AddExprSignals(exp->GetSample())) {
            //ErrPrintf("%s: invalid sample expression\n", name);
            return false;
        }

        EvalRegisters(exp, exp->GetSample());
        SetRegisterWrites(*exp);
        return true;
    }
    bool inc_trig1 = exp->HasSpecialIncrement();
    bool is_addtoctrVIVEK = false;

    if (format != PMCS_OUTPUT_TYPE_PERFALYZE_WITHCLOCKS &&
        format != PMCS_OUTPUT_TYPE_PERFALYZE_WITHOUTCLOCKS) {
        is_addtoctrVIVEK = exp->GetIncAmountMode() == PMCS_ADDTOCTR_VIVEK;
    }


    if (!AddSetClearFlagSignals(exp->GetSetFlag(),exp->GetTrigger0(),exp->GetTrigger1())) { // Clearflag takes the higher 2 bits of trigger1 and lower 2 bits of trigger0
        //  ErrPrintf("%s: invalid setflag expression\n", name);
        return false;
    }

    if (!AddSetClearFlagSignals(exp->GetClearFlag(),exp->GetTrigger1(),exp->GetTrigger0())) { // Clearflag takes the higher 2 bits of trigger0 and lower 2 bits of trigger1
        //ErrPrintf("%s: invalid clrflag expression\n", name);
        return false;
    }

    // check for use of ssel3 on event and sample expressions
    if (!AddSSel3Signal(exp, exp->GetEvent())) {
        //ErrPrintf("%s: invalid ssel3 in event expression\n", name);
        return false;
    }

    if (!AddSSel3Signal(exp, exp->GetSample())) {
        //ErrPrintf("%s: invalid ssel3 in sample expression\n", name);
        return false;
    }
    bool hasssel3 = (exp->GetSetFlag()!=NULL);

    // add delayed signals first (since they need to go into fields 0 & 1
    if (!AddExprSignals(exp->GetTrigger0())) {
        //ErrPrintf("%s: invalid delayed signal in trigger0 expression\n", name);
        return false;
    }

    if (!AddExprSignals(exp->GetTrigger1())) {
        //ErrPrintf("%s: invalid trigger1 expression\n", name);
        return false;
    }

    if (!AddExprSignals(exp->GetEvent())) {
        //ErrPrintf("%s: invalid event expression\n", name);
        return false;
    }

    if (!AddExprSignals(exp->GetSample())) {
        //ErrPrintf("%s: invalid sample expression\n", name);
        return false;
    }

    if (!AddExprSignals(exp->GetEngine())) {
        return false;
    }

    //This will set the sel and op register values for the experiment
    EvalRegisters(exp,exp->GetTrigger0());
    EvalRegisters(exp,exp->GetTrigger1());
    EvalRegisters(exp,exp->GetEvent());
    EvalRegisters(exp,exp->GetEngine());

    // evaluate registers
    if (is_addtoctrVIVEK) {
        UINT32 i, id;
        UINT32 sel = 0;
        int sigCount = exp->GetEventIncAmountSignals().size();

        for ( i = 0; i < 4; i++ ) {
            if (i<(unsigned int)sigCount && exp->GetEventIncAmountSignals()[i] ) {
                id = GetSignalID(exp->GetEventIncAmountSignals()[i], exp->GetDomainName());
                sel = ( sel << 8) | id;
            } else // use id for false signal
            {
                //Instance and route for special signals is 0,0
                id = m_prog->GetSignalID("false", exp->GetDomainName(),0,0);
                sel = sel | (id << (8*i));
            }
        }

        if(!exp->GetEvent()){
            //This should be set to true, however some pml experiments omit specifying it...
            exp->SetEvent(new PML::SignalOperatorExpression('!',new PML::SignalInstanceExpression(new PML::SignalInstance("false",-1)),NULL));
        }
        *(exp->GetEvent()->GetSelect()) = sel;

        sel = 0;
        sigCount = exp->GetTrig0IncAmountSignals().size();

        for ( i = 0; i < 3; i++ ) {
            if (i<(unsigned int)sigCount && exp->GetTrig0IncAmountSignals()[i] ) {
                id = GetSignalID(exp->GetTrig0IncAmountSignals()[i], exp->GetDomainName());
                sel = ( sel << 8) | id;
            } else // use id for false signal
            {
                //Instance and route for special signals is 0,0
                id = m_prog->GetSignalID("false", exp->GetDomainName(),0,0);
                sel = sel | (id << (8*i));
            }
        }

        if(!exp->GetTrigger0()){
            //This should be set to true, however some pml experiments omit specifying it...
            exp->SetTrigger0(new PML::SignalOperatorExpression('!',new PML::SignalInstanceExpression(new PML::SignalInstance("false",-1)),NULL));
            AddExprSignals(exp->GetTrigger0());
            EvalRegisters(exp,exp->GetTrigger0());
        }
        *(exp->GetTrigger0()->GetSelect()) &= 0x000000FF;
        *(exp->GetTrigger0()->GetSelect()) |= sel << 8;

        sel = 0;
        sigCount = exp->GetTrig1IncAmountSignals().size();

        for ( i = 0; i < 4; i++ ) {
            if (i<(unsigned int)sigCount && exp->GetTrig1IncAmountSignals()[i] ) {
                id = GetSignalID(exp->GetTrig1IncAmountSignals()[i], exp->GetDomainName());
                sel = ( sel << 8) | id;
            } else // use id for false signal
            {
                //Instance and route for special signals is 0,0
                id = m_prog->GetSignalID("false", exp->GetDomainName(),0,0);
                sel = sel | (id << (8*i));
            }
        }

        if(!exp->GetTrigger1()) {
            //This should be set to true, however some pml experiments omit specifying it...
            exp->SetTrigger1(new PML::SignalOperatorExpression('!',new PML::SignalInstanceExpression(new PML::SignalInstance("false",-1)),NULL));
        }
        *(exp->GetTrigger1()->GetSelect()) = sel;

        sel = 0;
        sigCount = exp->GetSampleIncAmountSignals().size();

        // Special case for experiments with the 12th signal defined in the sample field
        if (sigCount == 0 && exp->GetSample()) {
            GetAllSignalsFunctor sample_fnc;
            exp->GetSample()->OperateOnSignals(&sample_fnc);
            if(sample_fnc.m_signals.size()==1){
                SignalInstance* sample = new SignalInstance(*(sample_fnc.m_signals.begin()));
                vector<SignalInstance*> signals(1, sample);
                exp->SetSampleIncAmount(signals);
                exp->SetSample(NULL);
                sigCount = 1;
            }
        }

        for ( i = 0; i < 3; i++ ) {
            if (i<(unsigned int)sigCount && exp->GetSampleIncAmountSignals()[i] ) {
                 id = GetSignalID(exp->GetSampleIncAmountSignals()[i], exp->GetDomainName());
                 sel = ( sel << 8) | id;
             } else // use id for false signal
             {
                 //Instance and route for special signals is 0,0
                 id = m_prog->GetSignalID("false", exp->GetDomainName(),0,0);
                 sel = sel | (id << (8*i));
             }
        }

        if(!exp->GetSample()){
            //This should be set to true, however some pml experiments omit specifying it...
            exp->SetSample(new PML::SignalOperatorExpression('!',new PML::SignalInstanceExpression(new PML::SignalInstance("false",-1)),NULL));
            AddExprSignals(exp->GetSample());
        }
        EvalRegisters(exp, exp->GetSample());
        *(exp->GetSample()->GetSelect()) &= 0x000000FF;
        *(exp->GetSample()->GetSelect()) |= sel << 8;
    }
    else if (inc_trig1 && !hasssel3) {
        UINT32 i, id;
        UINT32 sel = 0;
        int sigCount = exp->GetIncAmountSignals().size();

        UINT32 start = ((exp->GetIncAmountMode() == PMCS_ADDTOCTR_EVENT6) ||
            (exp->GetIncAmountMode() == PMCS_ADDTOCTR_TRIG6))   ? (unsigned int)(sigCount - 4) : 0;

        for ( i = start; i < 4+start; i++ ) {

            if (i<(unsigned int)sigCount && exp->GetIncAmountSignals()[i] ) {
                id = GetSignalID(exp->GetIncAmountSignals()[i], exp->GetDomainName());
                sel = ( sel << 8) | id;
            } else // use id for false signal
            {
                //Instance and route for special signals is 0,0
                id = m_prog->GetSignalID("false", exp->GetDomainName(),0,0);
                sel = sel | (id << (8*i));
            }

        }

        *(exp->GetTrigger1()->GetSelect()) = sel;
        //*(exp->GetTrigger1()->GetOp()) = 0xffff;

        if ((exp->GetEventIncAmountSignals().size()>4) ||
            (exp->GetAddToCtrEvent6Signals().size()) ||
            (exp->GetAddToCtrTrig6Signals().size())) {

                if (*(exp->GetEvent()->GetSelect()) & 0xFFFF0000) {
                    //ErrPrintf("%s: using addtoctr_trig6 or addtoctr_event6 but signals are defined in the upper two signals of event.", name);
                    return false;
                }

                sel = 0;
                for ( i = 0; i < 2; i++ ) {
                    if (i<(unsigned int)(sigCount - 4) && exp->GetIncAmountSignals()[i] ) {
                        id = GetSignalID(exp->GetIncAmountSignals()[i], exp->GetDomainName());
                        sel = ( sel << 8) | id;
                    } else // use id for false signal
                    {
                        //Instance and route for special signals is 0,0
                        id = m_prog->GetSignalID("false", exp->GetDomainName(),0,0);
                        sel = sel | (id << (8*i));
                    }
                }
                *(exp->GetEvent()->GetSelect()) &= 0x0000FFFF;
                *(exp->GetEvent()->GetSelect()) |= (sel << 16);
                //Replicate the op table from the first 4-bit cell to the three others
                UINT32 op = *(exp->GetEvent()->GetOp())  & 0xF;
                op |= op << 4;
                op |= op << 8;
                //Keep the 16 MSBs
                *(exp->GetEvent()->GetOp()) &= 0xFFFF0000;
                //Set the 16 LSBs to our cloned table
                *(exp->GetEvent()->GetOp()) |= op;
        }

        EvalRegisters(exp, exp->GetSample());
    } else {
        EvalRegisters(exp, exp->GetSample());
    }

    EvalRegisters(exp, exp->GetSetFlag());
    EvalRegisters(exp, exp->GetClearFlag());

    if(exp->GetTrigger0() != NULL && exp->GetSetFlag() != NULL)
        *(exp->GetTrigger0()->GetSelect()) |= *(exp->GetSetFlag()->GetSelect()) >> 16;
    if(exp->GetTrigger0() != NULL && exp->GetClearFlag() != NULL)
        *(exp->GetTrigger0()->GetSelect()) |= *(exp->GetClearFlag()->GetSelect()) << 16;
    if(exp->GetTrigger1() != NULL && exp->GetSetFlag() != NULL)
        *(exp->GetTrigger1()->GetSelect()) |= *(exp->GetSetFlag()->GetSelect()) << 16;
    if(exp->GetTrigger1() != NULL && exp->GetClearFlag() != NULL)
		*(exp->GetTrigger1()->GetSelect()) |= *(exp->GetClearFlag()->GetSelect()) >> 16;

    //now that the select and op values have been calculated determine the list of writes
    SetRegisterWrites(*exp);

    return true;
}

bool GF100ChipManager::SetRegisterWritesForTemporalFlow(Experiment& exp,UINT32& control)
{
     string domainname = exp.GetDomainName();
     string pdomainname = exp.GetPhysicalDomainName();

     if(exp.GetMode() == PMCS_MODE_C || exp.GetMode() == PMCS_MODE_E || exp.GetMode() == PMCS_MODE_U || exp.GetMode() == PMCS_MODE_C_LATENCY_HISTOGRAM || exp.GetMode() == PMCS_MODE_C_PM_HISTOGRAM)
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
         control |= GetUniquePerfmonID(&exp)<<getPMRegisterValue(pdomainname,CONTROL_PERFMONID) ; //function returns shift values instead of value for PERFMONID

         UINT32 globalCntrlValue = 0;
         globalCntrlValue |= getPMRegisterValue(pdomainname,GLOBAL_CNTRL_HOLD_MODEC_TRUE,true); //value of router register
         globalCntrlValue |= getPMRegisterValue(pdomainname,GLOBAL_CNTRL_HOLD_TIMEBASES_TRUE,true);
         UINT32 globalCntrlMask = getPMRegisterMask(pdomainname,GLOBAL_CNTRL_HOLD_MODEC,true);
         globalCntrlMask |= getPMRegisterMask(pdomainname,GLOBAL_CNTRL_HOLD_TIMEBASES,true);

         exp.AddPMCommand(CREATEPMCOMMAND("HOLD_CAPTURE_ROUTER_GLOBAL_CNTRL",ROUTER_GLOBAL_CNTRL,set,exp,globalCntrlMask,globalCntrlValue)); //0:0 and 4:4

         if(m_format == PMCS_OUTPUT_TYPE_MODS)
         {
             UINT32 globalCntrlValue = 0;
             globalCntrlValue |= getPMRegisterValue(pdomainname,GLOBAL_CNTRL_HOLD_MODEC_FALSE,true);
             globalCntrlValue |= getPMRegisterValue(pdomainname,GLOBAL_CNTRL_HOLD_TIMEBASES_FALSE,true);
             UINT32 globalCntrlMask = getPMRegisterMask(pdomainname,GLOBAL_CNTRL_HOLD_MODEC,true);
             globalCntrlMask |= getPMRegisterMask(pdomainname,GLOBAL_CNTRL_HOLD_TIMEBASES,true);
             exp.AddPMCommand(CREATEPMCOMMAND("START_CAPTURE_ROUTER_GLOBAL_CNTRL",ROUTER_GLOBAL_CNTRL,set,exp,0x00000011,globalCntrlValue)); //0:0 and 4:4
             UINT32 engineStatusValue = getPMRegisterValue(pdomainname,ENGINESTATUS_STATUS_EMPTY);
             UINT32 engineStatusMask = getPMRegisterMask(pdomainname,ENGINESTATUS_STATUS);
             exp.AddPMCommand(CREATEPMCOMMAND("PMM_ENGINESTATUS",ENGINE_STATUS,poll,exp,engineStatusMask,engineStatusValue));
             UINT32 routerEngineStatusValue = getPMRegisterValue(pdomainname,ENGINESTATUS_STATUS_EMPTY,true);
             UINT32 routerEngineStatusMask = getPMRegisterMask(pdomainname,ENGINESTATUS_STATUS,true);
             exp.AddPMCommand(CREATEPMCOMMAND("ROUTER_ENGINESTATUS",ROUTER_ENGINESTATUS,poll,exp,routerEngineStatusMask,routerEngineStatusValue));
             UINT32 pmaEngineStatusValue = getPMARegisterValue(ENGINESTATUS_STATUS_EMPTY);
             UINT32 pmaEngineStatusMask = getPMARegisterMask(ENGINESTATUS_STATUS);
             exp.AddPMCommand(CREATEPMCOMMAND("PMA_ENGINESTATUS",PMA_ENGINESTATUS,poll,exp,pmaEngineStatusMask,pmaEngineStatusValue));
         }

         if(IsDfdTrace()) {
             printf("******* ERROR: GF100ChipManager::SetRegisterWrites modeE/C does not support DFD\n");
             exit(1);
         }
     }

     return true;
}

RegInfo GF100ChipManager::GetRegInfoFor(PML::Experiment::PmCounter counterType, const Experiment& exp) {
	RegInfo info;
	std::vector<UINT32> multipliers(5, 0);
	multipliers = exp.GetMultiplier();

	if (exp.GetMode() == PMCS_MODE_E) {
		if (multipliers.size() == 5) {
			printf("******* WARNING : Incorrect Multiplier format for exp %s \n", exp.GetName().c_str());
			std::fill(multipliers.begin(), multipliers.end(), 0);
		}
	}
	info.counterDescription = exp.GetCounterDescription(counterType);
	switch (counterType) {
	case PML::Experiment::PM_EVENT:
		info.pm_register = EVENTCNT;
		info.regType = "event";
		info.multiplier = multipliers[EVENT_MULTIPLIER];

		break;
	case PML::Experiment::PM_TRIGGER0:
		info.pm_register = TRIGGERCNT;
		info.regType = "trigger0";
		info.multiplier = multipliers[TRIG0_MULTIPLIER];
		break;
	case PML::Experiment::PM_THRESH:
		info.pm_register = THRESHCNT;
		info.regType = "trigger1";
		info.multiplier = multipliers[TRIG1_MULTIPLIER];
		break;
	case PML::Experiment::PM_SAMPLE:
		info.pm_register = SAMPLECNT;
		info.regType = "sample";
		info.multiplier = multipliers[SAMPLE_MULTIPLIER];
		break;
	default: break;
	}
	return info;
}

//This should be put into a perfmon class
bool GF100ChipManager::SetRegisterWrites(Experiment& exp)
{

    UINT32 control = 0;
    UINT32 cya_clamp_control = 0;
    UINT32 start_experiment = 0;
    string domainname = exp.GetDomainName();
    string pdomainname = exp.GetPhysicalDomainName();

    char buf[1024];
    ///Uniquify the names for these reg writes so they are done for all used perfmuxes
    sprintf(buf,"ENDEXPERIMENT.%s_chiplet%d",domainname.c_str(),exp.GetChiplet());
    string end_exp_string = buf;
    sprintf(buf,"PMCONTROL.%s_chiplet%d",domainname.c_str(),exp.GetChiplet());
    string pm_control_exp_string = buf;

    cya_clamp_control |= getPMRegisterValue(pdomainname,CLAMP_CYA_CONTROL_ENABLECYA_DISABLE);
    start_experiment |= getPMRegisterValue(pdomainname,STARTEXPERIMENT_START_DOIT);

    switch(exp.GetIncAmountMode()) {
        case PMCS_ADDTOEVENT_ADDTRIG1 :
            //For compatibility reasons, lets keep this mode and map it to the equivalent NV4X mode
        case PMCS_ADDTOCTR_EVENT4 :
            control |= getPMRegisterValue(pdomainname,CONTROL_ADDTOCTR_EVENT4);
            break;
        case PMCS_ADDTOCTR_EVENT6 :
            control |= getPMRegisterValue(pdomainname,CONTROL_ADDTOCTR_EVENT6);
            //control |= DRF_DEF(_PPM,_CONTROL,_ADDTOCTR,_EVENT6);
            break;
        case PMCS_ADDTOCTR_TRIG4 :
            control |= getPMRegisterValue(pdomainname,CONTROL_ADDTOCTR_TRIG4);
            //control |= DRF_DEF(_PPM,_CONTROL,_ADDTOCTR,_TRIG4);
            break;
        case PMCS_ADDTOCTR_TRIG6 :
            control |= getPMRegisterValue(pdomainname,CONTROL_ADDTOCTR_TRIG6);
            //control |= DRF_DEF(_PPM,_CONTROL,_ADDTOCTR,_TRIG6);
            break;
		case PMCS_ADDTOCTR_VIVEK:
			control |= getPMRegisterValue(pdomainname, CONTROL_ADDTOCTR_VIVEK);
			//control |= DRF_DEF(_PPM,_CONTROL,_ADDTOCTR,_VIVEK);
			break;
        case PMCS_ADDTOCTR_4444:
            control |= getPMRegisterValue(domainname,CONTROL_ADDTOCTR_4444);
            break;
        case PMCS_ADDTOCTR_2X4B4I:
            control |= getPMRegisterValue(domainname,CONTROL_ADDTOCTR_2X4B4I);
            break;
        default :
            control |= getPMRegisterValue(pdomainname,CONTROL_ADDTOCTR_INCR);
            //control |= DRF_DEF(_PPM,_CONTROL,_ADDTOCTR,_INCR);
            break;

    }

    control |= (exp.GetClearEventOnce())?
        getPMRegisterValue(pdomainname,CONTROL_CLEAR_EVENT_ONCE_ENABLE):
    getPMRegisterValue(pdomainname,CONTROL_CLEAR_EVENT_ONCE_DISABLE);

    ///Readback the current PM_TRIGGER COUNT for use in debugging cuda cyclestats
    if(UsesCudaCyclestats() || IsPerfalyzeStreamEnabled() || !s_primarychip.empty()){
        ///Setup Writes
        vector<UINT32> PmaEnableValues = GetPmaEnableValues();
        assert(PmaEnableValues.size()==2);
        UINT32 PmaEnableValue = PmaEnableValues.at(0), PmaEnableValueB = PmaEnableValues.at(1);
        // For chips older than t234, all PMs were part of the same programming guide, so we still need to program all SYS/GPC/FBP registers.
        // For newer chips, program only SYS registers for SOC chips
        bool isSOCChip = (m_config->getChipType()=="soc" && (m_config->getChipEnum() > PMCS_CHIP_T194));
        if(!isSOCChip)
        {
            exp.AddPMCommand(CREATEPMCOMMAND("NV_PERF_PMASYS_GPC_TRIGGER_START_MASK",GPC_TRIGGER_START_MASK,set_global,exp,0xffffffff,PmaEnableValue));
            if (m_config->getChipEnum() >= PMCS_CHIP_GA100) 
                exp.AddPMCommand(CREATEPMCOMMAND("NV_PERF_PMASYS_GPC_TRIGGER_START_MASKB",GPC_TRIGGER_START_MASKB,set_global,exp,0xffffffff,PmaEnableValueB));

            exp.AddPMCommand(CREATEPMCOMMAND("NV_PERF_PMASYS_GPC_TRIGGER_STOP_MASK",GPC_TRIGGER_STOP_MASK,set_global,exp,0xffffffff,PmaEnableValue));
            if (m_config->getChipEnum() >= PMCS_CHIP_GA100)
                exp.AddPMCommand(CREATEPMCOMMAND("NV_PERF_PMASYS_GPC_TRIGGER_STOP_MASKB",GPC_TRIGGER_STOP_MASKB,set_global,exp,0xffffffff,PmaEnableValueB));
        }
        exp.AddPMCommand(CREATEPMCOMMAND("NV_PERF_PMASYS_SYS_TRIGGER_START_MASK",SYS_TRIGGER_START_MASK,set_global,exp,0xffffffff,PmaEnableValue));
        if (m_config->getChipEnum() >= PMCS_CHIP_GA100) 
            exp.AddPMCommand(CREATEPMCOMMAND("NV_PERF_PMASYS_SYS_TRIGGER_START_MASKB",SYS_TRIGGER_START_MASKB,set_global,exp,0xffffffff,PmaEnableValueB));

        exp.AddPMCommand(CREATEPMCOMMAND("NV_PERF_PMASYS_SYS_TRIGGER_STOP_MASK",SYS_TRIGGER_STOP_MASK,set_global,exp,0xffffffff,PmaEnableValue));
        if (m_config->getChipEnum() >= PMCS_CHIP_GA100)
            exp.AddPMCommand(CREATEPMCOMMAND("NV_PERF_PMASYS_SYS_TRIGGER_STOP_MASKB",SYS_TRIGGER_STOP_MASKB,set_global,exp,0xffffffff,PmaEnableValueB));
        if(!isSOCChip)
        {
            exp.AddPMCommand(CREATEPMCOMMAND("NV_PERF_PMASYS_FBP_TRIGGER_START_MASK",FBP_TRIGGER_START_MASK,set_global,exp,0xffffffff,PmaEnableValue));
            if (m_config->getChipEnum() >= PMCS_CHIP_GA100)
                exp.AddPMCommand(CREATEPMCOMMAND("NV_PERF_PMASYS_FBP_TRIGGER_START_MASKB",FBP_TRIGGER_START_MASKB,set_global,exp,0xffffffff,PmaEnableValueB));

            exp.AddPMCommand(CREATEPMCOMMAND("NV_PERF_PMASYS_FBP_TRIGGER_STOP_MASK",FBP_TRIGGER_STOP_MASK,set_global,exp,0xffffffff,PmaEnableValue));
            if (m_config->getChipEnum() >= PMCS_CHIP_GA100)
                exp.AddPMCommand(CREATEPMCOMMAND("NV_PERF_PMASYS_FBP_TRIGGER_STOP_MASKB",FBP_TRIGGER_STOP_MASKB,set_global,exp,0xffffffff,PmaEnableValueB));
        }

        exp.AddPMCommand(CREATEPMCOMMAND("NV_PERF_PMASYS_TRIGGER_GLOBAL",TRIGGER_GLOBAL,set_global,exp,0xffffffff,0x00000701));
        if(!isSOCChip)
            exp.AddPMCommand(CREATEPMCOMMAND("NV_PERF_PMASYS_GPC_TRIGGER_CONFIG_MIXED_MODE",GPC_TRIGGER_CONFIG_MIXED_MODE,set_global,exp,0xffffffff,0xffffffff));
        exp.AddPMCommand(CREATEPMCOMMAND("NV_PERF_PMASYS_SYS_TRIGGER_CONFIG_MIXED_MODE",SYS_TRIGGER_CONFIG_MIXED_MODE,set_global,exp,0xffffffff,0xffffffff));
        if(!isSOCChip)
            exp.AddPMCommand(CREATEPMCOMMAND("NV_PERF_PMASYS_FBP_TRIGGER_CONFIG_MIXED_MODE",FBP_TRIGGER_CONFIG_MIXED_MODE,set_global,exp,0xffffffff,0xffffffff));

        if (m_config->getChipEnum() >= PMCS_CHIP_GA100) {
            if(!isSOCChip)
                exp.AddPMCommand(CREATEPMCOMMAND("NV_PERF_PMASYS_GPC_TRIGGER_CONFIG_MIXED_MODEB",GPC_TRIGGER_CONFIG_MIXED_MODEB,set_global,exp,0xffffffff,0xffffffff));
            exp.AddPMCommand(CREATEPMCOMMAND("NV_PERF_PMASYS_SYS_TRIGGER_CONFIG_MIXED_MODEB",SYS_TRIGGER_CONFIG_MIXED_MODEB,set_global,exp,0xffffffff,0xffffffff));
            if(!isSOCChip)
                exp.AddPMCommand(CREATEPMCOMMAND("NV_PERF_PMASYS_FBP_TRIGGER_CONFIG_MIXED_MODEB",FBP_TRIGGER_CONFIG_MIXED_MODEB,set_global,exp,0xffffffff,0xffffffff));
        }

        ///Reads
        if(!skipRegWrites)
            exp.AddPMCommand(CREATEPMCOMMAND("PM_TRIGGER_COUNT", PMMTRIGGERCNT, readback, exp, 0xffffffff, 0));

    }

	vector<PML::Experiment::PmCounter> counterNames(4);
	counterNames[0] = (PML::Experiment::PM_EVENT);
	counterNames[1] = (PML::Experiment::PM_TRIGGER0);
	counterNames[2] = (PML::Experiment::PM_THRESH);
	counterNames[3] = (PML::Experiment::PM_SAMPLE);

    if (exp.GetMode() == PMCS_MODE_B) {
        control |= getPMRegisterValue(pdomainname,CONTROL_MODE_B);
        control |= getPMRegisterValue(pdomainname,CONTROL_CTXSW_MODE_DISABLED);

        if(IsDfdTrace()) {
            printf("******* ERROR: GF100ChipManager::SetRegisterWrites modeB does not support DFD\n");
            exit(1);
        }

        //Ignore starting values given, just set this to zero (should be overriden by chip anyway)
        exp.AddPMCommand(CREATEPMCOMMAND("EVENTCNT",EVENTCNT,set,exp,0xffffffff,0));
        exp.AddPMCommand(CREATEPMCOMMAND("TRIGGERCNT",TRIGGERCNT,set,exp,0xffffffff,  0));
        exp.AddPMCommand(CREATEPMCOMMAND("SAMPLECNT",SAMPLECNT,set,exp,0xffffffff,   0));
        exp.AddPMCommand(CREATEPMCOMMAND("THRESHOLD",THRESHOLD,set,exp,0xffffffff, 0));
        exp.AddPMCommand(CREATEPMCOMMAND("RELEASE",RELEASE,set,exp,0xffffffff, 0));

        if(IsPerfTrace()||UsesCudaCyclestats()) {
            // Do nothing
            ;
        } else {
            //Add modeB/E triggers when running functional tests
            exp.AddPMCommand(CREATEPMCOMMAND(end_exp_string, STARTEXPERIMENT,readback_write,exp,0xffffffff, start_experiment));
        }

		for (int i = 0; i < (int)counterNames.size(); i++) {
			RegInfo regInfo = GetRegInfoFor(counterNames[i], exp);
			if (!skipRegWrites || (skipRegWrites && regInfo.counterDescription.compare(regInfo.counterDescription.size()-6,6,"_count")==0))
				exp.AddPMCommand(CREATEPMCOMMAND(regInfo.counterDescription, regInfo.pm_register, readback, exp, 0xffffffff, 0));
		}

        exp.AddPMCommand(CREATEPMCOMMAND(pm_control_exp_string,CONTROL,readback, exp,0xffffffff, 0));

        if(GlobalTriggerEnabled()){
            exp.AddPMCommand(CREATEPMCOMMAND("GLOBAL_TRIGGER_START",TRIGGER_GLOBAL,set,exp,0x00000010,0x00000010));
            exp.AddPMCommand(CREATEPMCOMMAND("GLOBAL_TRIGGER_STOP",TRIGGER_GLOBAL,readback_write,exp,0x00000020,0x00000020));
        }

        if(exp.GetIsMerged()) {
            // Alias elapsed and cycle count for trivial modeA -> modeB merger, ensure report CYCLECNT from ELAPSED register
            exp.AddPMCommand(CREATEPMCOMMAND(exp.GetCounterDescription(PML::Experiment::PM_CYCLE),    ELAPSED,    readback,exp,0xffffffff,0));
            exp.AddPMCommand(CREATEPMCOMMAND(exp.GetCounterDescription(PML::Experiment::PM_ELAPSED),  ELAPSED,    readback,exp,0xffffffff,0));
        } else {
            exp.AddPMCommand(CREATEPMCOMMAND(exp.GetCounterDescription(PML::Experiment::PM_CYCLE),    CYCLECNT,   readback,exp,0xffffffff,0));
            exp.AddPMCommand(CREATEPMCOMMAND(exp.GetCounterDescription(PML::Experiment::PM_ELAPSED),  ELAPSED,    readback,exp,0xffffffff,0));
        }
    }

     if(exp.GetMode() == PMCS_MODE_C || exp.GetMode() == PMCS_MODE_C_PM_HISTOGRAM || exp.GetMode() == PMCS_MODE_C_LATENCY_HISTOGRAM) {
         control |= getPMRegisterValue(pdomainname,CONTROL_MODE_C);
         control |= getPMRegisterValue(pdomainname,CONTROL_MODEC_4X16_4X32_DISABLE);
         control |= getPMRegisterValue(pdomainname,CONTROL_CTXSW_MODE_DISABLED);
     }

     if(exp.GetMode() == PMCS_MODE_C)
     {
         for(int i=0;i<Experiment::NUM_MODEC_COUNTERS;i++)
         {
             string counterId, counterName;
             if(exp.GetModeCCounter(i)!=NULL)
             {
                stringstream ss;
                ss<<"Counter"<<i;
                counterId = ss.str();
                counterName = exp.GetModeCCounter(i)->GetName();
                counterName.append(".event_count");
                exp.AddPMCommand(CREATEPMCOMMAND2(counterName, EVENTCNT, readback,exp,0xffffffff,0,counterId,0));
             }
         }
         exp.AddPMCommand(CREATEPMCOMMAND(exp.GetCounterDescription(PML::Experiment::PM_CYCLE),    ELAPSED,    readback,exp,0xffffffff,0));
         exp.AddPMCommand(CREATEPMCOMMAND(exp.GetCounterDescription(PML::Experiment::PM_ELAPSED),  ELAPSED,    readback,exp,0xffffffff,0));

         UINT32 skew_mask1=0, skew_mask2;
         //if(sel_regs[i] == TRIG0_SEL || sel_regs[i] == EVENT_SEL)
         skew_mask1 = (1<<14)-1;//DRF_MASK(14:0);
         //if(sel_regs[i] == TRIG1_SEL || sel_regs[i] == SAMPLE_SEL)
         skew_mask2 = ((1<<30) -1)^((1<<16) -1);//DRF_MASK(30:16);
         //    delay = delay<<16;

         if(exp.GetTrigger0()->m_delayedBits) 
         {
             exp.AddPMCommand(CREATEPMCOMMAND("WBSKEW_TRIG0",TRIG0_SKEW,set,exp,skew_mask1,exp.GetTrigger0()->m_delayedBits));
         }

         if(exp.GetEvent()->m_delayedBits)
         {
             exp.AddPMCommand(CREATEPMCOMMAND("WBSKEW_EVENT",EVENT_SKEW,set,exp,skew_mask1,exp.GetEvent()->m_delayedBits));
         }

         if(exp.GetTrigger1()->m_delayedBits)
         {
             UINT32 delay = (exp.GetTrigger1()->m_delayedBits)<<16;
             exp.AddPMCommand(CREATEPMCOMMAND("WBSKEW_TRIG1",TRIG1_SKEW,set,exp,skew_mask2,delay));
         }
     }

     SetRegisterWritesForTemporalFlow(exp,control);
     
     // Mode E support disabled temporarily
     if (exp.GetMode() == PMCS_MODE_E || exp.GetMode() == PMCS_MODE_U) {
         control |= getPMRegisterValue(pdomainname,CONTROL_MODE_E);
         control |= getPMRegisterValue(pdomainname,CONTROL_CTXSW_MODE_DISABLED);
     
	     struct ModeESnapshotEntry
		 {
			 // global 40 timestamp
			 UINT32 timestamp00_31;
			 unsigned char timestamp39_32;
			 unsigned char perfmonId;
			 // typically smplCnt is wired to #pmtrigger count
			 UINT16 smplCnt_ds_sz;

			 // counter results
			 UINT32 eventCnt;
			 UINT32 trigger0Cnt;
			 UINT32 trigger1Cnt;
			 UINT32 sampleCnt;

			 UINT32 zero2;
			 UINT32 zero3;
		 };

         //exp.AddPMCommand(CREATEPMCOMMAND("MEM_BLOCK", MEM_BLOCK, set, exp,0xffffffff,0));

         //Ignore starting values given, just set this to zero (should be overriden by chip anyway)
         exp.AddPMCommand(CREATEPMCOMMAND("EVENTCNT",EVENTCNT,set,exp,0xffffffff,0));
         exp.AddPMCommand(CREATEPMCOMMAND("TRIGGERCNT",TRIGGERCNT,set,exp,0xffffffff,  0));
         exp.AddPMCommand(CREATEPMCOMMAND("SAMPLECNT",SAMPLECNT,set,exp,0xffffffff,   0));
         exp.AddPMCommand(CREATEPMCOMMAND("THRESHOLD",THRESHOLD,set,exp,0xffffffff, 0));
         exp.AddPMCommand(CREATEPMCOMMAND("RELEASE",RELEASE,set,exp,0xffffffff, 0));


         if(IsPerfTrace()||UsesCudaCyclestats()) {
             // Do nothing
             ;
         } else {
             //Add modeB/E triggers when running functional tests
             exp.AddPMCommand(CREATEPMCOMMAND(end_exp_string, STARTEXPERIMENT,readback_write,exp,0xffffffff, start_experiment));
         }

         for (int i = 0; i < (int)counterNames.size(); i++) {
			 RegInfo regInfo = GetRegInfoFor(counterNames[i], exp);
             if (!skipRegWrites || (skipRegWrites && regInfo.counterDescription.compare(regInfo.counterDescription.size()-6,6,"_count")==0))
                 exp.AddPMCommand(CREATEPMCOMMAND2(regInfo.counterDescription, regInfo.pm_register, readback, exp, 0xffffffff, 0, regInfo.regType.c_str(), regInfo.multiplier));
         }

         exp.AddPMCommand(CREATEPMCOMMAND(pm_control_exp_string,CONTROL,readback, exp,0xffffffff, 0));

         if(GlobalTriggerEnabled()){
             exp.AddPMCommand(CREATEPMCOMMAND("GLOBAL_TRIGGER_START",TRIGGER_GLOBAL,set,exp,0x00000010,0x00000010));
             exp.AddPMCommand(CREATEPMCOMMAND("GLOBAL_TRIGGER_STOP",TRIGGER_GLOBAL,readback_write,exp,0x00000020,0x00000020));
         }

         if(exp.GetIsMerged()) {
             // Alias elapsed and cycle count for trivial modeA -> modeB merger, ensure report CYCLECNT from ELAPSED register
             exp.AddPMCommand(CREATEPMCOMMAND(exp.GetCounterDescription(PML::Experiment::PM_CYCLE),    ELAPSED,    readback,exp,0xffffffff,0));
             exp.AddPMCommand(CREATEPMCOMMAND(exp.GetCounterDescription(PML::Experiment::PM_ELAPSED),  ELAPSED,    readback,exp,0xffffffff,0));
         } else {
             exp.AddPMCommand(CREATEPMCOMMAND(exp.GetCounterDescription(PML::Experiment::PM_CYCLE),    CYCLECNT,   readback,exp,0xffffffff,0));
             exp.AddPMCommand(CREATEPMCOMMAND(exp.GetCounterDescription(PML::Experiment::PM_ELAPSED),  ELAPSED,    readback,exp,0xffffffff,0));
         }
     }

    else if( exp.GetMode() == PMCS_MODE_A ) {
        control |= getPMRegisterValue(pdomainname,CONTROL_MODE_A);
        control |= getPMRegisterValue(pdomainname,CONTROL_CTXSW_MODE_DISABLED);

        if(IsDfdTrace()) {
            control |= getPMRegisterValue(pdomainname,CONTROL_DRIVE_DFD_TRIGGER_DEBUG);
        }

        //Insert the starting values
        exp.AddPMCommand(CREATEPMCOMMAND("TRIGGERCNT",TRIGGERCNT,set,exp,0xffffffff, exp.GetTriggerCount()));
        exp.AddPMCommand(CREATEPMCOMMAND("SAMPLECNT",SAMPLECNT,set,exp,0xffffffff, exp.GetSampleCount()));
        exp.AddPMCommand(CREATEPMCOMMAND("DFD_CNT_UPPER",DFD_CNT_UPPER,set,exp,0xffffffff, 0));
        exp.AddPMCommand(CREATEPMCOMMAND("THRESHOLD",THRESHOLD,set,exp,0xffffffff, exp.GetThreshold()));

        exp.AddPMCommand(CREATEPMCOMMAND(exp.GetCounterDescription(PML::Experiment::PM_EVENT),    EVENTCNT,   readback,exp,0xffffffff,0));
        exp.AddPMCommand(CREATEPMCOMMAND(exp.GetCounterDescription(PML::Experiment::PM_TRIGGER0), TRIGGERCNT, readback,exp,0xffffffff,0));
        exp.AddPMCommand(CREATEPMCOMMAND(exp.GetCounterDescription(PML::Experiment::PM_THRESH),   THRESHCNT,  readback,exp,0xffffffff,0));
        exp.AddPMCommand(CREATEPMCOMMAND(exp.GetCounterDescription(PML::Experiment::PM_SAMPLE),   SAMPLECNT,  readback,exp,0xffffffff,0));
        exp.AddPMCommand(CREATEPMCOMMAND(exp.GetCounterDescription(PML::Experiment::PM_CYCLE),    CYCLECNT,   readback,exp,0xffffffff,0));
        exp.AddPMCommand(CREATEPMCOMMAND(exp.GetCounterDescription(PML::Experiment::PM_ELAPSED),  ELAPSED,    readback,exp,0xffffffff,0));
        exp.AddPMCommand(CREATEPMCOMMAND(pm_control_exp_string,CONTROL,readback, exp,0, 0));
    }
    
    UINT32 op,sel;

    exp.AddPMCommand(CREATEPMCOMMAND("CONTROL",CONTROL,set, exp,0xffffffff, control));

    if(exp.GetMode() == PMCS_MODE_B || exp.GetMode() == PMCS_MODE_E || exp.GetMode() == PMCS_MODE_U)
    {
        if(exp.GetEngine())
        {
            exp.AddPMCommand(CREATEPMCOMMAND("ENGINE_SEL",ENGINE_SEL,set,exp,0xffffffff,*(exp.GetEngine()->GetSelect())));
        }else
            exp.AddPMCommand(CREATEPMCOMMAND("ENGINE_SEL",ENGINE_SEL,set,exp,0xffffffff,m_prog->GetSignalID("perf_trigger",domainname,exp.GetInstance(),0)));
    }

    if(exp.GetTrigger1())
    {
        sel = *(exp.GetTrigger1()->GetSelect());
        op = *(exp.GetTrigger1()->GetOp());
    }else{
        op = sel = 0;
    }
    exp.AddPMCommand(CREATEPMCOMMAND("TRIG1_SEL",TRIG1_SEL,set,exp,0xffffffff, sel));
    exp.AddPMCommand(CREATEPMCOMMAND("TRIG1_OP",TRIG1_OP,set,exp,0xffffffff, op));
    
    if(exp.GetSample())
    {
        sel = *(exp.GetSample()->GetSelect());
        op = *(exp.GetSample()->GetOp());
    }else{
        op = sel = 0;
    }
    exp.AddPMCommand(CREATEPMCOMMAND("SAMPLE_SEL",SAMPLE_SEL,set,exp,0xffffffff, sel));
    exp.AddPMCommand(CREATEPMCOMMAND("SAMPLE_OP",SAMPLE_OP,set,exp,0xffffffff, op));
    
    if(exp.GetClearFlag() && exp.GetMode() != PMCS_MODE_C)
        op = *(exp.GetClearFlag()->GetOp());
    else
        op = 0;
    exp.AddPMCommand(CREATEPMCOMMAND("CLRFLAG_OP",CLRFLAG_OP,set,exp,0xffffffff, op));

    if(exp.GetSetFlag()  && exp.GetMode() != PMCS_MODE_C)
        op = *(exp.GetSetFlag()->GetOp());
    else
        op = 0;
    exp.AddPMCommand(CREATEPMCOMMAND("SETFLAG_OP",SETFLAG_OP,set,exp,0xffffffff, op));
    
    if(exp.GetEvent()){
        sel = *(exp.GetEvent()->GetSelect());
        op  = *(exp.GetEvent()->GetOp());
    }else{
        sel = op = 0;
    }
    exp.AddPMCommand(CREATEPMCOMMAND("EVENT_SEL",EVENT_SEL,set,exp,0xffffffff, sel));
    exp.AddPMCommand(CREATEPMCOMMAND("EVENT_OP",EVENT_OP,set,exp,0xffffffff, op));

    if(exp.GetTrigger0()){
        sel = *(exp.GetTrigger0()->GetSelect());
        op  = *(exp.GetTrigger0()->GetOp());
    }else{
        sel = op = 0;
    }
    exp.AddPMCommand(CREATEPMCOMMAND("TRIG0_SEL",TRIG0_SEL,set,exp,0xffffffff, sel));
    exp.AddPMCommand(CREATEPMCOMMAND("TRIG0_OP",TRIG0_OP,set,exp,0xffffffff, op));

    // disable protecting watchbus clamps
    exp.AddPMCommand(CREATEPMCOMMAND("CLAMP_CYA_CONTROL",CLAMP_CYA_CONTROL,set,exp,0xffffffff, cya_clamp_control));

    if( exp.GetMode() == PMCS_MODE_A ) {
        exp.AddPMCommand(CREATEPMCOMMAND("STARTEXPERIMENT",STARTEXPERIMENT,set,exp,0xffffffff, start_experiment));
    }

    if( exp.GetMode() == PMCS_MODE_B ) {
        if(IsPerfTrace()||UsesCudaCyclestats()) {
            // Do nothing
            ;
        } else {
            //Add modeB/E triggers when running functional tests
            exp.AddPMCommand(CREATEPMCOMMAND("STARTEXPERIMENT",STARTEXPERIMENT,set,exp,0xffffffff, start_experiment));
        }
    }
    return true;
}

UINT32 GF100ChipManager::getRouterRegisterAddress(PMREGISTER RegisterID, const std::string &domain, const int chiplet) const{
    int coffset = 0x200 * chiplet; ///Note this is currently not available anywhere directly, and could change in future variants
    string domainName = convertDomain2PerfMonChipletName(domain);

    switch(RegisterID)
    {
        case ROUTER_GLOBAL_CNTRL:
            if(domainName == "gpc"){
                return NV_PERF_PMMGPCROUTER_GLOBAL_CNTRL + coffset;
            }else if(domainName == "fbp"){
                return NV_PERF_PMMFBPROUTER_GLOBAL_CNTRL + coffset;
            }else{ ///This handles the SYS case and the default so that we at least attempt to disable the CG
                return NV_PERF_PMMSYSROUTER_GLOBAL_CNTRL;
            }
        case ENGINE_STATUS :
            if(domainName == "gpc"){
                return NV_PERF_PMMGPCROUTER_ENGINESTATUS + coffset;
            }else if(domainName == "fbp"){
                return NV_PERF_PMMFBPROUTER_ENGINESTATUS + coffset;
            }else{ ///This handles the SYS case and the default so that we at least attempt to disable the CG
                return NV_PERF_PMMSYSROUTER_ENGINESTATUS;
            }
        default :
            break;
    }
    printf("******* ERROR: GF100ChipManager::getRouterRegisterAddress regval=%d\n", RegisterID);
    return 0;
}

UINT32 GF100ChipManager::getPMRegisterAddress(const std::string &domain, PMREGISTER RegisterID,const int chiplet, const int index, const int pchiplet) const
{
    UNUSED(pchiplet);

    const PerfMon* pm = m_prog->GetPerfMon(domain);
    int offset = pm->getIntVariable("offsetfromPMMSYS");
    int domain_index  = pm->getIntVariable("index");
    int coffset = pm->getIntVariable("chipletoffset") * chiplet;

    offset = coffset + offset;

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
        case FBP_TRIGGER_STOP_MASK:
            return NV_PERF_PMASYS_FBP_TRIGGER_STOP_MASK;
        case GPC_TRIGGER_CONFIG_MIXED_MODE:
            return NV_PERF_PMASYS_GPC_TRIGGER_CONFIG_MIXED_MODE;
        case SYS_TRIGGER_CONFIG_MIXED_MODE:
            return NV_PERF_PMASYS_SYS_TRIGGER_CONFIG_MIXED_MODE;
        case FBP_TRIGGER_CONFIG_MIXED_MODE:
            return NV_PERF_PMASYS_FBP_TRIGGER_CONFIG_MIXED_MODE;
        case ROUTER_GLOBAL_CNTRL:
            return getRouterRegisterAddress(ROUTER_GLOBAL_CNTRL,domain,chiplet);
        case ROUTER_ENGINESTATUS:
            return getRouterRegisterAddress(ROUTER_ENGINESTATUS,domain,chiplet);
        case PMA_ENGINESTATUS:
            return NV_PERF_PMASYS_ENGINESTATUS;
        case PMACONTROL:
            return NV_PERF_PMASYS_CONTROL;
        case WATCH:
            return NV_PERF_PMMSYS_WATCH(domain_index, index) + offset;
        case PMASYS_MEM_BYTES:
            return NV_PERF_PMASYS_MEM_BYTES;
        case PMASYS_MEM_BUMP:
            return NV_PERF_PMASYS_MEM_BUMP;
        default:
            return 0;
    };

}

//Because there are any number of values its easiest to use macros to create a function
// to access all this information
#define GETPMVAL(d,r,f,c) case r ## f ## c: \
    return DRF_DEF(d,r,f,c)

#define GETPMREGSHIFT(d,r,f) case r ## f : \
    return DRF_SHIFT(d##r##f)

#define GETPMVALFORDFD(d) case CONTROL_DRIVE_DFD_TRIGGER_DEBUG: \
            return ((d ## CONTROL_DRIVE_DFD_TRIGGER_DEBUG)<< DRF_SHIFT(d ## CONTROL_DRIVE_DFD_TRIGGER)) 

#define CREATEREGVALSWITCHSTATEMENT(d) 	if(regprefix == #d) \
{ \
    switch(regval){ \
    GETPMVAL(d,CONTROL,_ADDTOCTR,_TRIG4); \
    GETPMVAL(d,CONTROL,_ADDTOCTR,_TRIG6); \
    GETPMVAL(d,CONTROL,_ADDTOCTR,_EVENT4); \
    GETPMVAL(d,CONTROL,_ADDTOCTR,_EVENT6); \
	GETPMVAL(d,CONTROL,_ADDTOCTR,_VIVEK); \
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
    GETPMREGSHIFT(d,CONTROL,_PERFMONID); \
    GETPMVAL(d,CLAMP_CYA_CONTROL,_ENABLECYA,_ENABLE); \
    GETPMVAL(d,CLAMP_CYA_CONTROL,_ENABLECYA,_DISABLE); \
    GETPMVAL(d,STARTEXPERIMENT,_START,_DOIT); \
    GETPMVAL(d,ENGINESTATUS,_STATUS,_EMPTY); \
    GETPMVAL(d,CONTROL,_MODEC_4X16_4X32,_DISABLE); \
    GETPMVALFORDFD(d); \
    default: \
             return 0; \
}; \
}


#define CREATEROUTERREGVALSWITCHSTATEMENT(d)  if(regprefix == #d) \
{ \
    switch(regval){ \
    GETPMVAL(d,GLOBAL_CNTRL,_HOLD_MODEC,_TRUE); \
    GETPMVAL(d,GLOBAL_CNTRL,_HOLD_MODEC,_FALSE); \
    GETPMVAL(d,GLOBAL_CNTRL,_HOLD_TIMEBASES,_TRUE); \
    GETPMVAL(d,GLOBAL_CNTRL,_HOLD_TIMEBASES,_FALSE); \
    GETPMVAL(d,ENGINESTATUS,_STATUS,_EMPTY); \
    default: \
             return 0; \
}; \
}

#define CREATEPMAREGVALSWITCHSTATEMENT(d)  if(regprefix == #d) \
{ \
    switch(regval){ \
    GETPMVAL(d,CONTROL,_STREAM,_ENABLE); \
    GETPMVAL(d,CONTROL,_PMACTXSW_MODE,_DISABLE); \
    GETPMVAL(d,CONTROL,_MEMBUF_CLEAR_STATUS,_DOIT); \
    GETPMVAL(d,CONTROL,_UPDATE_BYTES,_DOIT); \
    GETPMVAL(d,ENGINESTATUS,_STATUS,_EMPTY); \
    default: \
             return 0; \
}; \
}

#define CREATEPMAREGMASKSWITCHSTATEMENT(d) if(regprefix == #d) \
{ \
    switch(regval){ \
    GETPMMASK(d,CONTROL,_UPDATE_BYTES); \
    GETPMMASK(d,ENGINESTATUS,_STATUS); \
    default: \
             return 0; \
}; \
}

#define CREATEPMREGMASKSWITCHSTATEMENT(d) if(regprefix == #d) \
{ \
    switch(regval){ \
    GETPMMASK(d,ENGINESTATUS,_STATUS); \
    default: \
             return 0; \
}; \
}

#define CREATEROUTERREGMASKSWITCHSTATEMENT(d) if(regprefix == #d) \
{ \
    switch(regval){ \
    GETPMMASK(d,ENGINESTATUS,_STATUS); \
    GETPMMASK(d,GLOBAL_CNTRL,_HOLD_MODEC); \
    GETPMMASK(d,GLOBAL_CNTRL,_HOLD_TIMEBASES); \
    default: \
             return 0; \
}; \
}



UINT32 GF100ChipManager::getPMARegisterValue(PMREGISTER regval) const
{
    string regprefix = "NV_PERF_PMASYS_";
    CREATEPMAREGVALSWITCHSTATEMENT(NV_PERF_PMASYS_);

    printf("******* ERROR: GF100ChipManager::getPMARegisterValue  regval=%d\n", regval);
    exit(1);

    return 0;

}

UINT32 GF100ChipManager::getPMARegisterMask(PMREGISTER regval) const
{
    string regprefix = "NV_PERF_PMASYS_";
    CREATEPMAREGMASKSWITCHSTATEMENT(NV_PERF_PMASYS_);
    printf("******* ERROR: GF100ChipManager::getPMARegisterMask regval=%d\n", regval);
    exit(1);
}

UINT32 GF100ChipManager::getPMRegisterMask(const std::string &domain, PMREGISTER regval,const bool isRouter) const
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

    printf("******* ERROR: GF100ChipManager::getPMRegisterMask regval=%d\n", regval);
    exit(1);
}



UINT32 GF100ChipManager::getPMRegisterValue(const std::string &domain, PMREGISTER regval,const bool isRouter) const
{
    string regprefix = m_prog->GetPerfMon(domain)->getStringVariable("regprefix");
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

    printf("******* ERROR: GF100ChipManager::getPMRegisterValue could not parse domain=%s, regval=%d\n", domain.c_str(), regval);
    exit(1);

    return 0;
}

int GF100ChipManager::GetUniquePerfmonID(const string& fullDomain)
{
    map<string,unsigned>::iterator itr;
    if((itr = m_domainToIdMap.find(fullDomain))!=m_domainToIdMap.end())
    {
        return itr->second;
    }
    else
    {
        if(m_uniqueIdCounter >= 256)
        {
            printf("Unique ID limit reached for PERFMON_ID. Exiting.\n");
            exit(1);
        }
        m_domainToIdMap[fullDomain] = m_uniqueIdCounter++;
    }
    return m_domainToIdMap[fullDomain];
}


int GF100ChipManager::GetUniquePerfmonID(const Experiment *exp) 
{
    string pdomainname = exp->GetPhysicalDomainName();
    int domain_id = exp->GetChiplet();
    
    if ((exp->GetDomainName().find("ltc") != std::string::npos) && (-1 != exp->GetPhysicalChiplet())) {
        domain_id = exp->GetPhysicalChiplet();
    }
    std::ostringstream oss;
    oss << pdomainname << "_chiplet" << domain_id;
    string fullDomain = oss.str();
    return GetUniquePerfmonID(fullDomain);
}

bool GF100ChipManager::IsDefined(PMREGISTER reg) const {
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
