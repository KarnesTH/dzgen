#include "texts.h"

#include <cstdlib>
#include <string_view>

#ifdef _WIN32
#include <windows.h>
#endif

namespace kd::cli {
    namespace {
        constexpr Texts German{
            .german = true,
            .yesKey = 'j',
            .yes = "Ja",
            .no = "Nein",
            .aborted = "Abgebrochen",
            .notInteractive = "Keine Eingabe möglich: kein interaktives Terminal",
            .required = "Eingabe erforderlich",
            .minimum = "Mindestens",
            .maximum = "Höchstens",
            .notANumber = "Keine gültige Zahl",
            .rangeTo = "bis",
            .standard = "Standard",
            .confirmPassword = "Passwort bestätigen",
            .passwordMismatch = "Passwörter stimmen nicht überein",
            .more = "weitere",
            .of = "von",
            .noMatches = "Keine Treffer",
            .selected = "gewählt",
            .none = "keine",
            .remaining = "noch",
            .total = "Gesamt",
            .failed = "Abbruch",
            .selectHint = "↑↓ wählen · Enter bestätigen · Esc abbrechen",
            .multiSelectHint = "Leertaste umschalten · a alle · Enter bestätigen",
            .filterHint = "Tippen filtert · ↑↓ wählen · Enter bestätigen",
            .numberHint = "↑↓ erhöhen / verringern · Enter bestätigen",
            .pathHint = "Tab vervollständigen",
            .usage = "BENUTZUNG",
            .commands = "BEFEHLE",
            .options = "OPTIONEN",
        };

        constexpr Texts English{
            .german = false,
            .yesKey = 'y',
            .yes = "Yes",
            .no = "No",
            .aborted = "Aborted",
            .notInteractive = "No input possible: not an interactive terminal",
            .required = "Input required",
            .minimum = "At least",
            .maximum = "At most",
            .notANumber = "Not a valid number",
            .rangeTo = "to",
            .standard = "default",
            .confirmPassword = "Confirm password",
            .passwordMismatch = "Passwords do not match",
            .more = "more",
            .of = "of",
            .noMatches = "No matches",
            .selected = "selected",
            .none = "none",
            .remaining = "left",
            .total = "Total",
            .failed = "Failed",
            .selectHint = "↑↓ select · Enter confirm · Esc cancel",
            .multiSelectHint = "Space toggle · a all · Enter confirm",
            .filterHint = "Type to filter · ↑↓ select · Enter confirm",
            .numberHint = "↑↓ increase / decrease · Enter confirm",
            .pathHint = "Tab completes",
            .usage = "USAGE",
            .commands = "COMMANDS",
            .options = "OPTIONS",
        };

        bool germanLocale() {
#ifdef _WIN32
            return PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_GERMAN;
#else
            for (const char *name: {"LC_ALL", "LC_MESSAGES", "LANG"}) {
                const char *value = std::getenv(name);
                if (value != nullptr && *value != '\0') {
                    return std::string_view(value).starts_with("de");
                }
            }
            return false;
#endif
        }

        const Texts *active = nullptr;
    }

    const Texts &Texts::get() {
        if (active == nullptr) {
            active = germanLocale() ? &German : &English;
        }
        return *active;
    }

    void Texts::setGerman(bool german) {
        active = german ? &German : &English;
    }
}
