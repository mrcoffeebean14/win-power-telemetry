// Created by Mrcoffeebean14.
#pragma once

#include <windows.h>
#include <evntrace.h>
#include <tdh.h>
#include <string>
#include <unordered_map>

// Data structure to hold accumulated metrics per process
struct EtwProcessMetrics {
    DWORD pid;
    std::wstring processName;
    long long pageFaults;
    long long workingSetDelta;
    long long cpuTime;
};

class EtwConsumer {
public:
    EtwConsumer(const std::wstring& sessionName);
    ~EtwConsumer();

    bool StartConsuming();
    void StopConsuming();

    // Returns a copy of the accumulated metrics and clears the internal counters
    std::unordered_map<DWORD, EtwProcessMetrics> FlushMetrics();

private:
    std::wstring m_sessionName;
    TRACEHANDLE m_traceHandle;
    
    // Static callback required by ETW
    static void WINAPI EventRecordCallback(PEVENT_RECORD pEventRecord);

    // Context variable since callback is static
    static EtwConsumer* s_instance;

    std::unordered_map<DWORD, EtwProcessMetrics> m_metrics;
    CRITICAL_SECTION m_metricsLock;

    void ProcessEvent(PEVENT_RECORD pEventRecord);
};
