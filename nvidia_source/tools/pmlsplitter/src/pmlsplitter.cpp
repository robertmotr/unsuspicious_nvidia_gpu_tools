#include "pmlsplitter.h"
#include "Functors.h"
#include "errno.h"
#include "sys/stat.h"
#include "sys/types.h"
#include "external/json/picojson.h"

using namespace std;
using namespace PML;

//LCOV_EXCL_START
//This is just a string that is output with the DisplayVersion function
//Adding a chip here is for debug purposes primarily, and does not affect which chips are
// actually supported
bool InputDirectoryExists(const string& dirPath) {
    struct stat dirInfo;
    if(stat(dirPath.c_str(), &dirInfo) != 0) {
        return false;
    }
    return (dirInfo.st_mode & S_IFDIR);
}

bool CreateDirectory(const string& dirPath)
{
    int status; 
#if defined(_WIN32) || defined(_WIN64)
    status = _mkdir(dirPath.c_str());
#else 
    status = mkdir(dirPath.c_str(), 0777); // notice that 777 is different than 0777
#endif
    if(status!=0 && errno != EEXIST)
    {
         printf("**Error: Unable to create directory %s\n",dirPath.c_str());
         return false;
    }
    return true;
}

vector<string> split_string(const string& str, char delim)
{
    vector<string> result;
    string str1 = str;
    UINT32 i=0;
    do
    {
        while(i<str1.length() && str1[i] !=  delim)
            i++;
        result.push_back(str1.substr(0,i));
        if(i+1 >= str1.length())
            str1 = "";
        else
            str1 = str1.substr(i+1);
        i = 0;
    } while(str1.length());

    return result;
}


void Pmlsplitter::setChipId(pmcsChipId id)
{
    s_chipEnum = id;
    s_chipIdSet = true;
}

pmcsChipId Pmlsplitter::getChipId() const
{
    return s_chipEnum;
}

bool Pmlsplitter::isChipIdSet() const 
{
    return s_chipIdSet;
}

PmProgramming* Pmlsplitter::getProgGuide() const
{
    return s_pmProgGuide;
}

bool Pmlsplitter::loadProgGuide(const string& path)
{
    if(!s_pmProgGuide)
        s_pmProgGuide = new PmProgramming;
    if(! s_pmProgGuide->InitializePmProgGuide(path))
    {
        delete s_pmProgGuide;
        s_pmProgGuide = NULL;
        return false;
    }
    s_progGuidePath = path;
    s_hwpmEnabled = true;
    return true;
}

bool Pmlsplitter::loadSmpcProgGuide(const string& path)
{
    if(!s_pmProgGuide)
        s_pmProgGuide = new PmProgramming;
    if(! s_pmProgGuide->InitializeSmpcProgGuide(path))
    {
        delete s_pmProgGuide;
        s_pmProgGuide = NULL;
        return false;
    }
    s_smpcProgGuidePath = path;
    s_smpcEnabled = true;
    return true;
}


void Pmlsplitter::setProgGuideRoot(const string& path)
{
    s_exeRoot = path;
}

const string& Pmlsplitter::getProgGuidePath() const
{
    return s_progGuidePath;
}

void Pmlsplitter::setFormat(pmcsOutputType type) 
{
    s_format = type;
    s_formatSet = true;
}

pmcsOutputType Pmlsplitter::getFormat() const 
{
    return s_format;
}
bool Pmlsplitter::isFormatSet() const 
{
    return s_formatSet;
}
bool Pmlsplitter::hasProgGuideInLibrary(const string& name)
{
   if(s_pmProgGuideMap.find(name)!=s_pmProgGuideMap.end()) 
   {
       return true;
   }
   return false;
}

bool Pmlsplitter::clearProgGuideInLibrary(const string& name) 
{
    map<string,PmProgramming*>::iterator itr = s_pmProgGuideMap.find(name);
    if(itr == s_pmProgGuideMap.end()) return false;
    delete itr->second;
    s_pmProgGuideMap.erase(itr);
    return true;
}
bool Pmlsplitter::addProgGuideToLibrary(const string& name, PmProgramming *guide) 
{
    s_pmProgGuideMap[name] = guide;
    return true;
}

bool Pmlsplitter::loadProgGuideFromLibrary(const string& name)
{
    map<string,PmProgramming*>::iterator itr = s_pmProgGuideMap.find(name);
    if(itr == s_pmProgGuideMap.end()) return false;
    s_pmProgGuide = itr->second;
    s_hwpmEnabled = true;
    return true;
}

PmProgramming* Pmlsplitter::getProgGuideFromLibrary(const string& name)
{
    map<string,PmProgramming*>::iterator itr = s_pmProgGuideMap.find(name);
    if(itr == s_pmProgGuideMap.end()) return NULL;
    return itr->second;
}

bool Pmlsplitter::loadExplist(const string& path)
{
    if(!ReadUsedExperiments(path,s_usedExperimentList)) {
        return false;
    }
    s_experimentListFilename = path;
    return true;
}

bool Pmlsplitter::loadExplist2(const string& path)   
{
    if (!ReadUsedExperiments(path, s_usedExperimentList2)) {
        return false;
    }
    s_experimentList2Filename = path;
    return true;
}


bool Pmlsplitter::loadSmpcExplist(const string& path)
{
    if(!ReadUsedExperiments(path,s_usedSmpcExperimentList)) {
        return false;
    }
    s_smpcExperimentListFilename = path;
    return true;
}

bool Pmlsplitter::loadDifferentialTriggeringConfig(const string& path) {

    using namespace picojson;
    ifstream ifs(path.c_str());
    string content( (std::istreambuf_iterator<char>(ifs) ),(std::istreambuf_iterator<char>()) );

    value v;
    std::string err = parse(v, content);
    if (! err.empty()) {
        std::cerr << "***Error: loadDifferentialTriggeringConfig: " << err << std::endl;
        return false;
    }
    
    if(!v.contains("differential_trigger_rate")) {
        std::cerr << "***Error: loadDifferentialTriggeringConfig: Json doesn't have contain 'differential-trigger-rate'\n";
        return false;
    }
    value& v1 = v.get("differential_trigger_rate");
    if(!v1.is<value::array>()) {
        std::cerr << "***Error: loadDifferentialTriggeringConfig: \"differential_trigger_rate\" has be an array. Fix the differential_trigger json config\n";
        return false;
    }

    value::array& arr = v1.get<value::array>();

    for (unsigned i=0;i<arr.size();i++) 
    {
        value& domainMap = arr.at(i);
        if(!domainMap.is<object>()) 
        {
            std::cout<<"***Error: loadDifferentialTriggeringConfig: this is not an a map in the json\n"<<std::endl;
        }
        const picojson::value::object& domainObj = domainMap.get<picojson::object>();
        for (picojson::value::object::const_iterator itr = domainObj.begin(); itr != domainObj.end();++itr) {
            if(!(itr->second).is<double>()) {
                std::cerr<<"***Error: loadDifferentialTriggeringConfig: Value of domain \'"<<itr->first<<"\'is not Integer. Fix the json config\n"<<std::endl;
                return false;
            }
            s_pmmDifferentialTriggerMap[itr->first] = (UINT32)(itr->second.get<double>());
        }
    }
    return true;
}


const string& Pmlsplitter::getExpListPath() const 
{
    return s_experimentListFilename;
}

const string& Pmlsplitter::getExpList2Path() const
{
    return s_experimentList2Filename;
}

const string& Pmlsplitter::getSmpcExpListPath() const 
{
    return s_smpcExperimentListFilename;
}

void Pmlsplitter::enableExperiment(const string& name) 
{
    s_usedExperimentList[name] = 0;
}

map<string,unsigned>& Pmlsplitter::getExpList()
{
    return s_usedExperimentList;
}

map<string,unsigned>& Pmlsplitter::getSmpcExpList()
{
    return s_usedSmpcExperimentList;
}


void Pmlsplitter::clearUsedExperiments() 
{
    s_usedExperimentList.clear();
}

bool Pmlsplitter::loadPMGrouping(const string& path)
{
    if(!ReadGroupExperiments(path,s_pmgrouping))
    {
        delete  s_pmgrouping;
        s_pmgrouping = new PMGrouping;
        return false;
    }
    s_groupListFilename = path;
    return true;

}

const string& Pmlsplitter::getGroupListPath() const 
{
    return s_groupListFilename;
}

PMGrouping* Pmlsplitter::getPMGrouping()
{
    return s_pmgrouping;
}

bool Pmlsplitter::loadFsConfig(const string& path)
{
     bool collapse_physical_partitions_to_logical = (s_format == PMCS_OUTPUT_TYPE_MODS || s_format == PMCS_OUTPUT_TYPE_CUDA_CYCLESTATS || s_format == PMCS_OUTPUT_TYPE_SIGDUMP || s_smpcEnabled)
                         && (s_chipEnum >= PMCS_CHIP_GK104);
     s_fsConfig->init(s_chipEnum);
     if(! s_fsConfig->LoadFromXML(path,collapse_physical_partitions_to_logical))
     {
         delete s_fsConfig;
         s_fsConfig = new FloorsweepingConfig();
         return false;
     }
     s_fsConfig->ModifyFsConfigForChip(getChipId());
     s_fsFilename = path;

     return true;
}

FloorsweepingConfig* Pmlsplitter::getFsConfig()
{
    return s_fsConfig;
}

const string& Pmlsplitter::getFsFilePath() const 
{
    return s_fsFilename;
}

void Pmlsplitter::setExperimentsFromGuide()
{
    s_experimentsFromProgGuide = true;
}

void Pmlsplitter::addHwpmSignalFilter(const string& path)
{
    s_hwpmSignalFilter.push_back(path);
}

void Pmlsplitter::enableTestPerfmux()
{
    s_test_perfmux = true;
}

void Pmlsplitter::setMaxPasses(Uint32 max)
{
    s_max_passes = max;
}

void Pmlsplitter::setRandomSeed(Uint32 seed)
{
    s_random_seed = seed;
}

void Pmlsplitter::setMinChiplet(Uint32 min)
{
    s_chiplet = min;
}

Uint32 Pmlsplitter::getMinChiplet()
{
    return s_chiplet;
}


void Pmlsplitter::setMaxChiplet(Uint32 max)
{
    s_chipletmax = max;
}

Uint32 Pmlsplitter::getMaxChiplet()
{
    return s_chipletmax;
}

void Pmlsplitter::setMinInstance(Uint32 min) 
{
    s_instance = min;
}

Uint32 Pmlsplitter::getMinInstance()
{
    return s_instance;
}

void Pmlsplitter::setMaxInstance(Uint32 max)
{
    s_instancemax = max;
}

Uint32 Pmlsplitter::getMaxInstance()
{
    return s_instancemax;
}

void Pmlsplitter::setMustPassHwpm()
{
    s_must_pass_hwpm = true;
}

void Pmlsplitter::setUseGlobalTrigger()
{
    s_useGlobalTrig = true;
}

void Pmlsplitter::setWarnOnFloorswept()
{
    s_warn_on_floorswept = true;
}

void Pmlsplitter::setForceExperiment(const string& name)
{
    s_force_exp_name = name;
    s_force_exp = true;
}
void Pmlsplitter::setMergeType(pmcsMergeType type)
{
    s_mergetype = type;
}

void Pmlsplitter::setForceModeE()
{
    s_forceModeE = true;
}

void Pmlsplitter::enableModeE()
{
    s_onlyModeE = true;
}

void Pmlsplitter::enableModeC()
{
    s_onlyModeC = true;
}

void Pmlsplitter::enableTpulse()
{
    s_tpulseEnable = true;
    s_tpulseFreq = 2;
}

bool Pmlsplitter::setTpulseFreq(Uint32 freq)
{
    if(!(freq) || (freq&(freq-1)))
    {
        printf("Invalid value for tpulse_freq = %d, it has to be of form 2^n\n", s_tpulseFreq);
        return false;
    }

    s_tpulseFreq = freq;
    return true;
}

bool Pmlsplitter::setCauTpulseFreq(Uint32 freq)
{
    if(!(freq) || (freq&(freq-1)))
    {
        printf("Invalid value for tpulse_freq = %d, it has to be of form 2^n\n", s_cauTpulseFreq);
        return false;
    }

    s_cauTpulseFreq = freq;
    return true;
}

bool Pmlsplitter::setCauQuiescentTimeout(Uint32 timeoutPeriod)
{
    if(!(timeoutPeriod) || (timeoutPeriod&(timeoutPeriod-1)) || !(timeoutPeriod & 0x55555555) )
     {
        printf("Invalid value for CAU Quiescent Timeout = %d, it has to be of form 4^n\n",timeoutPeriod);
        return false;
     }

     s_cauQuiescentTimeoutPeriod = timeoutPeriod;
     return true;
}

void Pmlsplitter::enablePMApulse()
{
    s_pmapulseEnable = true;
    s_pmapulseFreq = 4096;
}

bool Pmlsplitter::setPMApulseFreq(Uint64 freq)
{
    s_pmapulseFreq = freq;
    return true;
}

void Pmlsplitter::setPMApulseWindowInside(bool enable) 
{
    s_pmapulseEnableWindowInside = enable;
}

void Pmlsplitter::enablePMARecord(bool enable )
{
    s_pmaRecordEnable = enable;
}

void Pmlsplitter::enablePMMTrigRcvModeCEnable(bool enable)
{
    s_pmmTrigRcvModeCEnable = enable;
}


bool Pmlsplitter::setOutputDirectory(const string& dir)
{
    if(!InputDirectoryExists(dir))
    {
         printf("Output directory %s doesn't exist.creating the directory\n",dir.c_str());
	 if(!CreateDirectory(dir))
	 {
	     printf("**Error: Unable to create directory = %s!\n",dir.c_str());
	     return false;
         }
    }
    s_pmlOutputDirectory = dir;
    return true;
}

void Pmlsplitter::setDisableAddClocks()
{
    s_disableAddClocks = true;
}

void Pmlsplitter::setEnableMultiSignalMux()
{
    s_enableMultiSignalMuxForSigdump = true;
}

void Pmlsplitter::setSMCConfig(Uint32 smc_config)
{
    s_smc_config = smc_config;
}
Uint32 Pmlsplitter::getSMCConfig()
{
    return s_smc_config;
}

bool Pmlsplitter::isMultiSignalMuxEnabled()
{
    return s_enableMultiSignalMuxForSigdump;
}


void Pmlsplitter::initFileData()
{
    s_fileData = new File;
}


bool Pmlsplitter::loadPMLFile(const string &path)
{
    s_fileData = new File;
    if(!PML::Read(path.c_str(), *s_fileData))
    {
        delete s_fileData;
        s_fileData = NULL;
        return false;
    }
    s_pmlInputFilename = path;
    return true;
}

bool Pmlsplitter::loadSiglist(const string &path)
{
    s_siglistFileData = new File;
    if(!PML::Read(path.c_str(),*s_siglistFileData))
    {
        delete s_siglistFileData;
        s_siglistFileData  = NULL;
        return false;
    }
    s_siglistFilePath = path;
    return true;
}

File* Pmlsplitter::getFileData()
{
    return s_fileData;
}

File* Pmlsplitter::getSiglistFileData()
{
    return s_siglistFileData;
}

void Pmlsplitter::enableCrossDomainCheck(bool enable)
{
    s_acrossDomainChecks = enable;
}

bool Pmlsplitter::enablePtimer(const string &domain)
{
    if(domain == "all")
    {
        s_enablePtimerForAllDomains = true;
    }
    else
    {
        if(domain.find("gpc")==string::npos)
        {
            printf("PTimer cannot be enabled for non-GPC domains!\n");
            return false;
        }
        else
            s_ptimerDomains.push_back(domain);
    }
    s_enablePtimer = true;
    return true;
}

Uint32 Pmlsplitter::getNumPasses() 
{
    Uint32 passesCount = s_expGroups.size();
    return passesCount;
}

void Pmlsplitter::enforceOnePass()
{
    s_enforceOnePass = true;
}

bool Pmlsplitter::setPmaRecordPulseCounter(int period)
{
    if(!(period ==1 || period==8 || period==16 || period==32))
    {
        printf("Error: Invalid pma_record_pulse_counter passed. Value should be either 1,8,16,32\n");
        return false;
    }
    s_pmaRecordPulseCounterPeriod = period;
    return true;
}

void Pmlsplitter::enablePmaInsertTrigger(bool enable)
{
    s_pmaInsertTrigger = enable;
}

void Pmlsplitter::setPMMDropOverflowRecords(bool enable)
{
    s_pmmDropOverflowRecords = enable;
}


void Pmlsplitter::setCheckPerfmuxGroup(bool enable) 
{
    s_checkPerfmuxGroup = enable;
}

const string& Pmlsplitter::getSmpcProgGuidePath() const
{
    return s_smpcProgGuidePath;
}

void Pmlsplitter::enableSMPCAggregate()
{
    s_smpcAggregateEnabled = true;
}

void Pmlsplitter::enableTemporalSMPC()
{
    s_smpcStreamoutEnabled = true;
}

void Pmlsplitter::setSmpcOverflowVal(int overflow) 
{
    s_smpcOverflowVal = overflow;
}

void Pmlsplitter::setPMARecordEngineVal(int pmaRecordEngine) 
{
    s_pmaRecordEngine = pmaRecordEngine;
}

Int32 Pmlsplitter::getSmpcOverflowVal() const
{
    return s_smpcOverflowVal;
}

bool Pmlsplitter::setCoalesceTimeoutCycles(string cycles)
{
    if(!(cycles =="0" || cycles=="32" || cycles=="64" || cycles=="256" || cycles=="1K" || cycles=="4K" || cycles=="16K"))
    {
        printf("Error: Invalid pma_coalesce_timeout_cycles passed. Value should be either on of these (0 / 32 / 64 / 256 / 1K / 4K / 16K) \n");
        return false;
    }
    if(cycles.find("K") != string::npos) {
        cycles = cycles.substr(0, cycles.size()-1); // remove last char "K" and append 000
        cycles += "000";
    }
    s_pma_coalesce_timeout_cycles = atoi(cycles.c_str());
    return true;
}


void Pmlsplitter::DisplayVersion(bool display_chips){
    printf("PMLSplitter Changelist: %s\n Build Date: %s\n",pmlsplitter_changelist.c_str(), pmlsplitter_build_date.c_str());
    if(display_chips) {
       printf(" Includes support for chips-\n");
       ConfigManager *mgr = ConfigManager::getInstance();
       mgr->printAllSupportedChips();
    }
}

void Pmlsplitter::Usage()
{
#if !defined __NDA__
    printf("Pmlsplitter usage: \n");
    printf("\nRequired options)\n");
    printf("\t-chip CHIP                : Which chip to use.  Run pmlsplitter -list_chips to see full list of supported chips\n");
    printf("\t-output_format MODE       : What type of output to generate.  Supported modes are:\n");
    printf("\t                            mods, cuda_cyclestats, perfalyze, perfalyze_noclocks, \n");
    printf("\t                            sigdump, sigdump_full, experiment_signallist\n");
    printf("\t-i input_pml_file         : Load experiments from specified pml file required option, unless running in sigdump mode\n");
    printf("\t-o output_directory       : Where to output results\n");
    printf("\t-p PATH                   : To pass HWPM programming guide. This is mandatory for HWPM flow.\n");
    printf("\t-smpc_p PATH              : To pass programming guide for SMPC flow. This is mandatory for enabling SMPC flow.\n");

    printf("\nOptional\n");
    printf("\t-root_dir Root_directory  : Directory where the chips folder is present for picking programming guides.\n");
    printf("\t-list_chips               : Prints all the supported chips by pmlsplitter\n");
    printf("\t                            will generate programming guides header file for these requested chips with name \'pm_prog_guide.h\' in output directory.\n");
    printf("\t-perf                     : Running perf test, use intrace triggers for modeB,E\n");
    printf("\t-dfd                      : Running dfd test\n");
    printf("\t-dfd_trig_mode            : Choose dfd trigger mode , it could be either normal or backpressure. normal being the default \n");
    printf("\t-e experiment_list_file   : Text files containing list of experiments to output\n");
    printf("\t-e2 experiment_list_file  : Secondary Text files containing list of experiments for mixed mode support \n");
    printf("\t-instance FROM[:TO]       : Only generate experiments/signals for specified instance(s)\n");
    printf("\t-chiplet  FROM[:TO]       : Only generate experiments/signals for specified chiplet(s)\n");
    printf("\t-floorsweeping filename   : Load the floorsweeping configuration from the specified file\n");
    printf("\t-merge MODE               : The type of experiment merging to use. Supported modes are 'nomerge','greedy','grouped'\n");
    printf("\t-force_experiment name    : Force the addition of the named experiment in each pass\n");
    printf("\t-warnOnFloorswept         : Output a warning for floorswept experiments\n");
    printf("\t-useGlobalTrigger         : Enable output of GLOBAL_TRIGGER_START and _STOP for mods output\n");
    printf("\t-h                        : This message\n");
    printf("\t-v                        : Display version number\n");
    printf("\t-hwpm_connectivity        : Instead of reading experiments from pml files, generate them from reading pm-programming-guide\n");
    printf("\t                            This is a feature for hwpm-connectivity flow\n");
    printf("\t-hwpm_connectivity_max_passes\n");
    printf("\t                          : This is only for hwpm-connectivity flow. By this you can specify the max number of passes to be generated\n");
    printf("\t-hwpm_connectivity_random_seed\n");
    printf("\t                          : This is also applicable only for hwpm-connectivity flow. This will help you regenerate the same set of passes\n");
    printf("\t                            by using random_seed as an identifier.\n");
    printf("\t-hwpm_connectivity_test_perfmux\n");
    printf("\t                          : This is also applicable only for hwpm-connectivity flow.\n");
    printf("\t                            This argument will help in minimizing the number of passes covering good enough percentage of all the perfmux outputs.\n");
    printf("\t-siglist <file>           : Path to the vpm siglist file which contains pm signals used by pml files. This option is\n");
    printf("\t                            mandatory if '-hwpm_connectivity' option has been passed!\n");
    printf("\t-hwpm_filter <sig>        : Perform a 'contains' check on the signal names using the filters passed.\n");
    printf("\t                            You can pass this option multiple times and if signal name 'contains' any one of these,\n");
    printf("\t                            pmlsplitter will generate a pm-experiment for that signal. Default is an all-pass-filter.\n");
    printf("\t-disable_add_clocks       : Disables adding experiments to get elasped clocks for all domains in both mods and cuda_cyclestats flows.\n");
    printf("\t-generate_pmguide_header_for_chips  <chips seperated by commas>\n");
    printf("\t                          : To generate programming guide header for these chips.\n");
    printf("\t-dump_all_signals         : To dump all the hw signals across all domains and chiplets.\n");
    printf("\t-dump_used_signal         : To dump all the used signals from the use explist HWPM: signal_list.txt,  SMPC:signal_list_smpc.txt\n");    
    printf("\t-generate_exp_header      : To generate pm experiments header for the input experiments.\n");
    printf("\t-explist_inorder          : To schedule the experiments in the same order as they appear in explist, applicable for both HWPM & SMPC explists.\n");
    printf("\t-temporal                 : To program the experiments in ModeE or for temporal data.\n");
    printf("\t-temporal_modec           : To program the experiments in ModeC or for temporal data.\n");
    printf("\t-temporal_mix             : To program the experiments inMixed mode  ModeE and ModeC.\n");
    printf("\t-temporal_tpulse          : To enable TPulse in HWPMs for temporal mode.\n");
    printf("\t-temporal_tpulse_freq  <period>  or -temporal_tpulse_period  <freq>.\n");
    printf("\t                          : To set perfmon cycles per sample for t_pulse in temporal mode , default being 2 which means 2K frequency. Supported are 1,2,4,8,16,32,64\n");
    printf("\t-temporal_pmapulse        : To enable pma_pulse in HWPMs/CAUs for temporal mode.\n");
    printf("\t-temporal_pmapulse_freq  <period> or -temporal_pmapulse_period <period>.\n");
    printf("\t                          : To set perfmon cycles per sample for pma_pulse in temporal mode, default being 4096 cycles \n");
    printf("\t-temporal_pmapulse_window_inside\n");
    printf("\t                          : To specify WINDOW_INSIDE in pma_pulse mode. Default being FREERUN.\n");
    printf("\t-temporal_mods_elapsed_clks  <num_of_clocks> : \n");
    printf("\t                          : To provide the elapsed_clocks for a given mods test used to calculate the buffer needed. Default being 500000 clocks \n");
    printf("\t-temporal_buffer_size <size_in_bytes>.\n");
    printf("\t                          : To overwrite the buffer that gets allocated for temporal run in MODS.\n");
    printf("\t-cross_domain             : Schedules only cross-domain experiments and ignores rest of the experiments. By default the cross domain experiments are ignored \n");
    printf("\t-pmm_trigrcv_modec_enable : To enable writing trigcnt into mode_c packets. this would consume 1 out of 12 slots in Mode_C.\n");
    printf("\t-pmm_local_trig_enable    : To enable LOCAL TrigA,TrigB or both e.g. -pmm_local_trig_enable <domain>,<type>      [type is a, b or both]\n");
    printf("\t-pmm_local_trig_tpulse_enable    : To enable LOCAL TRIGGER TPULSE e.g. -pmm_local_trig_tpulse_enable  <domain>\n");
    printf("\t-enforce_one_pass         : To enforce one pass output, if it's not possible it will error out. \n");
    printf("\t-cross_domain             : Schedules only cross-domain experiments and ignores rest of the experiments. By default the cross domain experiments are ignored \n");
    printf("\t-pma_record_enable        : To enable pma record stream. (Feature from GV11B and Turing )\n");
    printf("\t-pma_record_engine  <engine_number> \n");
    printf("\t                          : To select a particular engine for pma record stream. Refer to the respective manuals for the engine numbers.\n");
    printf("\t                            Default for GV11B is CE0 and from Turing is GR/Graphics\n");
    printf("\t-pma_record_pulse_cntr  <period>\n");
    printf("\t                          : Option to send a PMA Packet for every 'N' PMA pulses (Only from Turing) \n");
    printf("\t-pma_insert_trigger      : generate PMA Triggers when the workload doesn't have PM Triggers inserted. Works only for Temporal Flow.\n");
    printf("\t-pmm_drop_overflow_records\n");
    printf("\t                          : To cause us to wait until a trigger is received before triggering any overflow packets (Only from Turing)\n");
    printf("\t-enforce_one_pass         : To enforce one pass output, if it's not possible it will error out. \n");
    printf("\t-check_perfmux_groups     : To validate perfmux groups. Perfmux groups needs to be passed at a grouplist file\n");
    printf("\t-cross_domain             : Schedules only cross-domain experiments and ignores rest of the experiments. By default the cross domain experiments are ignored \n");
    printf("\t-enforce_one_pass         : To enforce one pass output, if it's not possible it will error out. \n");
    printf("\t-smpc                     : To enable SMPC flow.\n");
    printf("\t-smpc_p                   : To pass programming guide for SMPC flow. This is mandatory for enabling SMPC flow.\n");
    printf("\t-smpc_e                   : To pass experiment list for SMPC flow.\n");
    printf("\t-temporal_smpc | -smpc_streamout\n");
    printf("\t                          : To enable Temporal SMPC or CAU flow.\n");
    printf("\t-smpc_aggregate_enable    : To enable SCTL aggregation for SMPC-CAU flow.\n");
    printf("\t-smpc_overflow_val        : To override SMPC overflow value. default is 0x00FFFFFF. \n");
    printf("\t-temporal_cau_tpulse      : To enable Tpulse in CAU.\n");
    printf("\t-temporal_cau_tpulse_freq <period>\n");
    printf("\t                          : To set Tpulse period/frequency for sampling in CAU. Value should be of form 2^n and <= 16384\n");
    printf("\t-cau_enable_pma_trig      : To enable PMA Trigger in CAU. This is used to enable PMA Trigger even when cau_tpulse is enabled.\n");
    printf("\t-cau_add_quiescent_timeout <timeout period>\n");
    printf("\t                          : To add quiescent timeout period in CAU. This controls the number of cycles we wait for data from the SMPC before assuming a hang.\n");
    printf("\t                            Value should be of form 4^n and <= 4096.\n");
    printf("\t -pma_hs_enable           : Enable High Speed stream-out path: use -credit_per_router option to pass custom credir per router \n");
    printf("\t                          : -pma_hs_enable all to enable it for all the domain. \n");
    printf("\t                          : -pma_hs_enable gpc -pma_hs_enable fbp to enable HS for gpc and fbp or -pma_hs_enable gpc -pma_hs_enable sys\n");
    printf("\t -credit_per_router       : Option to set credit per router for High Speed mode default credit: total_available_credits / total_router_count_for_the_target\n");
    printf("\t -stream_vidmem           : Option to use vidmem as aperture for stream-out buffer allocation Defailt: sysmem  \n");
    printf("\t -smc_partition           : smc partition config Type1: sys0-sys2-sys4-sys6-sys7  Type:2 {(2)sys0-(2)sys2}{(1)sys4-(1)sys5}{(1)sys6}{(1)sys7}. Default: ALL Valid  \n");
    printf("\t -smc_enable_all          : enables all SMC domains in legacy flow. This is meant for HWPM-Verif use-case\n");
    printf("\t -rename_exp              : PMLSplitter will try to rename the gpc/gpctpc domain experiment w.r.t physical floorsweeping  \n");
    printf("\t -use_new_pma_reg         : To use new PMA registers \n");
    printf("\t -event_lt_thresh         : To increment threshold count when event is less than threshold \n");
    printf("\t -hold_all_counters       : To enable on demand HOLD_ALL_COUNTERS for all the modes\n");
    printf("\t -pmm_flag_timer          : It will hold/extend Flag bit for N number of clock cycles \n");
    printf("\t                          : -pmm_flag_timer N, here 0 <= N < 2^26 \n");
    printf("\t -pmm_flag_timer_assert   : To hold/extend Flag bit while signal gets assserted / goes high  \n");
    printf("\t -pmm_flag_timer_deassert : To hold/extend Flag bit while signal gets deassserted / goes low \n");
    printf("\t -differential_trigger_config <json file path>       : To skip every N number of PMA triggers before actually honoring/snapping on a trigger. \n");
    printf("\t -differential_trigger_rate  <domain1,N1,domain2,N2> : To skip every N number of PMA triggers before actually honoring/snapping on a trigger. Example: -differential_trigger_rate gpc0_chiplet0,10 \n");
    printf("\t -perfalyze_stream        : To add streaming specific register for perfalyze use case \n");
    printf("\t -skip_slcg               : To ignore programming to CG2 registers to disable/enable SLCG\n");
    printf("\t -fixed_freq_pma_pulse    : Option to generate PMA Pulse triggers based on a fixed frequency PMA_pulse source\n");
    printf("\t -invalid_chiplet_fatal   : Fatal error when incorrect chiplet IDs are used in experiments\n");
    printf("\t -dump_summary            : Dump exp_summary.json in output directory  \n");
    printf("\t -err_sigbus_width_mismatch   : To print out sigbus-width mismatch as errors, if not given it will print out mismatch as warnings \n");
    printf("\t -enable_histogram        : Use it to generate passes for PM and Latency Histogram Experiments too.\n");
    printf("\t -smpc_native_check       : To check if the signals present in PMs are smpc navite experiments, output will be a json file named smpc_native_explist.json.\n");
    printf("\t                            Please pass -i <pm_list_to_check> and -smpc_p <path_to_smpc_prog_guide> along with this option. \n");
    printf("\t -smpc_unicast            : To use unicast programming for SMPC perfmons.\n");
    printf("\t -pma_enable_keep_latest  : Enable keep latest bit in PMA register. This will enable a setting in which PMA just starts overwriting old data \n");
    printf("\t                            when the buffer fills up, otherwise the PMA will write until circular buffer is full and then wait for the CPU to consume\n");
    printf("\t                            the buffer before continuing.\n");
    printf("\t -pma_cross_trigger_enable <primary,secondary1,secondary2,..>\n");
    printf("\t                          : To enable the pma cross triggering from primary to secondary chip. Specify only the chiptype(gpu/soc/cpu) in place of primary/secondary \n");
    //printf("\t -pma_coalesce_timeout_cycles : Set the the number of cycles the coalesce FIFO will wait for data to from the PMA buffers.\n");
    //printf("\t                                <val> can be ( 0 / 32 / 64 / 256 / 1K / PROD / 4K / 16K ) Default is TIMEOUT_CYCLES_256.\n");

    printf("\nExamples:\n");
    printf("\nFor Mods:\n");
    printf("\tpmlsplitter.exe -i gf100/pml_files/experiments.pml -o result_dir -chip gf100 -output_format mods -e experiment_list.txt\n");
    printf("\nFor Perfalyze/Cyclestats:\n");
    printf("\tpmlsplitter.exe -i gf100x446/pml_files/experiments.pml -o result_dir -chip gf100x446 -output_format perfalyze -e experiment_list.txt -p ../gf100/pm_programming_guide.txt\n");
    printf("\nFor Cuda Cyclestats:\n");
    printf("\tpmlsplitter.exe -i gf100/pml_files/experiments.pml -o result_dir -chip gf100 -output_format cuda_cyclestats -e experiment_list.txt\n");
    printf("\nFor HWPM connectivity flow:\n");
    printf("\tpmlsplitter.exe -hwpm_connectivity -siglist vpm_sigList.h -o result_dir -output_format mods -chip gf100 -hwpm_filter t_ba_sig -hwpm_filter pg_status\n");
    printf("\nFor pm guide header generation:\n");
    printf("\tpmlsplitter.exe -o output -generate_pmguide_header_for_chips gm204,gm20b,gm20d -root_dir <dir>\n");
    printf("\nFor pm experiments header generation:\n");
    printf("\tpmlsplitter.exe -o output -i exp.pml -e experiment_list.txt -generate_exp_header\n");
    printf("\nFor getting all HW Signals:\n");
    printf("\tpmlsplitter.exe -o output -chip gm204 -dump_all_signals\n");
    printf("\nFor getting Mode E programming with Tpulse ( with 8K sampling period ) for cuda cyclestats:\n");
    printf("\tpmlsplitter.exe -i experiments.pml -o result_dir -chip gv100 -output_format cuda_cyclestats -temporal -temporal_tpulse -temporal_tpulse_period 8\n");
    printf("\nFor SMPC flow:(Only from GV100)\n");
    printf("\tpmlsplitter.exe -i gv100/pml_files/experiments.pml -o result_dir -chip gv100 -output_format mods -e experiment_list.txt -smpc -smpc_p chips/gv100/smpc_programming_guide.txt\n");
    printf("\nFor SMPC+HWPM temporal flow with PMAPULSE:\n");
    printf("\tpmlsplitter.exe -i tu102/pml_files/experiments.pml -o result_dir -chip tu102 -output_format mods -e hwpm_list.txt -p chips/gv100/pm_programming_guide.txt \n");
    printf("\t-smpc_p chips/tu102/smpc_programming_guide.txt -smpc_e smpc_explist.txt -temporal_modec -temporal_smpc -temporal_pmapulse \n");


    printf("\nPmlsplitter Wiki: https://wiki.nvidia.com/gpuhwdept/index.php/GPU_Performance_Infrastructure_Group/pmlsplitter\n");
#endif
    exit(1);
}
//LCOV_EXCL_STOP

pmcsOutputType Pmlsplitter::determineOutputFormat(const char *format){

    if(strcmp(format,"mods")==0)
        return PMCS_OUTPUT_TYPE_MODS;
    if(strcmp(format,"cuda_cyclestats")==0)
        return PMCS_OUTPUT_TYPE_CUDA_CYCLESTATS;
    if(strcmp(format,"fulllist")==0)
        return PMCS_OUTPUT_TYPE_DEBUGLIST;
    if(strcmp(format,"perfalyze")==0)
        return PMCS_OUTPUT_TYPE_PERFALYZE_WITHCLOCKS;
    if(strcmp(format,"perfalyze_clocks")==0)
        return PMCS_OUTPUT_TYPE_PERFALYZE_WITHCLOCKS;
    if(strcmp(format,"perfalyze_noclocks")==0)
        return PMCS_OUTPUT_TYPE_PERFALYZE_WITHOUTCLOCKS;
    if(strcmp(format,"sigdump")==0)
        return PMCS_OUTPUT_TYPE_SIGDUMP;
    if(strcmp(format,"sigdump_full")==0)
        return PMCS_OUTPUT_TYPE_SIGDUMP_FULL;
    if(strcmp(format,"experiment_signallist")==0)
        return PMCS_OUTPUT_TYPE_EXPERIMENT_SIGNAL_LIST;

    printf("\nWARNING: output format %s not recognized!\n\n",format);
    return PMCS_OUTPUT_TYPE_DEBUGLIST;

}

unsigned int Pmlsplitter::determineMergeFormat(const char *format){

    if(strcmp(format,"nomerge")==0 || strcmp(format,"skip_merge")==0)
        return NO_MERGE;
    if(strcmp(format,"greedy")==0)
        return GREEDY_MERGE;
    if(strcmp(format,"grouped")==0)
        return GROUP_MERGE;

    //Default
    return GREEDY_MERGE;

}

string FindExePath(const char *fullPath)
{
    string temp = fullPath;
    size_t location;
    if((location = temp.find_last_of("/\\"))!=temp.npos)
    {
        temp = temp.substr(0,location);
    }
    else {
        temp = ".";
    }
    return temp;
}

void Pmlsplitter::ProcessArgs(int argc, const char* argv[])
{
    int argNum = 1;

    //Get and store the path to the exe
    s_exeRoot = FindExePath(argv[0]);

    while( argNum  < argc )
    {
        if( argv[argNum][0] == '-' )
        {
            const char* argName = argv[argNum]+1;
            if( strcmp(argName,"i") == 0 )
            {
                s_pmlInputFilename = argv[argNum+1];
                argNum += 2;
            }
            else if( strcmp(argName,"o") == 0 )
            {
                s_pmlOutputDirectory = argv[argNum+1];
                argNum += 2;
            }
            else if( strcmp(argName,"e") == 0 )
            {
                s_experimentListFilename = argv[argNum+1];
                argNum += 2;
            }
            else if( strcmp(argName,"explist_inorder") == 0 )
            {
                s_expListUseInOrder = true;
                argNum += 1;
            }
            else if (strcmp(argName, "e2") == 0)   
            {
                s_experimentList2Filename = argv[argNum + 1];
                argNum += 2;
            }
            else if( strcmp(argName,"smpc_e") == 0 )
            {
                s_smpcExperimentListFilename = argv[argNum+1];
                argNum += 2;
            }
            else if( strcmp(argName,"grouplist") == 0 )
            {
                s_groupListFilename = argv[argNum+1];
                argNum += 2;
            }
            else if( strcmp(argName,"p") == 0 )
            {
                s_programmingGuide = argv[argNum+1];
                argNum += 2;
            }
            else if( strcmp(argName,"smpc_p") == 0 )
            {
                s_smpcProgrammingGuide = argv[argNum+1];
                argNum += 2;
            }
            else if( strcmp(argName,"chip") == 0 )
            {
                s_chip = argv[argNum+1];
                argNum += 2;
            }
            else if( strcmp(argName,"root_dir")==0)
            {
                s_exeRoot = argv[argNum+1];
                argNum += 2;
            }
            else if( strcmp(argName,"must_pass_hwpm") == 0 )
            {
                s_must_pass_hwpm = true;
                argNum += 1;
            }
            else if( strcmp(argName,"perf") == 0 )
            {
                s_tracetype = TRACE_PERF;
                argNum += 1;
            }
            else if( strcmp(argName,"dfd") == 0 )
            {
                s_tracetype = TRACE_DFD_NORMAL;
                argNum += 1;
            }
            else if( strcmp(argName,"dfd_trigger_from_flag") == 0 )
            {
                s_dfd_trigger_from_flag = true;
                argNum += 1;
            }
            else if( strcmp(argName, "dfd_trig_mode") == 0 )
            {
                string trigMode = argv[argNum+1];
                if(trigMode == "normal")
                    s_tracetype = TRACE_DFD_NORMAL;
                else if(trigMode == "backpressure")
                    s_tracetype = TRACE_DFD_BACKPRESSURE;
                else
                {
                    printf("Invalid -dfd_trig_mode provided. Only normal/backpressure is a valid option!\n");
                    exit(1);
                }
                argNum += 2;
            }
            else if( strcmp(argName,"useGlobalTrigger") == 0)
            {
                s_useGlobalTrig = true;
                argNum += 1;
            }else if(strcmp(argName,"instance")==0)
            {
                //Instance option can specify a particular instance, or range of instances that are valid
                string instance_arg = argv[argNum+1];
                size_t loc;
                if( (loc = instance_arg.find(":")) != instance_arg.npos)
                {
                    s_instance = atoi(instance_arg.substr(0,loc-1).c_str());
                    s_instancemax = atoi(instance_arg.substr(loc+1).c_str());
                }
                else
                    s_instancemax = s_instance = atoi(instance_arg.c_str());

                if(s_instancemax < s_instance)
                {
                    printf("Warning range specified is invalid- Will only use experiments from instance %d\n",s_instance);
                    s_instancemax = s_instance;
                }
                argNum += 2;
                s_instanceCheck = true;
            } else if(strcmp(argName,"chiplet")==0)
            {
                //Chiplet option can specify a particular chiplet, or range of chiplets that are valid
                string chiplet_arg = argv[argNum+1];
                size_t loc;
                if( (loc = chiplet_arg.find(":")) != chiplet_arg.npos)
                {
                    s_chiplet = atoi(chiplet_arg.substr(0,loc-1).c_str());
                    s_chipletmax = atoi(chiplet_arg.substr(loc+1).c_str());
                }
                else
                    s_chipletmax = s_chiplet = atoi(chiplet_arg.c_str());

                if(s_chipletmax < s_chiplet)
                {
                    printf("Warning range specified is invalid- Will only use experiments from chiplet %d\n",s_chiplet);
                    s_chipletmax = s_chiplet;
                }
                argNum += 2;
                s_chipletCheck = true;
            } else if (strcmp(argName, "debug")==0) {
                debug = true;
                argNum ++;
            } else if (strcmp(argName, "use_new_pma_reg")==0) {
                use_new_pma_reg = true;
                argNum ++;
            } else if (strcmp(argName, "output_format")==0){
                s_format = determineOutputFormat(argv[argNum+1]);
                argNum += 2;
            } else if (strcmp(argName, "nomerge")==0){  //This option should be removed in the future
                s_mergetype = NO_MERGE;
                argNum++;
            } else if (strcmp(argName, "merge")==0){
                s_mergetype = determineMergeFormat(argv[argNum+1]);
                argNum += 2;
            } else if (strcmp(argName,"floorsweeping")==0){
                s_fsFilename = argv[argNum+1];
                argNum += 2;
            } else if (strcmp(argName,"warnOnFloorswept")==0){
                s_warn_on_floorswept = true;
                argNum += 1;
            } else if (strcmp(argName,"force_experiment")==0){
                s_force_exp = true;
                s_force_exp_name = argv[argNum+1];
                argNum += 2;
            } else if(strcmp(argName,"force_mode_e")==0){
                s_forceModeE = true;
                argNum += 1;
            } else if(strcmp(argName, "hwpm_connectivity")==0){
                s_experimentsFromProgGuide = true;
                argNum++;
            } else if(strcmp(argName, "siglist")==0){
                s_siglist = argv[argNum+1];
                argNum += 2;
            } else if(strcmp(argName, "hwpm_filter")==0){
                s_hwpmSignalFilter.push_back(argv[argNum+1]);
                argNum += 2;
            } else if(strcmp(argName, "hwpm_ignore_filter")==0){
                s_hwpmIgnoreSignalFilter.push_back(argv[argNum+1]);
                argNum += 2;
            }
            else if(strcmp(argName, "hwpm_connectivity_max_passes")==0) {
                s_max_passes = atoi(argv[argNum+1]);
                argNum += 2;
            } else if(strcmp(argName, "hwpm_connectivity_random_seed")==0) {
                s_random_seed = atoi(argv[argNum+1]);
                argNum += 2;
            } else if(strcmp(argName, "hwpm_connectivity_test_perfmux")==0) {
                s_test_perfmux = true;
                argNum += 1;
            }
            else if(strcmp(argName, "skip_across_domain_checks")==0){
                s_acrossDomainChecks = false;
                argNum++;
            } else if(strcmp(argName, "disable_add_clocks")==0) {
                s_disableAddClocks = true;
                argNum++;
            }
            else if(strcmp(argName, "generate_pmguide_header_for_chips")==0) {
                s_requestedChipsForProgGuideHeader = argv[argNum+1];
                s_generateHeaderForPmGuides  = true;
                argNum += 2;
            }
            else if (strcmp(argName, "v")==0){
                DisplayVersion(true);
                exit(0);
            }
            else if(strcmp(argName, "list_chips")==0) {
                ConfigManager* config_mgr = ConfigManager::getInstance();
                config_mgr->printAllSupportedChips();
                exit(0);
            }
            else if(strcmp(argName, "dump_all_signals")==0) {
                s_dumpAllSignals = true;
                argNum += 1;
            }
            else if(strcmp(argName, "generate_exp_header")==0) {
                s_dumpPmExperimentsAsHeader = true;
                argNum += 1;
            }
            else if(strcmp(argName, "temporal_modec")==0){
                s_onlyModeC = true;
                argNum +=1;
            }
            else if (strcmp(argName, "temporal_mix") == 0){
                s_mix_mode = true;
                argNum += 1;
            }
            else if(strcmp(argName, "temporal")==0){
                s_onlyModeE = true;
                argNum +=1;
            }
            else if(strcmp(argName, "temporal_tpulse")==0){
                s_tpulseEnable = true;
                s_tpulseFreq = 4;
                argNum +=1 ;
            }
            else if(strcmp(argName, "temporal_cau_tpulse")==0){
                s_cauTpulseEnable = true;
                s_cauTpulseFreq = 4;
                argNum += 1;
            }
            else if(strcmp(argName, "temporal_cau_tpulse_freq")==0){
                int freq = atoi(argv[argNum+1]);
                argNum += 2;
                if(!setCauTpulseFreq(freq))
                {
                    exit(1);
                }
            }
            else if(strcmp(argName, "cau_enable_pma_trig")==0){
                s_cauEnablePmaTrigger = true;
                argNum += 1;
            }
            else if(strcmp(argName, "cau_add_quiescent_timeout")==0){
                int timeoutPeriod = atoi(argv[argNum+1]);
                argNum += 2;
                if(!setCauQuiescentTimeout(timeoutPeriod))
                {
                    exit(1);
                }
            }
            else if(strcmp(argName, "temporal_tpulse_freq")==0 || strcmp(argName, "temporal_tpulse_period")==0){
                int freq = atoi(argv[argNum+1]);
                argNum += 2;
                if(!setTpulseFreq(freq))
                {
                    exit(1);
                }
            }
            else if(strcmp(argName, "temporal_pmapulse")==0){
                s_pmapulseEnable = true;
                s_pmapulseFreq = 4096;
                argNum +=1 ;
            }
            else if(strcmp(argName, "temporal_mods_elapsed_clks")==0)
            {
                s_modsElapsedClks = atoi(argv[argNum+1]);
                argNum +=2 ;
            }
            else if(strcmp(argName, "temporal_buffer_size")==0)
            {
                s_temporalBufferSize = atoi(argv[argNum+1]);
                argNum +=2 ;
            }
            else if(strcmp(argName, "cross_domain")==0) {
                s_onlyCrossDomain = true;
                argNum += 1;
            }
            else if(strcmp(argName, "temporal_pmapulse_freq")==0 || strcmp(argName, "temporal_pmapulse_period")==0){
                s_pmapulseFreq = atol(argv[argNum+1]);
                argNum += 2;
                if(s_pmapulseFreq <= 0 )
                {
                    printf("Invalid value for pmapulse_freq = %ld, Has to be a positive number\n",s_pmapulseFreq);
                    exit(1);
                }
            }
            else if(strcmp(argName, "temporal_pmapulse_window_inside")==0) {
                s_pmapulseEnableWindowInside = true;
                argNum += 1;
            }
            else if(strcmp(argName, "differential_trigger_config")==0) {
                s_pmmDifferentialTriggerConfig = argv[argNum+1];
                argNum += 2;
            }
            else if(strcmp(argName, "differential_trigger_rate")==0) {
                string diffTrigger = argv[argNum+1];
                const vector<string>& diffTriggerVec = split_string(diffTrigger,',');
                if(diffTriggerVec.size()%2 != 0)
                {
                    printf("***Error: Invalid value passed to -differential_trigger_rate= %s\n",diffTrigger.c_str());
                    exit(1);
                }
                
                for(UINT32 i=0;i<diffTriggerVec.size();i=i+2)
                {
                    if(atoi(diffTriggerVec[i+1].c_str()) == 0) //default is 0, so skip
                        continue;
                    s_pmmDifferentialTriggerMap[diffTriggerVec[i]] = atoi(diffTriggerVec[i+1].c_str());
                }
                argNum += 2;
            }
            else if(strcmp(argName, "enable_ptimer")==0) {
                string domain = argv[argNum+1];
                if(!enablePtimer(domain))
                {
                    exit(1);
                }
                argNum += 2;
            }
            else if(strcmp(argName, "pma_record_enable")==0)
            {
                s_pmaRecordEnable = true;
                argNum += 1;
            }
            else if(strcmp(argName, "pma_record_engine")==0)
            {
                string value(argv[argNum+1]);
                Int32 val = -1;    
                if(value.find("0x")!=string::npos)
                {
                    val = (int)strtol(argv[argNum+1],NULL,16);
                }
                else
                    val = atoi(argv[argNum+1]);
                setPMARecordEngineVal(val);
                argNum += 2;
            }
            else if(strcmp(argName, "pma_record_pulse_cntr")==0)
            {
                int period = atoi(argv[argNum+1]);
                if(!setPmaRecordPulseCounter(period))
                {
                    exit(1);
                }
                argNum += 2;
            }
            else if(strcmp(argName, "pma_insert_trigger")==0)
            {
                enablePmaInsertTrigger();
                argNum +=1;
            }
            else if(strcmp(argName, "pmm_trigrcv_modec_enable")==0)
            {
                enablePMMTrigRcvModeCEnable();
                argNum += 1;
            }
            else if(strcmp(argName, "pmm_drop_overflow_records")==0)
            {
                setPMMDropOverflowRecords();
                argNum += 1;
            }
            else if(strcmp(argName, "sigdump_enable_multi_sig_mux")==0) {
                s_enableMultiSignalMuxForSigdump = true;
                argNum += 1;
            }
            else if(strcmp(argName, "enforce_one_pass")==0)
            {
                enforceOnePass();
                argNum +=1;
            }
            else if(strcmp(argName, "smpc")==0) {
                s_smpcEnabled = true;
                argNum += 1;
            }
            else if(strcmp(argName, "smpc_unicast")==0) {
                s_smpcUnicastEnabled = true;
                argNum += 1;
            }
            else if(strcmp(argName, "smpc_streamout")==0 || strcmp(argName, "temporal_smpc")==0) {
                s_smpcStreamoutEnabled = true;
                argNum += 1;
            }
            else if(strcmp(argName, "smpc_aggregate_enable")==0) {
                s_smpcAggregateEnabled = true;
                argNum += 1;
            }
            else if(strcmp(argName, "smpc_overflow_val")==0) {
                string value(argv[argNum+1]);
                Int32 val = -1;
                if(value.find("0x")!=string::npos)
                {
                    val = (int)strtol(argv[argNum+1],NULL,16);
                }
                else
                    val = atoi(argv[argNum+1]);

                if(val > 0xffffff)
                {
                    printf("Error: SMPC Overflow Value=0x%x cannot be more than 0xffffff\n",val);
                    exit(1);
                }
                setSmpcOverflowVal(val);
                argNum += 2;
            }
            else if(strcmp(argName, "check_perfmux_groups")==0)
            {
                setCheckPerfmuxGroup();
                argNum +=1; 
            }
            else if(strcmp(argName, "waveviz_mode")==0) //for rouslan's temporal waveform - wavewiz flow.
            {
                s_addAllPerfalyzeClocks = true;
                argNum += 1;
            }
            else if (strcmp(argName, "pma_hs_enable") == 0) {
                s_hs_domain.insert(argv[argNum + 1]);
                argNum += 2;
            }
            else if (strcmp(argName, "credit_per_router") == 0) {
                s_credit_router = atoi(argv[argNum + 1]);
                argNum += 2;
            }
            else if (strcmp(argName, "stream_vidmem") == 0) {
                s_enable_vidmemStream = true;
                 argNum += 1;
            }
            else if(strcmp(argName, "enable_gcm")==0)
            {
                s_enableGCMPerfmonFlow = true;
                argNum += 1;
            }
            else if(strcmp(argName, "smc_partition") == 0) {
                s_smc_partition = argv[argNum + 1];
                argNum += 2;
            }
            else if (strcmp(argName, "smc_enable_all") == 0) {
                s_smc_enable_all = true;
                argNum +=1;
            }
            else if (strcmp(argName, "rename_exp") == 0) {
			    s_renameExp = true;
				argNum += 1;
            }                         
            else if (strcmp(argName, "pmm_hold_all_counters")==0) {
                pmm_hold_all_counters = true;
				argNum += 1;
            }
            else if (strcmp(argName, "event_lt_thresh")==0) {
                event_lt_thresh = true;
                argNum ++;
            }
            else if (strcmp(argName, "pmm_flag_timer_assert") == 0) {
                s_pmm_flag_timer_assert = true;
                argNum += 1;
            }
            else if (strcmp(argName, "pmm_flag_timer_deassert") == 0) {
                s_pmm_flag_timer_deassert = true;
                argNum += 1;
            } 
            else if (strcmp(argName, "pmm_flag_timer") == 0) {
                s_pmm_flag_timer = atoi(argv[argNum + 1]);
                argNum += 2;
            } 
            else if (strcmp(argName, "pmm_local_trig_enable") == 0) {
                string domainTriggerType = argv[argNum+1];
                const vector<string> domainTriggerTypeVec = split_string(domainTriggerType,',');
                if(domainTriggerTypeVec.size()%2 != 0)
                {
                    printf("***Error: Invalid value passed to -\"pmm_local_trig_enable\"= %s\n",domainTriggerType.c_str());
                    exit(1);
                }
                for(UINT32 i=0;i<domainTriggerTypeVec.size();i=i+2){
                    if(domainTriggerTypeVec[i+1].compare("a")==0 || domainTriggerTypeVec[i+1].compare("b")==0 || domainTriggerTypeVec[i+1].compare("both")==0)
                        s_pmmDomainLocalTrigTypeMap[domainTriggerTypeVec[i]] = domainTriggerTypeVec[i+1];
                    else
                    {
                        printf("***Error: Invalid trigger type passed to -\"pmm_local_trig_enable\"= %s, type should be \"a\", \"b\" or \"both\"\n",domainTriggerType.c_str());
                        exit(1);
                    }
                }
                argNum += 2; 
            }
            else if (strcmp(argName, "pmm_local_trig_tpulse_enable") == 0) {
                string domainList = argv[argNum+1];
                const vector<string> domainListVec = split_string(domainList,',');
                for(UINT32 i=0;i<domainListVec.size();i++){
                    s_pmmDomainLocalTrigTpulseEnable.insert(domainListVec[i]);
                }
                argNum += 2;
            }
            else if (strcmp(argName, "perfalyze_stream")==0) {
		        s_enable_perfalyze_stream = true;
		        argNum += 1;
            }
            else if (strcmp(argName, "enable_histogram") == 0) {
                s_enable_histogram = true;
                argNum += 1;
            } 
            else if (strcmp(argName, "dump_used_signal") == 0) {
                s_dump_used_signal = true;
                argNum += 1;
            }
            else if (strcmp(argName, "skip_slcg") == 0) {
                s_skipSlcg = true;
                argNum += 1;
            }
            else if (strcmp(argName,"fixed_freq_pma_pulse") == 0) {
                s_fixed_freq_pma_pulse = true;
                argNum += 1;
            }
            else if (strcmp(argName, "invalid_chiplet_fatal") == 0) {
                s_enable_invalid_chiplet_fatal = true;
                argNum += 1;
            }
            else if (strcmp(argName, "dump_summary") == 0) {
                s_dump_summary = true;
                argNum += 1;
            }
            else if (strcmp(argName, "err_sigbus_width_mismatch") == 0) {
                s_err_sigbus_width_mismatch = true;
                argNum += 1;
            }
            else if (strcmp(argName, "smpc_native_check") == 0) {
                s_smpc_native_check = true;
                argNum += 1;
            }
            else if (strcmp(argName, "pma_enable_keep_latest") == 0) {
                s_pma_enable_keep_latest = true;
                argNum += 1;
            }
            else if (strcmp(argName, "pma_cross_trigger_enable") == 0) {
                string chipList = argv[argNum+1];
                const vector<string> chipListVec = split_string(chipList,',');
                ValidateChipsForPmaCrossTrigger(chipListVec);
                
                primarychip = chipListVec[0];
                for(UINT32 i=1;i<chipListVec.size();i++){
                    secondarychips.push_back(chipListVec[i]);
                }
                argNum += 2;
            }
            /*else if (strcmp(argName, "pma_coalesce_timeout_cycles") == 0) {
                setCoalesceTimeoutCycles(argv[argNum+1]);
                argNum +=2;
            }*/
            else if (strcmp(argName, "h")==0){
                Usage();
            } 
            else {
                printf("ERROR- unrecognized option %s\n",argName);
                Usage();
            }

        }
        else
        {
            printf("ERROR- unrecognized option %s\n",argv[argNum]);
            Usage();
        }
    }

    if( s_pmlOutputDirectory.size() == 0 )
    {
        printf("Need pml output directory (specify with -o) - you must mkdir\n");
        Usage();
    }
    else
    {
	if(!InputDirectoryExists(s_pmlOutputDirectory))
	{
	     printf("Output directory %s doesn't exist.creating the directory\n",s_pmlOutputDirectory.c_str());
             if(!CreateDirectory(s_pmlOutputDirectory))
             {
                  printf("**Error: Unable to create directory %s\n",s_pmlOutputDirectory.c_str());
                  exit(1);
             }
	}
        printf("Writing output to directory at %s\n", s_pmlOutputDirectory.c_str());
    }

    if(s_dumpAllSignals) {
        if(s_chip.size() == 0) {
            printf("Need the chip to dump the signals. Please use -chip \n");
            Usage();
        }
        return;
    }

    if(s_dumpPmExperimentsAsHeader) {
        if(s_pmlInputFilename.empty()) {
            printf("-generate_exp_header needs pml file as input. Please use -i \n");
            Usage();
        }
        else
            return;
    }

    if(s_generateHeaderForPmGuides) {
        if(s_requestedChipsForProgGuideHeader.empty()) {
            printf("Need the chips for which the header has to be generated!\n");
            Usage();
        }
        else
            return;
    }
   if(s_experimentsFromProgGuide  &&  s_siglist.empty())
    {
        printf("'-siglist' is a mandatory option if you pass '-hwpm_connectivity'!\n");
        Usage();
    }
    else
        printf("Using siglist at %s for hwpm-connectivity check\n", s_siglist.c_str());
    if(!s_experimentsFromProgGuide
            && (s_pmlInputFilename.size() == 0)
            && (s_format != PMCS_OUTPUT_TYPE_SIGDUMP)
            && (s_format != PMCS_OUTPUT_TYPE_SIGDUMP_FULL))
    {
        printf("Need pml input file (specify with -i)\n");
        Usage();
    }
    else
        printf("Reading pml file at %s\n", s_pmlInputFilename.c_str());

    if( s_programmingGuide.size() == 0 )
    {
        printf("******* WARNING: no programming guide specified, will attempt to use default for chip\n");
    }
    if( s_chip.size() == 0 )
    {
        printf("Need chip name (for example, -chip nv50)\n");
        Usage();
    }
    else
        printf("Using settings for chip %s\n", s_chip.c_str());
    ConfigManager* config_mgr = ConfigManager::getInstance();
    if(!config_mgr->validateChipName(s_chip)) {
        cout<<"Invalid Chip provided! Exiting\n";
        exit(1);
    }

    ChipConfig* config = config_mgr->getConfig(s_chip);
    s_chipEnum = config->getChipEnum();
    if (s_mix_mode) {
        s_onlyModeC = true;
        s_onlyModeE = false;
    }
    if(s_onlyModeE)
    {
        if(s_format==PMCS_OUTPUT_TYPE_PERFALYZE_WITHCLOCKS || s_format==PMCS_OUTPUT_TYPE_PERFALYZE_WITHOUTCLOCKS  )
        {
            printf("*****Error: Mode E doesn't work with Perfalzye output format\n");
            exit(1);
        }

        if(s_tpulseEnable && s_pmapulseEnable)
        {
            printf("*****Error: tpulse and pmapulse cannot be used together for Mode E\n");
            exit(1);
        }

        if(s_chipEnum <= PMCS_CHIP_GP100 && s_pmapulseEnable)
        {
            printf("*****Error: PMA Pulse is not available before GP10X.\n");
            exit(1);
        }
    }
    if(s_onlyCrossDomain && s_chipEnum < PMCS_CHIP_GV100)
    {
        printf("*****Error: Pmlsplitter doesn't support cross-domain experiments before GV100.");
        exit(1);
    }

    if(s_enableGCMPerfmonFlow && s_chipEnum < PMCS_CHIP_TU102)
    {
        printf("*****Error: GCM Counting method is not supported Before Turing Architecture.");
        exit(1);
    }

    if(s_enableGCMPerfmonFlow && (s_format==PMCS_OUTPUT_TYPE_PERFALYZE_WITHCLOCKS || s_format==PMCS_OUTPUT_TYPE_PERFALYZE_WITHOUTCLOCKS))
    {
        printf("*****Error: Cyclestats doesn't support GCM yet, disabling GCM for Perfalyze flow.\n");
        exit(1);
    }

    if(s_pmm_flag_timer_assert || s_pmm_flag_timer_deassert){
        if(s_pmm_flag_timer == 0){
            printf("*****Error: Flag Timer is not set. Please set it with option -pmm_flag_timer\n");
            exit(1);
        }
    }

    if(s_pmm_flag_timer > 0 )
    {
        if(!(s_pmm_flag_timer_assert || s_pmm_flag_timer_deassert)){
            printf("*****Error: Please specify when to apply Flag Timer while Assertion/Deassertion/Both, use below options:\n \
            1. For Assertion: -pmm_flag_timer_assert \n \
            2. For Deassertion: -pmm_flag_timer_deassert \n");
            exit(1);
        }
    }

    if(s_enable_histogram && s_chipEnum < PMCS_CHIP_GA100)
    {
        printf("*****Error: Pmlsplitter doesn't support histogram experiments for pre-ampere chips.\n");
        exit(1);
    }
}

ChipManager* CreateChipManager(const string chip_name){
    ConfigManager* config_mgr = ConfigManager::getInstance();
    ChipConfig* config = config_mgr->getConfig(chip_name);
    return (config->getFunctor())(chip_name);
}

ChipManager* CreateChipManager(pmcsChipId chipId){
    ConfigManager* config_mgr = ConfigManager::getInstance();
    ChipConfig* config = config_mgr->getConfig(chipId);
    return (config->getFunctor())(config->getChipName());
}

void Pmlsplitter::DumpSignals()
{
    //The used experiment list is simply a list of signals
    //Iterate over them and output the regwrites for them

    for(map<string,unsigned>::iterator itr = s_usedExperimentList.begin(); itr!=s_usedExperimentList.end();itr++)
    {
        Experiment *temp = new Experiment();
        temp->SetName(itr->first);
        s_chipMgr->AddExperiment(temp);
    }
}

bool Pmlsplitter::DumpProgGuidesIntoHeader(FILE *fp, string requestedChips) {

    ConfigManager* config_mgr = ConfigManager::getInstance();
    PmProgramming *guide = new PmProgramming;
    guide->dumpDeclarationsToHeader(fp);
    if(requestedChips=="" && s_programmingGuide!="" && s_chip!="") {
         PmProgramming *pmguide = new PmProgramming;
         bool status = pmguide->InitializePmProgGuide(s_programmingGuide);
         if(!status) {
             delete pmguide;
             return false;
         }
         pmguide->dumpChipDataToHeader(fp,s_chip);
         delete pmguide;

    }
    else {
        size_t endIndex;
        while(requestedChips!= "") {
            endIndex = requestedChips.find(',');
            string chipName;
            if(endIndex == string::npos) {
                chipName = requestedChips;
                requestedChips = "";
            }
            else {
                chipName = requestedChips.substr(0,endIndex);
                requestedChips = requestedChips.substr(endIndex+1);
            }
            cout<< "nextChip = " <<chipName<<endl;
            ChipConfig* config = config_mgr->getConfig(chipName);
            PmProgramming *pmguide = new PmProgramming;
            bool status = pmguide->InitializePmProgGuide(s_exeRoot+config->getProgGuidePath());
            if(!status) {
                delete pmguide;
                return false;
            }
            pmguide->dumpChipDataToHeader(fp,chipName);
            delete pmguide;
        }
    }
    guide->dumpFinishToHeader(fp);
    delete guide;
    return true;
}

void Pmlsplitter::CheckAndUpdateExperimentSignals(pmcsChipId chip,Experiment *exp)
{
    //Chip must be kepler
    if(chip == PMCS_CHIP_GK104 || chip == PMCS_CHIP_GK106 || chip == PMCS_CHIP_GK107 || chip == PMCS_CHIP_GK110)
    {
        //Currently we only update texrm experiments
        if(exp->GetGroup() == "texrm")
        {
            //only update experiments that are on trm1
            const std::string name = exp->GetName();
            if(name.find("_trm1")!=name.npos)
            {
                fixKeplerTrm1SignalNameFunctor fn;
                exp->OperateOnSignals(&fn);

            }
        }
    }
}


Pmlsplitter::Pmlsplitter():
    s_pmlInputFilename(),s_pmlOutputDirectory("./"),s_experimentListFilename(),
    s_groupListFilename(),s_chip(),s_programmingGuide(),s_exeRoot("./"),
    s_fsFilename(),s_siglist(),s_force_exp_name(),s_siglistFilePath(),
    s_progGuidePath(), s_requestedChipsForProgGuideHeader(), s_experimentList2Filename()  
{
   
    s_experimentsFromProgGuide = false;
    s_expListUseInOrder = false;

    //Added for clearing the PMGrouping global object
    s_format = PMCS_OUTPUT_TYPE_DEBUGLIST;
    s_formatSet = false;

    s_instanceCheck = false;
    s_chipletCheck = false;

    s_tracetype = TRACE_FUNCTIONAL;
    s_must_pass_hwpm = false;
    s_useGlobalTrig = false;
    s_warn_on_floorswept = false;
    s_instance = 0;
    s_instancemax = 0;
    s_force_exp = false;
    s_mergetype = GREEDY_MERGE;
    s_forceModeE = false;

    s_chiplet = 0;
    s_chipletmax = 0;

    s_max_passes = -1;
    s_random_seed = 0;


    s_test_perfmux = false;
    s_disableAddClocks = false;
    s_generateHeaderForPmGuides = false;
    s_dumpAllSignals = false;
    s_dumpPmExperimentsAsHeader = false;
    s_chipMgr = NULL;
    
    s_fileData = NULL;
    s_siglistFileData = NULL;
    s_fsConfig =  new FloorsweepingConfig();
    s_pmProgGuide = NULL;
    s_pmgrouping =  new PMGrouping();

    s_chipEnum = PMCS_CHIP_GF100;
    s_chipIdSet = false;
    debug = false;
    s_onlyModeC = false;
    s_onlyModeE = false;
    s_mix_mode = false;
    s_tpulseEnable = false;
    s_tpulseFreq = 4;
    s_pmapulseEnable = false;
    s_pmapulseFreq = 4096;
    s_pmapulseEnableWindowInside = false;
    s_pmaRecordEnable = false;
    s_pmaInsertTrigger = false;
    s_modsElapsedClks = 500000;
    s_temporalBufferSize = 0;
    s_enablePtimer = false;
    s_enablePtimerForAllDomains = false;
    s_enableMultiSignalMuxForSigdump = false;
    s_onlyCrossDomain = false;
    s_acrossDomainChecks = true;
    s_enforceOnePass = false;
    s_pmmTrigRcvModeCEnable = false;
    s_pmaRecordEngine = -1;
    s_pmaRecordPulseCounterPeriod = -1;
    s_pmmDropOverflowRecords = false;
    s_checkPerfmuxGroup = false;
    s_smpcEnabled = false;
    s_smpcUnicastEnabled = false;
    s_smpcStreamoutEnabled = false;
    s_smpcAggregateEnabled = false;
    s_smpcOverflowVal = -1;
    s_addAllPerfalyzeClocks = false;
    s_hwpmEnabled = false;
    s_cauTpulseEnable = false ;
    s_cauTpulseFreq = 4;
    s_cauEnablePmaTrigger = false;
    s_cauQuiescentTimeoutPeriod = -1;
    s_credit_router = 0;
    s_enable_vidmemStream = false;
    s_smc_partition = "";
    s_smc_enable_all = false;
    s_renameExp = false;
    use_new_pma_reg = false;
    s_dfd_trigger_from_flag = false;
    pmm_hold_all_counters = false;
    event_lt_thresh = false;
    s_pmm_flag_timer_assert = false;
    s_pmm_flag_timer_deassert = false;
    s_pmm_flag_timer = 0;
    s_enableGCMPerfmonFlow = false;
    s_enable_perfalyze_stream = false;
    s_enable_histogram = false;
    s_skipSlcg = false;
	s_enable_invalid_chiplet_fatal = false;
    s_err_sigbus_width_mismatch = false; 
    s_smc_config = 0;
    s_dump_used_signal = false;
    s_fixed_freq_pma_pulse = false;
    s_dump_summary = false;
    s_smpc_native_check = false;
    s_pma_enable_keep_latest = false;
    s_pma_coalesce_timeout_cycles = 256;
}

Pmlsplitter::~Pmlsplitter() {
    s_pmlInputFilename.clear();
    s_pmlOutputDirectory.clear();
    s_experimentListFilename.clear();
    s_experimentList2Filename.clear();
    s_groupListFilename.clear();
    s_chip.clear();
    s_programmingGuide.clear();
    s_exeRoot.clear();
    s_fsFilename.clear();
    s_siglist.clear();
    s_hwpmSignalFilter.clear();
    s_hwpmIgnoreSignalFilter.clear();
    s_force_exp_name.clear();
    s_requestedChipsForProgGuideHeader.clear();
    if(s_chipMgr)
        delete s_chipMgr ;
    s_usedExperimentList.clear();
    s_usedExperimentList2.clear();
    primarychip.clear();
    secondarychips.clear();
    if(s_fileData)
    {
        delete s_fileData;
    }
    if(s_siglistFileData)
    {
        delete s_siglistFileData;
    }
    s_siglistFilePath.clear();
    if(s_fsConfig)
    {
        delete s_fsConfig;
    }
    if(s_pmProgGuide)
    {
        delete s_pmProgGuide;
    }
    s_pmProgGuideMap.clear();
    s_progGuidePath.clear();
    if(s_pmgrouping)
    {
        delete s_pmgrouping;
    }
    s_ptimerDomains.clear();
    SignalInstance::CleanupAllSignals();
    for(vector<ExperimentGroup *>::iterator itr = s_expGroups.begin(); itr!=s_expGroups.end();itr++)
    {
        delete (*itr);
    }
    s_expGroups.clear();
}


void Pmlsplitter::PrintFatalMsg(const char *format, ...)
{
    va_list args;
    char errMsg[2048];
    char errBuff[2048];

    va_start(args, format);
    vsprintf(errMsg, format, args);
    va_end(args);
    sprintf(errBuff, "******** Fatal: %s\n", errMsg);
    printf("%s",errBuff);
}


void Pmlsplitter::dumpPmExpDeclarationToHeader(FILE *fp) {
    fprintf(fp,"#ifdef __cplusplus\n");
    fprintf(fp,"extern \"C\" {\n");
    fprintf(fp,"#endif\n");
    fprintf(fp,"     pmcsReturn pmcsAddExperimentsFromHeader(void);\n");
    fprintf(fp,"#ifdef __cplusplus\n");
    fprintf(fp,"}\n");
    fprintf(fp,"#endif\n");
    fprintf(fp,"pmcsReturn pmcsAddExperimentsFromHeader(void) {\n");
    fprintf(fp,"pmcsReturn ret = PMCS_SUCCESS;\n");
    fprintf(fp,"pmcsExperiment *exp = (pmcsExperiment*)malloc(sizeof(pmcsExperiment));\n");
}

void Pmlsplitter::dumpPmExpFinishToHeader(FILE *fp) {
    fprintf(fp,"delete exp;\n");
    fprintf(fp,"return PMCS_SUCCESS;\n}\n");
}

bool Pmlsplitter::DumpPmExperimentsToHeader() {
    FILE *fp_PMLHeader = NULL;
    string pmlHeader(s_pmlOutputDirectory);
    pmlHeader.append("/pm_exps.h");
    fp_PMLHeader = fopen(pmlHeader.c_str(), "w");
    if(!fp_PMLHeader) {
        PrintFatalMsg("Couldn't open file %s for writing. Exiting!",pmlHeader.c_str());
        return false;
    }
    dumpPmExpDeclarationToHeader(fp_PMLHeader);
    for( int i = 0 ; i < s_fileData->GetNumExperiments() ; ++i )
    {
        Experiment *exp = s_fileData->GetExperiment(i);
        if((s_usedExperimentList.size() > 0) && (s_usedExperimentList.find(exp->GetName()) == s_usedExperimentList.end()) )
            continue;
        exp->dumpAsHeader(fp_PMLHeader);
    }
    dumpPmExpFinishToHeader(fp_PMLHeader);
    fclose(fp_PMLHeader);
    printf("PML Experiments successfully dumped to header '<output>/pm_exps.h'!\n");

    return true;

}

bool Pmlsplitter::LoadPMLFiles() {
    int read_failure;
    bool status = false;

    if(!s_fileData) initFileData();

    if(s_experimentsFromProgGuide) {
        status = s_chipMgr->GenerateExperimentsAndPmlFromProgGuide(*s_fileData, s_hwpmSignalFilter, s_hwpmIgnoreSignalFilter, s_siglist, s_pmlOutputDirectory);
    }
    else {
        status = Read(s_pmlInputFilename.c_str(), *s_fileData);
        s_fileData->ExpandTemplates(s_chipMgr, *s_fsConfig);
    }
    if(!status)
    {
        printf("Error reading pml file %s. PMLSplitter is unable to continue\n",s_pmlInputFilename.c_str());
        read_failure = 1;
    }else
        read_failure = 0;


    if( s_fileData->EncounteredError() )
    {
        printf("Encountered errors while reading %s:\n", s_pmlInputFilename.c_str());
        for( int i = 0 ; i < s_fileData->GetNumErrors() ; ++i )
            printf("%s\n", s_fileData->GetErrorMessage(i).c_str());
        return false;
    }
    //If there was a read failure, but no errors were listed, still return-
    if(read_failure){
        return false;
    }

    std::map<std::string, int> domainCounts;
    for (int i = 0; i < s_fileData->GetNumExperiments(); ++i) {
        char buf[1024];
        string domainName = s_fileData->GetExperiment(i)->GetDomainName();
        int chiplet = s_fileData->GetExperiment(i)->GetChiplet();
        sprintf(buf,"%s[%d]",domainName.c_str(),chiplet);
        domainCounts[buf]++;
    }

    printf("Input experiments by domain\n");
    int count = 0;
    for (std::map<std::string, int>::iterator it = domainCounts.begin(); it != domainCounts.end(); ++it) {
        printf("%10s: %d\n", it->first.c_str(), it->second);
        count += it->second;
    }

    cout << "Total of "<<count<<" Experiments were loaded\n";
    return true;

}


void Pmlsplitter::ValidateChipsForPmaCrossTrigger(const vector<string>& chipListVec) const
{
    if(chipListVec.size()<2)
    {
        printf("**Error: One primary and atleast one secondary chips are required for pma_cross_trigger \n");
        exit(1);
    }
    string chiptype;
    for(vector<string>::const_iterator itr = chipListVec.begin(); itr!=chipListVec.end(); itr++)
    {
        chiptype = *itr;
        if(chiptype == "gpu" || chiptype == "soc" || chiptype == "cpu")
            continue;
        else
        {
            printf("**Error: Invalid chiptype %s passed for pma cross triggering. Specify only the chiptype gpu/soc/cpu \n", chiptype.c_str());
            exit(1);
        }
    }
    return; 
    
}

bool Pmlsplitter::isValidSmcExp(const Experiment *exp) {
    std::map <std::string, std::string>::const_iterator it = ChipManager::_smcDomainSysMap.find(exp->GetDomainName());
    if (it == ChipManager::_smcDomainSysMap.end()) {
        return true;
    }
    //SMC disabled  only sys0 exists.. 
    else if (s_smc_partition.empty()) {
        if (it->second == "sys0")
            return true;
        else
            return false;
    }
        
    else if(s_smc_partition.find(it->second) == std::string::npos){
        return false;
    }
    return true;
}

bool Pmlsplitter::FilterExperiments()
{
    size_t experiments_floorswept = 0;
    Experiment *force_exp = NULL;
    set <string> recognized_experiments;
    set <string> recognized_experiments2;
    set <string> smc_ignored_exp;
    bool list1Experiment = false;
    bool list2Experiment = false;
    bool is_force_exp =false;
    bool invalidChipletError=false;
    for( int i = 0 ; i < s_fileData->GetNumExperiments() ; ++i )
    {
        Experiment *exp = s_fileData->GetExperiment(i);
        //s_chipMgr->AddDefaultFields(exp);    //we will enable once more testing is done
		// Domain can be VPM_ONLY or other irrelevant domains, skip if irrelevant
        if (s_chipMgr->GetDomainID(exp->GetDomainName()) == -1)  
            continue;
        int chipletCount;
        stringstream errorMsg;
		if (!s_chipMgr->ValidateChiplet(exp->GetChiplet(), exp->GetDomainName(), chipletCount)) {
			errorMsg << "Experiment " << exp->GetName().c_str() << " cannot have chiplet value " << exp->GetChiplet() << ", Chiplet value should be ";
			if (chipletCount == 1)
				errorMsg << "0";
			else if (chipletCount > 1)
				errorMsg << "between 0 - " << chipletCount - 1;
			if (s_enable_invalid_chiplet_fatal) {
				printf("******* ERROR: %s\n", errorMsg.str().c_str());
				invalidChipletError = true;
			}
			else
				printf("******* WARNING: %s\n", errorMsg.str().c_str());
			continue;
        }

        if(!s_onlyCrossDomain && exp->isCrossDomain())
            continue;

        list1Experiment = false;
        list2Experiment = false;
        is_force_exp =false;
        if(s_force_exp && exp->GetName() == s_force_exp_name)
            is_force_exp=true;

        if (s_usedExperimentList.empty() || (s_usedExperimentList.find(exp->GetName()) != s_usedExperimentList.end())){
            list1Experiment = true;
        }

        if (!s_usedExperimentList2.empty() && (s_usedExperimentList2.find(exp->GetName()) != s_usedExperimentList2.end())){
            list2Experiment = true;
        }
        if (!(list1Experiment || list2Experiment || is_force_exp))
            continue;

        if (!s_smc_enable_all && this->getChipId() >= PMCS_CHIP_GA100) {
            if (!isValidSmcExp(exp)) {
                smc_ignored_exp.insert(exp->GetName());
                //printf("******* WARNING: ");
                //printf("Experiment %s cannot be output: Experiment is not part of valid SMC config \n", exp->GetName().c_str());
                continue;
            }
        }
        ///On Kepler there is a problem with some TRM experiments- if the experiment name contains _trm1 then it needs to have the signals renamed
        CheckAndUpdateExperimentSignals(s_chipEnum,exp);

        if((s_experimentsFromProgGuide || s_usedExperimentList.size() > 0) && list1Experiment) {
            recognized_experiments.insert(exp->GetName());
        }
        if ((s_experimentsFromProgGuide || s_usedExperimentList2.size() > 0) && list2Experiment) {
            recognized_experiments2.insert(exp->GetName());
        }

        //Make sure the chiplet and instance are valid
        // but only if the chiplet or instance have had the default overwritten on the
        // commandline
        if(s_chipletCheck) {
            if( (exp->GetChiplet() < s_chiplet) || (exp->GetChiplet() > s_chipletmax))
            {
                experiments_floorswept++;
                continue;
            }
        }

        if(s_instanceCheck) {
            if( (exp->GetInstance() < s_instance) || (exp->GetInstance() > s_instancemax))
            {
                experiments_floorswept++;
                continue;
            }
        }

        if (exp->GetName() == "pwr_total_power") {
            s_chipMgr->setPowerExp();
        }

        //Check against the floorsweeping information
        if(s_fsConfig->isUsed()) {
            bool result;
            if(s_format == PMCS_OUTPUT_TYPE_MODS || s_format == PMCS_OUTPUT_TYPE_CUDA_CYCLESTATS) { //Cyclestats already does the updating, so ignore it for perfalyze
                result = s_chipMgr->checkIfValidAndUpdate(exp,*s_fsConfig,s_fileData);
            } else {
                result = s_fsConfig->isValid(exp->GetDomainName(),exp->GetChiplet(),exp->GetInstance(),true);
            }

            if(!result) {
                experiments_floorswept++;
                if(s_warn_on_floorswept) {
                    printf("******* WARNING: ");
                    printf("In experiment %s cannot be output: Experiment is defined for floorswept partitions\n", exp->GetName().c_str());
                }
                continue;
            }
        }

        //Check if the experiment uses a graphics trigger
        exp->CheckAndSetGraphicsTrigger();

        //Check if it is a n-Bit counter experiment
        exp->CheckAndSetNBitCounter();

        //Only Mode A experiments can be merged into mode B experiments
        if(exp->GetMode()!=PMCS_MODE_A) {
            exp->SetCantMerge(true);
        }

        //Add it to the ChipManager
        if(is_force_exp) {
            //Dont add the chipManager since it will be added to each pass
            force_exp = exp;
            s_chipMgr->setForceExperiment(force_exp);
        }else{
            if (list1Experiment) {
                if(!s_usedExperimentList.empty() && s_usedExperimentList.find(exp->GetName())!=s_usedExperimentList.end())
                {
                    exp->SetSequenceId(s_usedExperimentList[exp->GetName()]);
                }
                s_chipMgr->AddExperiment(exp,PRIMARY);
            }
            else if (list2Experiment) {
                if(!s_usedExperimentList2.empty() && s_usedExperimentList2.find(exp->GetName())!=s_usedExperimentList2.end())
                {
                    exp->SetSequenceId(s_usedExperimentList2[exp->GetName()]);
                }
                s_chipMgr->AddExperiment(exp,SECONDARY); 
            }
        }
    }

    set<string> usedExperimentSet;
    set<string> usedExperimentSet2;
    for(map<string,unsigned>::iterator itr = s_usedExperimentList.begin(); itr!=s_usedExperimentList.end(); itr++)
    {
        usedExperimentSet.insert(itr->first);
    }
    for(map<string,unsigned>::iterator itr = s_usedExperimentList2.begin(); itr!=s_usedExperimentList2.end(); itr++)
    {
        usedExperimentSet2.insert(itr->first);
    }

    //Output any experiments that were requested, but never recognized
    if(!s_experimentsFromProgGuide && recognized_experiments.size()!=usedExperimentSet.size()){
        set<string>disjoint_union;
        set_difference(usedExperimentSet.begin(),usedExperimentSet.end(),recognized_experiments.begin(),recognized_experiments.end(),inserter(disjoint_union,disjoint_union.end()));
        for(set<string>::const_iterator itr = disjoint_union.begin();itr!=disjoint_union.end();itr++){
            if (smc_ignored_exp.find(*itr) != smc_ignored_exp.end())
                continue;
            printf("******* WARNING: ");
            printf("Experiment %s was requested, but not found in any PML files. Please check spelling\n",itr->c_str());
        }
    }
    //Output any experiments that were requested, but never recognized
    if(!s_experimentsFromProgGuide && recognized_experiments2.size()!=usedExperimentSet2.size()){
        set<string>disjoint_union;
        set_difference(usedExperimentSet2.begin(),usedExperimentSet2.end(),recognized_experiments2.begin(),recognized_experiments2.end(),inserter(disjoint_union,disjoint_union.end()));
        for(set<string>::const_iterator itr = disjoint_union.begin();itr!=disjoint_union.end();itr++){
            printf("******* WARNING: ");
            printf("Experiment %s was requested in list2 , but not found in any PML files. Please check spelling\n",itr->c_str());
        }
    }

    if(usedExperimentSet.size()>0 && recognized_experiments.size()==0)
    {
        printf("******* ERROR: ");
        printf("No valid experiments found in list!\n");
        cout<<"used experiments="<<s_usedExperimentList.size()<<endl;
        cout<<"name="<<*(usedExperimentSet.begin())<<endl;
        return false;
    }
    
    if(s_usedExperimentList.size())
    {
        cout<<"Experiments Requested "<<s_usedExperimentList.size();
        cout<<", Experiments Found "<<recognized_experiments.size();
        cout<<", Experiments scheduled to run "<<(recognized_experiments.size()-experiments_floorswept)<<endl;
    }

    if(s_usedExperimentList2.size())
    {
        cout<<"Secondary Experiments Requested  "<<s_usedExperimentList2.size();
        cout<<" Secondary Experiments Found   "<<recognized_experiments2.size()<<endl;
    }
	
    if(s_smpcEnabled) {
        unsigned smpcRecognizedExps = 0;
        for( int i = 0 ; i < s_fileData->GetNumExperiments() ; ++i )
        {
            Experiment *exp = s_fileData->GetExperiment(i);
            if(s_usedSmpcExperimentList.size() > 0 && (s_usedSmpcExperimentList.find(exp->GetName()) == s_usedSmpcExperimentList.end()))
                continue;
            Experiment *new_exp = new Experiment(*exp, true);
            new_exp->SetSequenceId(0); //since its cloned from HWPM experiment, Sequence ID might get carry forward from there, to avoid this resetting to 0
            if(s_usedSmpcExperimentList.size() > 0)
                new_exp->SetSequenceId(s_usedSmpcExperimentList[exp->GetName()]);
            s_chipMgr->AddRawSmpcExperiment(new_exp);
            ++smpcRecognizedExps;
        }

        if(s_usedSmpcExperimentList.size())
        {
            cout<<"SMPC Experiments Requested "<<s_usedSmpcExperimentList.size();

            if(s_usedSmpcExperimentList.size() != smpcRecognizedExps)
            {
                cout<<", But only "<<smpcRecognizedExps<<" experiments Found."<<endl;
                return false;
            }
            else
                cout<<", Experiments Found."<<smpcRecognizedExps<<endl;
        }

        for( int i = 0 ; i < s_fileData->GetNumSmpcExperiments() ; ++i )
        {
            SMPCExperiment *exp = s_fileData->GetSmpcExperiment(i);
            s_chipMgr->AddSmpcExperiment(exp);
        }
    }

    if (invalidChipletError)
        return false;

    return true;
}


bool Pmlsplitter::setUpChipManager()
{
    if(s_chipMgr == NULL)
    {
        s_chipMgr = CreateChipManager(s_chipEnum);
    }
    
    if(!s_chipMgr)
    {
        printf("Error: ChipManager couldn't be created!\n");
        return false;
    }

    if(s_pmProgGuide)
    {
        s_chipMgr->SetPmProgramming(s_pmProgGuide);
    }
    else
    {
        printf("Error: PM Programming is not initialized!\n");
        return false;
    }

    string errorlog(s_pmlOutputDirectory);
    errorlog += "/pmlsplitter_error.txt";
    s_chipMgr->setErrorLog(errorlog);

    if(s_enableGCMPerfmonFlow)
       s_chipMgr->enableGCM();

    if(s_tpulseEnable)
    {
         if(s_tpulseFreq > 64)
         {
             printf("Error: Tpulse freq=%d is >64 is not supported for Temporal HWPM flow !\n",s_tpulseFreq);
             return false;
         }
    }

    if(s_cauTpulseEnable)
    {
        if(s_cauTpulseFreq > 16384)
        {
            printf("Error: Tpulse freq=%d is >16384 is not supported for Temporal SMPC flow !\n",s_cauTpulseFreq);
            return false;
        }
    }
    
    s_chipMgr->SetFormat(s_format);
    if(s_format==PMCS_OUTPUT_TYPE_CUDA_CYCLESTATS)
        s_chipMgr->SetUsesCudaCyclestats(true);

    if ((s_smpcStreamoutEnabled || s_smpcEnabled) && (s_chipEnum == PMCS_CHIP_T234)) {
        printf("Error: SMPC is not available on  T234!\n");
        return false;
    }

    if(s_smpcStreamoutEnabled || s_onlyModeC || s_onlyModeE)
    {
        s_chipMgr->SetModsElapsedClks(s_modsElapsedClks);
        s_chipMgr->SetTemporalBufferSize(s_temporalBufferSize);
        if(s_pmapulseEnable)
        {
            if(s_chipEnum < PMCS_CHIP_GP102)
            {
                printf("Error: PMA Pulse is not available before GP102.");
                return false;
            }
            s_chipMgr->SetPmapulseEnable(s_pmapulseEnable);
            s_chipMgr->SetPmapulseFreq(s_pmapulseFreq);
            s_chipMgr->SetPmapulseEnableWindowInside(s_pmapulseEnableWindowInside);
        }
    }

    if(s_smpcStreamoutEnabled)
    {
        if(s_cauTpulseEnable)
        {
            s_chipMgr->SetCauTpulseEnable(s_cauTpulseEnable);
            s_chipMgr->SetCauTpulseFreq(s_cauTpulseFreq);
        }
        if(s_cauEnablePmaTrigger)
        {
            s_chipMgr->SetCauEnablePmaTrigger(s_cauEnablePmaTrigger);
        }
        if(s_cauQuiescentTimeoutPeriod > 0)
        {
            s_chipMgr->SetCauQuiescentTimeout(s_cauQuiescentTimeoutPeriod);
        }
    }
    
    if(s_onlyModeC || s_onlyModeE)
    {
        if(s_tpulseEnable)
        {
            s_chipMgr->SetTpulseEnable(s_tpulseEnable);
            s_chipMgr->SetTpulseFreq(s_tpulseFreq);
        }
        if(s_pmapulseEnable)
        {
            if(s_chipEnum < PMCS_CHIP_GP102)
            {
                printf("Error: PMA Pulse is not available before GP102.");
                return false;
            }
            s_chipMgr->SetPmapulseEnable(s_pmapulseEnable);
            s_chipMgr->SetPmapulseFreq(s_pmapulseFreq);
            s_chipMgr->SetPmapulseEnableWindowInside(s_pmapulseEnableWindowInside);
        }
    }

    s_chipMgr->SetEnforceOnePass(s_enforceOnePass);

    if(s_smpcEnabled)
    {
        if( !s_smpc_native_check &&  (s_format != PMCS_OUTPUT_TYPE_MODS && s_format!= PMCS_OUTPUT_TYPE_CUDA_CYCLESTATS))
        {
            printf("Error: SMPC is not support for this output format.");
            return false;
        }
        if(s_chipEnum < PMCS_CHIP_GV100)
        {
            printf("Error: SMPC is not supported before GV100 in Pmlsplitter!\n");
            return false;
        }

        if(s_chipEnum == PMCS_CHIP_GV100 && s_smpcStreamoutEnabled) 
        {
            printf("Error: SMPC Streamout is not available before Turing!\n");
            return false; 
        }
        if(s_smpcAggregateEnabled && !s_smpcStreamoutEnabled)
        {
            printf("Error: Aggregate is only applicable for SMPC Streamout flow!\n");
            return false;
        }
        s_chipMgr->SetSmpcEnabled(s_smpcStreamoutEnabled,s_smpcAggregateEnabled, s_smpcOverflowVal);
        if(s_smpcUnicastEnabled) s_chipMgr->SetSMPCUnicastEnabled();
    }

    if(s_hwpmEnabled) {
        s_chipMgr->SetHwpmEnabled();
        s_chipMgr->setPMGrouping(s_pmgrouping); 
        s_chipMgr->setAcrossDomainChecks(s_acrossDomainChecks);

        s_chipMgr->SetChiplets(s_chiplet,s_chipletmax);
        s_chipMgr->SetInstances(s_instance,s_instancemax);
        s_chipMgr->SetTraceType(s_tracetype);
        s_chipMgr->SetMustPassHWPM(s_must_pass_hwpm);
        s_chipMgr->SetUseGlobalTrigger(s_useGlobalTrig);

        if ((!s_experimentList2Filename.empty() && !s_experimentListFilename.empty()) || s_mix_mode){
            s_chipMgr->SetRunMixMode();
        }
        if(s_onlyModeC)
        {
            s_chipMgr->SetRunModeCOnly();
        }
        s_chipMgr->SetForceModeE(s_forceModeE);
        if(s_experimentsFromProgGuide)
        {
            s_chipMgr->SetIsHwpmConnectivityFlow(s_experimentsFromProgGuide);
            s_chipMgr->SetMaxPasses(s_max_passes);
            s_chipMgr->SetRandomSeed(s_random_seed);
            s_chipMgr->SetTestPerfmux(s_test_perfmux);
        }
        
        if(s_format == PMCS_OUTPUT_TYPE_PERFALYZE_WITHCLOCKS || s_format == PMCS_OUTPUT_TYPE_PERFALYZE_WITHOUTCLOCKS)
        {
            s_chipMgr->SetUsesCyclestat(true);
            s_chipMgr->SetAddAllPerfalyzeClocks(s_addAllPerfalyzeClocks);
        }
        else
            s_chipMgr->SetUsesCyclestat(false);

        if(s_onlyModeE) {
            s_disableAddClocks = true;
            s_chipMgr->SetRunModeEOnly();
        }
        if (!s_smc_partition.empty()) {
            s_chipMgr->setSmcConfig(s_smc_partition);
        }
        if(s_onlyModeE || s_onlyModeC)
        {
            s_disableAddClocks = true;
            s_chipMgr->SetEnablePtimer(s_enablePtimer);
            s_chipMgr->SetEnablePtimerForAllDomains(s_enablePtimerForAllDomains);
            s_chipMgr->SetEnablePtimerForDomains(s_ptimerDomains);
        
            if(s_pmmDropOverflowRecords)
            {
                if(s_chipEnum < PMCS_CHIP_TU101)
                {
                    printf("Error: PMM Drop overflow records feature is not available before TU10X");
                    return false;
                }
                s_chipMgr->SetPmmDropOverflowRecords(s_pmmDropOverflowRecords);
            }
    
            if(s_onlyModeC && s_pmmTrigRcvModeCEnable)
            {
                if(s_chipEnum < PMCS_CHIP_TU101)
                {
                    printf("Error: PMM Trig Rcv ModeC is not available before TU101\n");
                    return false;
                }
                s_chipMgr->SetPmmTrigRcvModeCEnable(s_pmmTrigRcvModeCEnable);
            }
        }       
        if (!s_experimentList2Filename.empty() && !(s_onlyModeC || s_onlyModeE)){
            printf("Error: Mix Mode only supported with temporal mode  mode C or mode E temporal_modec/temporal argument \n");
            return false; 
        }
        if(s_tracetype == TRACE_DFD_NORMAL || s_tracetype == TRACE_DFD_BACKPRESSURE) {
            s_mergetype = NO_MERGE;
            s_disableAddClocks = true;
        }
        s_chipMgr->SetDisableAddClocks(s_disableAddClocks);
    }

    if (s_smpcEnabled||s_hwpmEnabled) {
        if (s_enable_vidmemStream) {
            s_chipMgr->SetEnableVidmemStream();
        }
        
        if (s_renameExp) {
            s_chipMgr->enableExperimentRename();
        }
        
        if (s_onlyModeE || s_onlyModeC || s_smpcStreamoutEnabled)
        {
            if (s_pmaRecordEnable)
            {
                if (s_chipEnum < PMCS_CHIP_GV11B)
                {
                    printf("Error: PMA record is not available before GV11B and TU10X \n");
                    return false;
                }
                s_chipMgr->SetPmaRecordEnable(s_pmaRecordEnable);
                if (!s_chipMgr->validatePmaRecordEngine(s_pmaRecordEngine))
                {
                    return false;
                }
                s_chipMgr->SetPmaRecordEngine(s_pmaRecordEngine);
            }

            if (s_pmaRecordPulseCounterPeriod != -1)
            {
                if (s_chipEnum < PMCS_CHIP_TU101)
                {
                    printf("Error: PMA record pulse cntr is not available before TU10X \n");
                    return false;
                }
                s_chipMgr->SetPmaRecordPulseCounter(s_pmaRecordPulseCounterPeriod);
            }

            if (s_pmmDifferentialTriggerMap.size())
            {
                s_chipMgr->SetDifferentialTriggerMap(s_pmmDifferentialTriggerMap);
            }
        }
    }
    if (!s_hs_domain.empty()) {
        s_chipMgr->SetPmaHsEnable(s_hs_domain);
        Uint32 activeUnit = (s_chipMgr->IsHsEnabled("sys") || s_chipMgr->IsHsEnabled("all")) ?1:0;
        Uint32 gpcCnt = 0, fbpCnt = 0;
        bool result = true;
        if (s_fsConfig) {
            if ((s_chipMgr->IsHsEnabled("gpc") || s_chipMgr->IsHsEnabled("all"))) {
                result = s_fsConfig->getInstanceCount("gpc", gpcCnt);
            }
            if ((s_chipMgr->IsHsEnabled("fbp") || s_chipMgr->IsHsEnabled("all"))) {
                result &= s_fsConfig->getInstanceCount("fbp", fbpCnt);
            }
            if (result) {
                activeUnit += gpcCnt+ fbpCnt;
                s_chipMgr->SetTotalActiveRouter(activeUnit);
            }
        }
        
        if (s_credit_router) {
            s_chipMgr->SetHsCreditPerRouter(s_credit_router);
        }
    }

    if(s_enable_histogram) 
        s_chipMgr->EnableHistogramExps();  //Need to set this upfront, because based on the rawExperiments are populated.

    if(getFileData())
    {
        if(!FilterExperiments())
        {
            printf("Error while filitering the experiments based on explist and floorsweeping passed.\n");
            return false;
        }
    }
    if (s_dump_used_signal) {
        s_chipMgr->printSignalName(s_pmlOutputDirectory, getFsConfig());
        return true;
    }
    ConfigManager *config_mgr = ConfigManager::getInstance();
    if(config_mgr->isADAChip(s_chipEnum) || s_chipEnum < PMCS_CHIP_GH100) //From GH100, we don't have support for older PMA registers
        s_chipMgr->SetNewPMARegEnable(use_new_pma_reg);
    else {
        s_chipMgr->SetNewPMARegEnable(true);
        printf("INFO: Using New PMA reg by default ! '-use_new_pma_reg' option will not have any effect from Hopper/CA300\n");
    }
    s_chipMgr->SetDFDTrigFromFlag(s_dfd_trigger_from_flag);
    s_chipMgr->SetHoldAllCounters(pmm_hold_all_counters);
    s_chipMgr->SetEventLessThanThresholdBit(event_lt_thresh);
    s_chipMgr->SetPMMFlagTimer(s_pmm_flag_timer_assert, s_pmm_flag_timer_deassert, s_pmm_flag_timer);
    s_chipMgr->SetCrossDomain(s_onlyCrossDomain);
    s_chipMgr->SetEnablePerfalyzeStream(s_enable_perfalyze_stream);
    s_chipMgr->SetSkipSLCGEnabled(s_skipSlcg);
    s_chipMgr->setFsConfig(s_fsConfig);
    if(s_fixed_freq_pma_pulse)
        s_chipMgr->SetFixedFreqPMAPulse();
    s_chipMgr->SetPmaInsertTrigger(s_pmaInsertTrigger);
    if (s_dump_summary) {
        s_chipMgr->SetDumpSummary();
    }
    if(s_err_sigbus_width_mismatch)
        s_chipMgr->SetErrSigBusWidthMismatch();
    if(s_pmmDomainLocalTrigTypeMap.size())
        s_chipMgr->SetDomainLocalTrigTypeMap(s_pmmDomainLocalTrigTypeMap);
    if(s_pmmDomainLocalTrigTpulseEnable.size())
        s_chipMgr->SetDomainsForLocalTrigTpulseEnable(s_pmmDomainLocalTrigTpulseEnable);
    if(debug)
        s_chipMgr->skipRegWrites = false;
    s_chipMgr->SetExpListUseInOrder(s_expListUseInOrder);
    s_chipMgr->SetPmaKeepLatest(s_pma_enable_keep_latest);
    s_chipMgr->SetPrimaryChip(primarychip);
    s_chipMgr->SetSecondaryChips(secondarychips);
    return true;
}

bool Pmlsplitter::getModsPass(Uint32 loc, pmcsModsPass *pass) 
{
   
    if(loc >= s_expGroups.size()) return false;
    if(s_smpcEnabled)
    {
        if(!s_chipMgr->populateSMPCModsPass(s_expGroups[loc],pass))
            return false;
    }
    else {
        if(!s_chipMgr->OutputModsFormat(s_expGroups[loc], loc, "", pass))
            return false;
    }
    return true;
}

bool Pmlsplitter::generatePasses()
{
    //merge experiments
    bool merge_result = true;
    bool group_result = true;
    
    if (s_hwpmEnabled)
    {
        merge_result = s_chipMgr->MergeExperiments(s_mergetype,s_format);
        if(!merge_result){
            printf("Failed to merge results\n");
            return false;
        }
        if (s_chipMgr->GetRunMixMode())
        {
            s_chipMgr->SetRunModeCOnly(!s_chipMgr->GetRunModeCOnly());
            s_chipMgr->SetRunModeEOnly(!s_chipMgr->GetRunModeEOnly());
            
            merge_result = s_chipMgr->MergeExperiments(s_mergetype, s_format, SECONDARY);
            if (!merge_result) {
                printf("Failed to merge results\n");
                return false;
            }
        }
        printf("Finished merging!\n");
        group_result = s_chipMgr->GroupExperiments(s_expGroups, s_format,getFsConfig());
        if (!group_result) {
            printf("Failed to group experiments\n");
            return false;
        }
        printf("Successfully merged/grouped HWPM experiments.\n");
    }
    if(s_smpcEnabled)
    {
        merge_result = s_chipMgr->MergeSMPCExperiments(*getFsConfig());
        if(!merge_result){
            printf("Failed to merge results\n");
            return false;
        }
        s_chipMgr->GroupSMPCExperiments(s_expGroups, *getFsConfig());
        printf("Successfully merged/grouped SMPC experiments.\n");
    }
    return true;
}

bool Pmlsplitter::main_pmlsplitter(int argc, const char* argv[])
{
    printf("PMLSPLITTER CMDLINE: ");
    for(int i=0;i<argc;i++)
    {
        printf("%s ",argv[i]);
    }
    printf("\n");

    ProcessArgs(argc, argv);

    if (s_generateHeaderForPmGuides) {
        string header(s_pmlOutputDirectory);
        header.append("/pm_prog_guide.h");
        FILE *fp = fopen(header.c_str(),"w");
        bool failed = false;
        if(!DumpProgGuidesIntoHeader(fp,s_requestedChipsForProgGuideHeader)) {
            failed = true;
        }
        fclose(fp);

        if(failed)
            return false;
        else
            return true;
    }

    if(s_dumpPmExperimentsAsHeader) {

        if(!LoadPMLFiles())
        {
            cout<<"Couldn't load PML files!\n";
            return false;
        }
        //now read the list of used experiments
        if(pmcsInputSetExpListPath(s_experimentListFilename.c_str()) == PMCS_ERROR_INVALID_EXPLIST_SYNTAX)
        {
            printf("Failed to determine which experiments to load, exiting\n");
            return false;
        }

        if (s_fileData->GetNumTemplates() != 0) {
            printf("******* WARNING - There are simple_experiments present in %s. These will not appear in %s/pm_exps.h", s_pmlInputFilename.c_str(), s_pmlOutputDirectory.c_str());
        }

        if (!DumpPmExperimentsToHeader())
        {
            cout<<"Couldn't dump PM experiments to header!\n";
            return false;
        }
        return true;
    }

    DisplayVersion(false);
    ConfigManager *config_mgr = ConfigManager::getInstance();
    if(!config_mgr->validateChipName(s_chip)) {
        cout<<"Invalid Chip provided! Exiting\n";
        return false;
    }

    if(!(s_chipMgr = CreateChipManager(s_chip))){
        return false;
    }

    if(s_chipMgr) 
        printf("ChipManager loaded successfully for %s.\n",s_chip.c_str());

    bool retVal = true;

    if(s_programmingGuide.size()>0) {
        retVal = loadProgGuide(s_programmingGuide.c_str());
        if(!retVal)
        {
            cout<< "Couldn't load pm programming guide\n";
            return false;
        }
        s_chipMgr->SetPmProgramming(s_pmProgGuide);
        printf("PM Programming guide loaded successfully = %s\n",s_programmingGuide.c_str());
    }
    else if(s_format == PMCS_OUTPUT_TYPE_SIGDUMP || s_format == PMCS_OUTPUT_TYPE_SIGDUMP_FULL){
        ChipConfig* config = config_mgr->getConfig(s_chip);
        string prog_guide(config->getProgGuidePath());
        prog_guide = s_exeRoot + prog_guide;
        retVal = loadProgGuide(prog_guide.c_str());
        if(!retVal) {
            cout<< "Couldn't load pm programming guide\n";
            return false;
        }
        s_chipMgr->SetPmProgramming(s_pmProgGuide);
        printf("PM Programming guide loaded successfully = %s\n",prog_guide.c_str());
    }

    if(s_dumpAllSignals) {
        if(s_pmProgGuide==NULL){
            cout<<"Programming guide couldn't be loaded! Exiting.\n";
            return false;
        }
        s_chipMgr->DumpAllSignals(s_pmlOutputDirectory);
        return true;
    }

    if(s_smpcProgrammingGuide.size()>0)
    {
        retVal = loadSmpcProgGuide(s_smpcProgrammingGuide.c_str());
        if(!retVal)
        {
            cout<< "Couldn't load SMPC programming guide\n";
            return false;
        }
        s_chipMgr->SetPmProgramming(s_pmProgGuide);
        printf("SMPC programming guide loaded successfully = %s\n",s_smpcProgrammingGuide.c_str());
    }

    if(s_fsFilename.size())
    {
        if(loadFsConfig(s_fsFilename))
        {
            printf("Floorsweeping XML loaded successfully = %s\n",s_fsFilename.c_str());
        }
        else
        {
            cout<<"Floorsweeping file couldn't be loaded! Exiting.\n";
            return false;
        }
    }


    if((s_pmlInputFilename.size() || s_experimentsFromProgGuide ) && (s_format != PMCS_OUTPUT_TYPE_SIGDUMP && s_format != PMCS_OUTPUT_TYPE_SIGDUMP_FULL))
    {
        if(LoadPMLFiles())
        {
            printf("Experiments File loaded successfully = %s\n",s_pmlInputFilename.c_str());
        }
        else {
            printf("Failed to load Experiments, exiting\n");
            return false;
        }
    }


    if(s_experimentListFilename.size())
    {
        if(loadExplist(s_experimentListFilename))
        {
            printf("Experiments List File loaded successfully = %s\n",s_experimentListFilename.c_str());
        }
        else
        {
            printf("Failed to load Explist, exiting\n");
            return false;
        }
    }

    if (s_experimentList2Filename.size())
    {
        if (loadExplist2(s_experimentList2Filename))
        {
            printf("Experiments List 2 File loaded successfully = %s\n", s_experimentList2Filename.c_str());
        }
        else
        {
            printf("Failed to load Explist 2, exiting\n");
            return false;
        }
    }

    if(s_experimentListFilename.size()>0 && s_usedExperimentList.size()==0)
    {
        printf("experiment list file passed, but the file is empty, exiting.\n");
        return false;
    }

    if(s_smpcExperimentListFilename.size()>0)
    {
        if(loadSmpcExplist(s_smpcExperimentListFilename))
        {
            printf("SMPC Experiment List File loaded successfully = %s\n",s_smpcExperimentListFilename.c_str());
        }
        else
        {
            printf("Failed to load SMPC Explist, exiting\n"); 
            return false;
        }
    }

    if(s_groupListFilename.size())
    {
        if(loadPMGrouping(s_groupListFilename))
        {
            printf("GroupList File loaded successfully = %s\n",s_groupListFilename.c_str());
        }
        else
        {
            printf("Failed to load grouping list file, exiting\n");
            return false;
        }
    }

    if(s_pmmDifferentialTriggerConfig.size()) 
    {
        if(loadDifferentialTriggeringConfig(s_pmmDifferentialTriggerConfig))
        {
            printf("Differential triggering config loaded successfully = %s\n",s_pmmDifferentialTriggerConfig.c_str());
        }
        else {
            printf("***Error: Failed to load Differential triggering config = %s, exiting\n", s_pmmDifferentialTriggerConfig.c_str());
            return  false;
        }
    }

    if(!setUpChipManager())
    {
        cout<<"Couln't set up ChipManager!\n";
        return false;
    }
    else
    {
        printf("ChipManager Setup successful.\n");
    }
    if (s_dump_used_signal) {
        printf("Signal dump sucessfull\n");
        return true;
    }
    
    if(s_smpc_native_check)
    {
        s_chipMgr->CheckForNativeSMPCPMs(s_pmlOutputDirectory);
        printf("SMPC Compatibitliy test ran on PM List successfully. Please check results in <output_dir>/smpc_native_explist.json file.\n");
        return true;
    }

    if(s_checkPerfmuxGroup)
    {
        if(getGroupListPath().size()==0)
        {
            printf("Error: PM Grouping file is not provided for checking Pefmux Groups!\n");
            return false;
        }
        if(!s_chipMgr->CheckPerfmuxGroups())
        {
            printf("Error: Failed to validate the perfmux groups in the grouplist !\n"); 
            return false;
        }
        printf("All perfmux groups validated successfully!\n");
        return true;
    }
    if(s_onlyCrossDomain)
    {
        int count = s_fileData->GetNumCrossDomainPairs();
        for(int i=0;i<count;i++)
        {
            s_chipMgr->AddCrossDomainPair(s_fileData->GetCrossDomainPairAt(i));
        }

        if(!s_chipMgr->MergeAndOutputCrossDomainExperiments(s_expGroups, s_pmlOutputDirectory,s_format))
        {
            printf("failed to merge or output cross domain experiments!\n");
            return false;
        }
        printf("Successfully merged cross-domain experiments and generated passes!\n");
        return true;
    }

    if(s_format == PMCS_OUTPUT_TYPE_SIGDUMP || s_format == PMCS_OUTPUT_TYPE_SIGDUMP_FULL){
        getFsConfig()->setSigDumpFlow();
        s_chipMgr->SetEnableMultiSignalMux(s_enableMultiSignalMuxForSigdump);
        DumpSignals();
        if(!s_chipMgr->OutputSigDump(*(getFsConfig()), s_pmlOutputDirectory + "/sigdump.txt",s_format)){
            printf("Failed to generate sigdump PM data!\n");
            return false;    
        }
        printf("Successfully generated sigdump PM data!\n");
        return true;
    }

    if(s_format == PMCS_OUTPUT_TYPE_EXPERIMENT_SIGNAL_LIST){
        s_chipMgr->OutputUsedSignalList(s_pmlOutputDirectory + "/signal_list.txt");
        printf("Successfully generated signal list!\n");
        return true;
    }
    
    if(generatePasses())
    {
        printf("Experiments Merging/Grouping successful.\n");
    }
    else {
        cout<<"Error generating passes!\n";
        return false;
    }

    if(s_expGroups.size()==0)
    {
        printf("Error: There are no PMLSplitter passes generated!\n");
        return true;
    }

    int ret = s_chipMgr->OutputExperimentGroups(s_expGroups, s_pmlOutputDirectory, s_format);
    if(ret == 0)
    {
        printf("Some passes skipped. No passes generated!\n");
        return true;
    }
    else if(ret < 0)
    {
        cout<<"Error occured while generating passes!";
        return false;
    }
    else 
    {
        printf("Total of %d passes are generated!\n",ret);
        if(s_enforceOnePass && ret > 1)
        {
            cerr<<"Error: More than one pass generated with -enforce_one_pass!"<<endl;
            return false;
        }
    }
       return true;
}
