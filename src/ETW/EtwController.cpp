// Created by Mrcoffeebean14.
#include "EtwController.h"
#include <iostream>
#include <strsafe.h>
#include <initguid.h>
#include <wmistr.h>
#include <evntrace.h>

#pragma comment(lib, "advapi32.lib")

EtwController::EtwController(const std::wstring& sessionName, const std::wstring& logFilePath)
    : m_sessionName(sessionName), m_logFilePath(logFilePath), m_sessionHandle(0), m_traceProperties(nullptr) {
}

EtwController::~EtwController() {
    Stop();
}

bool EtwController::Start() {
    // Allocate memory for the properties structure + session name + log file name
    m_propertiesSize = sizeof(EVENT_TRACE_PROPERTIES) + 
                       (m_sessionName.length() + 1) * sizeof(wchar_t) + 
                       (m_logFilePath.length() + 1) * sizeof(wchar_t);

    m_traceProperties = (PEVENT_TRACE_PROPERTIES)malloc(m_propertiesSize);
    if (!m_traceProperties) {
        return false;
    }

    ZeroMemory(m_traceProperties, m_propertiesSize);
    m_traceProperties->Wnode.BufferSize = (ULONG)m_propertiesSize;
    m_traceProperties->Wnode.Flags = WNODE_FLAG_TRACED_GUID;
    m_traceProperties->Wnode.ClientContext = 1; // QPC clock resolution
    m_traceProperties->Wnode.Guid = SystemTraceControlGuid; // NT Kernel Logger GUID

    // Configure for both Real-Time mode and File logging
    m_traceProperties->LogFileMode = EVENT_TRACE_REAL_TIME_MODE | EVENT_TRACE_FILE_MODE_SEQUENTIAL;
    
    // Set what we want to trace: Process creation/termination, Page Faults, and CPU profiles.
    m_traceProperties->EnableFlags = EVENT_TRACE_FLAG_PROCESS | EVENT_TRACE_FLAG_MEMORY_PAGE_FAULTS | EVENT_TRACE_FLAG_PROFILE;
    
    m_traceProperties->LoggerNameOffset = sizeof(EVENT_TRACE_PROPERTIES);
    m_traceProperties->LogFileNameOffset = sizeof(EVENT_TRACE_PROPERTIES) + (m_sessionName.length() + 1) * sizeof(wchar_t);

    // Copy strings into the buffer
    StringCbCopyW((LPWSTR)((char*)m_traceProperties + m_traceProperties->LoggerNameOffset), 
                  (m_sessionName.length() + 1) * sizeof(wchar_t), 
                  m_sessionName.c_str());
    
    StringCbCopyW((LPWSTR)((char*)m_traceProperties + m_traceProperties->LogFileNameOffset), 
                  (m_logFilePath.length() + 1) * sizeof(wchar_t), 
                  m_logFilePath.c_str());

    // Stop any existing session with this name just in case
    ControlTrace(0, m_sessionName.c_str(), m_traceProperties, EVENT_TRACE_CONTROL_STOP);

    ULONG status = StartTrace(&m_sessionHandle, m_sessionName.c_str(), m_traceProperties);
    if (status != ERROR_SUCCESS) {
        std::cerr << "StartTrace failed with error " << status << ". Are you running as Administrator?" << std::endl;
        free(m_traceProperties);
        m_traceProperties = nullptr;
        return false;
    }

    return true;
}

bool EtwController::Stop() {
    if (m_sessionHandle != 0 && m_traceProperties != nullptr) {
        ULONG status = ControlTrace(m_sessionHandle, m_sessionName.c_str(), m_traceProperties, EVENT_TRACE_CONTROL_STOP);
        m_sessionHandle = 0;
        free(m_traceProperties);
        m_traceProperties = nullptr;
        if (status == ERROR_SUCCESS || status == ERROR_WMI_INSTANCE_NOT_FOUND) {
            return true;
        }
    }
    return false;
}
