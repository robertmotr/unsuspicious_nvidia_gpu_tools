/*
 * NVIDIA_COPYRIGHT_BEGIN
 *
 * Copyright 2020 by NVIDIA Corporation.  All rights reserved.  All
 * information contained herein is proprietary and confidential to NVIDIA
 * Corporation.  Any use, reproduction, or disclosure without the written
 * permission of NVIDIA Corporation is prohibited.
 *
 * NVIDIA_COPYRIGHT_END
 */


#include <cstring>
#include <string>
#include <unordered_set>
#include <deque>
#include "core/include/rc.h"
#include "core/include/types.h"
#include "core/include/tasker.h"

#define __STDC_FORMAT_MACROS
#include <inttypes.h>

#include "socmodebuffer.h"
#include "hwpmrecordformat.h"


SocModeEBuffer::SocModeEBuffer()
    : recordFormat(RecordFormatType::ModeE)
    , numValidRecords(0)
    , numPmaRecords(0)
    , numSamples(0)
    , delayedSampleDetected(false)
    , mergedSamplesDetected(false)
    , sumCounterValues(0)
    , zeroTimestampDetected(false)
    , reversedTriggerCountDetected(false)
    , localTriggerBookmarkMismatch(false)
    , maxRecords(0)
    , unreadHead(0)
    , pmaBufferSize(0)
    , pmaBufferCpuVa(nullptr)
    , memBytesBufferCpuVa(nullptr)
{
}

SocModeEBuffer::~SocModeEBuffer()
{
}

RC SocModeEBuffer::Initialize(size_t bufferSize, SocHwpmDriver * pSocHwpmDriver)
{
    RC rc = OK;
    pmaBufferSize = bufferSize;
    maxRecords = bufferSize / sizeof(ModeERecordRaw);
    CHECK_RC(pSocHwpmDriver->AllocPmaChannel(pmaBufferSize, NULL, NULL));
    const SocPmaBuffer recordBuffer =  pSocHwpmDriver->GetRecordBuffer();
    const SocPmaBuffer memBytesBuffer =  pSocHwpmDriver->GetMemBytesBuffer();
    pmaBufferCpuVa = recordBuffer.pBuffer;
    memBytesBufferCpuVa = memBytesBuffer.pBuffer;

    return OK;
}

void SocModeEBuffer::ResetParsedData()
{
    numValidRecords = 0;
    numPmaRecords = 0;
    numSamples = 0;
    delayedSampleDetected = false;
    mergedSamplesDetected = false;
    sumCounterValues = 0;
    numLocalTriggers = 0;
    zeroTimestampDetected = false;
    reversedTriggerCountDetected = false;
    localTriggerBookmarkMismatch = false;
    perfmonIdTriggerCountMap.clear();
}

RC SocModeEBuffer::SetRecordFormat(const RecordFormatType recordFormatType)
{
    recordFormat = recordFormatType;
    return OK;
}

void SocModeEBuffer::ParseRecords()
{

    ResetParsedData();

    // init buffer parsing variables
    UINT32 recordIdxLo = unreadHead;
    UINT32 recordIdxHi = maxRecords;
    bool validRecordEndDetected = false;

    // Buffer wraparound requires two iterations
    for (UINT32 circularBufferSegment = 0; circularBufferSegment < 2; circularBufferSegment++)
    {
        // Iterate records in buffer
        for (UINT32 ii = recordIdxLo; ii < recordIdxHi; ii++)
        {
            auto pRecord = (ModeERecordRaw*)(pmaBufferCpuVa) + ii;
            auto pRecordCommonPrefix = (PmRecordSocCommonPrefix*)(pRecord);
            UINT32 recordPerfmonId;

            pRecordCommonPrefix->GetPerfmonId(recordPerfmonId);

            if (recordPerfmonId == PMA_PerfmonId)  // PMA Record
            {
                numPmaRecords++;
            }
            else if (recordPerfmonId)  // Mode C/E Record
            {
                numValidRecords++;

                if (recordFormat == RecordFormatType::ModeC)
                {
                    auto pModeCRecord = (ModeCRecordVolta_12x16*)pRecord;
                    UINT16 sampleCount = 0;

                    pModeCRecord->GetSampleCount(sampleCount);

                    numSamples += sampleCount;
                    if (sampleCount > 1)
                    {
                        mergedSamplesDetected = true;
                    }
                    if (pModeCRecord->IsDelayedSampled())
                    {
                        delayedSampleDetected = true;
                    }
                    for (UINT32 counterIdx = 0; counterIdx < 12; counterIdx++)
                    {
                        sumCounterValues += pModeCRecord->counter[counterIdx];
                    }

                    // Mode C record does not have TOTAL_TRIG_RCV
                    perfmonIdTriggerCountMap.emplace(recordPerfmonId, 0);

                    // Local trigger field checks
                    const UINT16 localTriggerCount = pModeCRecord->counter[10];
                    numLocalTriggers += localTriggerCount;

                    const UINT16 localTriggerBookmark = pModeCRecord->counter[11];
                    if (localTriggerBookmark != LOCAL_TRIGGER_BOOKMARK_VAL)
                    {
                        localTriggerBookmarkMismatch = true;
                    }

                    // TODO: Timestamp monotonic increment check
                    UINT64 timestamp = 0;
                    pModeCRecord->GetTimestamp(timestamp);
                    if (!timestamp)
                    {
                        zeroTimestampDetected = true;
                    }
                }
                else
                {
                    auto pModeERecord = (ModeERecordVolta*)pRecord;
                    UINT16 sampleCount = 0;

                    pModeERecord->GetSampleCount(sampleCount);

                    numSamples += sampleCount; 
                    if (sampleCount > 1)
                    {
                        mergedSamplesDetected = true;
                    }
                    if (pModeERecord->IsDelayedSampled())
                    {
                        delayedSampleDetected = true;
                    }
                    sumCounterValues += pModeERecord->counter[0] + pModeERecord->counter[1] + pModeERecord->counter[2] + pModeERecord->counter[3];

                    // TOTAL_TRIG_RCV monotonic check
                    const UINT32 totalTriggerCount = pModeERecord->zero2;
                    auto mapEntry = perfmonIdTriggerCountMap.find(recordPerfmonId);
                    if (mapEntry != perfmonIdTriggerCountMap.end())
                    {
                        if (mapEntry->second >= totalTriggerCount)
                        {
                            reversedTriggerCountDetected = true;
                        }
                        mapEntry->second = totalTriggerCount;
                    }
                    else
                    {
                        perfmonIdTriggerCountMap.emplace(recordPerfmonId, totalTriggerCount);
                    }

                    // Local trigger field checks
                    const UINT16 localTriggerCount = pModeERecord->zero3 & 0xFFFF;
                    numLocalTriggers += localTriggerCount;

                    const UINT16 localTriggerBookmark = pModeERecord->zero3 >> 16;
                    if (localTriggerBookmark != LOCAL_TRIGGER_BOOKMARK_VAL)
                    {
                        localTriggerBookmarkMismatch = true;
                    }

                    // TODO: Timestamp monotonic increment check
                    UINT64 timestamp = 0;
                    pModeERecord->GetTimestamp(timestamp);
                    if (!timestamp)
                    {
                        zeroTimestampDetected = true;
                    }
                }
            }
            else
            {
                // Reach the end of valid records
                validRecordEndDetected = true;
                break;
            }
        }

        if (validRecordEndDetected)
        {
            // Early escape when buffer wraparound does not occur
            break;
        }
        else
        {
            // Buffer wraparound detected! Alter buffer segment bounds for the second parsing loop
            recordIdxLo = 0;
            recordIdxHi = unreadHead;
        }
    }
}

RC SocModeEBuffer::GetNumValidRecords(UINT32 &Value)
{
    RC rc = OK;
    ParseRecords();
    Value = numValidRecords;
    return OK;
}

RC SocModeEBuffer::GetNumPmaRecords(UINT32 &Value)
{
    RC rc = OK;
    ParseRecords();
    Value = numPmaRecords;
    return OK;
}

RC SocModeEBuffer::GetNumSamples(UINT32 &Value)
{
    RC rc = OK;
    ParseRecords();
    Value = numSamples;
    return OK;
}

bool SocModeEBuffer::IsDelayedSampleDetected()
{
    ParseRecords();
    return delayedSampleDetected;
}

bool SocModeEBuffer::IsMergedSamplesDetected()
{
    ParseRecords();
    return mergedSamplesDetected;
}

RC SocModeEBuffer::GetCounterValueSum(UINT64 &Value)
{
    RC rc;
    ParseRecords();
    Value = sumCounterValues;
    return OK;
}

RC SocModeEBuffer::GetNumUniquePerfmonID(UINT32 &Value)
{
    RC rc = OK;
    ParseRecords();
    Value = perfmonIdTriggerCountMap.size();
    return OK;
}

RC SocModeEBuffer::GetNumLocalTriggers(UINT32 &Value)
{
    RC rc = OK;
    ParseRecords();
    Value = numLocalTriggers;
    return OK;
}

bool SocModeEBuffer::IsZeroTimestampDetected()
{
    ParseRecords();
    return zeroTimestampDetected;
}

bool SocModeEBuffer::IsReversedTriggerCountDetected()
{
    ParseRecords();
    return reversedTriggerCountDetected;
}

bool SocModeEBuffer::IsLocalTriggerBookmarkMismatchDetected()
{
    ParseRecords();
    return localTriggerBookmarkMismatch;
}

RC SocModeEBuffer::GetMemBytes(UINT64 &Value)
{
    // Emulation: Wait for in-flight mem_bytes to arrive.
    //NV::SleepMilliseconds(10);
    Tasker::Sleep(10);

    UINT64* pMemBytesAddr = (UINT64*)(memBytesBufferCpuVa);
    Value = *pMemBytesAddr;
    return OK;
}

RC SocModeEBuffer::FlushRecordsInBuffer(SocHwpmDriver* pSocHwpmDriver, const UINT32 bytesToFlush)
{
    RC rc = OK;
    // Empty flush
    if (!bytesToFlush)
    {
        return OK;
    }

    const UINT32 numRecordsToFlush = bytesToFlush / sizeof(ModeERecordRaw);
    auto pRecords = (ModeERecordRaw*)(pmaBufferCpuVa);
    if (unreadHead + numRecordsToFlush <= maxRecords)  // Single segment
    {
        memset(&pRecords[unreadHead], 0, bytesToFlush);
        unreadHead = (unreadHead + numRecordsToFlush) % maxRecords;  // Move unread head back to 0 if unreadHead + numRecordsToFlush == maxRecords
    }
    else  // Two segments
    {
        int numRecordsFirstSegment = maxRecords - unreadHead;
        int numRecordsSecondSegment = numRecordsToFlush - numRecordsFirstSegment;
        memset(&pRecords[unreadHead], 0, sizeof(ModeERecordRaw) * numRecordsFirstSegment);
        memset(&pRecords[0], 0, sizeof(ModeERecordRaw) * numRecordsSecondSegment);
        unreadHead = numRecordsSecondSegment;
    }

    // Report flushed bytes to HW
    rc = pSocHwpmDriver->UpdateMemBytesAndGetChannelState(bytesToFlush, SocStreamMemBytes::no, NULL, NULL);
    if (rc != OK)
    {
        Printf(Tee::PriError, "SOC HWPM UpdateMemBytesAndGetChannelState failed!\n");
    }

    return rc;
}

RC SocModeEBuffer::PrintRecords(const size_t numRecordsToPrint) const
{
    RC rc;
    char strBuffer[256];
    std::deque<string> recordStrings;
    if (recordFormat == RecordFormatType::ModeC)
    {
        printf("No.  PerfmonID Elaps_cyc DS SmpCt  C0   C1   C2   C3   C4   C5   C6   C7   C8   C9  C10  C11 \n");
        printf("---- --------- --------- -- ----- ---- ---- ---- ---- ---- ---- ---- ---- ---- ---- ---- ----\n");
    }
    else
    {    
        printf("No.  PerfmonID Elaps_cyc DS SmpCt Count0  Count1  Count2  Count3    TrgB     TrgA  \n");
        printf("---- --------- --------- -- ----- ------- ------- ------- ------- -------- --------\n");
    }

    UINT32 recordIdxLo = unreadHead;
    UINT32 recordIdxHi = maxRecords;
    bool validRecordEndDetected = false;

    for (UINT32 circularBufferSegment = 0; circularBufferSegment < 2; circularBufferSegment++)
    {
        // Iterate records in buffer
        for (UINT32 ii = recordIdxLo; ii < recordIdxHi; ii++)
        {
            auto pRecord = (ModeERecordRaw*)(pmaBufferCpuVa) + ii;
            auto pRecordCommonPrefix = (PmRecordSocCommonPrefix*)(pRecord);
            UINT32 perfmonId = 0;
            CHECK_RC(pRecordCommonPrefix->GetPerfmonId(perfmonId));

            if (perfmonId && perfmonId != PMA_PerfmonId) // Mode C/E Record
            {
                if (recordFormat == RecordFormatType::ModeC)
                {
                    auto pModeCRecord = (ModeCRecordVolta_12x16*)pRecord;
                    UINT64 timestamp = 0;
                    CHECK_RC(pModeCRecord->GetTimestamp(timestamp));
                    bool isDelaySampled = pModeCRecord->IsDelayedSampled();
                    UINT16 sampleCnt = 0;
                    pModeCRecord->GetSampleCount(sampleCnt);

                    sprintf(strBuffer,
                        "%4d %9x %9llx %2x %5d %4x %4x %4x %4x %4x %4x %4x %4x %4x %4x %4x %4x\n",
                        ii,
                        perfmonId,
                        timestamp,
                        isDelaySampled,
                        sampleCnt,
                        pModeCRecord->counter[0],
                        pModeCRecord->counter[1],
                        pModeCRecord->counter[2],
                        pModeCRecord->counter[3],
                        pModeCRecord->counter[4],
                        pModeCRecord->counter[5],
                        pModeCRecord->counter[6],
                        pModeCRecord->counter[7],
                        pModeCRecord->counter[8],
                        pModeCRecord->counter[9],
                        pModeCRecord->counter[10],
                        pModeCRecord->counter[11]
                    );
                }
                else
                {
                    auto pModeERecord = (ModeERecordVolta*)pRecord;
                    UINT64 timestamp = 0;
                    UINT16 sampleCnt = 0;
                    bool isDelaySampled = pModeERecord->IsDelayedSampled();

                    CHECK_RC(pModeERecord->GetTimestamp(timestamp));
                     
                    CHECK_RC(pModeERecord->GetSampleCount(sampleCnt));

                    sprintf(strBuffer,
                        "%4d %9x %9llx %2x %5d %7d %7d %7d %7d %8x %8x\n",
                        ii,
                        perfmonId,
                        timestamp,
                        isDelaySampled,
                        sampleCnt,
                        pModeERecord->event,
                        pModeERecord->trig0,
                        pModeERecord->trig1,
                        pModeERecord->sampl,
                        pModeERecord->zero2,
                        pModeERecord->zero3
                    );
                }
                recordStrings.emplace_back(std::string(strBuffer));

                if (recordStrings.size() > numRecordsToPrint)
                {
                    recordStrings.pop_front();
                }
            }
            else if (perfmonId == PMA_PerfmonId)
            {
                // Do not print PMA records in this function
                continue;
            }
            else
            {
                // Reach the end of valid records
                validRecordEndDetected = true;
                break;
            }
        }

        if (validRecordEndDetected)
        {
            // Early escape when buffer wraparound does not occur
            break;
        }
        else
        {
            // Buffer wraparound
            recordIdxLo = 0;
            recordIdxHi = unreadHead;
        }
    }

    for (size_t ii = 0; ii < recordStrings.size(); ii++)
    {
        Printf(Tee::PriNormal, "%s", recordStrings[ii].c_str());
    }
    return OK;
}

RC SocModeEBuffer::PrintPmaRecords(const size_t numRecordsToPrint) const
{
    RC rc;
    char strBuffer[256];

    deque<string> recordStrings;
    Printf(Tee::PriNormal, "No.  Ptimer    DR TotalTrig StartTrig StopTrig  Bookmark \n");
    Printf(Tee::PriNormal, "---- --------- -- --------- --------- --------- ---------\n");

    UINT32 recordIdxLo = unreadHead;
    UINT32 recordIdxHi = maxRecords;
    bool validRecordEndDetected = false;

    for (UINT32 circularBufferSegment = 0; circularBufferSegment < 2; circularBufferSegment++)
    {
        // Iterate records in buffer
        for (UINT32 ii = recordIdxLo; ii < recordIdxHi; ii++)
        {
            auto pRecords = (ModeERecordVolta*)(pmaBufferCpuVa);
            auto pRecordCommonPrefix = (PmRecordSocCommonPrefix*)(&pRecords[ii]);
            UINT32 perfmonId = 0;

            CHECK_RC(pRecordCommonPrefix->GetPerfmonId(perfmonId));

            if (perfmonId == PMA_PerfmonId) // PMA Record
            {
                const PmaRecordSoc* pPmaRecord = (const PmaRecordSoc*)(pRecordCommonPrefix);
                UINT64 timestamp;
                UINT32 totalTrigCnt; 
                UINT32 startTrigCnt;
                UINT32 stopTrigCnt;
                UINT32 bookmark;
                bool isDroppedRecord;

                CHECK_RC(pPmaRecord->GetPtimer(timestamp));
                CHECK_RC(pPmaRecord->GetTotalTriggerCount(totalTrigCnt));
                CHECK_RC(pPmaRecord->GetStartTriggerCount(startTrigCnt));
                CHECK_RC(pPmaRecord->GetStopTriggerCount(stopTrigCnt));
                CHECK_RC(pPmaRecord->GetBookmark(bookmark));
                isDroppedRecord = pPmaRecord->IsDroppedRecord();

                sprintf(strBuffer,
                    "%4d %9llx %2x %9d %9d %9d %9d\n",
                    ii,
                    timestamp,
                    isDroppedRecord,
                    totalTrigCnt,
                    startTrigCnt,
                    stopTrigCnt,
                    bookmark
                );
                recordStrings.emplace_back(std::string(strBuffer));

                if (recordStrings.size() > numRecordsToPrint)
                {
                    recordStrings.pop_front();
                }
            }
            else if (perfmonId) // Mode C/E Record
            {
            }
            else
            {
                // Reach the end of valid records
                validRecordEndDetected = true;
                break;
            }
        }

        if (validRecordEndDetected)
        {
            // Early escape when buffer wraparound does not occur
            break;
        }
        else
        {
            // Buffer wraparound
            recordIdxLo = 0;
            recordIdxHi = unreadHead;
        }
    }

    for (size_t ii = 0; ii < recordStrings.size(); ii++)
    {
        Printf(Tee::PriNormal, "%s", recordStrings[ii].c_str());
    }

    return OK;
}
