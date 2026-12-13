#include "gui/panels.hpp"

#include <algorithm>
#include <cstdlib>
#include <string>

#include "gui/board_view.hpp"
#include "gui/widgets.hpp"

using namespace relay;

namespace gui {

namespace {
unsigned seedValue(const std::string& textValue) {
    return static_cast<unsigned>(std::strtoul(textValue.c_str(), nullptr, 10));
}
} // namespace

// ---------------------------------------------------------------- controls
void drawControls(GameSession& s, UiState& ui) {
    const float x = kPanelX;
    const bool planning = s.mode() == Mode::Planning;
    window({x - 8, 18, 534, 196}, "controls", kOrange);

    if (button({x + 6, 60, 120, 38}, "> Run", planning || s.mode() == Mode::Paused)) s.run();
    if (button({x + 134, 60, 120, 38}, "|| Pause", s.mode() == Mode::Running, s.mode() == Mode::Paused)) s.pause();
    if (button({x + 262, 60, 120, 38}, ">| Step", planning || s.mode() == Mode::Paused)) s.step();
    if (button({x + 390, 60, 120, 38}, "<< Reset")) s.reset();

    if (button({x + 6, 112, 120, 38}, "Fixed Map", true, !s.isGenerated())) s.loadFixed();
    if (button({x + 134, 112, 120, 38}, "Generate", true, s.isGenerated())) s.generate(seedValue(ui.seedText));

    text("Seed", x + 266, 123, 16, kDark);
    Rectangle sb{x + 310, 112, 112, 38};
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) ui.seedEdit = CheckCollisionPointRec(GetMousePosition(), sb);
    box(sb, ui.seedEdit ? kYellow : kWhite);
    text(ui.seedText + (ui.seedEdit ? "_" : ""), sb.x + 10, sb.y + 11, 16, kDark);
    unsigned seed = seedValue(ui.seedText);
    if (button({x + 430, 112, 36, 38}, "-") && seed > 0) ui.seedText = std::to_string(seed - 1);
    if (button({x + 474, 112, 36, 38}, "+")) ui.seedText = std::to_string(seed + 1);

    if (button({x + 6, 164, 160, 36}, "Load Solution", s.isGenerated() && planning)) s.loadSolution();
    if (button({x + 174, 164, 190, 36}, s.forceReject() ? "Force reject: ON" : "Force reject: OFF", true,
               s.forceReject()))
        s.setForceReject(!s.forceReject());
    if (button({x + 372, 164, 138, 36}, "Warm-up")) ui.warmup = true;
}

// ---------------------------------------------------------------- robot plans
void drawPlans(GameSession& s) {
    const float x = kPanelX;
    const Simulation& sim = s.sim();
    window({x - 8, 232, 534, 246}, "robot plans", kViolet);

    for (int a = 0; a < actorCount; ++a) {
        Rectangle row{x + 6, 274.0f + a * 52, 504, 46};
        box(row, s.selected() == a ? kYellow : kWhite);
        if (CheckCollisionPointRec(GetMousePosition(), row) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) s.selectRobot(a);
        robotIcon(row.x + 26, row.y + 23, 34, a, false);

        std::string cmds;
        for (const auto& c : sim.queue(a)) cmds += (c ? cellName(*c) : std::string("Wait")) + "  ";
        text(TextFormat("%s   next: %s   (%d queued)", kNames[a], sim.nextCommand(a).c_str(),
                        static_cast<int>(sim.queue(a).size())), row.x + 54, row.y + 6, 16, kDark);
        text(fit(cmds.empty() ? "(empty - holds position)" : cmds, 440, 16), row.x + 54, row.y + 25, 16, kViolet);
    }

    if (button({x + 6, 434, 120, 32}, "Wait", s.canEditPlans())) s.addWait();
    if (button({x + 134, 434, 120, 32}, "Clear Plan", s.canEditPlans())) s.clearPlan();
    text(s.selected() < 0 ? "pick a robot first" : "click a tile to move", x + 270, 443, 16, kGray);
}

// ---------------------------------------------------------------- event log
void drawLog(const GameSession& s) {
    const float x = kPanelX;
    window({x - 8, 496, 534, 242}, "chat - event log", kMagenta);
    box({x + 6, 538, 504, 152}, kWhite);

    const auto& ev = s.sim().events();
    const int n = static_cast<int>(ev.size()), shown = std::min(7, n);
    if (n == 0) text("No messages yet. Press Run or Step.", x + 18, 550, 16, kGray);
    for (int i = 0; i < shown; ++i) {
        const std::string& e = ev[n - shown + i];
        Color dot = kPurple;
        for (int a = 0; a < actorCount; ++a) {
            if (e.find(kNames[a]) != std::string::npos) dot = kActor[a];
        }
        DrawCircleV({x + 21, 553.0f + i * 20}, 7, kDark);
        DrawCircleV({x + 21, 553.0f + i * 20}, 5, dot);
        text(fit(e, 466, 16), x + 34, 545 + i * 20.0f, 16, e.find("blocked") != std::string::npos ? kRed : kDark);
    }

    // status line, like the chat input box
    box({x + 6, 698, 504, 32}, kOrange);
    box({x + 10, 702, 496, 24}, kWhite);
    text(fit(s.message().text, 480, 16), x + 18, 706, 16, toneColor(s.message().tone));
}

// ---------------------------------------------------------------- warm-up
void drawWarmup(UiState& ui) {
    const float T = 100;
    window({18, 18, 648, 720}, "warm-up: 5x5 practice grid", kViolet);
    Vector2 o = boardCorner(5, 5, T);
    for (int r = 0; r < 5; ++r) {
        for (int c = 0; c < 5; ++c) {
            bool sel = r == ui.warmRow && c == ui.warmCol;
            box({o.x + c * T, o.y + r * T, T, T}, sel ? kOrange : kWhite);
        }
    }
    window({kPanelX - 8, 18, 534, 230}, "practice", kOrange);
    text(TextFormat("Tick %d", ui.warmTick), kPanelX + 6, 64, 30, kDark);
    text(ui.warmRow < 0 ? "No tile selected" : TextFormat("Selected row %d, col %d", ui.warmRow, ui.warmCol),
         kPanelX + 6, 106, 20, kViolet);
    if (button({kPanelX + 6, 140, 120, 38}, "> Run", !ui.warmRun)) ui.warmRun = true;
    if (button({kPanelX + 134, 140, 120, 38}, "|| Pause", ui.warmRun)) ui.warmRun = false;
    if (button({kPanelX + 262, 140, 120, 38}, ">| Step", !ui.warmRun)) ++ui.warmTick;
    if (button({kPanelX + 6, 192, 180, 36}, "Back to game")) ui.warmup = false;
    int r, c;
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && pixelToCell(GetMousePosition(), 5, 5, T, r, c)) {
        ui.warmRow = r;
        ui.warmCol = c;
    }
}

} // namespace gui
