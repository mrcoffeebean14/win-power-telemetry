// Created by Mrcoffeebean14.
#include <iostream>
#include <string>
#include <thread>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <ctime>

#include "ETW/EtwController.h"
#include "ETW/EtwConsumer.h"
#include "../AnomalyDetector.h"
#include "../SecurityHelper.h"

void printUsage() {
    std::cout << "Usage: EtwTracer.exe [--target-pid <PID>]\n"
              << "Options:\n"
              << "  --target-pid <PID>   Filter anomaly detection to a specific Process ID.\n";
}

int main(int argc, char* argv[]) {
    if (!SecurityHelper::IsElevated()) {
        std::cerr << "[ERROR] ETW tracing requires Administrator privileges.\n"
                  << "Please restart your command prompt or terminal as Administrator and try again.\n";
        return 1;
    }

    DWORD targetPid = 0;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--target-pid" && i + 1 < argc) {
            targetPid = std::stoul(argv[++i]);
        } else if (arg == "-h" || arg == "--help") {
            printUsage();
            return 0;
        }
    }

    std::wstring sessionName = L"NT Kernel Logger";
    std::wstring logFile = L"trace.etl";

    EtwController controller(sessionName, logFile);
    EtwConsumer consumer(sessionName);

    std::cout << "[INFO] Starting ETW Session..." << std::endl;
    if (!controller.Start()) {
        std::cerr << "[ERROR] Failed to start ETW session. Ensure another kernel logger is not running." << std::endl;
        return 1;
    }

    std::cout << "[INFO] Session started. Logging to trace.etl" << std::endl;
    
    // Start consumer in a separate thread since ProcessTrace is blocking
    std::thread consumerThread([&consumer]() {
        consumer.StartConsuming();
    });

    // Z-score anomaly detector: 10 samples, 2.0 stddev threshold
    AnomalyDetector anomalyDetector(10, 2.0);
    std::ofstream jsonLog("etw_log.json", std::ios::app);

    std::cout << "[INFO] Monitoring live events. Press Ctrl+C to stop..." << std::endl;

    while (true) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        
        auto metrics = consumer.FlushMetrics();

        // If filtering by PID, only process that one
        if (targetPid > 0) {
            if (metrics.find(targetPid) != metrics.end()) {
                auto& p = metrics[targetPid];
                double workingSetDeltaMB = p.workingSetDelta / (1024.0 * 1024.0);
                
                std::string details;
                // For ETW we use the delta directly to look for monotonic growth / spikes
                if (anomalyDetector.checkMemoryLeak(workingSetDeltaMB, details)) {
                    std::cout << "[ANOMALY] PID " << targetPid << " | " << details 
                              << " (Delta: " << workingSetDeltaMB << " MB/s)" << std::endl;
                    
                    jsonLog << "{ \"timestamp\": \"" << time(NULL) 
                            << "\", \"pid\": " << targetPid 
                            << ", \"metric\": \"WorkingSetDeltaMB\", \"value\": " 
                            << workingSetDeltaMB << ", \"anomaly\": true }\n";
                    jsonLog.flush();
                } else {
                    std::cout << "PID " << targetPid << " | PageFaults: " << p.pageFaults 
                              << " | WS Delta: " << workingSetDeltaMB << " MB/s" << std::endl;
                }
            }
        } else {
            // Process all (omitted for brevity, typically find top consumers)
            for (const auto& pair : metrics) {
                if (pair.second.workingSetDelta > 1024 * 1024) { // Only log significant deltas
                    std::cout << "PID " << pair.first << " | WS Delta: " 
                              << pair.second.workingSetDelta / (1024.0 * 1024.0) << " MB/s" << std::endl;
                }
            }
        }
    }

    // Unreachable due to infinite loop, but good practice
    controller.Stop();
    consumerThread.join();
    return 0;
}
