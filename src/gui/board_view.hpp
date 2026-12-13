#pragma once

#include "game_session.hpp"
#include "gui/theme.hpp"
#include "raylib.h"

// The board window: where tiles are on screen, which tile a click hit, and drawing them.
namespace gui {

float tileSize(const relay::Level& level);
Vector2 boardCorner(int rows, int cols, float tile);                 // top-left of a centred board
Rectangle tileRect(const relay::Level& level, relay::Cell cell);

// Click -> cell: reject outside the board, subtract origin, divide by tile, round down.
bool pixelToCell(Vector2 mouse, int rows, int cols, float tile, int& row, int& col);

void drawBoard(const relay::GameSession& session, const UiState& ui);

} // namespace gui
