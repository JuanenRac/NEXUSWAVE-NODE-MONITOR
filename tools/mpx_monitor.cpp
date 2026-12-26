// NEXUSWAVE-NODE-MONITOR - measures an MPX composite on a PC, from a file or from a simulated signal.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
//
//   mpx_monitor --file PATH --rate HZ [options]        raw 32-bit float samples, 1.0 = 75 kHz of deviation;
//                                                      PATH - reads the standard input
//   mpx_monitor --simulate normal|silence|deviation|pilot [--seconds N] [options]
//   options: --config DIR (default "config"), --start-ms N, --every N (print one second of every N),
//            --simulated (the samples are computed by a program, not taken from a transmitter: the readings say so)
//
// One telemetry message per second goes to the standard output; the statuses and the RDS decoded from the composite go to
// the standard error, at each printed second and at the end.
// The simulation only makes numbers in memory: no radio signal is produced.

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

#include "../core/dsp/mpx_generator.hpp"
#include "../core/mpx_analyzer.hpp"

namespace {

bool read_text(const std::string& path, std::string& out) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        return false;
    }
    std::ostringstream text;
    text << file.rdbuf();
    out = text.str();
    return true;
}

// Digits and nothing else: "30s" or "-1" is a mistake, not zero or a very large number.
bool read_count(const std::string& text, unsigned long long& out) {
    if (text.empty() || text.size() > 15 || text.find_first_not_of("0123456789") != std::string::npos) {
        return false;
    }
    out = std::strtoull(text.c_str(), nullptr, 10);
    return true;
}

int usage() {
    std::fprintf(stderr,
                 "usage: mpx_monitor (--file PATH --rate HZ | --simulate normal|silence|deviation|pilot [--seconds N])"
                 " [--config DIR] [--start-ms N] [--every N] [--simulated]\n");
    return 2;
}

// One second of a made up station. The fault of a scenario holds in the middle third of the run.
class Simulation {
public:
    Simulation() {
        nexuswave::dsp::RdsConfig station;
        station.pi = 0xE123;
        station.pty = 10;
        station.ps = "NEXUSSIM";
        station.radio_text = "Simulated station";
        generator_.rds().set_config(station);
    }

    void second(const std::string& scenario, bool fault, std::vector<float>& out) {
        constexpr double two_pi = 6.28318530717958647692;
        const double rate = static_cast<double>(generator_.config().sample_rate);
        out.resize(generator_.config().sample_rate);
        for (float& sample : out) {
            const double time = static_cast<double>(index_++) / rate;
            const bool silent = fault && scenario == "silence";
            const float left = silent ? 0.0F : static_cast<float>(0.5 * std::sin(two_pi * 1000.0 * time));
            const float right = silent ? 0.0F : static_cast<float>(0.3 * std::sin(two_pi * 440.0 * time));
            // The clock of the pilot runs beside the one of the generator, to weaken the pilot in that scenario.
            const double pilot = std::sin(clock_.phase());
            clock_.advance();
            sample = generator_.sample(left, right);
            if (fault && scenario == "pilot") {
                sample -= static_cast<float>((generator_.config().pilot_level - 0.05F) * pilot);
            }
            if (fault && scenario == "deviation") {
                sample += static_cast<float>(0.6 * std::sin(two_pi * 700.0 * time));
            }
        }
    }

private:
    nexuswave::dsp::MpxGenerator generator_;
    nexuswave::dsp::PilotClock clock_{nexuswave::dsp::MpxConfig{}.sample_rate};
    unsigned long long index_ = 0;
};

// The programme data decoded from the composite so far.
void say_rds(const nexuswave::RdsStation& station, const char* mark) {
    if (!station.pi) {
        std::fprintf(stderr, "%srds none\n", mark);
        return;
    }
    char clock[32] = "none";
    if (station.clock) {
        std::snprintf(clock, sizeof clock, "%02u:%02uUTC%+dmin", static_cast<unsigned>(station.clock->hour),
                      static_cast<unsigned>(station.clock->minute), station.clock->local_offset * 30);
    }
    std::string frequencies;
    for (const int tenths : station.af) {
        frequencies += (frequencies.empty() ? "" : ",") + std::to_string(tenths / 10) + "." + std::to_string(tenths % 10);
    }
    const auto code = [](const std::optional<std::uint8_t>& value) {
        char text[8] = "none";
        if (value) {
            std::snprintf(text, sizeof text, "%02X", static_cast<unsigned>(*value));
        }
        return std::string(text);
    };
    std::fprintf(stderr, "%srds pi=%04X pty=%u tp=%d ta=%d ps=\"%s\" radiotext=\"%s\" clock=%s ptyn=\"%s\" ecc=%s lic=%s af=%s\n",
                 mark, static_cast<unsigned>(*station.pi), static_cast<unsigned>(station.pty), station.tp ? 1 : 0,
                 station.ta ? 1 : 0, station.ps.c_str(), station.radiotext.c_str(), clock, station.ptyn.c_str(),
                 code(station.ecc).c_str(), code(station.lic).c_str(), frequencies.empty() ? "none" : frequencies.c_str());
}

}  // namespace

int main(int argc, char** argv) {
    std::string file_path;
    std::string scenario;
    std::string config_dir = "config";
    unsigned long long rate = 0;
    unsigned long long seconds = 30;
    unsigned long long start_ms = 0;
    unsigned long long every = 1;
    bool computed = false;
    for (int i = 1; i < argc; i += 2) {
        const std::string name = argv[i];
        if (name == "--simulated") {
            computed = true;
            --i;  // it takes no value
            continue;
        }
        if (i + 1 >= argc) {
            return usage();
        }
        const std::string value = argv[i + 1];
        if (name == "--file") {
            file_path = value;
        } else if (name == "--simulate") {
            scenario = value;
        } else if (name == "--config") {
            config_dir = value;
        } else if (name == "--rate" || name == "--seconds" || name == "--every" || name == "--start-ms") {
            if (!read_count(value, name == "--rate" ? rate : name == "--seconds" ? seconds : name == "--every" ? every : start_ms)) {
                return usage();
            }
        } else {
            return usage();
        }
    }
    const bool simulated = !scenario.empty();
    if (every == 0 || simulated == !file_path.empty() ||
        (simulated && scenario != "normal" && scenario != "silence" && scenario != "deviation" && scenario != "pilot")) {
        return usage();
    }
    if (simulated) {
        rate = nexuswave::dsp::MpxConfig{}.sample_rate;
    }

    std::string text;
    std::string error;
    nexuswave::Thresholds thresholds;
    nexuswave::BroadcastSettings broadcast;
    if (!read_text(config_dir + "/thresholds.conf", text) || !nexuswave::parse_thresholds(text, thresholds, error) ||
        !read_text(config_dir + "/broadcast.conf", text) ||
        !nexuswave::parse_broadcast_settings(text, broadcast, error)) {
        std::fprintf(stderr, "mpx_monitor: cannot use the settings of %s %s\n", config_dir.c_str(), error.c_str());
        return 2;
    }

    nexuswave::MpxAnalyzer analyzer;
    if (rate > nexuswave::kAnalyzerMaximumRate || !analyzer.configure(static_cast<std::uint32_t>(rate))) {
        std::fprintf(stderr, "mpx_monitor: the rate must be 128000 to 768000\n");
        return 2;
    }
    std::ifstream opened;
    std::istream* samples = &std::cin;
    if (!simulated && file_path != "-") {
        opened.open(file_path, std::ios::binary);
        samples = &opened;
        if (!opened) {
            std::fprintf(stderr, "mpx_monitor: cannot read %s\n", file_path.c_str());
            return 2;
        }
    }

#ifdef _WIN32
    if (file_path == "-") {
        _setmode(_fileno(stdin), _O_BINARY);
    }
#endif
    const std::string node = simulated || computed ? "mpx-monitor-sim" : "mpx-monitor";

    Simulation simulation;
    nexuswave::SilenceDetector silence(broadcast);
    nexuswave::PeriodSummary summary;
    std::vector<float> block;
    for (unsigned long long second = 0;; ++second) {
        if (simulated) {
            if (second >= seconds) {
                break;
            }
            simulation.second(scenario, second >= seconds / 3 && second < 2 * seconds / 3, block);
        } else {
            block.resize(rate);
            samples->read(reinterpret_cast<char*>(block.data()),
                      static_cast<std::streamsize>(block.size() * sizeof(float)));
            block.resize(static_cast<std::size_t>(samples->gcount()) / sizeof(float));
            if (block.empty()) {
                break;
            }
        }
        analyzer.process(block.data(), block.size());
        const nexuswave::MpxReport report = analyzer.finish_window();
        const nexuswave::Measurements m = nexuswave::measurements_of(report);
        const nexuswave::ChainStatus chain =
            nexuswave::evaluate_chain(thresholds, m.level_dbfs, m.pilot_percent, m.rds_percent);
        const nexuswave::Verdict deviation =
            m.deviation_khz ? nexuswave::evaluate_deviation(*m.deviation_khz, broadcast) : nexuswave::Verdict::kUnknown;
        const nexuswave::Verdict quiet = silence.update(m.level_dbfs, static_cast<double>(second));
        summary.add(m, quiet);
        if (second % every != 0) {
            continue;
        }
        std::printf("%s\n", nexuswave::telemetry_message(node, second, start_ms + second * 1000ULL, m).c_str());
        std::fflush(stdout);
        std::fprintf(stderr, "%ssecond=%llu level=%s pilot=%s rds=%s deviation=%s silence=%s\n", simulated || computed ? "SIMULATED " : "", second,
                     nexuswave::status_name(chain.level), nexuswave::status_name(chain.pilot),
                     nexuswave::status_name(chain.rds), nexuswave::status_name(deviation),
                     nexuswave::status_name(quiet));
        say_rds(analyzer.rds().station(), simulated || computed ? "SIMULATED " : "");
    }

    for (const std::string& line : summary.lines()) {
        std::fprintf(stderr, "%ssummary %s\n", simulated || computed ? "SIMULATED " : "", line.c_str());
    }
    const nexuswave::RdsCounters& counters = analyzer.rds().counters();
    say_rds(analyzer.rds().station(), "");
    std::fprintf(stderr, "rds blocks_good=%llu blocks_bad=%llu groups=%llu sync_losses=%llu\n",
                 static_cast<unsigned long long>(counters.blocks_good),
                 static_cast<unsigned long long>(counters.blocks_bad),
                 static_cast<unsigned long long>(counters.groups),
                 static_cast<unsigned long long>(counters.sync_losses));
    return 0;
}
