// Core Relay window. All game rules live in GameSession (include/game_session.hpp);
// this file only opens the window, feeds it input and draws what it reports.
#include "raylib.h"

#include "game_session.hpp"
#include "gui/board_view.hpp"
#include "gui/input.hpp"
#include "gui/panels.hpp"
#include "gui/theme.hpp"
#include "gui/widgets.hpp"

int main() {
    SetConfigFlags(FLAG_MSAA_4X_HINT);   // smooth rounded edges
    InitWindow(gui::kWinW, gui::kWinH, "Core Relay");
    SetTargetFPS(60);
    gui::loadFonts();
    gui::loadSprites();

    relay::GameSession session;
    gui::UiState ui;

    while (!WindowShouldClose()) {
        const float dt = GetFrameTime();
        if (ui.rejectTimer > 0) ui.rejectTimer -= dt;

        // ---- update
        if (ui.warmup) {
            if (ui.warmRun) {
                ui.warmAcc += dt;
                while (ui.warmAcc >= relay::GameSession::kTickSeconds) {
                    ui.warmAcc -= relay::GameSession::kTickSeconds;
                    ++ui.warmTick;
                }
            }
        } else {
            gui::handleKeys(session, ui);
            gui::handleBoardClick(session);
            session.update(dt);
            if (auto refused = session.takeRejectedCell()) {   // flash the tile that was refused
                ui.rejectCell = *refused;
                ui.rejectTimer = 1.5f;
            }
        }

        // ---- draw
        BeginDrawing();
        gui::drawBackground();
        if (ui.warmup) {
            gui::drawWarmup(ui);
        } else {
            gui::drawBoard(session, ui);
            gui::drawControls(session, ui);
            gui::drawPlans(session);
            gui::drawLog(session);
        }
        EndDrawing();
    }

    gui::unloadSprites();
    gui::unloadFonts();
    CloseWindow();
    return 0;
}
