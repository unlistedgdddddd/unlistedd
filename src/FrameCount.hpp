#pragma once
#include <cstdint>

// Frame Count: measures the frame window of every click.
//  gap  = frames between this press and the previous press
//  hold = frames the button was held down
namespace ul::frames {
    struct State {
        uint64_t frame = 0;
        uint64_t lastPress = 0;
        uint64_t pressStart = 0;
        bool hasPress = false;
        bool down = false;
        int lastGap = 0;
        int lastHold = 0;
        int clicks = 0;
        double avgGap = 0.0;
    };

    State& state();
    void reset();
    void tick();
    void onButton(bool down);
}
