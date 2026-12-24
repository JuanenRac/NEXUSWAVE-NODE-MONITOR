// NEXUSWAVE-NODE-MONITOR - host tests of the simulated readings and alarms of the node.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

#include "../core/monitor_link_app.hpp"

using namespace nexuswave;

static int failures = 0;
#define CHECK(x)                                             \
    do {                                                     \
        if (!(x)) {                                          \
            std::printf("FAIL line %d: %s\n", __LINE__, #x); \
            ++failures;                                      \
        }                                                    \
    } while (false)

static std::string file(const char* name) {
    std::ifstream in(std::string(NEXUSWAVE_CONFIG_DIR) + "/" + name);
    std::stringstream out;
    out << in.rdbuf();
    return out.str();
}

static bool active(MonitorLinkApp& app, const std::string& code) {
    for (const NodeAlarm& alarm : app.alarms()) {
        if (alarm.code == code) return alarm.active;
    }
    return false;
}

int main() {
    double now = 100.0;
    MonitorLinkApp app(file("thresholds.conf"), file("broadcast.conf"), [&now] { return now; });
    PanelView view;
    NodeReadings found;
    std::string answer;
    CHECK(!app.panel_view(view) && !app.readings(found));
    CHECK(app.command("sim normal", answer) && app.panel_view(view) && view.simulated && view.readings.size() == 5);
    for (const NodeAlarm& alarm : app.alarms()) CHECK(!alarm.active);
    CHECK(app.readings(found) && found.simulated && found.type == "audio.mpx.status" && found.metrics.size() == 4);
    CHECK(app.command("sim pilot", answer) && active(app, "sim_pilot_percent"));
    CHECK(app.command("sim deviation", answer) && active(app, "sim_deviation_khz") && !active(app, "sim_pilot_percent"));
    CHECK(app.command("sim silence", answer) && active(app, "sim_level_dbfs") && !active(app, "sim_silence"));
    now += 11.0;
    CHECK(active(app, "sim_silence"));
    CHECK(app.command("sim off", answer) && !active(app, "sim_silence"));
    MonitorLinkApp unconfigured;
    CHECK(unconfigured.command("sim normal", answer) && answer.rfind("no simulation", 0) == 0);
    if (failures == 0) std::printf("link app tests passed\n");
    return failures == 0 ? 0 : 1;
}
