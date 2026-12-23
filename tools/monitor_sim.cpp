// NEXUSWAVE-NODE-MONITOR - simulated node: prints one telemetry message per second of a scenario, one per line.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
//
//   monitor_sim [normal|silence|deviation|pilot] [seconds] [start_ms] [--live]
//
// The values are made up: nothing is measured. With --live it waits a second between messages.

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>

#include "../core/broadcast.hpp"

int main(int argc, char** argv) {
    const std::string scenario = argc > 1 ? argv[1] : "normal";
    if (scenario != "normal" && scenario != "silence" && scenario != "deviation" && scenario != "pilot") {
        std::fprintf(stderr, "usage: monitor_sim [normal|silence|deviation|pilot] [seconds] [start_ms] [--live]\n");
        return 2;
    }
    const long seconds = argc > 2 ? std::strtol(argv[2], nullptr, 10) : 30;
    const unsigned long long now_ms = static_cast<unsigned long long>(
        std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch())
            .count());
    const unsigned long long start_ms = argc > 3 ? std::strtoull(argv[3], nullptr, 10) : now_ms;
    const bool live = argc > 4 && std::string(argv[4]) == "--live";
    using nexuswave::Origin;
    using nexuswave::Reading;
    for (long i = 0; i < seconds; ++i) {
        // The fault of a scenario holds in the middle third of the run.
        const bool fault = i >= seconds / 3 && i < 2 * seconds / 3;
        nexuswave::Measurements m;
        m.level_dbfs = Reading{"level_dbfs", fault && scenario == "silence" ? -80.0F : -18.0F, Origin::kCalculated};
        m.deviation_khz = Reading{"deviation_khz", fault && scenario == "deviation" ? 82.0F : 62.0F, Origin::kCalculated};
        m.pilot_percent = Reading{"pilot_percent", fault && scenario == "pilot" ? 5.0F : 9.0F, Origin::kCalculated};
        m.rds_percent = Reading{"rds_percent", 2.0F, Origin::kCalculated};
        const std::string line = nexuswave::telemetry_message("monitor-sim", static_cast<unsigned long long>(i),
                                                              start_ms + static_cast<unsigned long long>(i) * 1000ULL, m);
        std::printf("%s\n", line.c_str());
        std::fflush(stdout);
        if (live) {
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
    }
    return 0;
}
