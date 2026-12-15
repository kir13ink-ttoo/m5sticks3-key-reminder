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

// ===== TEST MODE =====
#define SAMPLE_RATE_HZ      50
#define WINDOW_SIZE         25
#define ZCR_HYSTERESIS      0.05f
#define SPEAKER_TEST_FREQ_HZ 1000
#define SPEAKER_TEST_MS     200
#define SPEAKER_SWEEP_MIN_HZ 200
#define SPEAKER_SWEEP_MAX_HZ 4000
#define SPEAKER_SWEEP_STEP_HZ 50
#define SPEAKER_SWEEP_STEP_MS 50
#define ORIENTATION_HORIZONTAL_Z 0.85f
