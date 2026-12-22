#pragma once

// Small deterministic helpers shared by the Win32 GC-K layout and portable tests.
namespace VRCClassicGCKLayout {
inline int clampColumnWidth(int value, int minimum, int maximum) noexcept {
    if (maximum < minimum) maximum = minimum;
    return value < minimum ? minimum : (value > maximum ? maximum : value);
}
} // namespace VRCClassicGCKLayout
