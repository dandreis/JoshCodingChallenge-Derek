// LightMonitor.cpp - prints the state of every light on a lights hub, then
// prints each change (on/off, brightness, added, removed) until stopped.
//
// Light events go to stdout; connection problems go to stderr.
#include <algorithm>
#include <chrono>
#include <iostream>
#include <string>
#include <thread>

#include "hub_client.h"
#include "light.h"

namespace {

const char* const kHost = "localhost";
const int kPort = 8080;
const std::chrono::seconds kPollInterval(1);
const int kStartupAttempts = 5;  // waits 1, 2, 4, 8 s between them

std::string hubAddress() {
    return std::string("http://") + kHost + ":" + std::to_string(kPort);
}

// Fetches the first snapshot, retrying with doubling waits so the monitor
// can be started a little before the hub.
bool fetchInitialState(LightMap& lights) {
    std::chrono::seconds wait(1);
    for (int attempt = 1; attempt <= kStartupAttempts; ++attempt) {
        std::string error;
        if (fetchSnapshot(kHost, kPort, lights, error)) {
            return true;
        }
        std::cerr << "Attempt " << attempt << " of " << kStartupAttempts << ": " << error << std::endl;
        if (attempt < kStartupAttempts) {
            std::this_thread::sleep_for(wait);
            wait *= 2;
        }
    }
    return false;
}

}  // namespace

int main() {
    LightMap lights;
    if (!fetchInitialState(lights)) {
        std::cerr << "Could not reach the lights hub at " << hubAddress() << ". Is the simulator running?" << std::endl;
        return 1;
    }
    std::cout << formatAll(lights) << std::endl;

    bool failing = false;
    auto nextPoll = std::chrono::steady_clock::now() + kPollInterval;
    while (true) {
        std::this_thread::sleep_until(nextPoll);
        // Schedule from the previous tick so the interval doesn't drift, but
        // never queue up missed ticks after a slow poll.
        nextPoll = std::max(nextPoll + kPollInterval, std::chrono::steady_clock::now());

        LightMap current;
        std::string error;
        if (!fetchSnapshot(kHost, kPort, current, error)) {
            if (!failing) {
                std::cerr << "Polling failed, keeping last known state: " << error << std::endl;
                failing = true;
            }
            continue;
        }
        if (failing) {
            std::cerr << "Polling recovered" << std::endl;
            failing = false;
        }

        for (const std::string& line : diff(lights, current)) {
            std::cout << line << std::endl;
        }
        lights.swap(current);
    }
}
