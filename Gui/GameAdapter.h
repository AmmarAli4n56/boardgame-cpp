#pragma once
#include <memory>
#include <string>

enum GameId {
    SUS, FOUR, FIVE, Game_WORD, MISERE, DIAMOND,
    SLIDE, PYRAMID, NUMERICAL, MEMORY, Game_INFINITY, GAME_COUNT
};

struct PlayerInfo {
    std::string name;
    int type;   // 0 = Human, 1 = Smart AI, 2 = Random AI
    char mark;  // 'X'/'O' or 'S'/'U'
};

struct IGame {
    int selR = -1, selC = -1;
    virtual ~IGame() = default;
    virtual int rows() const = 0;
    virtual int cols() const = 0;
    virtual char cell(int r, int c) const = 0;
    virtual int turn() const = 0;
    virtual bool humanTurn() const = 0;
    virtual bool over() const = 0;
    virtual int winner() const = 0;   // 0, 1, or -1 (draw)
    virtual std::string info() const { return ""; }
    virtual bool click(int r, int c, char extra) = 0;
    virtual bool stepAI() = 0;
};

bool hasSmartAI(int id);
std::unique_ptr<IGame> createGame(int id, PlayerInfo p1, PlayerInfo p2);