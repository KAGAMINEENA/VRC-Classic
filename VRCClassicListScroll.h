#pragma once

namespace vrc_list_scroll {
// ListView_Scroll moves the contents by the supplied signed pixel offset.
// A positive offset moves rows downward; restoring an item to a smaller top
// coordinate therefore requires a negative offset.
inline int restoreDelta(int desiredTop, int currentTop) noexcept {
    return desiredTop - currentTop;
}
} // namespace vrc_list_scroll
