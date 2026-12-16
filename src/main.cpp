#include <M5Unified.h>
#include <math.h>
#include <stdio.h>

#include "config.h"

namespace {

constexpr uint32_t SAMPLE_PERIOD_MS = 1000 / SAMPLE_RATE_HZ;
constexpr uint32_t DISPLAY_PERIOD_MS = 100;
constexpr uint32_t SERIAL_PERIOD_MS = 200;
constexpr uint32_t HOLD_THRESHOLD_MS = 1000;
constexpr float WINDOW_DURATION_S =
    static_cast<float>(WINDOW_SIZE) / static_cast<float>(SAMPLE_RATE_HZ);

constexpr int16_t LINE_HEIGHT = 18;
constexpr int16_t LINE_CLEAR_HEIGHT = 16;

float accelBuf[WINDOW_SIZE][3] = {};
uint8_t bufHead = 0;
uint8_t bufCount = 0;

float curAx = 0.0f;
float curAy = 0.0f;
float curAz = 0.0f;
float curMag = 0.0f;
float amp = 0.0f;
float zcrX = 0.0f;
float zcrY = 0.0f;
float zcrZ = 0.0f;
float domZcr = 0.0f;
float orientationZ = 0.0f;
char orient = 'V';

void resetMetrics() {
    curMag = 0.0f;
    amp = 0.0f;
    zcrX = 0.0f;
    zcrY = 0.0f;
    zcrZ = 0.0f;
    domZcr = 0.0f;
    orientationZ = 0.0f;
    orient = 'V';
}

void resetBuffer() {
    bufHead = 0;
    bufCount = 0;
    resetMetrics();
}

void computeWindow() {
    if (bufCount < WINDOW_SIZE) {
        resetMetrics();
        return;
    }

    float mean[3] = {0.0f, 0.0f, 0.0f};
    for (uint8_t i = 0; i < bufCount; ++i) {
        mean[0] += accelBuf[i][0];
        mean[1] += accelBuf[i][1];
        mean[2] += accelBuf[i][2];
    }
    for (uint8_t axis = 0; axis < 3; ++axis) {
        mean[axis] /= static_cast<float>(bufCount);
    }

    const uint8_t start =
        static_cast<uint8_t>((bufHead + WINDOW_SIZE - bufCount) % WINDOW_SIZE);

    float magMin = 0.0f;
    float magMax = 0.0f;
    bool first = true;

    uint16_t crossings[3] = {0, 0, 0};
    int8_t zone[3] = {0, 0, 0};  // -1: negative, 0: dead band, +1: positive

    for (uint8_t i = 0; i < bufCount; ++i) {
        const uint8_t idx = static_cast<uint8_t>((start + i) % WINDOW_SIZE);
        const float x = accelBuf[idx][0];
        const float y = accelBuf[idx][1];
        const float z = accelBuf[idx][2];

        const float mag = sqrtf(x * x + y * y + z * z);
        if (first) {
            magMin = mag;
            magMax = mag;
            first = false;
        } else {
            if (mag < magMin) magMin = mag;
            if (mag > magMax) magMax = mag;
        }

        const float values[3] = {x, y, z};
        for (uint8_t axis = 0; axis < 3; ++axis) {
            const float v = values[axis] - mean[axis];
            if (zone[axis] > 0) {
                if (v < -ZCR_HYSTERESIS) {
                    ++crossings[axis];
                    zone[axis] = -1;
                }
            } else if (zone[axis] < 0) {
                if (v > ZCR_HYSTERESIS) {
                    ++crossings[axis];
                    zone[axis] = 1;
                }
            } else {
                if (v > ZCR_HYSTERESIS) {
                    zone[axis] = 1;
                } else if (v < -ZCR_HYSTERESIS) {
                    zone[axis] = -1;
                }
            }
        }
    }

    amp = magMax - magMin;
    zcrX = (crossings[0] / 2.0f) / WINDOW_DURATION_S;
    zcrY = (crossings[1] / 2.0f) / WINDOW_DURATION_S;
    zcrZ = (crossings[2] / 2.0f) / WINDOW_DURATION_S;
    domZcr = zcrX;
    if (zcrY > domZcr) domZcr = zcrY;
    if (zcrZ > domZcr) domZcr = zcrZ;

    orientationZ = fabsf(curAz);
    orient = (orientationZ > ORIENTATION_HORIZONTAL_Z) ? 'H' : 'V';
}

void printDisplayLine(int16_t y, const char* text) {
    M5.Display.fillRect(0, y, M5.Display.width(), LINE_CLEAR_HEIGHT, BLACK);
    M5.Display.setCursor(0, y);
    M5.Display.print(text);
}

void drawValues() {
    char line[64];

    snprintf(line, sizeof(line), "ax=%.2f ay=%.2f az=%.2f", curAx, curAy, curAz);
    printDisplayLine(LINE_HEIGHT, line);

    snprintf(line, sizeof(line), "|a|=%.2fg  amp=%.2fg", curMag, amp);
    printDisplayLine(LINE_HEIGHT * 2, line);

    snprintf(line, sizeof(line), "ZCR x=%.1f y=%.1f z=%.1f", zcrX, zcrY, zcrZ);
    printDisplayLine(LINE_HEIGHT * 3, line);

    snprintf(line, sizeof(line), "dom=%.1fHz  Z=%.2fg %c", domZcr, orientationZ,
             orient);
    printDisplayLine(LINE_HEIGHT * 4, line);
}

void printSerial() {
    Serial.printf(
        "TEST t=%lu ax=%.3f ay=%.3f az=%.3f |a|=%.3f amp=%.3f zcr_x=%.1f "
        "zcr_y=%.1f zcr_z=%.1f dom=%.1f Z=%.3f orient=%c\n",
        static_cast<unsigned long>(millis()), curAx, curAy, curAz, curMag, amp,
        zcrX, zcrY, zcrZ, domZcr, orientationZ, orient);
}

void runSpeakerSweep() {
    Serial.println("SWEEP_START");
    for (uint32_t freq = SPEAKER_SWEEP_MIN_HZ; freq <= SPEAKER_SWEEP_MAX_HZ;
         freq += SPEAKER_SWEEP_STEP_HZ) {
        M5.Speaker.tone(static_cast<float>(freq), SPEAKER_SWEEP_STEP_MS);
        delay(SPEAKER_SWEEP_STEP_MS);
    }
    M5.Speaker.stop();
    Serial.println("SWEEP_DONE");
}

}  // namespace

void setup() {
    M5.begin();
    M5.Display.setRotation(0);
    M5.Display.fillScreen(BLACK);
    Serial.begin(115200);

    M5.Imu.begin();
    if (!M5.Imu.isEnabled()) {
        Serial.println("IMU_INIT_FAILED");
        M5.Display.setTextColor(WHITE, BLACK);
        M5.Display.setTextSize(1);
        M5.Display.setCursor(0, 0);
        M5.Display.println("IMU_INIT_FAILED");
        while (true) {
            delay(1000);
        }
    }

    M5.Speaker.begin();
    M5.BtnA.setHoldThresh(HOLD_THRESHOLD_MS);
    delay(1000);

    M5.Display.setTextColor(WHITE, BLACK);
    M5.Display.setTextSize(1);
    M5.Display.setCursor(0, 0);
    M5.Display.print("TEST MODE");

    Serial.println("BOOT OK");
    resetBuffer();
    Serial.println("SAMPLE_RATE_HZ=50 WINDOW_SIZE=25");
}

void loop() {
    static uint32_t lastSampleMs = 0;
    static uint32_t lastDisplayMs = 0;
    static uint32_t lastSerialMs = 0;

    M5.update();

    if (M5.BtnA.wasHold()) {
        runSpeakerSweep();
        lastSampleMs = millis();
        lastDisplayMs = lastSampleMs;
        lastSerialMs = lastSampleMs;
    } else if (M5.BtnA.wasClicked()) {
        M5.Speaker.tone(static_cast<float>(SPEAKER_TEST_FREQ_HZ),
                        SPEAKER_TEST_MS);
    }

    if (M5.BtnB.wasClicked()) {
        resetBuffer();
        Serial.println("BUFFER_RESET");
    }

    uint32_t now = millis();

    if (now - lastSampleMs >= SAMPLE_PERIOD_MS) {
        lastSampleMs = now;

        float ax = curAx;
        float ay = curAy;
        float az = curAz;
        if (M5.Imu.getAccel(&ax, &ay, &az)) {
            curAx = ax;
            curAy = ay;
            curAz = az;
            curMag = sqrtf(ax * ax + ay * ay + az * az);

            accelBuf[bufHead][0] = ax;
            accelBuf[bufHead][1] = ay;
            accelBuf[bufHead][2] = az;
            bufHead = static_cast<uint8_t>((bufHead + 1) % WINDOW_SIZE);
            if (bufCount < WINDOW_SIZE) {
                ++bufCount;
            }
            computeWindow();
        }
    }

    if (now - lastDisplayMs >= DISPLAY_PERIOD_MS) {
        lastDisplayMs = now;
        drawValues();
    }

    if (now - lastSerialMs >= SERIAL_PERIOD_MS) {
        lastSerialMs = now;
        printSerial();
    }

    delay(1);
}
