// Created by Mrcoffeebean14.
#include "TelemetryCollector.h"
#include <iostream>
#include <psapi.h>

#pragma comment(lib, "pdh.lib")

TelemetryCollector::TelemetryCollector(DWORD targetPid)
    : targetPid(targetPid), cpuQuery(nullptr), memQuery(nullptr), diskQuery(nullptr), processQuery(nullptr) {
}

TelemetryCollector::~TelemetryCollector() {
    if (cpuQuery) PdhCloseQuery(cpuQuery);
    if (memQuery) PdhCloseQuery(memQuery);
    if (diskQuery) PdhCloseQuery(diskQuery);
    if (processQuery) PdhCloseQuery(processQuery);
}

bool TelemetryCollector::getProcessNameFromPid(DWORD pid, std::wstring& outName) {
    HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, pid);
    if (hProcess) {
        WCHAR processNameBuffer[MAX_PATH];
        if (GetProcessImageFileNameW(hProcess, processNameBuffer, MAX_PATH) > 0) {
            std::wstring fullPath(processNameBuffer);
            size_t pos = fullPath.find_last_of(L"\\");
            if (pos != std::wstring::npos) {
                outName = fullPath.substr(pos + 1);
            } else {
                outName = fullPath;
            }
            // Remove .exe extension for PDH process name
            size_t extPos = outName.find_last_of(L".");
            if (extPos != std::wstring::npos) {
                outName = outName.substr(0, extPos);
            }
            CloseHandle(hProcess);
            return true;
        }
        CloseHandle(hProcess);
    }
    return false;
}

bool TelemetryCollector::initialize() {
    PDH_STATUS status;

    // CPU Query
    status = PdhOpenQuery(nullptr, 0, &cpuQuery);
    if (status != ERROR_SUCCESS) return false;
    status = PdhAddCounterW(cpuQuery, L"\\Processor(_Total)\\% Processor Time", 0, &cpuTotalCounter);
    if (status != ERROR_SUCCESS) return false;
    PdhCollectQueryData(cpuQuery); // Initial collection

    // Memory Query
    status = PdhOpenQuery(nullptr, 0, &memQuery);
    if (status != ERROR_SUCCESS) return false;
    status = PdhAddCounterW(memQuery, L"\\Memory\\Available MBytes", 0, &memAvailableCounter);
    if (status != ERROR_SUCCESS) return false;
    PdhCollectQueryData(memQuery);

    // Disk Query
    status = PdhOpenQuery(nullptr, 0, &diskQuery);
    if (status != ERROR_SUCCESS) return false;
    status = PdhAddCounterW(diskQuery, L"\\PhysicalDisk(_Total)\\Current Disk Queue Length", 0, &diskQueueCounter);
    if (status != ERROR_SUCCESS) return false;
    PdhCollectQueryData(diskQuery);

    // Process Query (if targetPid > 0)
    if (targetPid > 0) {
        if (getProcessNameFromPid(targetPid, processName)) {
            status = PdhOpenQuery(nullptr, 0, &processQuery);
            if (status == ERROR_SUCCESS) {
                std::wstring counterPath = L"\\Process(" + processName + L")\\Working Set";
                status = PdhAddCounterW(processQuery, counterPath.c_str(), 0, &processWSCounter);
                if (status == ERROR_SUCCESS) {
                    PdhCollectQueryData(processQuery);
                } else {
                    std::cerr << "Failed to add process counter for: " << std::string(processName.begin(), processName.end()) << std::endl;
                    targetPid = 0; // Disable process tracking on failure
                }
            }
        } else {
            std::cerr << "Could not find process name for PID: " << targetPid << std::endl;
            targetPid = 0;
        }
    }

    return true;
}

double TelemetryCollector::getCounterValue(PDH_HCOUNTER counter) {
    PDH_FMT_COUNTERVALUE counterVal;
    PDH_STATUS status = PdhGetFormattedCounterValue(counter, PDH_FMT_DOUBLE, nullptr, &counterVal);
    if (status == ERROR_SUCCESS) {
        return counterVal.doubleValue;
    }
    return 0.0;
}

bool TelemetryCollector::collect(double& cpuUsage, double& availableMemoryMB, double& diskQueueLength, double& processWorkingSetMB) {
    PdhCollectQueryData(cpuQuery);
    PdhCollectQueryData(memQuery);
    PdhCollectQueryData(diskQuery);

    cpuUsage = getCounterValue(cpuTotalCounter);
    availableMemoryMB = getCounterValue(memAvailableCounter);
    diskQueueLength = getCounterValue(diskQueueCounter);

    if (targetPid > 0 && processQuery) {
        PdhCollectQueryData(processQuery);
        // Working set is in bytes, convert to MB
        processWorkingSetMB = getCounterValue(processWSCounter) / (1024.0 * 1024.0);
    } else {
        processWorkingSetMB = 0.0;
    }

    return true;
}
