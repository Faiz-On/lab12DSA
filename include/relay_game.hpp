#pragma once

#include <deque>
#include <optional>
#include <random>
#include <string>
#include <vector>

#include "relay_support.hpp"

namespace relay {

enum Actor { Engineer = 0, Scout = 1, Runner = 2 };
inline constexpr int actorCount = 3;

const char* actorName(int actor);
std::string cellName(Cell c);              // {2,0} -> "A3"
int rowsOf(const Level& level);
int colsOf(const Level& level);
bool inBounds(const Level& level, Cell c);
bool isWall(const Level& level, Cell c);
Cell startOf(const Level& level, int actor);
std::vector<Plans::Command>& planOf(Plans& plans, int actor);
const std::vector<Plans::Command>& planOf(const Plans& plans, int actor);

// BFS, neighbours in order up, right, down, left. Route omits the start tile.
// nullopt: invalid or unreachable. Empty vector: start == goal.
std::optional<std::vector<Cell>> findPath(
    const Level& level, Cell start, Cell goal, std::optional<Cell> blocked = std::nullopt);
// Floor tiles reachable from start in BFS order (includes start).
std::vector<Cell> reachableCells(
    const Level& level, Cell start, std::optional<Cell> blocked = std::nullopt);

// ---------------------------------------------------------------- planning
class Planner {
public:
    void setLevel(const Level& level);          // clears all plans
    const Level& level() const { return level_; }
    const Plans& plans() const { return plans_; }
    void setPlans(const Plans& plans) { plans_ = plans; }
    Cell endpoint(int actor) const;             // last planned position
    bool addDestination(int actor, Cell dest, std::string& message);
    void addWait(int actor);
    void clear(int actor);
    void clearAll();
    // Tiles visited by the plan, start first; Waits repeat nothing.
    std::vector<Cell> routeCells(int actor) const;
private:
    Level level_{};
    Plans plans_;
};

// -------------------------------------------------------------- simulation
struct BlockInfo {
    bool blocked = false;
    Cell target{0, 0};
    std::string reason;
};

class Simulation {
public:
    void start(const Level& level, const Plans& plans);  // fresh state, tick 0
    void reset();                                         // restore initial state, rebuild queues
    ReplayResult step();                                  // one tick (stepTick)
    ReplayResult stepTick() { return step(); }
    void setLogging(bool on) { logging_ = on; }  // off for bulk trials

    const Level& level() const { return level_; }
    int tick() const { return tick_; }
    ReplayResult result() const { return result_; }
    Cell position(int actor) const { return pos_[actor]; }
    Cell cart() const { return cart_; }
    bool cartFrozen() const { return cartFrozen_; }
    bool gateOpen() const { return pos_[Engineer] == level_.plate; }
    bool carryingCore() const { return carrying_; }
    const std::deque<Plans::Command>& queue(int actor) const { return queue_[actor]; }
    const BlockInfo& lastBlock(int actor) const { return block_[actor]; }
    const std::vector<std::string>& events() const { return events_; }       // whole run
    const std::vector<std::string>& tickEvents() const { return tickEvents_; } // last tick
    std::string nextCommand(int actor) const;  // "B3", "Wait" or "-"
    std::string traceLine() const;             // state after the latest tick

private:
    std::string blockReason(int actor, Cell dest) const;
    void log(int actor, const std::string& what);

    Level level_{};
    Plans original_;
    Cell pos_[actorCount]{};
    Cell cart_{0, 0};
    bool cartFrozen_ = false, carrying_ = false, logging_ = true;
    std::deque<Plans::Command> queue_[actorCount];
    BlockInfo block_[actorCount];
    int tick_ = 0;
    ReplayResult result_ = ReplayResult::Running;
    std::vector<std::string> events_, tickEvents_;
};

// --------------------------------------------------------------- generation
struct Maze {
    std::vector<std::string> grid;
    int roomsVisited = 0, passages = 0, floorReachable = 0;
    bool valid() const { return roomsVisited == 9 && passages == 8 && floorReachable == 17; }
};
Maze carveMaze(std::mt19937& rng);  // iterative DFS on a 7x7 grid

struct GenResult {
    bool ok = false;
    unsigned seed = 0;
    int attempt = 0;          // accepted attempt, or attempts used on failure
    Level level;
    Plans solution;           // winning replay (includes Scout delay)
    int deliveryTick = 0;
    Maze maze;
    std::string message;
    std::vector<std::string> attemptLog;
};
// Up to maxAttempts total attempts. A rejected maze and every extra placement replay
// each cost one attempt; the first replay of a maze shares that maze's attempt.
// forceReject makes every replay validation fail to exercise the fallback.
GenResult generateLevel(unsigned seed, int maxAttempts = 100, bool forceReject = false);

} // namespace relay
