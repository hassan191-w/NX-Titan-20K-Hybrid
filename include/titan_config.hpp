#pragma once
#include <cstdint>

namespace titan {
constexpr int SCREEN_WIDTH = 1280;
constexpr int SCREEN_HEIGHT = 720;
constexpr int PROFILE_COUNT = 4;

struct Color {
    std::uint8_t r, g, b, a;
};

struct Profile {
    const char* name;
    const char* description;
    Color accent;
    int fanRpm;              // UI target only; not a hardware command.
    int waterCoolingPercent; // UI target only; simulated.
    int powerWatts;          // UI label only; not a charging request.
    int performancePercent;  // UI indicator only; no overclock is applied.
};

inline constexpr Profile PROFILES[PROFILE_COUNT] = {
    {"Eco Phone", "Low-power interface profile",
     {70, 220, 150, 255}, 4200, 25, 15, 45},
    {"Balanced Gaming", "Balanced performance profile",
     {60, 190, 255, 255}, 9000, 55, 45, 70},
    {"Titan Max OC", "Visual high-performance profile (no OC applied)",
     {190, 105, 255, 255}, 16000, 85, 200, 100},
    {"Thermal Protect", "Conservative thermal display profile",
     {255, 155, 65, 255}, 7000, 100, 10, 35}
};

// Project concept specifications, not capabilities of a stock Switch.
// The UI never sends fan, charging, voltage, or clock-control commands.
constexpr int CONCEPT_FAN_MAX_RPM = 24000;
constexpr int CONCEPT_CHARGER_MAX_W = 200;
constexpr int CONCEPT_BATTERY_CAPACITY_MAH = 20000;
} // namespace titan
