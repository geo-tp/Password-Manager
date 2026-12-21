#pragma once
#include <cstdint>
#include <string>

// Stable preference IDs are independent of the labels shown on the device.
// Timed modes start hidden on every visit to the saved password field.
struct PasswordMask {
    const char* id;
    const char* label;
    uint32_t seconds;
    bool hideMaster;

    bool hideSaved() const { return seconds != 0; }
    static const PasswordMask& load(const std::string& id);
    static constexpr const char* key = "passMask";
};

inline constexpr PasswordMask defaultPasswordMask{"5", "5 seconds", 5, true};
inline constexpr PasswordMask passwordMasks[] = {
    {"1", "1 second", 1, true}, {"2", "2 seconds", 2, true},
    {"3", "3 seconds", 3, true}, defaultPasswordMask,
    {"10", "10 seconds", 10, true}, {"15", "15 seconds", 15, true},
    {"30", "30 seconds", 30, true}, {"60", "60 seconds", 60, true},
    {"saved", "Off (saved)", 0, true}, {"all", "Off (all)", 0, false}
};

inline const PasswordMask& PasswordMask::load(const std::string& id) {
    for (const auto& mode : passwordMasks) if (id == mode.id) return mode;
    return defaultPasswordMask;
}
