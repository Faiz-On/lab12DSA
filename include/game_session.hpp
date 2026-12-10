#pragma once

#include <optional>
#include <string>

#include "relay_game.hpp"

namespace relay {

// GameSession holds everything the game needs to know while it is being played:
// the current level, the plans, the running simulation and the status message.
// It has NO graphics code, so the window (src/gui/) only has to call these
// functions and draw what the getters return. It can also be tested from the console.

enum class Mode { Planning, Running, Paused, Finished };

enum class Tone { Info, Good, Bad };   // how the status message should be shown

struct Message {
    std::string text;
    Tone tone = Tone::Info;
};

class GameSession {
public:
    static constexpr float kTickSeconds = 0.5f;   // one tick every half second while running

    GameSession();

    // ---- read-only state for the GUI
    const Level& level() const { return level_; }
    const Simulation& sim() const { return sim_; }
    Mode mode() const { return mode_; }
    int selected() const { return selected_; }                 // -1 = nobody selected
    const std::string& mapName() const { return mapName_; }
    bool isGenerated() const { return generated_; }            // true when playing a generated map
    const GenResult& generation() const { return gen_; }
    const std::string& generationMessage() const { return genMessage_; }
    const Message& message() const { return message_; }
    bool forceReject() const { return forceReject_; }
    bool canEditPlans() const { return mode_ == Mode::Planning && selected_ >= 0; }
    int robotAt(Cell c) const;                                 // -1 when the tile has no robot
    std::optional<Cell> takeRejectedCell();                    // last refused click, returned once

    // ---- playback
    void run();
    void pause();
    void togglePlay() { mode_ == Mode::Running ? pause() : run(); }
    void step();
    void reset();                 // back to planning, plans are kept
    void update(float seconds);   // call every frame; advances ticks while running

    // ---- planning
    void selectRobot(int actor);
    void clickCell(Cell c, bool rightClick);   // select a robot or add a BFS route to the tile
    void addWait();
    void clearPlan();

    // ---- levels
    void loadFixed();
    void generate(unsigned seed);
    void loadSolution();
    void setForceReject(bool on) { forceReject_ = on; }

private:
    void say(const std::string& text, Tone tone = Tone::Info);
    void refreshSimulation();
    void loadLevel(const Level& level, const std::string& name, bool generated);
    void beginRunIfPlanning();
    void doTick();
    void planDestination(Cell dest);

    Level fixedLevel_;
    Level level_;
    Planner planner_;
    Simulation sim_;
    Mode mode_ = Mode::Planning;
    float acc_ = 0;
    int selected_ = -1;
    std::string mapName_ = "Fixed training map";
    bool generated_ = false, forceReject_ = false;
    GenResult gen_;
    std::string genMessage_;
    Message message_;
    std::optional<Cell> rejected_;
};

} // namespace relay
