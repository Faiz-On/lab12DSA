#pragma once

#include "game_session.hpp"
#include "gui/theme.hpp"

// Keyboard and mouse input for the main game screen.
namespace gui {

void handleKeys(relay::GameSession& session, UiState& ui);   // Space / N / R and typing the seed
void handleBoardClick(relay::GameSession& session);           // turns a mouse click into a tile

} // namespace gui
