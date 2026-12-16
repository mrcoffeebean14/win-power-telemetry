// Created by Mrcoffeebean14.
#pragma once

class SecurityHelper {
public:
    // Checks if the current process is running with elevated (Administrator) privileges.
    static bool IsElevated();
};
