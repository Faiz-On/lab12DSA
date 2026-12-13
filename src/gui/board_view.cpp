#include "gui/board_view.hpp"

#include <algorithm>
#include <string>

#include "gui/widgets.hpp"

using namespace relay;

namespace gui {

// ---------------------------------------------------------------- geometry
float tileSize(const Level& level) {
    float t = std::min(kBoardMax / rowsOf(level), kBoardMax / colsOf(level));
    return static_cast<float>(static_cast<int>(std::min(t, 120.0f)));
}

Vector2 boardCorner(int rows, int cols, float tile) {
    return {kBoardX + (kBoardMax - cols * tile) / 2, kBoardY + (kBoardMax - rows * tile) / 2};
}

Rectangle tileRect(const Level& level, Cell cell) {
    float t = tileSize(level);
    Vector2 o = boardCorner(rowsOf(level), colsOf(level), t);
    return {o.x + cell.col * t, o.y + cell.row * t, t, t};
}

bool pixelToCell(Vector2 mouse, int rows, int cols, float tile, int& row, int& col) {
    Vector2 o = boardCorner(rows, cols, tile);
    if (!CheckCollisionPointRec(mouse, {o.x, o.y, cols * tile, rows * tile})) return false;
    col = static_cast<int>((mouse.x - o.x) / tile);
    row = static_cast<int>((mouse.y - o.y) / tile);
    return row >= 0 && row < rows && col >= 0 && col < cols;
}

// ---------------------------------------------------------------- drawing
namespace {

void drawHeader(const GameSession& s) {
    const Simulation& sim = s.sim();
    text(TextFormat("Tick %d/%d", sim.tick(), tickLimit), 34, 62, 20, kDark);
    for (int i = 0; i < tickLimit; ++i) {
        box({160.0f + i * 22, 60, 19, 26}, i < sim.tick() ? kMagenta : kWhite, 7);   // one block per tick
    }
    const char* outcome = sim.result() == ReplayResult::Delivered ? "DELIVERED"
                          : sim.result() == ReplayResult::Failed  ? "FAILED"
                          : s.mode() == Mode::Planning            ? "PLANNING"
                          : s.mode() == Mode::Paused              ? "PAUSED"
                                                                  : "RUNNING";
    box({510, 58, 140, 28}, kOrange);
    textCenter(outcome, 580, 72, 20, kDark);
    text(fit(s.mapName(), 610, 16), 34, 94, 16, kViolet);
}

// label shown in a tile's top-left corner, or nullptr
const char* tileTag(const GameSession& s, Cell cell) {
    const Level& lv = s.level();
    if (lv.terrain[cell.row][cell.col] == '#') return nullptr;
    if (cell == lv.gate) return s.sim().gateOpen() ? "OPEN" : "GATE";
    if (cell == lv.cartParking) return "PARK";
    if (cell == lv.exit) return "EXIT";
    if (cell == lv.switchTile) return "SWITCH";
    if (cell == lv.plate) return "PLATE";
    return nullptr;
}

// drawn after the robots so a sprite never hides a label
void drawTags(const GameSession& s, float T, int fs) {
    const Level& lv = s.level();
    for (int r = 0; r < rowsOf(lv); ++r) {
        for (int c = 0; c < colsOf(lv); ++c) {
            const char* tag = tileTag(s, Cell{r, c});
            if (!tag) continue;
            Rectangle tr = tileRect(lv, Cell{r, c});
            text(tag, tr.x + 9, tr.y + 13, fs == 20 ? 16 : 10, kDark, true);
        }
    }
}

void drawTiles(const GameSession& s, float T, int fs) {
    const Level& lv = s.level();
    const Simulation& sim = s.sim();
    for (int r = 0; r < rowsOf(lv); ++r) {
        for (int c = 0; c < colsOf(lv); ++c) {
            Cell cell{r, c};
            Rectangle tr = tileRect(lv, cell);
            Rectangle in{tr.x + 1, tr.y + 1, T - 2, T - 2};
            const bool wall = lv.terrain[r][c] == '#';
            Color fill = kWhite;
            if (!wall) {
                if (cell == lv.plate) fill = kYellow;
                if (cell == lv.switchTile) fill = kPink;
                if (cell == lv.exit) fill = kMint;
                if (cell == lv.gate) fill = sim.gateOpen() ? kMint : kPink;
            }
            if (wall) wallTile(in);
            else floorTile(in, fill);
            if (!wall && cell == lv.gate && !sim.gateOpen()) {
                for (int k = 1; k < 4; ++k) box({tr.x + T * k / 4 - 6, tr.y + 32, 12, T - 52}, kRed, 6);   // bars
            }
            text(cellName(cell), tr.x + 9, tr.y + T - 22, 10, wall ? kWhite : kGray, true);
        }
    }
}

void drawRoutes(const GameSession& s, float T) {
    const Level& lv = s.level();
    for (int a = 0; a < actorCount; ++a) {
        Rectangle start = tileRect(lv, s.sim().position(a));
        Vector2 prev{start.x + T / 2 + (a - 1) * 6, start.y + T / 2 + (a - 1) * 6};
        const bool sel = s.selected() == a;
        for (const auto& cmd : s.sim().queue(a)) {
            if (!cmd) continue;      // a Wait has no tile
            Rectangle tr = tileRect(lv, *cmd);
            Vector2 next{tr.x + T / 2 + (a - 1) * 6, tr.y + T / 2 + (a - 1) * 6};
            DrawLineEx(prev, next, sel ? 8.0f : 4.0f, kActor[a]);
            DrawCircleV(prev, sel ? 4.0f : 2.0f, kActor[a]);
            DrawCircleV(next, 8, kDark);
            DrawCircleV(next, 5.5f, kActor[a]);
            prev = next;
        }
    }
}

void drawCore(const GameSession& s, float T, int fs) {
    if (s.sim().carryingCore()) return;
    Rectangle tr = tileRect(s.level(), s.level().core);
    Vector2 c{tr.x + T / 2, tr.y + T / 2};
    DrawCircleV(c, T * 0.22f, kDark);                                  // drawn like a disk
    DrawCircleV(c, T * 0.19f, kOrange);
    DrawCircleSector(c, T * 0.19f, 200, 250, 12, Fade(kWhite, 0.7f));   // shine
    DrawCircleSector(c, T * 0.19f, 20, 70, 12, Fade(kWhite, 0.7f));
    DrawCircleV(c, T * 0.075f, kDark);
    DrawCircleV(c, T * 0.05f, kWhite);
    textCenter("CORE", c.x, c.y + T * 0.32f, fs, kDark);
}

void drawCart(const GameSession& s, float T, int fs) {
    const bool frozen = s.sim().cartFrozen();
    Rectangle tr = tileRect(s.level(), s.sim().cart());
    Rectangle body{tr.x + T * 0.12f, tr.y + T * 0.3f, T * 0.76f, T * 0.36f};
    for (float wx : {body.x + 16, body.x + body.width - 16}) {          // two wheels
        DrawCircleV({wx, body.y + body.height}, T * 0.09f, kDark);
        DrawCircleV({wx, body.y + body.height}, T * 0.035f, kLilac);
    }
    box(body, frozen ? kGridLine : kViolet, 10);
    shine(body);
    textCenter(frozen ? "FROZEN" : "CART", body.x + body.width / 2, body.y + body.height / 2, fs,
               frozen ? kDark : kWhite);
}

void drawRobots(const GameSession& s, float T) {
    for (int a = 0; a < actorCount; ++a) {
        Rectangle tr = tileRect(s.level(), s.sim().position(a));
        const float cy = tr.y + T * (hasSprite(a) ? 0.5f : 0.59f);   // drawn robots sit lower: room for the antenna
        robotIcon(tr.x + T / 2, cy, T * (T >= 100 ? 0.6f : 0.5f), a, s.selected() == a);
        if (a == Runner && s.sim().carryingCore()) {
            DrawCircleV({tr.x + T * 0.8f, tr.y + T * 0.2f}, T * 0.13f, kDark);
            DrawCircleV({tr.x + T * 0.8f, tr.y + T * 0.2f}, T * 0.1f, kYellow);
        }
    }
}

void drawProblems(const GameSession& s, const UiState& ui) {
    std::string blockedText;
    for (int a = 0; a < actorCount; ++a) {
        const BlockInfo& b = s.sim().lastBlock(a);
        if (!b.blocked) continue;
        DrawRectangleRoundedLinesEx(tileRect(s.level(), b.target), 0.2f, 8, 5, kRed);
        blockedText += std::string(actorName(a)) + " -> " + cellName(b.target) + " blocked: " + b.reason + ".  ";
    }
    if (ui.rejectTimer > 0) DrawRectangleRoundedLinesEx(tileRect(s.level(), ui.rejectCell), 0.2f, 8, 5, kRed);
    if (!blockedText.empty()) text(fit(blockedText, 610, 16), 34, 718, 16, kRed);
}

void drawResultPopup(const GameSession& s) {
    if (s.mode() != Mode::Finished) return;
    bool win = s.sim().result() == ReplayResult::Delivered;
    window({152, 560, 380, 130}, "message", win ? kViolet : kRed);
    textCenter(win ? "MISSION DELIVERED!" : "MISSION FAILED", 342, 624, 30, win ? kViolet : kRed);
    textCenter(win ? TextFormat("on tick %d - press R to replay", s.sim().tick()) : "tick limit reached - press R",
               342, 664, 16, kDark);
}

} // namespace

void drawBoard(const GameSession& s, const UiState& ui) {
    const Level& lv = s.level();
    const float T = tileSize(lv);
    const int fs = T >= 100 ? 20 : 10;

    window({18, 18, 648, 720}, "core_relay.exe", kViolet);
    drawHeader(s);

    // dark base plate under the tiles
    Vector2 corner = boardCorner(rowsOf(lv), colsOf(lv), T);
    rounded({corner.x - 7, corner.y - 7, colsOf(lv) * T + 14, rowsOf(lv) * T + 14}, 16, kDark);

    drawTiles(s, T, fs);
    drawRoutes(s, T);
    drawCore(s, T, fs);
    drawCart(s, T, fs);
    drawRobots(s, T);
    drawTags(s, T, fs);
    drawProblems(s, ui);
    drawResultPopup(s);
}

} // namespace gui
