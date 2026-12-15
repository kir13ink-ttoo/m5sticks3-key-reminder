#pragma once

#include <cstdint>

// Все пороги — калибровать на конкретном байке
struct Config {
    uint32_t T_ride_confirm_ms = 25000;
    uint32_t T_stop_detect_ms = 4000;
    uint32_t T_check_window_ms = 15000;
    float VIBRATION_AMP_THRESHOLD = 0.05f;
    float ZCR_MOTOR_MIN_HZ = 15.0f;
    float ZCR_WALK_MAX_HZ = 3.0f;
    float ORIENTATION_HORIZONTAL_Z = 0.85f;
};
