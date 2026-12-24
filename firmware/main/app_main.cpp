// NEXUSWAVE-NODE-MONITOR - firmware entry point: the common base only; the node's own function is not on the chip yet.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#include "nexuswave_platform.hpp"

extern "C" void app_main(void) {
    static nexuswave::NodeWithout node("mpx_analyser_has_no_input");  // said in the health report
    nexuswave::esp::start_node("nexuswave-node-monitor", nexuswave::Settings{}, &node);
}
