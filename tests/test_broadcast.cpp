// NEXUSWAVE-NODE-MONITOR - tests of deviation, silence, the report statistics and the telemetry message.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#include <cstdio>
#include <fstream>
#include <limits>
#include <optional>
#include <sstream>
#include <string>

#include "../core/broadcast.hpp"

#ifndef NEXUSWAVE_CONFIG_DIR
#error "NEXUSWAVE_CONFIG_DIR must point to the config directory"
#endif

static int failures = 0;
#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            std::printf("FAIL line %d: %s\n", __LINE__, #condition); \
            ++failures; \
        } \
    } while (false)

using nexuswave::BroadcastSettings;
using nexuswave::Origin;
using nexuswave::Reading;
using nexuswave::Verdict;

static Reading value_of(float value) { return Reading{"x", value, Origin::kMeasured}; }

static BroadcastSettings shipped() {
    std::ifstream file(std::string(NEXUSWAVE_CONFIG_DIR) + "/broadcast.conf");
    CHECK(file.good());
    std::stringstream buffer;
    buffer << file.rdbuf();
    BroadcastSettings settings;
    std::string error;
    CHECK(nexuswave::parse_broadcast_settings(buffer.str(), settings, error));
    return settings;
}

static void test_settings() {
    const BroadcastSettings s = shipped();
    CHECK(s.deviation_alarm_khz == 75.0F && s.silence_after_s == 10.0F);
    BroadcastSettings out;
    std::string error;
    const std::string good =
        "deviation_khz.warn_high=72\ndeviation_khz.alarm_high=75\nsilence.threshold_dbfs=-50\nsilence.after_s=10\n";
    CHECK(nexuswave::parse_broadcast_settings(good, out, error));
    CHECK(!nexuswave::parse_broadcast_settings("", out, error));
    CHECK(error == "missing key deviation_khz.warn_high");
    CHECK(!nexuswave::parse_broadcast_settings(good + "silence.after_s=1\n", out, error));
    CHECK(!nexuswave::parse_broadcast_settings(good + "other=1\n", out, error));
    CHECK(!nexuswave::parse_broadcast_settings("garbage\n", out, error));
    CHECK(!nexuswave::parse_broadcast_settings(
        "deviation_khz.warn_high=76\ndeviation_khz.alarm_high=75\nsilence.threshold_dbfs=-50\nsilence.after_s=10\n", out,
        error));
    CHECK(out.deviation_warn_khz == 72.0F);
}

static void test_deviation() {
    const BroadcastSettings s = shipped();
    CHECK(nexuswave::evaluate_deviation(value_of(60.0F), s) == Verdict::kOk);
    CHECK(nexuswave::evaluate_deviation(value_of(73.0F), s) == Verdict::kWarn);
    CHECK(nexuswave::evaluate_deviation(value_of(75.0F), s) == Verdict::kWarn);
    CHECK(nexuswave::evaluate_deviation(value_of(75.5F), s) == Verdict::kAlarm);
    CHECK(nexuswave::evaluate_deviation(value_of(std::numeric_limits<float>::quiet_NaN()), s) == Verdict::kUnknown);
}

static void test_silence() {
    nexuswave::SilenceDetector detector(shipped());
    const std::optional<Reading> quiet = value_of(-70.0F);
    CHECK(detector.update(quiet, 0.0) == Verdict::kOk);
    CHECK(detector.update(quiet, 9.9) == Verdict::kOk);
    CHECK(detector.update(quiet, 10.0) == Verdict::kAlarm);
    CHECK(detector.update(value_of(-20.0F), 11.0) == Verdict::kOk);
    CHECK(detector.update(quiet, 12.0) == Verdict::kOk);
    CHECK(detector.update(std::nullopt, 30.0) == Verdict::kUnknown);
    CHECK(detector.update(quiet, 31.0) == Verdict::kOk);
}

static void test_statistics_and_message() {
    nexuswave::Statistics stats;
    CHECK(stats.mean() == 0.0);
    stats.add(2.0F);
    stats.add(-4.0F);
    stats.add(std::numeric_limits<float>::infinity());
    CHECK(stats.count == 2 && stats.minimum == -4.0F && stats.maximum == 2.0F && stats.mean() == -1.0);

    nexuswave::Measurements m;
    m.level_dbfs = value_of(-18.5F);
    m.pilot_percent = value_of(std::numeric_limits<float>::quiet_NaN());
    CHECK(nexuswave::telemetry_message("mon-1", 7, 1000, m) ==
          "{\"schema_version\":\"0.0.1\",\"msg_type\":\"audio.mpx.status\",\"msg_id\":\"mon-1-7\",\"timestamp_ms\":1000,"
          "\"source\":\"mon-1\",\"payload\":{\"node_id\":\"mon-1\",\"metrics\":{\"level_dbfs\":-18.500}}}");
}

int main() {
    test_settings();
    test_deviation();
    test_silence();
    test_statistics_and_message();
    std::printf("%d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
