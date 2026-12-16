// Created by Mrcoffeebean14.
#pragma once

#include <windows.h>
#include <pdh.h>
#include <string>

class TelemetryCollector {
public:
    TelemetryCollector(DWORD targetPid = 0);
    ~TelemetryCollector();

    bool initialize();
    bool collect(double& cpuUsage, double& availableMemoryMB, double& diskQueueLength, double& processWorkingSetMB);

private:
    DWORD targetPid;
    std::wstring processName;

    PDH_HQUERY cpuQuery;
    PDH_HCOUNTER cpuTotalCounter;

    PDH_HQUERY memQuery;
    PDH_HCOUNTER memAvailableCounter;

    PDH_HQUERY diskQuery;
    PDH_HCOUNTER diskQueueCounter;

    PDH_HQUERY processQuery;
    PDH_HCOUNTER processWSCounter;

    bool getProcessNameFromPid(DWORD pid, std::wstring& outName);
    double getCounterValue(PDH_HCOUNTER counter);
};
