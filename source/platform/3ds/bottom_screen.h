// The bottom screen's own pages: the map, the people, the bag and the calendar
// (GameDesc::panel_picture). They only read the game's memory.
#ifndef HM64_BOTTOM_SCREEN_H
#define HM64_BOTTOM_SCREEN_H

#include <cstdint>

#include "touch_panel.h"

namespace bottom_screen {

inline constexpr const char* const kTabs[] = { "Map", "People", "Bag", "Calendar" };
inline constexpr int kTabCount = 4;
int picture(const uint8_t* rdram, const recomp3ds::panel::Canvas& to, int page, bool fresh, int tap_x, int tap_y);

}   // namespace bottom_screen

#endif
