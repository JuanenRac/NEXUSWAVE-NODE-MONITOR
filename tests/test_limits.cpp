// NEXUSWAVE-NODE-MONITOR - deterministic tests of limit values and failure paths of the thresholds and the chain status.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#include <cstdio>
#include <limits>
#include <optional>
#include <string>

#include "../core/thresholds.hpp"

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

constexpr int kKeyCount = 12;

const char* const kKeys[kKeyCount] = {
    "level_dbfs.alarm_low",    "level_dbfs.warn_low",    "level_dbfs.warn_high",    "level_dbfs.alarm_high",
    "pilot_percent.alarm_low", "pilot_percent.warn_low", "pilot_percent.warn_high", "pilot_percent.alarm_high",
    "rds_percent.alarm_low",   "rds_percent.warn_low",   "rds_percent.warn_high",   "rds_percent.alarm_high",
};

const char* const kGoodValues[kKeyCount] = {"-60", "-50", "-3", "-0.5", "7", "8", "10", "11", "0.5", "1", "4", "5"};

// Builds a thresholds file from the good values, replacing the value of one key (index -1 replaces nothing).
std::string text_with(int index, const std::string& value, const std::string& newline = "\n") {
    std::string text;
    for (int i = 0; i < kKeyCount; ++i) {
        text += kKeys[i];
        text += " = ";
        text += (i == index) ? value : std::string(kGoodValues[i]);
        text += newline;
    }
    return text;
}

Reading measured(float value) { return Reading{"x", value, Origin::kMeasured}; }
Reading estimated(float value) { return Reading{"x", value, Origin::kEstimated}; }

}  // namespace

static void test_degenerate_band() {
    // All four limits equal: there is no warning zone, the limit itself is ok and anything beyond it is an alarm.
    const Band flat{-10.0F, -10.0F, -10.0F, -10.0F};
    CHECK(flat.ordered());
    CHECK(nexuswave::evaluate(measured(-10.0F), flat) == Verdict::kOk);
    CHECK(nexuswave::evaluate(measured(-9.99F), flat) == Verdict::kAlarm);
    CHECK(nexuswave::evaluate(measured(-10.01F), flat) == Verdict::kAlarm);
    // An estimated value cannot alarm, so it is capped at a warning.
    CHECK(nexuswave::evaluate(estimated(-9.0F), flat) == Verdict::kWarn);

    // Warning limits equal to the alarm limits: the alarm limit is still the milder status (ok here).
    const Band tight{1.0F, 1.0F, 2.0F, 2.0F};
    CHECK(nexuswave::evaluate(measured(1.0F), tight) == Verdict::kOk);
    CHECK(nexuswave::evaluate(measured(2.0F), tight) == Verdict::kOk);
    CHECK(nexuswave::evaluate(measured(0.99F), tight) == Verdict::kAlarm);
    CHECK(nexuswave::evaluate(measured(2.01F), tight) == Verdict::kAlarm);
}

static void test_ordered_pairs() {
    CHECK((Band{1.0F, 2.0F, 3.0F, 4.0F}).ordered());
    CHECK(!(Band{2.0F, 1.0F, 3.0F, 4.0F}).ordered());
    CHECK(!(Band{1.0F, 3.0F, 2.0F, 4.0F}).ordered());
    CHECK(!(Band{1.0F, 2.0F, 4.0F, 3.0F}).ordered());
    CHECK(!(Band{4.0F, 3.0F, 2.0F, 1.0F}).ordered());
    // A not-a-number limit never counts as ordered.
    const float nan = std::numeric_limits<float>::quiet_NaN();
    CHECK(!(Band{nan, 2.0F, 3.0F, 4.0F}).ordered());
    CHECK(!(Band{1.0F, 2.0F, 3.0F, nan}).ordered());
}

static void test_infinite_and_nan_readings() {
    const Band band{-60.0F, -50.0F, -3.0F, -0.5F};
    const float inf = std::numeric_limits<float>::infinity();
    const float nan = std::numeric_limits<float>::quiet_NaN();
    CHECK(nexuswave::evaluate(measured(inf), band) == Verdict::kAlarm);
    CHECK(nexuswave::evaluate(measured(-inf), band) == Verdict::kAlarm);
    CHECK(nexuswave::evaluate(Reading{"x", inf, Origin::kCalculated}, band) == Verdict::kAlarm);
    CHECK(nexuswave::evaluate(estimated(inf), band) == Verdict::kWarn);
    CHECK(nexuswave::evaluate(estimated(-inf), band) == Verdict::kWarn);
    // Not a number is unknown whatever its origin, and never an alarm.
    CHECK(nexuswave::evaluate(measured(nan), band) == Verdict::kUnknown);
    CHECK(nexuswave::evaluate(Reading{"x", nan, Origin::kCalculated}, band) == Verdict::kUnknown);
    CHECK(nexuswave::evaluate(estimated(nan), band) == Verdict::kUnknown);
    // The largest and smallest finite values are plain alarms.
    CHECK(nexuswave::evaluate(measured(std::numeric_limits<float>::max()), band) == Verdict::kAlarm);
    CHECK(nexuswave::evaluate(measured(std::numeric_limits<float>::lowest()), band) == Verdict::kAlarm);
}

static void test_status_order_and_names() {
    const Verdict all[] = {Verdict::kOk, Verdict::kWarn, Verdict::kUnknown, Verdict::kAlarm};
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            const Verdict a = all[i];
            const Verdict b = all[j];
            const Verdict expected = (i >= j) ? a : b;
            CHECK(nexuswave::worst(a, b) == expected);
            CHECK(nexuswave::worst(a, b) == nexuswave::worst(b, a));
        }
        CHECK(nexuswave::worst(all[i], all[i]) == all[i]);
        CHECK(nexuswave::worst(all[i], Verdict::kOk) == all[i]);
        CHECK(nexuswave::worst(all[i], Verdict::kAlarm) == Verdict::kAlarm);
    }
    CHECK(std::string(nexuswave::status_name(Verdict::kOk)) == "ok");
    CHECK(std::string(nexuswave::status_name(Verdict::kWarn)) == "warn");
    CHECK(std::string(nexuswave::status_name(Verdict::kUnknown)) == "unknown");
    CHECK(std::string(nexuswave::status_name(Verdict::kAlarm)) == "alarm");
}

static void test_chain_failures() {
    Thresholds t;
    std::string error;
    CHECK(nexuswave::parse_thresholds(text_with(-1, ""), t, error));
    const auto level_ok = std::optional<Reading>(measured(-20.0F));
    const auto pilot_ok = std::optional<Reading>(measured(9.0F));
    const auto rds_ok = std::optional<Reading>(measured(2.0F));

    // Each missing reading alone makes the whole chain unknown, and only that measurement.
    nexuswave::ChainStatus chain = nexuswave::evaluate_chain(t, std::nullopt, pilot_ok, rds_ok);
    CHECK(chain.level == Verdict::kUnknown && chain.pilot == Verdict::kOk && chain.rds == Verdict::kOk);
    CHECK(chain.overall == Verdict::kUnknown);
    chain = nexuswave::evaluate_chain(t, level_ok, std::nullopt, rds_ok);
    CHECK(chain.level == Verdict::kOk && chain.pilot == Verdict::kUnknown && chain.rds == Verdict::kOk);
    CHECK(chain.overall == Verdict::kUnknown);
    chain = nexuswave::evaluate_chain(t, level_ok, pilot_ok, std::nullopt);
    CHECK(chain.rds == Verdict::kUnknown && chain.overall == Verdict::kUnknown);

    // A present but not-a-number reading is unknown, like a missing one.
    const float nan = std::numeric_limits<float>::quiet_NaN();
    chain = nexuswave::evaluate_chain(t, level_ok, std::optional<Reading>(measured(nan)), rds_ok);
    CHECK(chain.pilot == Verdict::kUnknown && chain.overall == Verdict::kUnknown);

    // An alarm outranks an unknown, and the three measurements are judged with their own bands.
    chain = nexuswave::evaluate_chain(t, std::optional<Reading>(measured(0.0F)), std::nullopt, rds_ok);
    CHECK(chain.level == Verdict::kAlarm && chain.overall == Verdict::kAlarm);
    // The same number is ok for the level and an alarm for the pilot: bands are not mixed up.
    chain = nexuswave::evaluate_chain(t, std::optional<Reading>(measured(-9.0F)), std::optional<Reading>(measured(-9.0F)),
                                      std::optional<Reading>(measured(-9.0F)));
    CHECK(chain.level == Verdict::kOk && chain.pilot == Verdict::kAlarm && chain.rds == Verdict::kAlarm);

    // Estimated readings never produce an alarm, even in every position at once.
    chain = nexuswave::evaluate_chain(t, std::optional<Reading>(estimated(0.0F)), std::optional<Reading>(estimated(50.0F)),
                                      std::optional<Reading>(estimated(50.0F)));
    CHECK(chain.level == Verdict::kWarn && chain.pilot == Verdict::kWarn && chain.rds == Verdict::kWarn);
    CHECK(chain.overall == Verdict::kWarn);

    // The overall status is always the worst of the three, over a fixed grid of values.
    const float grid[] = {-70.0F, -55.0F, -20.0F, -2.0F, 0.0F, 6.0F, 7.5F, 9.0F, 10.5F, 12.0F};
    for (float a : grid) {
        for (float b : grid) {
            for (float c : grid) {
                const nexuswave::ChainStatus g = nexuswave::evaluate_chain(
                    t, std::optional<Reading>(measured(a)), std::optional<Reading>(measured(b)),
                    std::optional<Reading>(measured(c)));
                CHECK(g.overall == nexuswave::worst(nexuswave::worst(g.level, g.pilot), g.rds));
            }
        }
    }
}

static void test_parser_text_edges() {
    Thresholds t;
    std::string error;

    // The good text parses, with Windows line endings too.
    CHECK(nexuswave::parse_thresholds(text_with(-1, ""), t, error));
    CHECK(error.empty());
    CHECK(nexuswave::parse_thresholds(text_with(-1, "", "\r\n"), t, error));
    CHECK(t.level_dbfs.alarm_low == -60.0F && t.rds_percent.alarm_high == 5.0F);

    // Tabs around the key and the value, and indentation, are accepted.
    std::string tabbed = text_with(-1, "");
    tabbed.replace(tabbed.find("level_dbfs.warn_low = -50"), 25, "\tlevel_dbfs.warn_low\t=\t-50\t");
    CHECK(nexuswave::parse_thresholds(tabbed, t, error));

    // Empty text, and text with only comments, report the first missing key.
    CHECK(!nexuswave::parse_thresholds("", t, error));
    CHECK(error == "missing key level_dbfs.alarm_low");
    CHECK(!nexuswave::parse_thresholds("# nothing\n\n# here\n", t, error));
    CHECK(error == "missing key level_dbfs.alarm_low");
    CHECK(!nexuswave::parse_thresholds("\n\n\n", t, error));
    CHECK(error == "missing key level_dbfs.alarm_low");

    // Every key is required: removing any one of the twelve names that key.
    for (int i = 0; i < kKeyCount; ++i) {
        std::string text;
        for (int j = 0; j < kKeyCount; ++j) {
            if (j != i) {
                text += std::string(kKeys[j]) + " = " + kGoodValues[j] + "\n";
            }
        }
        CHECK(!nexuswave::parse_thresholds(text, t, error));
        CHECK(error == std::string("missing key ") + kKeys[i]);
    }

    // Keys are case sensitive and an empty key is unknown.
    CHECK(!nexuswave::parse_thresholds(std::string("Level_dbfs.alarm_low = 1\n") + text_with(-1, ""), t, error));
    CHECK(error == "line 1: unknown key Level_dbfs.alarm_low");
    CHECK(!nexuswave::parse_thresholds("= 5\n", t, error));
    CHECK(error == "line 1: unknown key ");

    // The first error wins, by line number.
    CHECK(!nexuswave::parse_thresholds("bogus.key = 1\nlevel_dbfs.alarm_low = abc\n", t, error));
    CHECK(error == "line 1: unknown key bogus.key");
    CHECK(!nexuswave::parse_thresholds("# c\nlevel_dbfs.alarm_low = abc\nbogus.key = 1\n", t, error));
    CHECK(error == "line 2: level_dbfs.alarm_low is not a number");

    // A comment marker only counts at the start of a line: a trailing comment makes the value not a number.
    CHECK(!nexuswave::parse_thresholds(text_with(0, "-60 # silence"), t, error));
    CHECK(error == "line 1: level_dbfs.alarm_low is not a number");
}

static void test_parser_bad_numbers() {
    Thresholds t;
    std::string error;
    const char* const bad[] = {"",      "abc",   "5 dB",  "1,5",     "--1", "1e999",  "-1e999", "nan",
                               "inf",   "-inf",  "infinity", "NaN", "= 3",  "1 2",    "+",      "."};
    for (const char* value : bad) {
        CHECK(!nexuswave::parse_thresholds(text_with(0, value), t, error));
        CHECK(error == "line 1: level_dbfs.alarm_low is not a number");
        CHECK(!nexuswave::parse_thresholds(text_with(11, value), t, error));
        CHECK(error == "line 12: rds_percent.alarm_high is not a number");
    }
    // A key with no value at all is also not a number.
    CHECK(!nexuswave::parse_thresholds("level_dbfs.alarm_low =\n", t, error));
    CHECK(error == "line 1: level_dbfs.alarm_low is not a number");
    // A line without an equals sign is not key = value.
    CHECK(!nexuswave::parse_thresholds("level_dbfs.alarm_low -60\n", t, error));
    CHECK(error == "line 1: expected key = value");

    // Accepted spellings of a number.
    const char* const low_good[] = {"-5", ".5", "+.5", "5e-1", "5E-1", "0.", "-0", "  0.5  "};
    for (const char* value : low_good) {
        CHECK(nexuswave::parse_thresholds(text_with(8, value), t, error));
    }
    const char* const high_good[] = {"5", "+5", "5.", "5e0", "5E0", "0.5e1", "  7  "};
    for (const char* value : high_good) {
        CHECK(nexuswave::parse_thresholds(text_with(11, value), t, error));
    }
    CHECK(nexuswave::parse_thresholds(text_with(0, "-6e1"), t, error));
    CHECK(t.level_dbfs.alarm_low == -60.0F);
}

static void test_parser_ordering_per_band() {
    Thresholds t;
    std::string error;
    const char* const names[3] = {"level_dbfs", "pilot_percent", "rds_percent"};
    for (int band = 0; band < 3; ++band) {
        const int base = band * 4;
        const std::string expected =
            std::string(names[band]) + ": limits are not ordered alarm_low <= warn_low <= warn_high <= alarm_high";
        // Each limit pushed far above the next one breaks the order, except the last, which is pushed below.
        CHECK(!nexuswave::parse_thresholds(text_with(base + 0, "1000"), t, error));
        CHECK(error == expected);
        CHECK(!nexuswave::parse_thresholds(text_with(base + 1, "1000"), t, error));
        CHECK(error == expected);
        CHECK(!nexuswave::parse_thresholds(text_with(base + 2, "-1000"), t, error));
        CHECK(error == expected);
        CHECK(!nexuswave::parse_thresholds(text_with(base + 3, "-1000"), t, error));
        CHECK(error == expected);
    }

    // Equal neighbouring limits are allowed.
    CHECK(nexuswave::parse_thresholds(text_with(1, "-60"), t, error));
    CHECK(nexuswave::parse_thresholds(text_with(2, "-0.5"), t, error));
    CHECK(nexuswave::parse_thresholds(text_with(5, "7"), t, error));
    CHECK(nexuswave::parse_thresholds(text_with(7, "10"), t, error));

    // When two bands are wrong, the first one in file order is reported.
    std::string two = text_with(-1, "");
    two.replace(two.find("rds_percent.alarm_low = 0.5"), 27, "rds_percent.alarm_low = 100");
    two.replace(two.find("pilot_percent.alarm_low = 7"), 27, "pilot_percent.alarm_low = 100");
    CHECK(!nexuswave::parse_thresholds(two, t, error));
    CHECK(error.rfind("pilot_percent:", 0) == 0);
}

static void test_failed_parse_keeps_output() {
    Thresholds t;
    std::string error;
    CHECK(nexuswave::parse_thresholds(text_with(-1, ""), t, error));
    t.level_dbfs.alarm_low = 123.0F;
    const char* const failing[] = {"", "level_dbfs.alarm_low = abc\n", "bogus = 1\n", "garbage\n"};
    for (const char* text : failing) {
        CHECK(!nexuswave::parse_thresholds(text, t, error));
        CHECK(!error.empty());
        CHECK(t.level_dbfs.alarm_low == 123.0F);
    }
    // A success afterwards replaces the output and clears the error.
    CHECK(nexuswave::parse_thresholds(text_with(-1, ""), t, error));
    CHECK(error.empty());
    CHECK(t.level_dbfs.alarm_low == -60.0F);
}

int main() {
    test_degenerate_band();
    test_ordered_pairs();
    test_infinite_and_nan_readings();
    test_status_order_and_names();
    test_chain_failures();
    test_parser_text_edges();
    test_parser_bad_numbers();
    test_parser_ordering_per_band();
    test_failed_parse_keeps_output();
    std::printf("%d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
