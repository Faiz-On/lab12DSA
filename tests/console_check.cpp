// Console checks for Tasks 1-6. No raylib needed.
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <string>

#include "relay_game.hpp"

using namespace relay;

static int failures = 0;
#define CHECK(cond, label)                                                   \
    do {                                                                     \
        bool ok_ = (cond);                                                   \
        std::printf("  [%s] %s\n", ok_ ? "PASS" : "FAIL", label);            \
        if (!ok_) ++failures;                                                \
    } while (0)

struct RunInfo {
    ReplayResult result;
    int tick;
    int firstBlockTick = 0;
    std::string firstBlockFront;
    std::vector<std::string> trace;
};

static RunInfo run(const Level& lv, const Plans& plans, bool print) {
    Simulation sim;
    sim.start(lv, plans);
    RunInfo info{ReplayResult::Running, 0};
    while (sim.result() == ReplayResult::Running) {
        sim.step();
        info.trace.push_back(sim.traceLine());
        for (int a = 0; a < actorCount; ++a) {
            if (sim.lastBlock(a).blocked && !info.firstBlockTick) {
                info.firstBlockTick = sim.tick();
                info.firstBlockFront = std::string(actorName(a)) + " front=" + sim.nextCommand(a);
            }
        }
        if (print) {
            for (const auto& e : sim.tickEvents()) std::printf("    %s\n", e.c_str());
            std::printf("  %s\n", sim.traceLine().c_str());
        }
    }
    info.result = sim.result();
    info.tick = sim.tick();
    return info;
}

static Plans withEngineerWaits(int waits) {
    Plans p = trainingPlan();
    p.engineer = {Cell{1, 1}};
    for (int i = 0; i < waits; ++i) p.engineer.push_back(std::nullopt);
    p.engineer.push_back(Cell{1, 0});
    return p;
}

static bool sameLayout(const GenResult& a, const GenResult& b) {
    return a.ok == b.ok && a.attempt == b.attempt && a.level.terrain == b.level.terrain &&
           a.level.engineer == b.level.engineer && a.level.scout == b.level.scout &&
           a.level.runner == b.level.runner && a.level.plate == b.level.plate &&
           a.level.gate == b.level.gate && a.level.switchTile == b.level.switchTile &&
           a.level.core == b.level.core && a.level.exit == b.level.exit &&
           a.level.cartParking == b.level.cartParking;
}

int main(int argc, char** argv) {
    const Level lv = trainingLevel();

    std::puts("Task 1: BFS");
    auto path = findPath(lv, {2, 0}, {2, 4});
    const bool routeOk = path && path->size() == 4 && (*path)[0] == Cell{2, 1} && (*path)[1] == Cell{2, 2} &&
                         (*path)[2] == Cell{2, 3} && (*path)[3] == Cell{2, 4};
    CHECK(routeOk, "A3 -> E3 = B3,C3,D3,E3 through the closed gate");
    auto self = findPath(lv, Cell{2, 0}, Cell{2, 0});
    CHECK(self && self->empty(), "current endpoint adds zero moves");
    CHECK(!findPath(lv, Cell{2, 0}, Cell{1, 2}), "wall C2 rejected");
    CHECK(!findPath(lv, Cell{2, 0}, Cell{9, 9}), "out of bounds rejected");

    std::puts("Task 4: successful plan (B2, Wait, Wait, A2 / B4 / B3,C3,D3,E3)");
    RunInfo ok = run(lv, trainingPlan(), true);
    CHECK(ok.result == ReplayResult::Delivered && ok.tick == 4, "delivered on tick 4");

    std::puts("Repair: remove both Engineer waits");
    RunInfo bad = run(lv, withEngineerWaits(0), true);
    CHECK(bad.firstBlockTick == 2 && bad.firstBlockFront == "Runner front=C3", "first block tick 2, Runner queue front C3");
    CHECK(bad.result == ReplayResult::Failed && bad.tick == tickLimit, "fails at tick 12");
    std::puts("Repair: one Engineer wait");
    RunInfo one = run(lv, withEngineerWaits(1), true);
    CHECK(one.result == ReplayResult::Delivered && one.tick == 4, "one wait succeeds (minimum), tick 4");

    std::puts("Additional checks");
    Plans p = trainingPlan();
    p.scout.clear();
    RunInfo a = run(lv, p, false);
    CHECK(a.result == ReplayResult::Delivered && a.tick == 5, "clear Scout plan: Runner wins on tick 5");
    p = trainingPlan();
    p.scout.insert(p.scout.begin(), std::nullopt);
    a = run(lv, p, false);
    CHECK(a.result == ReplayResult::Failed, "Scout delayed one tick: cart frozen on E3, mission fails");
    Planner planner;
    planner.setLevel(lv);
    planner.setPlans(trainingPlan());
    std::string msg;
    size_t before = planner.plans().runner.size();
    bool added = planner.addDestination(Runner, Cell{1, 2}, msg);
    CHECK(!added && planner.plans().runner.size() == before, "waypoint C2 rejected, plan intact");
    RunInfo r1 = run(lv, trainingPlan(), false), r2 = run(lv, trainingPlan(), false);
    CHECK(r1.trace == r2.trace && r1.result == r2.result, "reset and repeat: identical events and outcome");
    Simulation sim;
    sim.start(lv, trainingPlan());
    sim.step();
    sim.step();
    sim.reset();
    CHECK(sim.tick() == 0 && sim.position(Runner) == lv.runner && sim.events().empty(), "Reset restores tick 0 and clears history");

    std::puts("Task 5: maze");
    {
        std::mt19937 rng(7);
        Maze m = carveMaze(rng);
        for (const auto& row : m.grid) std::printf("    %s\n", row.c_str());
        std::printf("    rooms=%d passages=%d floor=%d\n", m.roomsVisited, m.passages, m.floorReachable);
        CHECK(m.valid(), "9 rooms, 8 passages, 17 reachable floor tiles");
    }
    bool allValid = true;
    for (unsigned s = 0; s < 500; ++s) {
        std::mt19937 rng(s);
        allValid = allValid && carveMaze(rng).valid();
    }
    CHECK(allValid, "500 seeds all verify");

    std::puts("Task 6: generation");
    GenResult g1 = generateLevel(12345), g2 = generateLevel(12345);
    std::printf("  seed=%u accepted attempt=%d delivery tick=%d\n", g1.seed, g1.attempt, g1.deliveryTick);
    for (const auto& row : g1.level.terrain) std::printf("    %s\n", row.c_str());
    CHECK(g1.ok, "seed 12345 generates a winning board");
    CHECK(sameLayout(g1, g2), "same seed -> identical layout");
    CHECK(g1.ok && run(g1.level, g1.solution, false).result == ReplayResult::Delivered, "winning replay re-runs to Delivered");
    GenResult f = generateLevel(12345, 100, true);
    std::printf("  forced rejection: %s\n", f.message.c_str());
    CHECK(!f.ok && f.attempt == 100, "forced rejection exhausts 100 attempts and reports failure");

    int okCount = 0, tot = 1000, maxAttempt = 0;
    long sumAttempt = 0;
    for (int s = 1; s <= tot; ++s) {
        GenResult g = generateLevel(s);
        if (g.ok) { ++okCount; sumAttempt += g.attempt; maxAttempt = std::max(maxAttempt, g.attempt); }
    }
    std::printf("  seeds 1..%d: %d accepted, mean attempt %.2f, max attempt %d\n", tot, okCount,
                okCount ? double(sumAttempt) / okCount : 0.0, maxAttempt);
    CHECK(okCount > tot * 9 / 10, "over 90% of seeds generate within 100 attempts");

    if (argc > 1) {
        GenResult g = generateLevel(static_cast<unsigned>(std::atoi(argv[1])));
        std::printf("Seed %u: %s\n", g.seed, g.message.c_str());
        for (const auto& l : g.attemptLog) std::printf("  %s\n", l.c_str());
        if (g.ok) run(g.level, g.solution, true);
    }

    std::printf("\n%s (%d failure%s)\n", failures ? "SOME CHECKS FAILED" : "ALL CHECKS PASSED", failures,
                failures == 1 ? "" : "s");
    return failures ? 1 : 0;
}
