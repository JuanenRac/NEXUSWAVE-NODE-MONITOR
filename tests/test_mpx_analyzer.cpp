// NEXUSWAVE-NODE-MONITOR - host tests of the MPX analyser, fed with the composite generator of the DSP library.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <string>
#include <vector>

#include "../core/dsp/mpx_generator.hpp"
#include "../core/mpx_analyzer.hpp"

namespace {

int failures = 0;

#define CHECK(condition)                                        \
    do {                                                        \
        if (!(condition)) {                                     \
            std::printf("FAIL line %d: %s\n", __LINE__, #condition); \
            ++failures;                                         \
        }                                                       \
    } while (false)

constexpr double kTwoPiTest = 6.28318530717958647692;

using nexuswave::MpxAnalyzer;
using nexuswave::MpxReport;
namespace dsp = nexuswave::dsp;

bool near(const std::optional<float>& value, float wanted, float margin) {
    return value && std::fabs(*value - wanted) <= margin;
}

struct Station {
    dsp::MpxGenerator generator;
    unsigned long long index = 0;

    explicit Station(const dsp::MpxConfig& config = dsp::MpxConfig{}, std::uint16_t pi = 0xE123) {
        generator.configure(config);
        dsp::RdsConfig station;
        station.pi = pi;
        station.pty = 10;
        station.tp = true;
        station.ps = "NEXUS FM";
        station.radio_text = "Canci\xC3\xB3n de prueba";
        CHECK(generator.rds().set_config(station).empty());
    }

    // A 1 kHz tone on the left and a 400 Hz tone on the right.
    void feed(MpxAnalyzer& analyzer, double seconds, float left, float right) {
        const double rate = static_cast<double>(generator.config().sample_rate);
        const auto count = static_cast<std::size_t>(seconds * rate);
        for (std::size_t i = 0; i < count; ++i) {
            const double time = static_cast<double>(index++) / rate;
            const float sample = generator.sample(left * static_cast<float>(std::sin(kTwoPiTest * 1000.0 * time)),
                                                  right * static_cast<float>(std::sin(kTwoPiTest * 400.0 * time)));
            analyzer.process(&sample, 1);
        }
    }
};

void measures_a_station(std::uint32_t rate, bool quadrature) {
    dsp::MpxConfig config;
    config.sample_rate = rate;
    config.pre_emphasis_us = 0.0;
    config.rds_quadrature = quadrature;
    Station station(config);
    MpxAnalyzer analyzer;
    CHECK(analyzer.configure(rate));
    station.feed(analyzer, 1.0, 0.5F, 0.25F);
    analyzer.finish_window();  // the pilot loop and the filters settle
    station.feed(analyzer, 3.0, 0.5F, 0.25F);
    const MpxReport report = analyzer.finish_window();
    const float gain = station.generator.audio_gain();
    CHECK(report.pilot_locked);
    CHECK(near(report.pilot_percent, 9.0F, 0.2F));
    CHECK(near(report.pilot_hz, 19000.0F, 0.5F));
    CHECK(near(report.left_dbfs, 20.0F * std::log10(0.5F * gain), 0.3F));
    CHECK(near(report.right_dbfs, 20.0F * std::log10(0.25F * gain), 0.3F));
    CHECK(near(report.level_dbfs, 20.0F * std::log10(0.5F * gain), 0.3F));
    // The subcarrier peaks at or a little under its set level of 2 kHz in 75.
    CHECK(report.rds_percent && *report.rds_percent > 1.8F && *report.rds_percent < 2.9F);
    CHECK(report.deviation_khz && *report.deviation_khz > 25.0F && *report.deviation_khz < 75.5F);

    const nexuswave::RdsStation& received = analyzer.rds().station();
    CHECK(analyzer.rds().synced());
    CHECK(received.pi && *received.pi == 0xE123);
    CHECK(received.pty == 10);
    CHECK(received.tp);
    CHECK(!received.ta);
    CHECK(received.ps == "NEXUS FM");
    CHECK(received.radiotext == "Canci\xC3\xB3n de prueba");
    CHECK(analyzer.rds().counters().blocks_bad == 0);
    CHECK(analyzer.rds().counters().groups > 20);
}

void tells_what_is_missing() {
    // Mono and no RDS: no pilot, no subcarrier, and no left or right.
    dsp::MpxConfig config;
    config.stereo = false;
    config.rds = false;
    Station station(config);
    MpxAnalyzer analyzer;
    CHECK(analyzer.configure(config.sample_rate));
    station.feed(analyzer, 1.0, 0.5F, 0.5F);
    analyzer.finish_window();
    station.feed(analyzer, 1.0, 0.5F, 0.5F);
    const MpxReport report = analyzer.finish_window();
    CHECK(!report.pilot_locked);
    CHECK(report.pilot_percent && *report.pilot_percent < 0.5F);
    CHECK(report.rds_percent && *report.rds_percent < 0.2F);
    CHECK(!report.left_dbfs);
    CHECK(!report.pilot_hz);
    CHECK(report.level_dbfs && *report.level_dbfs > -12.0F);
    CHECK(!analyzer.rds().station().pi);
}

void hears_silence() {
    Station station;
    MpxAnalyzer analyzer;
    CHECK(analyzer.configure(192000));
    station.feed(analyzer, 1.0, 0.0F, 0.0F);
    analyzer.finish_window();
    station.feed(analyzer, 1.0, 0.0F, 0.0F);
    const MpxReport report = analyzer.finish_window();
    CHECK(report.level_dbfs && *report.level_dbfs < -60.0F);  // well under the shipped silence threshold
    CHECK(near(report.pilot_percent, 9.0F, 0.2F));
}

void refuses_bad_input() {
    MpxAnalyzer analyzer;
    CHECK(!analyzer.configure(96000));
    CHECK(!analyzer.configure(1000000));
    const float zero = 0.0F;
    analyzer.process(&zero, 1);  // not configured: nothing happens
    CHECK(analyzer.finish_window().samples == 0);
    CHECK(analyzer.configure(192000));
    const MpxReport empty = analyzer.finish_window();
    CHECK(!empty.deviation_khz && !empty.pilot_percent && !empty.level_dbfs && !empty.rds_percent);
    const std::vector<float> broken(1000, std::numeric_limits<float>::quiet_NaN());
    analyzer.process(broken.data(), broken.size());
    const MpxReport report = analyzer.finish_window();
    CHECK(report.invalid == 1000);
    CHECK(!report.deviation_khz && !report.pilot_percent && !report.level_dbfs);
    CHECK(!nexuswave::measurements_of(report).level_dbfs);
}

void feeds_the_telemetry_of_the_node() {
    MpxReport report;
    report.pilot_percent = 9.0F;
    const nexuswave::Measurements m = nexuswave::measurements_of(report);
    CHECK(m.pilot_percent && m.pilot_percent->origin == nexuswave::Origin::kCalculated);
    const std::string message = nexuswave::telemetry_message("monitor-1", 1, 2, m);
    CHECK(message.find("\"metrics\":{\"pilot_percent\":9.000}") != std::string::npos);
}

// The bits of one group, straight into the decoder.
void send(nexuswave::RdsDecoder& decoder, const dsp::RdsGroup& group) {
    for (const std::uint8_t bit : dsp::rds_group_bits(group)) {
        decoder.push_bit(bit);
    }
}

void decodes_groups() {
    dsp::RdsScheduler encoder(dsp::RdsProfile::kFull);
    dsp::RdsConfig station;
    station.pi = 0x1234;
    station.tp = true;
    station.ta = true;
    station.music = false;
    station.ps = "ABCDEFGH";
    station.radio_text = "first";
    station.clock = true;
    station.clock_offset = -3;
    CHECK(encoder.set_config(station).empty());
    // 21:37 UTC of modified Julian day 61041; a group 4A leaves when the minute is seen to change.
    const std::uint64_t utc = (61041ULL - 40587ULL) * 86400ULL + 21ULL * 3600ULL + 37ULL * 60ULL;
    CHECK(encoder.next(utc - 60).has_value());
    nexuswave::RdsDecoder decoder;
    for (int i = 0; i < 3; ++i) {
        decoder.push_bit(1);  // out of step at the start
    }
    for (int i = 0; i < 12; ++i) {
        send(decoder, *encoder.next(utc));
    }
    CHECK(decoder.synced());
    CHECK(decoder.station().ta && !decoder.station().music);
    CHECK(decoder.station().ps == "ABCDEFGH");
    CHECK(decoder.station().radiotext == "first");
    const auto clock = decoder.station().clock;
    CHECK(clock && clock->modified_julian_day == 61041 && clock->hour == 21 && clock->minute == 37 &&
          clock->local_offset == -3);

    // A new text replaces the old one; nothing is shown while it is incomplete.
    station.radio_text = "a longer second text";
    CHECK(encoder.set_config(station).empty());
    send(decoder, *encoder.next(utc));
    send(decoder, *encoder.next(utc));
    CHECK(decoder.station().radiotext.empty());
    for (int i = 0; i < 16; ++i) {
        send(decoder, *encoder.next(utc));
    }
    CHECK(decoder.station().radiotext == "a longer second text");

    // Another station: one group is not enough to believe it, two are, and the old data goes.
    station.pi = 0x5678;
    CHECK(encoder.set_config(station).empty());
    send(decoder, *encoder.next(utc));
    CHECK(*decoder.station().pi == 0x1234);
    send(decoder, *encoder.next(utc));
    CHECK(*decoder.station().pi == 0x5678);
    CHECK(decoder.station().ps.empty());

    // A lost bit: the synchronisation is given up and found again.
    decoder.push_bit(0);
    for (int i = 0; i < 12; ++i) {
        send(decoder, *encoder.next(utc));
    }
    CHECK(decoder.synced());
    CHECK(decoder.counters().sync_losses == 1);
    CHECK(decoder.station().ps == "ABCDEFGH");
}

void drops_damaged_blocks() {
    dsp::RdsScheduler encoder(dsp::RdsProfile::kFull);
    dsp::RdsConfig station;
    station.pi = 0x1234;
    station.ps = "ABCDEFGH";
    CHECK(encoder.set_config(station).empty());
    nexuswave::RdsDecoder decoder;
    send(decoder, *encoder.next());
    // Every group from now on carries a wrong bit in its name characters.
    for (int i = 0; i < 16; ++i) {
        dsp::RdsBits bits = dsp::rds_group_bits(*encoder.next());
        bits[90] ^= 1U;
        for (const std::uint8_t bit : bits) {
            decoder.push_bit(bit);
        }
    }
    CHECK(decoder.counters().blocks_bad == 16);
    CHECK(decoder.station().ps.empty());  // nothing is guessed

    nexuswave::RdsDecoder noise;
    std::uint32_t state = 1;
    for (int i = 0; i < 20000; ++i) {
        state = state * 1103515245U + 12345U;
        noise.push_bit(static_cast<std::uint8_t>((state >> 30) & 1U));
    }
    CHECK(noise.station().ps.empty());
}

void decodes_frequencies_names_and_codes() {
    dsp::RdsScheduler encoder(dsp::RdsProfile::kFull);
    dsp::RdsConfig station;
    station.pi = 0x1234;
    station.ps = "ABCDEFGH";
    station.ptyn = "Jazz";
    station.ecc = 0xE2;
    station.lic = 0x0A;
    station.af = {1012, 876, 987};
    CHECK(encoder.set_config(station).empty());
    nexuswave::RdsDecoder decoder;
    for (int i = 0; i < 80; ++i) {
        send(decoder, *encoder.next());
    }
    CHECK((decoder.station().af == std::vector<int>{876, 987, 1012}));
    CHECK(decoder.station().ptyn == "Jazz");
    CHECK(decoder.station().ecc && *decoder.station().ecc == 0xE2);
    CHECK(decoder.station().lic && *decoder.station().lic == 0x0A);

    // Another station forgets them all.
    dsp::RdsConfig other;
    other.pi = 0x5678;
    other.ps = "OTHER";
    CHECK(encoder.set_config(other).empty());
    for (int i = 0; i < 8; ++i) {
        send(decoder, *encoder.next());
    }
    CHECK(*decoder.station().pi == 0x5678);
    CHECK(decoder.station().af.empty() && decoder.station().ptyn.empty() && !decoder.station().ecc && !decoder.station().lic);
}

// Groups with good check words and any content: whatever a station sends, the texts stay within their lengths.
void takes_any_content() {
    nexuswave::RdsDecoder decoder;
    std::uint32_t state = 7;
    const auto word = [&state]() {
        state = state * 1103515245U + 12345U;
        return static_cast<std::uint16_t>(state >> 12);
    };
    for (int i = 0; i < 4000; ++i) {
        std::array<std::uint16_t, 4> info{};
        info[0] = i % 97 < 90 ? 0x1234 : word();
        // Mostly the groups that are read (0A, 0B, 2A, 2B, 4A), with any flags, segment and characters.
        static const std::uint16_t kTypes[] = {0x0000, 0x0800, 0x2000, 0x2800, 0x4000, 0xF000};
        info[1] = static_cast<std::uint16_t>(kTypes[word() % 6] | (word() & 0x07FFU));
        info[2] = word();
        info[3] = word();
        dsp::RdsBits bits = dsp::rds_group_bits(dsp::rds_make_group(info));  // version B takes the offset word C'
        for (const std::uint8_t one : bits) {
            decoder.push_bit(one);
        }
        const nexuswave::RdsStation& station = decoder.station();
        CHECK(station.ps.size() <= 8 * 3);
        CHECK(station.radiotext.size() <= 64 * 3);
        CHECK(!station.clock || (station.clock->hour <= 23 && station.clock->minute <= 59));
    }
    CHECK(decoder.synced());
    CHECK(decoder.counters().blocks_bad == 0);
}

}  // namespace

int main() {
    measures_a_station(192000, true);
    measures_a_station(192000, false);
    measures_a_station(228000, true);
    tells_what_is_missing();
    hears_silence();
    refuses_bad_input();
    feeds_the_telemetry_of_the_node();
    decodes_groups();
    drops_damaged_blocks();
    takes_any_content();
    decodes_frequencies_names_and_codes();
    std::printf("%s\n", failures == 0 ? "OK" : "FAILED");
    return failures == 0 ? 0 : 1;
}
