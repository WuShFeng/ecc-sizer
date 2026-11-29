#include <cmath>
#include <iostream>
#include <string>

#include "option_line.h"

namespace {

bool expect(bool condition, const char* message) {
    if(!condition) {
        std::cerr << "FAIL: " << message << '\n';
    }
    return condition;
}

}  // namespace

int main() {
    bool passed = true;

    // File paths containing flag-like substrings must only parse their leading
    // option token, never triggering embedded flags such as -preplace,
    // -hold_only, -postroute, -eco, -noDEF, -x, or -log.
    {
        const std::string path =
            "/work/ecc-post-preplace-hold_only-postroute-eco-noDEF-x-log/BM64.def.gz";
        const auto opt = ecc::parseOptionLine("-def " + path);
        passed &= expect(opt.key == "-def", "leading token is -def");
        passed &= expect(opt.has_value && opt.value == path,
                         "path value with embedded flag substrings is preserved");
        passed &= expect(opt.key != "-preplace" && opt.key != "-hold_only" &&
                             opt.key != "-postroute" && opt.key != "-eco",
                         "embedded flag substrings in path are not matched as keys");
    }

    // Leading whitespace and tabs are handled cleanly.
    {
        const auto opt = ecc::parseOptionLine("  \t-use_gr_rc\t1  ");
        passed &= expect(opt.key == "-use_gr_rc", "trimmed leading option token");
        passed &= expect(opt.has_value && ecc::parseOptionInt(opt) == 1,
                         "tab-separated integer value parses cleanly");
    }

    // Standalone flags have no value, including with trailing inline comments.
    {
        const auto opt = ecc::parseOptionLine("  -preplace  # comment");
        passed &= expect(opt.key == "-preplace", "standalone flag key matches");
        passed &= expect(!opt.has_value && opt.value.empty(),
                         "trailing inline comment is not treated as value");
    }

    // Blank lines and comment lines (with or without leading whitespace) are
    // ignored.
    {
        passed &= expect(ecc::parseOptionLine("").key.empty(), "empty line ignored");
        passed &= expect(ecc::parseOptionLine("   \t  ").key.empty(),
                         "whitespace line ignored");
        passed &= expect(ecc::parseOptionLine("# -preplace").key.empty(),
                         "comment line ignored");
        passed &= expect(ecc::parseOptionLine("   # -hold_only").key.empty(),
                         "indented comment line ignored");
    }

    // Floating-point options parse accurately and ignore malformed fallback.
    {
        const auto opt = ecc::parseOptionLine(
            "-placement_wire_resistance_ohm_per_um 1.43092115");
        passed &= expect(opt.key == "-placement_wire_resistance_ohm_per_um",
                         "double option key matches");
        passed &= expect(
            std::abs(ecc::parseOptionDouble(opt) - 1.43092115) < 1e-12,
            "double option value parses cleanly");

        const auto bad = ecc::parseOptionLine("-hold_margin not_a_number");
        passed &= expect(ecc::parseOptionDouble(bad, -1.0) == -1.0,
                         "non-numeric value returns fallback");
    }

    // Exact leading-token matching distinguishes prefix-similar options.
    {
        const auto hold_margin = ecc::parseOptionLine("-hold_margin 0.04");
        const auto hold_only = ecc::parseOptionLine("-hold_only");
        const auto preplace_gain = ecc::parseOptionLine("-preplace_gain");
        passed &= expect(hold_margin.key == "-hold_margin" &&
                             hold_margin.key != "-hold",
                         "-hold_margin does not match -hold");
        passed &= expect(hold_only.key == "-hold_only" &&
                             hold_only.key != "-hold",
                         "-hold_only does not match -hold");
        passed &= expect(preplace_gain.key == "-preplace_gain" &&
                             preplace_gain.key != "-preplace",
                         "-preplace_gain does not match -preplace");
    }

    return passed ? 0 : 1;
}
