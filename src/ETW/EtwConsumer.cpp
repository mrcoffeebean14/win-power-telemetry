// Created by Mrcoffeebean14.
#include "EtwConsumer.h"
#include <iostream>

#pragma comment(lib, "tdh.lib")

EtwConsumer* EtwConsumer::s_instance = nullptr;

EtwConsumer::EtwConsumer(const std::wstring& sessionName)
    : m_sessionName(sessionName), m_traceHandle(INVALID_PROCESSTRACE_HANDLE) {
    InitializeCriticalSection(&m_metricsLock);
    s_instance = this;
}

EtwConsumer::~EtwConsumer() {
    StopConsuming();
    DeleteCriticalSection(&m_metricsLock);
    if (s_instance == this) {
        s_instance = nullptr;
    }
}

void WINAPI EtwConsumer::EventRecordCallback(PEVENT_RECORD pEventRecord) {
    if (s_instance) {
        s_instance->ProcessEvent(pEventRecord);
    }
}

bool EtwConsumer::StartConsuming() {
    EVENT_TRACE_LOGFILEW logFile = { 0 };
    logFile.LoggerName = (LPWSTR)m_sessionName.c_str();
    logFile.ProcessTraceMode = PROCESS_TRACE_MODE_REAL_TIME | PROCESS_TRACE_MODE_EVENT_RECORD;
    logFile.EventRecordCallback = EventRecordCallback;

    m_traceHandle = OpenTraceW(&logFile);
    if (m_traceHandle == INVALID_PROCESSTRACE_HANDLE) {
        std::cerr << "OpenTrace failed with error " << GetLastError() << std::endl;
        return false;
    }

    // ProcessTrace blocks until the session is stopped
    ULONG status = ProcessTrace(&m_traceHandle, 1, 0, 0);
    if (status != ERROR_SUCCESS && status != ERROR_CANCELLED) {
        std::cerr << "ProcessTrace failed with error " << status << std::endl;
        return false;
    }

    return true;
}

void EtwConsumer::StopConsuming() {
    if (m_traceHandle != INVALID_PROCESSTRACE_HANDLE) {
        CloseTrace(m_traceHandle);
        m_traceHandle = INVALID_PROCESSTRACE_HANDLE;
    }
}

std::unordered_map<DWORD, EtwProcessMetrics> EtwConsumer::FlushMetrics() {
    std::unordered_map<DWORD, EtwProcessMetrics> copy;
    EnterCriticalSection(&m_metricsLock);
    copy = m_metrics;
    // Reset counters but keep process names
    for (auto& pair : m_metrics) {
        pair.second.pageFaults = 0;
        pair.second.workingSetDelta = 0;
        pair.second.cpuTime = 0;
    }
    LeaveCriticalSection(&m_metricsLock);
    return copy;
}

// Basic struct for PageFault_V2 event parsing for hardcoded extraction (faster than TDH)
struct PageFault_V2 {
    ULONG VirtualAddress;
    ULONG ProgramCounter;
};

void EtwConsumer::ProcessEvent(PEVENT_RECORD pEventRecord) {
    DWORD pid = pEventRecord->EventHeader.ProcessId;
    
    EnterCriticalSection(&m_metricsLock);
    
    // Ensure entry exists
    if (m_metrics.find(pid) == m_metrics.end()) {
        m_metrics[pid] = { pid, L"", 0, 0, 0 };
    }

    // Process event types based on Provider GUID and Event Type
    // Note: In a production tracer, TdhGetProperty would be used to fully parse
    // For performance and brevity, we use direct struct parsing for known NT Kernel events.
    
    if (IsEqualGUID(pEventRecord->EventHeader.ProviderId, PageFaultGuid)) {
        // Opcode 10 is Transition Fault, Opcode 11 is Demand Zero fault
        if (pEventRecord->EventHeader.EventDescriptor.Opcode == 10 || 
            pEventRecord->EventHeader.EventDescriptor.Opcode == 11) {
            m_metrics[pid].pageFaults++;
            // Simplify working set delta: assume each page fault brings in a 4KB page
            m_metrics[pid].workingSetDelta += 4096; 
        }
    } else if (IsEqualGUID(pEventRecord->EventHeader.ProviderId, ProcessGuid)) {
        // Process creation/termination
        // TdhGetProperty can be used here to get ImageName
    }
    
    LeaveCriticalSection(&m_metricsLock);
}
