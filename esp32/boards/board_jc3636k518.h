#pragma once

// Guition JC3636K518C_I_YR1 / Waveshare ESP32-S3-Knob-Touch-LCD-1.8.
// LCD and touch wiring from the Waveshare LVGL demo and Guition board profile.
#define BOARD_DISPLAY_TYPE   DISPLAY_ST77916_QSPI
#define BOARD_PIN_QSPI_CS    14
#define BOARD_PIN_QSPI_CLK   13
#define BOARD_PIN_QSPI_D0    15
#define BOARD_PIN_QSPI_D1    16
#define BOARD_PIN_QSPI_D2    17
#define BOARD_PIN_QSPI_D3    18
#define BOARD_PIN_RST        21
#define BOARD_PIN_BL         47

#define BOARD_TOUCH_TYPE     TOUCH_CST816S
#define BOARD_TOUCH_ADDR     0x15
#define BOARD_PIN_TOUCH_SDA  11
#define BOARD_PIN_TOUCH_SCL  12
#define BOARD_PIN_TOUCH_INT  9
#define BOARD_PIN_TOUCH_RST  10

#define BOARD_PIN_KNOB_CW     8
#define BOARD_PIN_KNOB_CCW    7
#define BOARD_PIN_BATTERY     1  // ADC1 channel 0, 2:1 power-rail divider
#define BOARD_PIN_HAPTIC_EN   38 // DRV2605L enable. Low: the chip answers but the motor stays off.
#define BOARD_HAPTIC_ADDR     0x5A

#define BOARD_ROTATION       0
#define BOARD_INVERT         false
#define BOARD_NATIVE_W       360
#define BOARD_NATIVE_H       360
