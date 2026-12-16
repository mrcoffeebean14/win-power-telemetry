// Created by Mrcoffeebean14.
#include "AnomalyDetector.h"
#include <numeric>
#include <algorithm>
#include <cmath>
#include <sstream>

AnomalyDetector::AnomalyDetector(size_t windowSize, double thresholdMultiplier)
    : windowSize(windowSize), thresholdMultiplier(thresholdMultiplier) {
}

void AnomalyDetector::addSample(std::vector<double>& history, size_t& index, double value) {
    if (history.size() < windowSize) {
        history.push_back(value);
    } else {
        history[index] = value;
        index = (index + 1) % windowSize;
    }
}

bool AnomalyDetector::isAnomalous(const std::vector<double>& history, double currentValue, double threshold, bool checkMonotonic) {
    if (history.size() < windowSize) {
        return false; // Not enough data
    }

    if (checkMonotonic) {
        // Simple check: is the memory constantly growing?
        int increasingCount = 0;
        for (size_t i = 1; i < history.size(); ++i) {
            if (history[i] > history[i-1]) {
                increasingCount++;
            }
        }
        if (increasingCount >= windowSize - 1 && currentValue > history.back()) {
            return true;
        }
    } else {
        double sum = std::accumulate(history.begin(), history.end(), 0.0);
        double mean = sum / history.size();
        
        double sq_sum = std::inner_product(history.begin(), history.end(), history.begin(), 0.0);
        double stdev = std::sqrt(sq_sum / history.size() - mean * mean);

        // Simple threshold check: more than N standard deviations, or just a fixed % above mean
        if (currentValue > mean + (stdev * thresholdMultiplier) && currentValue > threshold) {
            return true;
        }
    }
    
    return false;
}

bool AnomalyDetector::checkCpuAnomaly(double currentCpu, std::string& details) {
    bool anomaly = isAnomalous(cpuHistory, currentCpu, 80.0); // Threshold at least 80% to care
    addSample(cpuHistory, cpuIndex, currentCpu);
    if (anomaly) {
        details = "Sustained high CPU usage detected.";
    }
    return anomaly;
}

bool AnomalyDetector::checkMemoryLeak(double currentWorkingSetMB, std::string& details) {
    // For memory, check if it's monotonically increasing over the window
    bool anomaly = false;
    if (memHistory.size() == windowSize) {
        bool increasing = true;
        double prev = memHistory[0];
        for (size_t i = 1; i < memHistory.size(); ++i) {
            if (memHistory[i] <= prev) {
                increasing = false;
                break;
            }
            prev = memHistory[i];
        }
        if (increasing && currentWorkingSetMB > prev) {
            anomaly = true;
        }
    }

    addSample(memHistory, memIndex, currentWorkingSetMB);
    if (anomaly) {
        details = "Potential memory leak detected (monotonic increase).";
    }
    return anomaly;
}

bool AnomalyDetector::checkDiskAnomaly(double currentDiskQueue, std::string& details) {
    bool anomaly = isAnomalous(diskHistory, currentDiskQueue, 2.0); // Threshold at least 2 queue length
    addSample(diskHistory, diskIndex, currentDiskQueue);
    if (anomaly) {
        details = "Abnormal disk I/O queue spike.";
    }
    return anomaly;
}
