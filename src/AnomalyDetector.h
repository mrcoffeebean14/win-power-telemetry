// Created by Mrcoffeebean14.
#pragma once

#include <vector>
#include <string>

class AnomalyDetector {
public:
    AnomalyDetector(size_t windowSize, double thresholdMultiplier);

    // Returns true if anomalous, also sets details
    bool checkCpuAnomaly(double currentCpu, std::string& details);
    bool checkMemoryLeak(double currentWorkingSetMB, std::string& details);
    bool checkDiskAnomaly(double currentDiskQueue, std::string& details);

private:
    size_t windowSize;
    double thresholdMultiplier;

    std::vector<double> cpuHistory;
    size_t cpuIndex = 0;

    std::vector<double> memHistory;
    size_t memIndex = 0;

    std::vector<double> diskHistory;
    size_t diskIndex = 0;

    void addSample(std::vector<double>& history, size_t& index, double value);
    bool isAnomalous(const std::vector<double>& history, double currentValue, double threshold, bool checkMonotonic = false);
};
