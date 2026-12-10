// Console checks for GameSession (the game logic behind the window). No raylib needed.
#include <cstdio>

#include "game_session.hpp"

using namespace relay;

static int failures = 0;
#define CHECK(cond, label)                                                   \
    do {                                                                     \
        bool ok_ = (cond);                                                   \
        std::printf("  [%s] %s\n", ok_ ? "PASS" : "FAIL", label);            \
        if (!ok_) ++failures;                                                \
    } while (0)

static void finishRun(GameSession& s) {
    for (int i = 0; i < tickLimit + 2 && s.mode() != Mode::Finished; ++i) s.step();
}

int main() {
    std::printf("GameSession: planning\n");
    {
        GameSession s;
        CHECK(s.mode() == Mode::Planning, "starts in planning mode");
        CHECK(s.selected() == -1, "nobody selected at the start");

        s.clickCell({3, 4}, false);   // no robot selected yet
        CHECK(s.message().tone == Tone::Bad, "planning without a robot is refused");

        s.selectRobot(Runner);
        CHECK(s.selected() == Runner, "selectRobot selects the Runner");
        s.clickCell({3, 4}, false);
        CHECK(s.sim().queue(Runner).size() > 0, "clicking a tile queues a BFS route");
        CHECK(s.message().tone == Tone::Good, "accepted route reports success");

        s.clickCell({0, 0}, false);   // wall in the corner of the fixed map
        CHECK(s.message().tone == Tone::Bad, "clicking a wall is rejected");
        CHECK(s.takeRejectedCell().has_value(), "rejected cell is reported once");
        CHECK(!s.takeRejectedCell().has_value(), "...and then cleared");

        std::size_t before = s.sim().queue(Runner).size();
        s.addWait();
        CHECK(s.sim().queue(Runner).size() == before + 1, "Wait adds one command");
        s.clearPlan();
        CHECK(s.sim().queue(Runner).empty(), "Clear Plan empties the queue");
    }

    std::printf("GameSession: playback\n");
    {
        GameSession s;
        s.selectRobot(Engineer);
        s.clickCell({1, 1}, false);   // plate
        s.step();
        CHECK(s.mode() == Mode::Paused, "Step leaves the game paused");
        CHECK(s.sim().tick() == 1, "Step advances one tick");

        s.clickCell({2, 2}, false);
        CHECK(s.message().tone == Tone::Bad, "plans are locked once a run has started");

        s.reset();
        CHECK(s.mode() == Mode::Planning && s.sim().tick() == 0, "Reset returns to tick 0");
        CHECK(s.sim().queue(Engineer).size() == 1, "Reset keeps the plans");

        s.run();
        s.update(GameSession::kTickSeconds * 2.01f);
        CHECK(s.sim().tick() == 2, "update() advances one tick per half second");
        s.pause();
        s.update(5);
        CHECK(s.sim().tick() == 2, "paused game does not advance");
    }

    std::printf("GameSession: levels\n");
    {
        GameSession s;
        s.generate(12345);
        CHECK(s.isGenerated(), "seed 12345 generates a level");
        CHECK(s.level().terrain.size() == 7, "generated level is 7x7");
        s.loadSolution();
        finishRun(s);
        CHECK(s.sim().result() == ReplayResult::Delivered, "loaded solution delivers the core");
        CHECK(s.mode() == Mode::Finished, "game ends in Finished mode");

        s.loadFixed();
        CHECK(!s.isGenerated() && s.mapName() == "Fixed training map", "Fixed map can be restored");

        s.setForceReject(true);
        s.generate(12345);
        CHECK(!s.isGenerated() && s.message().tone == Tone::Bad, "forced rejection falls back to the fixed map");
    }

    std::printf(failures == 0 ? "\nALL SESSION CHECKS PASSED\n" : "\n%d SESSION CHECK(S) FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
