// NEXUSWAVE-NODE-MONITOR - host tests of the MPX analyser, fed with the composite generator of the DSP library.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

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
        dsp::RdsIdentity identity;
        identity.pi = pi;
        identity.pty = 10;
        identity.tp = true;
        generator.rds().set_identity(identity);
        generator.rds().set_ps("NEXUS FM");
        generator.rds().set_radiotext("Canci\xC3\xB3n de prueba");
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
    dsp::RdsEncoder encoder;
    dsp::RdsIdentity identity;
    identity.pi = 0x1234;
    identity.ta = true;
    identity.music = false;
    encoder.set_identity(identity);
    encoder.set_ps("ABCDEFGH");
    encoder.set_radiotext("first");
    dsp::RdsClockTime time;
    time.modified_julian_day = 61041;
    time.hour = 21;
    time.minute = 37;
    time.local_offset = -3;
    CHECK(encoder.set_clock_time(time));
    nexuswave::RdsDecoder decoder;
    for (int i = 0; i < 3; ++i) {
        decoder.push_bit(1);  // out of step at the start
    }
    for (int i = 0; i < 12; ++i) {
        send(decoder, encoder.next_group());
    }
    CHECK(decoder.synced());
    CHECK(decoder.station().ta && !decoder.station().music);
    CHECK(decoder.station().ps == "ABCDEFGH");
    CHECK(decoder.station().radiotext == "first");
    const auto clock = decoder.station().clock;
    CHECK(clock && clock->modified_julian_day == 61041 && clock->hour == 21 && clock->minute == 37 &&
          clock->local_offset == -3);

    // A new text replaces the old one; nothing is shown while it is incomplete.
    encoder.set_radiotext("a longer second text");
    send(decoder, encoder.next_group());
    send(decoder, encoder.next_group());
    CHECK(decoder.station().radiotext.empty());
    for (int i = 0; i < 16; ++i) {
        send(decoder, encoder.next_group());
    }
    CHECK(decoder.station().radiotext == "a longer second text");

    // Another station: one group is not enough to believe it, two are, and the old data goes.
    identity.pi = 0x5678;
    encoder.set_identity(identity);
    send(decoder, encoder.next_group());
    CHECK(*decoder.station().pi == 0x1234);
    send(decoder, encoder.next_group());
    CHECK(*decoder.station().pi == 0x5678);
    CHECK(decoder.station().ps.empty());

    // A lost bit: the synchronisation is given up and found again.
    decoder.push_bit(0);
    for (int i = 0; i < 12; ++i) {
        send(decoder, encoder.next_group());
    }
    CHECK(decoder.synced());
    CHECK(decoder.counters().sync_losses == 1);
    CHECK(decoder.station().ps == "ABCDEFGH");
}

void drops_damaged_blocks() {
    dsp::RdsEncoder encoder;
    dsp::RdsIdentity identity;
    identity.pi = 0x1234;
    encoder.set_identity(identity);
    encoder.set_ps("ABCDEFGH");
    nexuswave::RdsDecoder decoder;
    send(decoder, encoder.next_group());
    // Every group from now on carries a wrong bit in its name characters.
    for (int i = 0; i < 16; ++i) {
        dsp::RdsBits bits = dsp::rds_group_bits(encoder.next_group());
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

// Groups with good check words and any content: whatever a station sends, the texts stay within their lengths.
void takes_any_content() {
    nexuswave::RdsDecoder decoder;
    std::uint32_t state = 7;
    const auto word = [&state]() {
        state = state * 1103515245U + 12345U;
        return static_cast<std::uint16_t>(state >> 12);
    };
    for (int i = 0; i < 4000; ++i) {
        dsp::RdsGroup group;
        group[0] = i % 97 < 90 ? 0x1234 : word();
        // Mostly the groups that are read (0A, 0B, 2A, 2B, 4A), with any flags, segment and characters.
        static const std::uint16_t kTypes[] = {0x0000, 0x0800, 0x2000, 0x2800, 0x4000, 0xF000};
        group[1] = static_cast<std::uint16_t>(kTypes[word() % 6] | (word() & 0x07FFU));
        group[2] = word();
        group[3] = word();
        dsp::RdsBits bits = dsp::rds_group_bits(group);
        if ((group[1] & 0x0800U) != 0) {  // version B: block C carries the offset word C'
            const std::uint32_t c = (static_cast<std::uint32_t>(group[2]) << 10) | dsp::rds_checkword(group[2], 0x350);
            for (int bit = 0; bit < 26; ++bit) {
                bits[static_cast<std::size_t>(52 + bit)] = static_cast<std::uint8_t>((c >> (25 - bit)) & 1U);
            }
        }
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
    std::printf("%s\n", failures == 0 ? "OK" : "FAILED");
    return failures == 0 ? 0 : 1;
}
