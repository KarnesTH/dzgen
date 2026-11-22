#pragma once

#include <string_view>

namespace kd::cli {
    struct Texts {
        bool german;
        char yesKey;
        std::string_view yes;
        std::string_view no;
        std::string_view aborted;
        std::string_view notInteractive;
        std::string_view required;
        std::string_view minimum;
        std::string_view maximum;
        std::string_view notANumber;
        std::string_view rangeTo;
        std::string_view standard;
        std::string_view confirmPassword;
        std::string_view passwordMismatch;
        std::string_view more;
        std::string_view of;
        std::string_view noMatches;
        std::string_view selected;
        std::string_view none;
        std::string_view remaining;
        std::string_view total;
        std::string_view failed;
        std::string_view selectHint;
        std::string_view multiSelectHint;
        std::string_view filterHint;
        std::string_view numberHint;
        std::string_view pathHint;
        std::string_view usage;
        std::string_view commands;
        std::string_view options;

        /// Returns the German texts when LC_ALL, LC_MESSAGES or LANG starts with `de` (on Windows: the
        /// user interface language is German), otherwise the English texts.
        static const Texts &get();

        /// Uses the German or English texts for every following get() instead of the detected locale.
        static void setGerman(bool german);
    };
}
