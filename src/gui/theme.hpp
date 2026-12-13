#pragma once

#include "game_session.hpp"
#include "raylib.h"

// GUI layer: window size, board position and the retro desktop colours.
namespace gui {

constexpr int kWinW = 1240, kWinH = 760;
constexpr float kBoardX = 42, kBoardY = 118, kBoardMax = 600;   // board area inside its window
constexpr float kPanelX = 692;                                   // left edge of the right-hand windows

inline const Color kTeal{8, 168, 180, 255}, kGridLine{150, 226, 230, 255}, kDark{30, 12, 52, 255};
inline const Color kOrange{255, 166, 0, 255}, kMagenta{250, 20, 220, 255}, kViolet{92, 44, 224, 255};
inline const Color kPurple{134, 94, 204, 255}, kLilac{228, 206, 255, 255}, kWhite{255, 255, 255, 255};
inline const Color kMint{128, 236, 190, 255}, kPink{255, 190, 240, 255}, kYellow{255, 214, 40, 255};
inline const Color kRed{222, 30, 90, 255}, kGreen{0, 128, 96, 255}, kGray{112, 92, 140, 255};

inline const Color kActor[3] = {kOrange, kMagenta, kViolet};   // Engineer, Scout, Runner
inline const char* const kNames[3] = {"Engineer", "Scout", "Runner"};
inline const char* const kLetters[3] = {"E", "S", "R"};

inline Color toneColor(relay::Tone tone) {
    return tone == relay::Tone::Good ? kGreen : tone == relay::Tone::Bad ? kRed : kDark;
}

// Things only the window cares about (the game logic never sees them).
struct UiState {
    std::string seedText = "1";
    bool seedEdit = false;
    float rejectTimer = 0;            // how long to keep the red flash on a refused tile
    relay::Cell rejectCell{0, 0};
    // warm-up (5x5 practice grid)
    bool warmup = false, warmRun = false;
    float warmAcc = 0;
    int warmTick = 0, warmRow = -1, warmCol = -1;
};

} // namespace gui
