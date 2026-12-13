#include "gui/input.hpp"

#include <cstdlib>

#include "gui/board_view.hpp"
#include "raylib.h"

using namespace relay;

namespace gui {

void handleKeys(GameSession& s, UiState& ui) {
    if (ui.seedEdit) {   // typing in the seed box
        for (int ch = GetCharPressed(); ch > 0; ch = GetCharPressed()) {
            if (ch >= '0' && ch <= '9' && ui.seedText.size() < 9) ui.seedText += static_cast<char>(ch);
        }
        if (IsKeyPressed(KEY_BACKSPACE) && !ui.seedText.empty()) ui.seedText.pop_back();
        if (IsKeyPressed(KEY_ENTER)) {
            ui.seedEdit = false;
            s.generate(static_cast<unsigned>(std::strtoul(ui.seedText.c_str(), nullptr, 10)));
        }
        return;
    }
    if (IsKeyPressed(KEY_SPACE)) s.togglePlay();
    if (IsKeyPressed(KEY_N)) s.step();
    if (IsKeyPressed(KEY_R)) s.reset();
}

void handleBoardClick(GameSession& s) {
    const bool left = IsMouseButtonPressed(MOUSE_BUTTON_LEFT), right = IsMouseButtonPressed(MOUSE_BUTTON_RIGHT);
    if (!left && !right) return;
    const Level& lv = s.level();
    int row, col;
    if (!pixelToCell(GetMousePosition(), rowsOf(lv), colsOf(lv), tileSize(lv), row, col)) return;
    s.clickCell({row, col}, right);   // the game decides what the click means
}

} // namespace gui
