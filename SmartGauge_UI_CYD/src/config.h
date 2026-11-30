#pragma once
// CYD ESP32-2432S028R reference setup, copied from the supplied working project.
// Keep display driver, SPI pins and XPT2046 bit-bang pins unchanged.
#define UI_WIDTH 320
#define UI_HEIGHT 240
#define TOUCH_CS_PIN 33
#define TOUCH_CLK_PIN 25
#define TOUCH_DIN_PIN 32
#define TOUCH_DOUT_PIN 39
#define TOUCH_CAL_XMIN 526
#define TOUCH_CAL_XMAX 3443
#define TOUCH_CAL_YMIN 750
#define TOUCH_CAL_YMAX 3377
#define TOUCH_CAL_AXIS 1
