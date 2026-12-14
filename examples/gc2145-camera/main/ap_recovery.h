#pragma once
#include <cstdint>

// Owned by the existing button task. Only AP lifecycle events feed this
// policy. A missing station (even a 209) must never cycle the access point.
class ApRecovery {
    unsigned attempts = 0;
    int64_t since_ms = 0;
    bool was_up = true;

public:
    bool due(bool up, int64_t now_ms)
    {
        if (up != was_up) {
            was_up = up;
            since_ms = now_ms;
        }
        if (up) {
            if (now_ms - since_ms >= 60000) attempts = 0;
            return false;
        }
        if (attempts >= 3 || now_ms - since_ms < (1000 << attempts)) return false;
        since_ms = now_ms;
        ++attempts;
        return true;
    }

    unsigned attempt() const { return attempts; }
};
