// NEXUSWAVE-NODE-MONITOR - measures an MPX composite on a PC, from a file or from a simulated signal.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
//
//   mpx_monitor --file PATH --rate HZ [options]        raw 32-bit float samples, 1.0 = 75 kHz of deviation
//   mpx_monitor --simulate normal|silence|deviation|pilot [--seconds N] [options]
//   options: --config DIR (default "config"), --start-ms N
//
// One telemetry message per second goes to the standard output; the statuses and the RDS go to the standard error.
// The simulation only makes numbers in memory: no radio signal is produced.

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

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

int usage() {
    std::fprintf(stderr,
                 "usage: mpx_monitor (--file PATH --rate HZ | --simulate normal|silence|deviation|pilot [--seconds N])"
                 " [--config DIR] [--start-ms N]\n");
    return 2;
}

// One second of a made up station. The fault of a scenario holds in the middle third of the run.
class Simulation {
public:
    Simulation() {
        nexuswave::dsp::RdsIdentity identity;
        identity.pi = 0xE123;
        identity.pty = 10;
        generator_.rds().set_identity(identity);
        generator_.rds().set_ps("NEXUSSIM");
        generator_.rds().set_radiotext("Simulated station");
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

}  // namespace

int main(int argc, char** argv) {
    std::string file_path;
    std::string scenario;
    std::string config_dir = "config";
    unsigned long rate = 0;
    long seconds = 30;
    unsigned long long start_ms = 0;
    for (int i = 1; i < argc; i += 2) {
        const std::string name = argv[i];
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
        } else if (name == "--rate") {
            rate = std::strtoul(value.c_str(), nullptr, 10);
        } else if (name == "--seconds") {
            seconds = std::strtol(value.c_str(), nullptr, 10);
        } else if (name == "--start-ms") {
            start_ms = std::strtoull(value.c_str(), nullptr, 10);
        } else {
            return usage();
        }
    }
    const bool simulated = !scenario.empty();
    if (simulated == !file_path.empty() ||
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
    std::ifstream file;
    if (!simulated) {
        file.open(file_path, std::ios::binary);
        if (!file) {
            std::fprintf(stderr, "mpx_monitor: cannot read %s\n", file_path.c_str());
            return 2;
        }
    }

    Simulation simulation;
    nexuswave::SilenceDetector silence(broadcast);
    std::vector<float> block;
    for (unsigned long long second = 0;; ++second) {
        if (simulated) {
            if (second >= static_cast<unsigned long long>(seconds > 0 ? seconds : 0)) {
                break;
            }
            const long at = static_cast<long>(second);
            simulation.second(scenario, at >= seconds / 3 && at < 2 * seconds / 3, block);
        } else {
            block.resize(rate);
            file.read(reinterpret_cast<char*>(block.data()),
                      static_cast<std::streamsize>(block.size() * sizeof(float)));
            block.resize(static_cast<std::size_t>(file.gcount()) / sizeof(float));
            if (block.empty()) {
                break;
            }
        }
        analyzer.process(block.data(), block.size());
        const nexuswave::MpxReport report = analyzer.finish_window();
        const nexuswave::Measurements m = nexuswave::measurements_of(report);
        const nexuswave::ChainStatus chain =
            nexuswave::evaluate_chain(thresholds, m.level_dbfs, m.pilot_percent, m.rds_percent);
        const nexuswave::Status deviation =
            m.deviation_khz ? nexuswave::evaluate_deviation(*m.deviation_khz, broadcast) : nexuswave::Status::kUnknown;
        const nexuswave::Status quiet = silence.update(m.level_dbfs, static_cast<double>(second));
        std::printf("%s\n",
                    nexuswave::telemetry_message("mpx-monitor", second, start_ms + second * 1000ULL, m).c_str());
        std::fprintf(stderr, "second=%llu level=%s pilot=%s rds=%s deviation=%s silence=%s\n", second,
                     nexuswave::status_name(chain.level), nexuswave::status_name(chain.pilot),
                     nexuswave::status_name(chain.rds), nexuswave::status_name(deviation),
                     nexuswave::status_name(quiet));
    }

    const nexuswave::RdsStation& station = analyzer.rds().station();
    const nexuswave::RdsCounters& counters = analyzer.rds().counters();
    if (station.pi) {
        std::fprintf(stderr, "rds pi=%04X pty=%u tp=%d ta=%d ps=\"%s\" radiotext=\"%s\"\n",
                     static_cast<unsigned>(*station.pi), static_cast<unsigned>(station.pty), station.tp ? 1 : 0,
                     station.ta ? 1 : 0, station.ps.c_str(), station.radiotext.c_str());
    } else {
        std::fprintf(stderr, "rds none\n");
    }
    std::fprintf(stderr, "rds blocks_good=%llu blocks_bad=%llu groups=%llu sync_losses=%llu\n",
                 static_cast<unsigned long long>(counters.blocks_good),
                 static_cast<unsigned long long>(counters.blocks_bad),
                 static_cast<unsigned long long>(counters.groups),
                 static_cast<unsigned long long>(counters.sync_losses));
    return 0;
}
