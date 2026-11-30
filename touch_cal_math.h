#pragma once
#include <stdint.h>
static const int TOUCH_CAL_MARGIN = 30;
inline int touchCalMap(long raw, int lo, int hi, int res) {
  if (hi == lo) return 0;
  long v = (raw - lo) * (long)((res - TOUCH_CAL_MARGIN) - TOUCH_CAL_MARGIN) / (hi - lo) + TOUCH_CAL_MARGIN;
  return v < 0 ? 0 : v > res ? res : (int)v;
}
