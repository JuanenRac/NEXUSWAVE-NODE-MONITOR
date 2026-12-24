// NEXUSWAVE-NODE-MONITOR - what this node says to the server and to its panel while the chip has no input.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
//
// The analyser has no input on the chip. The readings exist only as a simulation, off at every start and switched on from
// the serial port (`sim normal`), judged by the limits of config/; they are marked as simulated wherever they go.

#pragma once

#include <chrono>
#include <cstdio>
#include <functional>
#include <mutex>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "base/node_link.hpp"
#include "broadcast.hpp"

namespace nexuswave {

enum class MonitorScenario { kOff, kNormal, kSilence, kDeviation, kPilot };

class MonitorLinkApp : public NodeWithout {
public:
    // The content of config/thresholds.conf and config/broadcast.conf. seconds: the steady clock when empty.
    MonitorLinkApp(const std::string& thresholds_text = {}, const std::string& broadcast_text = {},
                   std::function<double()> seconds = {})
        : NodeWithout("mpx_analyser_has_no_input"), seconds_(std::move(seconds)) {
        configured_ = parse_thresholds(thresholds_text, thresholds_, error_) &&
                      parse_broadcast_settings(broadcast_text, broadcast_, error_);
    }

    std::vector<std::string> health_messages() override {
        std::vector<std::string> out = NodeWithout::health_messages();
        const std::lock_guard<std::mutex> lock(mutex_);
        if (scenario_ != MonitorScenario::kOff) out.push_back("simulated_readings");
        return out;
    }

    // "sim", "sim off|normal|silence|deviation|pilot" on the serial port.
    bool command(const std::string& line, std::string& answer) {
        if (line != "sim" && line.rfind("sim ", 0) != 0) return false;
        const std::string word = line.size() > 4 ? line.substr(4) : std::string();
        static const std::pair<const char*, MonitorScenario> kWords[] = {{"off", MonitorScenario::kOff},
                                                                         {"normal", MonitorScenario::kNormal},
                                                                         {"silence", MonitorScenario::kSilence},
                                                                         {"deviation", MonitorScenario::kDeviation},
                                                                         {"pilot", MonitorScenario::kPilot}};
        for (const auto& item : kWords) {
            if (word != item.first) continue;
            if (item.second != MonitorScenario::kOff && !configured_) {
                answer = "no simulation: " + error_;
                return true;
            }
            const std::lock_guard<std::mutex> lock(mutex_);
            scenario_ = item.second;
            silence_.emplace(broadcast_);
            answer = item.second == MonitorScenario::kOff ? "simulated readings off" : "SIMULATED readings on: nothing is measured";
            return true;
        }
        answer = "sim off | normal | silence | deviation | pilot (made-up readings, not kept after a restart)";
        return true;
    }

    bool panel_view(PanelView& out) override {
        const std::vector<Item> items = evaluate_now();
        if (items.empty()) return false;
        out.simulated = true;
        for (const Item& item : items) out.readings.push_back({item.name, item.value, status_name(item.status)});
        return true;
    }

    bool readings(NodeReadings& out) override {
        const std::vector<Item> items = evaluate_now();
        if (items.empty()) return false;
        out = NodeReadings{"audio.mpx.status", {}, true};
        for (const Item& item : items) {
            if (item.number) out.metrics.emplace_back(item.name, *item.number);
        }
        return true;
    }

    std::vector<NodeAlarm> alarms() override {
        static const char* const kNames[] = {"level_dbfs", "deviation_khz", "pilot_percent", "rds_percent", "silence"};
        const std::vector<Item> items = evaluate_now();
        std::vector<NodeAlarm> out;
        for (std::size_t i = 0; i < 5; ++i) {
            const Verdict status = items.empty() ? Verdict::kOk : items[i].status;
            const bool active = status == Verdict::kWarn || status == Verdict::kAlarm;
            out.push_back({std::string("sim_") + kNames[i], status == Verdict::kAlarm ? "critical" : "warning",
                           std::string("Simulated: ") + kNames[i] + (active ? " " + items[i].value : ""), active});
        }
        return out;
    }

private:
    struct Item {
        const char* name;
        std::string value;
        std::optional<double> number;
        Verdict status;
    };

    double now() const {
        if (seconds_) return seconds_();
        return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
    }

    // Empty while the simulation is off.
    std::vector<Item> evaluate_now() {
        const std::lock_guard<std::mutex> lock(mutex_);
        if (scenario_ == MonitorScenario::kOff) return {};
        const Reading level{"level_dbfs", scenario_ == MonitorScenario::kSilence ? -80.0F : -18.0F, Origin::kCalculated};
        const Reading deviation{"deviation_khz", scenario_ == MonitorScenario::kDeviation ? 82.0F : 62.0F, Origin::kCalculated};
        const Reading pilot{"pilot_percent", scenario_ == MonitorScenario::kPilot ? 5.0F : 9.0F, Origin::kCalculated};
        const Reading rds{"rds_percent", 2.0F, Origin::kCalculated};
        const Verdict silence = silence_->update(level, now());
        const auto item = [](const char* name, const Reading& reading, Verdict status) {
            char text[32];
            std::snprintf(text, sizeof text, "%.1f", static_cast<double>(reading.value));
            return Item{name, text, static_cast<double>(reading.value), status};
        };
        return {item("level_dbfs", level, evaluate(level, thresholds_.level_dbfs)),
                item("deviation_khz", deviation, evaluate_deviation(deviation, broadcast_)),
                item("pilot_percent", pilot, evaluate(pilot, thresholds_.pilot_percent)),
                item("rds_percent", rds, evaluate(rds, thresholds_.rds_percent)),
                Item{"silence", silence == Verdict::kAlarm ? "yes" : "no", std::nullopt, silence}};
    }

    std::function<double()> seconds_;
    Thresholds thresholds_;
    BroadcastSettings broadcast_;
    std::string error_;
    bool configured_ = false;
    std::mutex mutex_;
    MonitorScenario scenario_ = MonitorScenario::kOff;
    std::optional<SilenceDetector> silence_;
};

}  // namespace nexuswave
