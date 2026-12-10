#include "relay_game.hpp"

#include <algorithm>
#include <cstdlib>
#include <sstream>

namespace relay {

namespace {
const int kDr[4] = {-1, 0, 1, 0};  // up, right, down, left
const int kDc[4] = {0, 1, 0, -1};

bool sameCell(Cell a, Cell b) { return a.row == b.row && a.col == b.col; }
}

const char* actorName(int actor) {
    static const char* names[] = {"Engineer", "Scout", "Runner"};
    return names[actor];
}

std::string cellName(Cell c) {
    return std::string(1, static_cast<char>('A' + c.col)) + std::to_string(c.row + 1);
}

int rowsOf(const Level& level) { return static_cast<int>(level.terrain.size()); }
int colsOf(const Level& level) { return level.terrain.empty() ? 0 : static_cast<int>(level.terrain[0].size()); }

bool inBounds(const Level& level, Cell c) {
    return c.row >= 0 && c.row < rowsOf(level) && c.col >= 0 && c.col < colsOf(level);
}

bool isWall(const Level& level, Cell c) {
    return !inBounds(level, c) || level.terrain[c.row][c.col] == '#';
}

Cell startOf(const Level& level, int actor) {
    return actor == Engineer ? level.engineer : actor == Scout ? level.scout : level.runner;
}

std::vector<Plans::Command>& planOf(Plans& p, int actor) {
    return actor == Engineer ? p.engineer : actor == Scout ? p.scout : p.runner;
}
const std::vector<Plans::Command>& planOf(const Plans& p, int actor) {
    return actor == Engineer ? p.engineer : actor == Scout ? p.scout : p.runner;
}

// ---------------------------------------------------------------------- BFS
namespace {
struct BfsResult {
    std::vector<int> parent;   // index of parent, -1 for none
    std::vector<char> seen;
    std::vector<Cell> order;
};

BfsResult bfs(const Level& level, Cell start, std::optional<Cell> blocked) {
    const int R = rowsOf(level), C = colsOf(level);
    BfsResult out;
    out.parent.assign(R * C, -1);
    out.seen.assign(R * C, 0);
    if (isWall(level, start) || (blocked && sameCell(*blocked, start))) return out;
    std::deque<Cell> q;
    q.push_back(start);
    out.seen[start.row * C + start.col] = 1;   // visited when enqueued
    while (!q.empty()) {
        Cell cur = q.front();
        q.pop_front();
        out.order.push_back(cur);
        for (int d = 0; d < 4; ++d) {
            Cell nb{cur.row + kDr[d], cur.col + kDc[d]};
            if (isWall(level, nb)) continue;
            if (blocked && sameCell(*blocked, nb)) continue;
            int idx = nb.row * C + nb.col;
            if (out.seen[idx]) continue;
            out.seen[idx] = 1;
            out.parent[idx] = cur.row * C + cur.col;
            q.push_back(nb);
        }
    }
    return out;
}
}

std::optional<std::vector<Cell>> findPath(
    const Level& level, Cell start, Cell goal, std::optional<Cell> blocked) {
    if (isWall(level, start) || isWall(level, goal)) return std::nullopt;
    BfsResult r = bfs(level, start, blocked);
    const int C = colsOf(level);
    if (!r.seen[goal.row * C + goal.col]) return std::nullopt;
    std::vector<Cell> route;
    for (int idx = goal.row * C + goal.col; idx != start.row * C + start.col; idx = r.parent[idx]) {
        route.push_back({idx / C, idx % C});
    }
    std::reverse(route.begin(), route.end());
    return route;
}

std::vector<Cell> reachableCells(const Level& level, Cell start, std::optional<Cell> blocked) {
    return bfs(level, start, blocked).order;
}

// ------------------------------------------------------------------ Planner
void Planner::setLevel(const Level& level) {
    level_ = level;
    plans_ = Plans{};
}

Cell Planner::endpoint(int actor) const {
    const auto& plan = planOf(plans_, actor);
    for (auto it = plan.rbegin(); it != plan.rend(); ++it) {
        if (*it) return **it;
    }
    return startOf(level_, actor);
}

bool Planner::addDestination(int actor, Cell dest, std::string& message) {
    if (!inBounds(level_, dest)) { message = "Rejected: destination is out of bounds"; return false; }
    if (isWall(level_, dest)) { message = "Rejected: " + cellName(dest) + " is a wall"; return false; }
    Cell from = endpoint(actor);
    auto path = findPath(level_, from, dest);   // gate and occupants ignored while planning
    if (!path) { message = "Rejected: " + cellName(dest) + " is unreachable"; return false; }
    for (Cell c : *path) planOf(plans_, actor).push_back(c);
    message = path->empty() ? "Already at " + cellName(dest) + " (0 moves added)"
                            : std::string(actorName(actor)) + ": +" + std::to_string(path->size()) +
                              " moves to " + cellName(dest);
    return true;
}

void Planner::addWait(int actor) { planOf(plans_, actor).push_back(std::nullopt); }
void Planner::clear(int actor) { planOf(plans_, actor).clear(); }
void Planner::clearAll() { plans_ = Plans{}; }

std::vector<Cell> Planner::routeCells(int actor) const {
    std::vector<Cell> cells{startOf(level_, actor)};
    for (const auto& c : planOf(plans_, actor)) {
        if (c) cells.push_back(*c);
    }
    return cells;
}

// --------------------------------------------------------------- Simulation
void Simulation::start(const Level& level, const Plans& plans) {
    level_ = level;
    original_ = plans;
    for (int a = 0; a < actorCount; ++a) {
        pos_[a] = startOf(level_, a);
        queue_[a].assign(planOf(plans, a).begin(), planOf(plans, a).end());
        block_[a] = BlockInfo{};
    }
    cart_ = level_.cartParking;
    cartFrozen_ = false;
    carrying_ = false;
    tick_ = 0;
    result_ = ReplayResult::Running;
    events_.clear();
    tickEvents_.clear();
}

void Simulation::reset() { start(level_, original_); }

std::string Simulation::nextCommand(int actor) const {
    if (queue_[actor].empty()) return "-";
    const auto& c = queue_[actor].front();
    return c ? cellName(*c) : "Wait";
}

void Simulation::log(int actor, const std::string& what) {
    if (!logging_) return;
    std::string who = actor >= 0 ? std::string(actorName(actor)) + " at " + cellName(pos_[actor])
                                 : "Cart at " + cellName(cart_);
    std::string line = "Tick " + std::to_string(tick_) + " | " + who + " | " + what;
    events_.push_back(line);
    tickEvents_.push_back(line);
}

std::string Simulation::blockReason(int actor, Cell dest) const {
    if (!inBounds(level_, dest)) return "out of bounds";
    if (isWall(level_, dest)) return "wall";
    Cell p = pos_[actor];
    if (std::abs(p.row - dest.row) + std::abs(p.col - dest.col) != 1) return "non-adjacent destination";
    if (sameCell(dest, level_.gate) && !gateOpen()) return "closed gate";
    for (int o = 0; o < actorCount; ++o) {
        if (o != actor && sameCell(pos_[o], dest)) return std::string("occupied by ") + actorName(o);
    }
    if (sameCell(cart_, dest)) return "occupied by cart";
    return "";
}

ReplayResult Simulation::step() {
    if (result_ != ReplayResult::Running) return result_;
    ++tick_;
    tickEvents_.clear();
    for (int a = 0; a < actorCount; ++a) block_[a] = BlockInfo{};

    for (int a = 0; a < actorCount; ++a) {
        if (queue_[a].empty()) continue;                 // stays on the tile
        Plans::Command cmd = queue_[a].front();
        if (!cmd) {
            queue_[a].pop_front();
            log(a, "waits");
            continue;
        }
        Cell dest = *cmd;
        std::string reason = blockReason(a, dest);
        if (!reason.empty()) {
            block_[a] = {true, dest, reason};
            log(a, cellName(dest) + " blocked by " + reason + " | Move retained");
            continue;
        }
        const bool wasOnPlate = a == Engineer && sameCell(pos_[a], level_.plate);
        pos_[a] = dest;
        queue_[a].pop_front();
        std::string what = "moves to " + cellName(dest);
        if (a == Engineer && sameCell(dest, level_.plate)) what += " | gate opens";
        if (wasOnPlate) what += " | gate closes";
        if (a == Scout && sameCell(dest, level_.switchTile) && !cartFrozen_) {
            cartFrozen_ = true;
            what += " | cart frozen at " + cellName(cart_);
        }
        if (a == Runner && sameCell(dest, level_.core) && !carrying_) {
            carrying_ = true;
            what += " | collects core";
        }
        if (a == Runner && carrying_ && sameCell(dest, level_.exit)) {
            what += " | delivers core";
            log(a, what);
            result_ = ReplayResult::Delivered;
            return result_;
        }
        log(a, what);
    }

    if (!cartFrozen_) {
        Cell target = sameCell(cart_, level_.cartParking) ? level_.exit : level_.cartParking;
        bool occupied = false;
        for (int o = 0; o < actorCount; ++o) occupied = occupied || sameCell(pos_[o], target);
        if (occupied) {
            log(-1, cellName(target) + " occupied | cart stays");
        } else {
            Cell from = cart_;
            cart_ = target;
            log(-1, "moves from " + cellName(from));
        }
    }

    if (tick_ >= tickLimit) {
        result_ = ReplayResult::Failed;
        log(-1, "time limit reached | Failed");
    }
    return result_;
}

std::string Simulation::traceLine() const {
    std::ostringstream os;
    os << "Tick " << tick_ << " | E=" << cellName(pos_[Engineer]) << " S=" << cellName(pos_[Scout])
       << " R=" << cellName(pos_[Runner]) << " cart=" << cellName(cart_)
       << (cartFrozen_ ? "(frozen)" : "(moving)") << " | gate=" << (gateOpen() ? "open" : "closed")
       << " core=" << (carrying_ ? "carried" : "on floor") << " | next E:" << nextCommand(Engineer)
       << " S:" << nextCommand(Scout) << " R:" << nextCommand(Runner) << " | "
       << (result_ == ReplayResult::Running ? "Running"
           : result_ == ReplayResult::Delivered ? "Delivered" : "Failed");
    return os.str();
}

// --------------------------------------------------------------- Generation
Maze carveMaze(std::mt19937& rng) {
    Maze m;
    m.grid.assign(7, std::string(7, '#'));
    bool visited[7][7] = {};
    std::vector<Cell> stack;
    m.grid[1][1] = '.';
    visited[1][1] = true;
    m.roomsVisited = 1;
    stack.push_back({1, 1});
    while (!stack.empty()) {
        Cell top = stack.back();
        std::vector<Cell> cand;
        for (int d = 0; d < 4; ++d) {
            Cell nb{top.row + 2 * kDr[d], top.col + 2 * kDc[d]};
            if (nb.row < 1 || nb.row > 5 || nb.col < 1 || nb.col > 5) continue;
            if (!visited[nb.row][nb.col]) cand.push_back(nb);
        }
        if (cand.empty()) { stack.pop_back(); continue; }
        Cell pick = cand[rng() % cand.size()];
        m.grid[(top.row + pick.row) / 2][(top.col + pick.col) / 2] = '.';
        m.grid[pick.row][pick.col] = '.';
        visited[pick.row][pick.col] = true;
        ++m.roomsVisited;
        ++m.passages;
        stack.push_back(pick);
    }
    Level probe;
    probe.terrain = m.grid;
    m.floorReachable = static_cast<int>(reachableCells(probe, {1, 1}).size());
    return m;
}

GenResult generateLevel(unsigned seed, int maxAttempts, bool forceReject) {
    GenResult res;
    res.seed = seed;
    std::mt19937 rng(seed);   // one engine reused across all attempts
    int attempt = 0;
    auto note = [&](const std::string& s) {
        res.attemptLog.push_back("Attempt " + std::to_string(attempt) + ": " + s);
    };

    while (attempt < maxAttempts) {
        ++attempt;
        Maze maze = carveMaze(rng);
        if (!maze.valid()) { note("maze failed verification"); continue; }

        Level lv;
        lv.terrain = maze.grid;
        std::vector<Cell> rooms;
        for (int r = 1; r <= 5; r += 2)
            for (int c = 1; c <= 5; c += 2) rooms.push_back({r, c});
        Cell start = rooms[rng() % rooms.size()];

        // Farthest floor tile by BFS distance; ties: smallest row, then column.
        std::vector<Cell> all = reachableCells(lv, start);
        Cell far = start;
        int farDist = -1;
        for (Cell c : all) {
            int dist = static_cast<int>(findPath(lv, start, c)->size());
            if (dist > farDist || (dist == farDist && (c.row < far.row || (c.row == far.row && c.col < far.col)))) {
                far = c;
                farDist = dist;
            }
        }
        std::vector<Cell> route{start};
        const std::vector<Cell> toFar = *findPath(lv, start, far);
        route.insert(route.end(), toFar.begin(), toFar.end());
        if (route.size() < 3) { note("route too short"); continue; }
        lv.cartParking = route.back();
        route.pop_back();
        lv.exit = route.back();
        const int L = static_cast<int>(route.size()) - 1;
        if (L < 4) { note("route shorter than four moves (L=" + std::to_string(L) + ")"); continue; }
        lv.gate = route[L / 2];
        lv.core = route[L / 2 + 1];
        lv.runner = start;

        std::vector<Cell> reach = reachableCells(lv, start, lv.gate);
        if (std::find(reach.begin(), reach.end(), lv.core) != reach.end()) {
            note("core still reachable with gate blocked");
            continue;
        }

        // Placements are tried in the helper's fixed order; the first winning replay is kept.
        int tried = 0;
        bool exhausted = false;
        for (const SupportPlacement& p : supportPlacements(reach, route)) {
            auto toPlate = findPath(lv, p.engineer, p.plate, lv.gate);
            auto toSwitch = findPath(lv, p.scout, p.switchTile, lv.gate);
            if (!toPlate || !toSwitch) continue;      // missing route: skip placement
            if (forceReject) break;                   // test hook: reject every replay
            if (tried > 0) {                          // first trial shares the maze's attempt
                if (attempt >= maxAttempts) { exhausted = true; break; }
                ++attempt;
            }
            ++tried;

            Level trial = lv;
            trial.engineer = p.engineer;
            trial.plate = p.plate;
            trial.scout = p.scout;
            trial.switchTile = p.switchTile;
            Plans direct;
            for (Cell c : *toPlate) direct.engineer.push_back(c);
            for (Cell c : *toSwitch) direct.scout.push_back(c);
            for (size_t i = 1; i < route.size(); ++i) direct.runner.push_back(route[i]);

            Simulation sim;
            sim.setLogging(false);
            ReplayHooks hooks{
                [&](const Level& l, const Plans& pl) { sim.start(l, pl); },
                [&]() { return sim.step(); }};
            auto win = validateReplay(trial, direct, hooks);
            if (win) {
                res.ok = true;
                res.attempt = attempt;
                res.level = trial;
                res.solution = win->plans;
                res.deliveryTick = win->deliveryTick;
                res.maze = maze;
                note("accepted after " + std::to_string(tried) + " placement(s), delivery on tick " +
                     std::to_string(win->deliveryTick));
                res.message = "Generated seed " + std::to_string(seed) + ", accepted attempt " +
                              std::to_string(attempt);
                return res;
            }
        }
        note(forceReject ? "forced rejection" : "all " + std::to_string(tried) + " placements rejected");
        if (exhausted) break;
    }
    res.attempt = attempt;
    res.message = "Generation failed after " + std::to_string(res.attempt) +
                  " attempts (seed " + std::to_string(seed) + "). Fixed map still available.";
    return res;
}

} // namespace relay
