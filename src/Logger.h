// Created by Mrcoffeebean14.
#pragma once

#include <string>
#include <fstream>
#include <mutex>
#include <vector>

struct TelemetryRecord {
    std::string timestamp;
    double cpuUsage;
    double availableMemoryMB;
    double diskQueueLength;
    double processWorkingSetMB; // 0 if no target PID
    bool hasAnomaly;
    std::string anomalyDetails;
};

class Logger {
public:
    Logger(const std::string& filename);
    ~Logger();

    void logRecord(const TelemetryRecord& record);
    void logMessage(const std::string& message);

private:
    std::ofstream fileStream;
    std::mutex logMutex;
};
