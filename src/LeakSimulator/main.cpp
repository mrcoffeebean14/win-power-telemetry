// Created by Mrcoffeebean14.
#include <iostream>
#include <vector>
#include <thread>
#include <chrono>
#include <windows.h>
#include <cstdlib>
#include <cstring>

int main() {
    std::cout << "Memory Leak Simulator started. PID: " << GetCurrentProcessId() << std::endl;
    std::cout << "Leaking ~10MB every 2 seconds..." << std::endl;

    std::vector<void*> allocatedMemory;

    while (true) {
        // Allocate 10 MB
        size_t sizeToAllocate = 10 * 1024 * 1024;
        void* ptr = malloc(sizeToAllocate);
        
        if (ptr) {
            // Touch the memory to ensure it's committed to the working set
            memset(ptr, 0x1, sizeToAllocate);
            allocatedMemory.push_back(ptr);
            std::cout << "Allocated 10MB. Total leaked chunks: " << allocatedMemory.size() << std::endl;
        } else {
            std::cerr << "Failed to allocate memory." << std::endl;
        }

        std::this_thread::sleep_for(std::chrono::seconds(2));
    }

    // Cleanup (never reached, but good practice)
    for (void* p : allocatedMemory) {
        free(p);
    }

    return 0;
}
