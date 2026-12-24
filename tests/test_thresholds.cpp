// NEXUSWAVE-NODE-MONITOR - tests of the alarm thresholds and the chain status.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#include <cmath>
#include <cstdio>
#include <fstream>
#include <limits>
#include <optional>
#include <sstream>
#include <string>

#include "../core/thresholds.hpp"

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

using nexuswave::Band;
using nexuswave::Origin;
using nexuswave::Reading;
using nexuswave::Verdict;
using nexuswave::Thresholds;

namespace {

// The same numbers as config/thresholds.conf, written out by hand so that the shipped file is checked against them.
const char* const kGoodText =
    "level_dbfs.alarm_low = -60\nlevel_dbfs.warn_low = -50\nlevel_dbfs.warn_high = -3\nlevel_dbfs.alarm_high = -0.5\n"
    "pilot_percent.alarm_low = 7\npilot_percent.warn_low = 8\npilot_percent.warn_high = 10\n"
    "pilot_percent.alarm_high = 11\n"
    "rds_percent.alarm_low = 0.5\nrds_percent.warn_low = 1\nrds_percent.warn_high = 4\nrds_percent.alarm_high = 5\n";

Reading measured(float value) { return Reading{"x", value, Origin::kMeasured}; }

Thresholds good() {
    Thresholds thresholds;
    std::string error;
    const bool ok = nexuswave::parse_thresholds(kGoodText, thresholds, error);
    CHECK(ok);
    return thresholds;
}

}  // namespace

static void test_level_bands() {
    const Thresholds t = good();
    CHECK(nexuswave::evaluate(measured(-20.0F), t.level_dbfs) == Verdict::kOk);
    CHECK(nexuswave::evaluate(measured(-3.0F), t.level_dbfs) == Verdict::kOk);       // limit is the milder status
    CHECK(nexuswave::evaluate(measured(-2.0F), t.level_dbfs) == Verdict::kWarn);
    CHECK(nexuswave::evaluate(measured(-0.5F), t.level_dbfs) == Verdict::kWarn);     // alarm limit itself is a warning
    CHECK(nexuswave::evaluate(measured(-0.4F), t.level_dbfs) == Verdict::kAlarm);
    CHECK(nexuswave::evaluate(measured(-50.0F), t.level_dbfs) == Verdict::kOk);
    CHECK(nexuswave::evaluate(measured(-55.0F), t.level_dbfs) == Verdict::kWarn);
    CHECK(nexuswave::evaluate(measured(-60.0F), t.level_dbfs) == Verdict::kWarn);
    CHECK(nexuswave::evaluate(measured(-61.0F), t.level_dbfs) == Verdict::kAlarm);   // silence
}

static void test_pilot_and_rds_bands() {
    const Thresholds t = good();
    CHECK(nexuswave::evaluate(measured(9.0F), t.pilot_percent) == Verdict::kOk);
    CHECK(nexuswave::evaluate(measured(10.0F), t.pilot_percent) == Verdict::kOk);
    CHECK(nexuswave::evaluate(measured(10.5F), t.pilot_percent) == Verdict::kWarn);
    CHECK(nexuswave::evaluate(measured(11.5F), t.pilot_percent) == Verdict::kAlarm);
    CHECK(nexuswave::evaluate(measured(7.5F), t.pilot_percent) == Verdict::kWarn);
    CHECK(nexuswave::evaluate(measured(6.9F), t.pilot_percent) == Verdict::kAlarm);
    CHECK(nexuswave::evaluate(measured(2.0F), t.rds_percent) == Verdict::kOk);
    CHECK(nexuswave::evaluate(measured(4.5F), t.rds_percent) == Verdict::kWarn);
    CHECK(nexuswave::evaluate(measured(5.5F), t.rds_percent) == Verdict::kAlarm);
    CHECK(nexuswave::evaluate(measured(0.75F), t.rds_percent) == Verdict::kWarn);
    CHECK(nexuswave::evaluate(measured(0.25F), t.rds_percent) == Verdict::kAlarm);   // RDS lost
}

static void test_origin_and_nan() {
    const Thresholds t = good();
    // A calculated value alarms like a measured one; an estimated one is capped at a warning.
    CHECK(nexuswave::evaluate(Reading{"p", 12.0F, Origin::kCalculated}, t.pilot_percent) == Verdict::kAlarm);
    CHECK(nexuswave::evaluate(Reading{"p", 12.0F, Origin::kEstimated}, t.pilot_percent) == Verdict::kWarn);
    CHECK(nexuswave::evaluate(Reading{"p", 9.0F, Origin::kEstimated}, t.pilot_percent) == Verdict::kOk);
    CHECK(nexuswave::evaluate(Reading{"p", 10.5F, Origin::kEstimated}, t.pilot_percent) == Verdict::kWarn);
    CHECK(nexuswave::evaluate(measured(std::numeric_limits<float>::quiet_NaN()), t.pilot_percent) == Verdict::kUnknown);
}

static void test_chain_status() {
    const Thresholds t = good();
    const auto level_ok = std::optional<Reading>(measured(-20.0F));
    const auto pilot_ok = std::optional<Reading>(measured(9.0F));
    const auto rds_ok = std::optional<Reading>(measured(2.0F));

    nexuswave::ChainStatus chain = nexuswave::evaluate_chain(t, level_ok, pilot_ok, rds_ok);
    CHECK(chain.level == Verdict::kOk && chain.pilot == Verdict::kOk && chain.rds == Verdict::kOk);
    CHECK(chain.overall == Verdict::kOk);

    chain = nexuswave::evaluate_chain(t, level_ok, std::optional<Reading>(measured(10.5F)), rds_ok);
    CHECK(chain.pilot == Verdict::kWarn);
    CHECK(chain.overall == Verdict::kWarn);

    // A missing reading is unknown, not ok.
    chain = nexuswave::evaluate_chain(t, level_ok, pilot_ok, std::nullopt);
    CHECK(chain.rds == Verdict::kUnknown);
    CHECK(chain.overall == Verdict::kUnknown);

    // Unknown ranks above a warning ...
    chain = nexuswave::evaluate_chain(t, std::optional<Reading>(measured(-2.0F)), pilot_ok, std::nullopt);
    CHECK(chain.level == Verdict::kWarn);
    CHECK(chain.overall == Verdict::kUnknown);

    // ... and below an alarm.
    chain = nexuswave::evaluate_chain(t, level_ok, std::optional<Reading>(measured(12.0F)), std::nullopt);
    CHECK(chain.pilot == Verdict::kAlarm);
    CHECK(chain.overall == Verdict::kAlarm);

    chain = nexuswave::evaluate_chain(t, std::nullopt, std::nullopt, std::nullopt);
    CHECK(chain.overall == Verdict::kUnknown);
    CHECK(std::string(nexuswave::status_name(chain.overall)) == "unknown");
    CHECK(std::string(nexuswave::status_name(Verdict::kAlarm)) == "alarm");
}

static void test_parser() {
    Thresholds t;
    std::string error;
    CHECK(nexuswave::parse_thresholds(kGoodText, t, error));
    CHECK(t.level_dbfs.alarm_low == -60.0F && t.level_dbfs.warn_low == -50.0F);
    CHECK(t.level_dbfs.warn_high == -3.0F && t.level_dbfs.alarm_high == -0.5F);
    CHECK(t.pilot_percent.alarm_low == 7.0F && t.pilot_percent.alarm_high == 11.0F);
    CHECK(t.rds_percent.warn_low == 1.0F && t.rds_percent.warn_high == 4.0F);

    // Comments, blank lines and spaces around the sign are accepted, and the last line may have no newline.
    const std::string with_comments =
        std::string("# comment\n\n  ") + kGoodText + "   \n# end";
    CHECK(nexuswave::parse_thresholds(with_comments, t, error));

    // Missing key.
    std::string missing = kGoodText;
    missing.erase(missing.find("rds_percent.alarm_high"));
    CHECK(!nexuswave::parse_thresholds(missing, t, error));
    CHECK(error == "missing key rds_percent.alarm_high");

    // Unknown key, repeated key, not a number, no sign.
    CHECK(!nexuswave::parse_thresholds(std::string(kGoodText) + "level_dbfs.other = 1\n", t, error));
    CHECK(error == "line 13: unknown key level_dbfs.other");
    CHECK(!nexuswave::parse_thresholds(std::string(kGoodText) + "rds_percent.warn_low = 1\n", t, error));
    CHECK(error == "line 13: repeated key rds_percent.warn_low");
    std::string bad_number = kGoodText;
    bad_number.replace(bad_number.find("-60"), 3, "abc");
    CHECK(!nexuswave::parse_thresholds(bad_number, t, error));
    CHECK(error == "line 1: level_dbfs.alarm_low is not a number");
    CHECK(!nexuswave::parse_thresholds(std::string(kGoodText) + "garbage\n", t, error));
    CHECK(error == "line 13: expected key = value");

    // Limits out of order: warn_low above warn_high for the pilot.
    std::string disordered = kGoodText;
    disordered.replace(disordered.find("pilot_percent.warn_low = 8"), 26, "pilot_percent.warn_low = 12");
    CHECK(!nexuswave::parse_thresholds(disordered, t, error));
    CHECK(error == "pilot_percent: limits are not ordered alarm_low <= warn_low <= warn_high <= alarm_high");

    // A failed parse leaves the output as it was.
    t.pilot_percent.alarm_low = 99.0F;
    CHECK(!nexuswave::parse_thresholds(disordered, t, error));
    CHECK(t.pilot_percent.alarm_low == 99.0F);
}

static void test_shipped_file() {
    std::ifstream file(std::string(NEXUSWAVE_CONFIG_DIR) + "/thresholds.conf");
    CHECK(file.good());
    std::stringstream buffer;
    buffer << file.rdbuf();
    Thresholds shipped;
    std::string error;
    CHECK(nexuswave::parse_thresholds(buffer.str(), shipped, error));
    const Thresholds expected = good();
    CHECK(shipped.level_dbfs.alarm_low == expected.level_dbfs.alarm_low);
    CHECK(shipped.level_dbfs.warn_low == expected.level_dbfs.warn_low);
    CHECK(shipped.level_dbfs.warn_high == expected.level_dbfs.warn_high);
    CHECK(shipped.level_dbfs.alarm_high == expected.level_dbfs.alarm_high);
    CHECK(shipped.pilot_percent.alarm_low == expected.pilot_percent.alarm_low);
    CHECK(shipped.pilot_percent.warn_low == expected.pilot_percent.warn_low);
    CHECK(shipped.pilot_percent.warn_high == expected.pilot_percent.warn_high);
    CHECK(shipped.pilot_percent.alarm_high == expected.pilot_percent.alarm_high);
    CHECK(shipped.rds_percent.alarm_low == expected.rds_percent.alarm_low);
    CHECK(shipped.rds_percent.warn_low == expected.rds_percent.warn_low);
    CHECK(shipped.rds_percent.warn_high == expected.rds_percent.warn_high);
    CHECK(shipped.rds_percent.alarm_high == expected.rds_percent.alarm_high);
}

int main() {
    test_level_bands();
    test_pilot_and_rds_bands();
    test_origin_and_nan();
    test_chain_status();
    test_parser();
    test_shipped_file();
    std::printf("%d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
