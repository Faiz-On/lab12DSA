#include "game_session.hpp"

#include <cstdio>

namespace relay {

GameSession::GameSession() : fixedLevel_(trainingLevel()), level_(fixedLevel_) {
    planner_.setLevel(level_);
    refreshSimulation();
    say("Click a robot, then click a tile to plan a route");
}

// ---------------------------------------------------------------- helpers
void GameSession::say(const std::string& text, Tone tone) { message_ = {text, tone}; }

void GameSession::refreshSimulation() { sim_.start(level_, planner_.plans()); }

void GameSession::loadLevel(const Level& level, const std::string& name, bool generated) {
    level_ = level;
    planner_.setLevel(level);   // switching levels clears the old plans
    selected_ = -1;
    mode_ = Mode::Planning;
    acc_ = 0;
    mapName_ = name;
    generated_ = generated;
    refreshSimulation();
}

int GameSession::robotAt(Cell c) const {
    for (int a = 0; a < actorCount; ++a) {
        if (sim_.position(a) == c) return a;
    }
    return -1;
}

std::optional<Cell> GameSession::takeRejectedCell() {
    std::optional<Cell> c = rejected_;
    rejected_.reset();
    return c;
}

// ---------------------------------------------------------------- playback
void GameSession::doTick() {
    ReplayResult r = sim_.stepTick();
    for (const auto& e : sim_.tickEvents()) std::printf("  %s\n", e.c_str());
    std::printf("%s\n", sim_.traceLine().c_str());
    std::fflush(stdout);
    if (r != ReplayResult::Running) mode_ = Mode::Finished;
}

void GameSession::beginRunIfPlanning() {
    if (mode_ == Mode::Planning) {
        refreshSimulation();    // copy plans into fresh FIFO queues
        std::printf("--- run start (%s) ---\n", mapName_.c_str());
    }
}

void GameSession::run() {
    if (mode_ == Mode::Planning) beginRunIfPlanning();
    if (mode_ == Mode::Planning || mode_ == Mode::Paused) mode_ = Mode::Running;
}

void GameSession::pause() {
    if (mode_ == Mode::Running) mode_ = Mode::Paused;
}

void GameSession::step() {
    if (mode_ != Mode::Planning && mode_ != Mode::Paused) return;
    beginRunIfPlanning();
    mode_ = Mode::Paused;
    doTick();
}

void GameSession::reset() {
    mode_ = Mode::Planning;
    acc_ = 0;
    refreshSimulation();        // initial state, queues rebuilt, plans preserved
    say("Reset: back to planning");
}

void GameSession::update(float seconds) {
    if (mode_ != Mode::Running) return;
    acc_ += seconds;
    while (acc_ >= kTickSeconds && mode_ == Mode::Running) {
        acc_ -= kTickSeconds;
        doTick();
    }
}

// ---------------------------------------------------------------- planning
void GameSession::selectRobot(int actor) {
    selected_ = actor;
    say(std::string("Selected ") + actorName(actor));
}

void GameSession::planDestination(Cell dest) {
    if (selected_ < 0) { say("Select a robot first", Tone::Bad); return; }
    std::string msg;
    if (planner_.addDestination(selected_, dest, msg)) {
        say(msg, Tone::Good);
        refreshSimulation();
    } else {
        say(msg, Tone::Bad);
        rejected_ = dest;
    }
}

void GameSession::clickCell(Cell c, bool rightClick) {
    int robot = robotAt(c);
    if (!rightClick && robot >= 0 && robot != selected_) {   // a robot's own tile = select it
        selectRobot(robot);
        return;
    }
    if (mode_ != Mode::Planning) { say("Press Reset to edit plans", Tone::Bad); return; }
    planDestination(c);
}

void GameSession::addWait() {
    if (!canEditPlans()) return;
    planner_.addWait(selected_);
    refreshSimulation();
    say("Wait appended (one idle tick)");
}

void GameSession::clearPlan() {
    if (!canEditPlans()) return;
    planner_.clear(selected_);
    refreshSimulation();
    say(std::string(actorName(selected_)) + " plan cleared");
}

// ---------------------------------------------------------------- levels
void GameSession::loadFixed() {
    loadLevel(fixedLevel_, "Fixed training map", false);
    genMessage_.clear();
    say("Fixed training map loaded");
}

void GameSession::generate(unsigned seed) {
    gen_ = generateLevel(seed, 100, forceReject_);
    genMessage_ = gen_.message;
    if (gen_.ok) {
        loadLevel(gen_.level, "Generated 7x7 (seed " + std::to_string(seed) + ", attempt " +
                                  std::to_string(gen_.attempt) + ")", true);
        std::printf("Seed %u accepted on attempt %d (delivery tick %d)\n", seed, gen_.attempt, gen_.deliveryTick);
        say(gen_.message, Tone::Good);
    } else {
        loadLevel(fixedLevel_, "Fixed training map", false);   // 100 attempts used: fall back
        std::printf("%s\n", gen_.message.c_str());
        say(gen_.message, Tone::Bad);
    }
    std::fflush(stdout);
}

void GameSession::loadSolution() {
    if (!generated_ || mode_ != Mode::Planning) return;
    planner_.setPlans(gen_.solution);
    refreshSimulation();
    say("Winning replay loaded into the plans", Tone::Good);
}

} // namespace relay
