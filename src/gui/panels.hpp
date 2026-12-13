#pragma once

#include "game_session.hpp"
#include "gui/theme.hpp"

// The windows on the right-hand side, and the warm-up screen.
namespace gui {

void drawControls(relay::GameSession& session, UiState& ui);   // Run / Step / Reset, map and seed buttons
void drawPlans(relay::GameSession& session);                    // one row per robot, Wait / Clear Plan
void drawLog(const relay::GameSession& session);                // event log styled as a chat window
void drawWarmup(UiState& ui);                                   // 5x5 raylib practice grid

} // namespace gui
