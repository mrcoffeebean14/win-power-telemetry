// Created by Mrcoffeebean14.
#include <iostream>
#include <string>
#include <chrono>
#include <thread>
#include <ctime>
#include <iomanip>
#include <sstream>

#include "TelemetryCollector.h"
#include "AnomalyDetector.h"
#include "Logger.h"

void printUsage() {
    std::cout << "Usage: SysmonPerf.exe [--target-pid <PID>] [--interval <ms>]\n"
              << "Options:\n"
              << "  --target-pid <PID>   Target a specific Process ID for working set telemetry.\n"
              << "  --interval <ms>      Collection interval in milliseconds (default: 1000).\n";
}

std::string getCurrentTimestamp() {
    auto now = std::chrono::system_clock::now();
    std::time_t now_c = std::chrono::system_clock::to_time_t(now);
    std::tm now_tm;
    localtime_s(&now_tm, &now_c);
    
    std::stringstream ss;
    ss << std::put_time(&now_tm, "%Y-%m-%d %H:%M:%S");
    return ss.str();
}

int main(int argc, char* argv[]) {
    DWORD targetPid = 0;
    int intervalMs = 1000;

    // Parse arguments
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--target-pid" && i + 1 < argc) {
            targetPid = std::stoul(argv[++i]);
        } else if (arg == "--interval" && i + 1 < argc) {
            intervalMs = std::stoi(argv[++i]);
        } else if (arg == "-h" || arg == "--help") {
            printUsage();
            return 0;
        } else {
            std::cerr << "Unknown argument: " << arg << std::endl;
            printUsage();
            return 1;
        }
    }

    Logger logger("sysmon_log.csv");
    logger.logMessage("Starting Windows System Telemetry & Performance Monitor");
    
    TelemetryCollector collector(targetPid);
    if (!collector.initialize()) {
        logger.logMessage("Failed to initialize PDH telemetry collector.");
        return 1;
    }

    if (targetPid > 0) {
        logger.logMessage("Tracking per-process telemetry for PID: " + std::to_string(targetPid));
    }

    // Window size of 10 samples, 2.0 std-dev threshold (or simple threshold in the implementation)
    AnomalyDetector anomalyDetector(10, 2.0);

    logger.logMessage("Monitoring active... Press Ctrl+C to stop.");

    while (true) {
        double cpuUsage = 0.0, memAvailable = 0.0, diskQueue = 0.0, processWS = 0.0;
        
        if (collector.collect(cpuUsage, memAvailable, diskQueue, processWS)) {
            TelemetryRecord record;
            record.timestamp = getCurrentTimestamp();
            record.cpuUsage = cpuUsage;
            record.availableMemoryMB = memAvailable;
            record.diskQueueLength = diskQueue;
            record.processWorkingSetMB = processWS;
            record.hasAnomaly = false;
            record.anomalyDetails = "";

            std::string anomalyDetails;
            if (anomalyDetector.checkCpuAnomaly(cpuUsage, anomalyDetails)) {
                record.hasAnomaly = true;
                record.anomalyDetails += anomalyDetails + " ";
            }
            if (anomalyDetector.checkDiskAnomaly(diskQueue, anomalyDetails)) {
                record.hasAnomaly = true;
                record.anomalyDetails += anomalyDetails + " ";
            }
            if (targetPid > 0 && anomalyDetector.checkMemoryLeak(processWS, anomalyDetails)) {
                record.hasAnomaly = true;
                record.anomalyDetails += anomalyDetails + " ";
            }

            logger.logRecord(record);
        } else {
            logger.logMessage("Failed to collect telemetry data.");
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(intervalMs));
    }

    return 0;
}
