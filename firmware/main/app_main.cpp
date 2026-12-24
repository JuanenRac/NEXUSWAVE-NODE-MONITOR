// NEXUSWAVE-NODE-MONITOR - firmware entry point: the common base only; the node's own function is not on the chip yet.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#include <string>

#include "console.hpp"
#include "monitor_link_app.hpp"
#include "nexuswave_platform.hpp"

extern const char kThresholdsConf[] asm("_binary_thresholds_conf_start");
extern const char kBroadcastConf[] asm("_binary_broadcast_conf_start");

extern "C" void app_main(void) {
    static nexuswave::MonitorLinkApp node(kThresholdsConf, kBroadcastConf);
    nexuswave::node_commands() = [](const std::string& line, std::string& answer) { return node.command(line, answer); };
    nexuswave::esp::start_node("nexuswave-node-monitor", nexuswave::Settings{}, &node);
}
