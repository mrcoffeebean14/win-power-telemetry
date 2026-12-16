// Created by Mrcoffeebean14.
#pragma once

#include <windows.h>
#include <evntrace.h>
#include <string>

class EtwController {
public:
    EtwController(const std::wstring& sessionName, const std::wstring& logFilePath);
    ~EtwController();

    // Starts the ETW session, configuring it for both real-time and file logging.
    bool Start();

    // Stops the ETW session.
    bool Stop();

private:
    std::wstring m_sessionName;
    std::wstring m_logFilePath;
    TRACEHANDLE m_sessionHandle;
    PEVENT_TRACE_PROPERTIES m_traceProperties;
    size_t m_propertiesSize;
};
