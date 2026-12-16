// Created by Mrcoffeebean14.
#include "Logger.h"
#include <iostream>
#include <iomanip>

Logger::Logger(const std::string& filename) {
    fileStream.open(filename, std::ios::out | std::ios::app);
    if (fileStream.is_open()) {
        // Write CSV header if file is empty
        fileStream.seekp(0, std::ios::end);
        if (fileStream.tellp() == 0) {
            fileStream << "Timestamp,CPU_Usage_%,Available_Memory_MB,Disk_Queue_Length,Process_WS_MB,Anomaly,Anomaly_Details\n";
        }
    } else {
        std::cerr << "Failed to open log file: " << filename << std::endl;
    }
}

Logger::~Logger() {
    if (fileStream.is_open()) {
        fileStream.close();
    }
}

void Logger::logRecord(const TelemetryRecord& record) {
    std::lock_guard<std::mutex> lock(logMutex);
    
    // Log to CSV
    if (fileStream.is_open()) {
        fileStream << record.timestamp << ","
                   << std::fixed << std::setprecision(2) << record.cpuUsage << ","
                   << record.availableMemoryMB << ","
                   << record.diskQueueLength << ","
                   << record.processWorkingSetMB << ","
                   << (record.hasAnomaly ? "1" : "0") << ","
                   << "\"" << record.anomalyDetails << "\"\n";
        fileStream.flush();
    }

    // Output to console
    std::cout << "[" << record.timestamp << "] "
              << "CPU: " << std::fixed << std::setprecision(2) << record.cpuUsage << "% | "
              << "Mem: " << record.availableMemoryMB << " MB | "
              << "Disk Q: " << record.diskQueueLength;

    if (record.processWorkingSetMB > 0) {
        std::cout << " | Proc WS: " << record.processWorkingSetMB << " MB";
    }

    if (record.hasAnomaly) {
        std::cout << " *** ANOMALY: " << record.anomalyDetails << " ***";
    }

    std::cout << std::endl;
}

void Logger::logMessage(const std::string& message) {
    std::lock_guard<std::mutex> lock(logMutex);
    std::cout << "[INFO] " << message << std::endl;
}
