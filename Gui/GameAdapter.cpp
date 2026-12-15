#include "GameAdapter.h"
#include "Diamond_Game.h"
#include "FiveByFive_Game.h"
#include "FourByFour_Game.h"
#include "FourInRow_Game.h"
#include "Infinity_Game.h"
#include "Memory_Game.h"
#include "Misere_Game.h"
#include "Numerical_Game.h"
#include "Pyramid_Game.h"
#include "SUS_Game.h"
#include "Word_Game.h"
#include <cstdlib>
#include <string>

using namespace bgf;

namespace {

template <class B, class AI>
std::shared_ptr<Player<char>> makeCharPlayer(const PlayerInfo& p, char sym) {
    if (p.type == 1) return std::make_shared<AI>(p.name, sym);
    if (p.type == 2) return std::make_shared<RandomPlayer<char>>(p.name, sym);
    return std::make_shared<Player<char>>(p.name, sym, PlayerType::HUMAN);
}

struct NoAI : Player<char> { NoAI(std::string n, char s) : Player(n, s, PlayerType::HUMAN) {} };

template <class B, class AI = NoAI>
class CharAdapter : public IGame {
protected:
    std::shared_ptr<B> board;
    GameEngine<char> engine;
    int t = 0;
    bool swapped = false;

    int mapIdx(int engineIdx) const { return swapped ? (1 - engineIdx) : engineIdx; }

    template <class P1, class P2>
    CharAdapter(std::shared_ptr<B> b, P1 a, P2 c, bool swapOrder = false)
        : board(b), engine(b, { a, c }), swapped(swapOrder) {}

public:
    CharAdapter(PlayerInfo p1, PlayerInfo p2, char s1 = 'X', char s2 = 'O', bool swapOrder = false)
        : CharAdapter(std::make_shared<B>(),
                      makeCharPlayer<B, AI>(swapOrder ? p2 : p1, s1),
                      makeCharPlayer<B, AI>(swapOrder ? p1 : p2, s2),
                      swapOrder) {}

    int rows() const override { return board->get_rows(); }
    int cols() const override { return board->get_columns(); }
    char cell(int r, int c) const override { return board->get_display_matrix()[r][c]; }
    int turn() const override { return mapIdx(t); }
    bool humanTurn() const override { return engine.get_current_player().get_type() == PlayerType::HUMAN; }
    bool over() const override { return engine.get_status() != GameStatus::IN_PROGRESS; }

    int winner() const override {
        if (engine.get_status() == GameStatus::WIN)  return mapIdx(t);
        if (engine.get_status() == GameStatus::LOSE) return mapIdx(1 - t);
        return -1;
    }

    bool click(int r, int c, char extra) override {
        if (!humanTurn() || !engine.submit_move(Move<char>(r, c, makeSymbol(extra)))) return false;
        if (!over()) t = 1 - t;
        return true;
    }

    bool stepAI() override {
        if (!engine.step_ai()) return false;
        if (!over()) t = 1 - t;
        return true;
    }

    virtual char makeSymbol(char) const { return engine.get_current_player().get_symbol(); }
};

struct SUSAdapter : CharAdapter<SUSBoard, SUSMinimaxPlayer> {
    SUSAdapter(PlayerInfo p1, PlayerInfo p2)
        : CharAdapter(p1, p2, 'S', 'U', p1.mark == 'U') {}

    std::string info() const override {
        int s0 = board->get_score(swapped ? 'U' : 'S');
        int s1 = board->get_score(swapped ? 'S' : 'U');
        return "Score: " + std::to_string(s0) + " : " + std::to_string(s1);
    }
};

struct FourAdapter : CharAdapter<FourInRowBoard, FourInRowMinimaxPlayer> {
    FourAdapter(PlayerInfo p1, PlayerInfo p2)
        : CharAdapter(p1, p2, 'X', 'O', p1.mark == 'O') {}

    bool click(int, int c, char) override {
        int r = board->lowest_empty_row(c);
        return r >= 0 && CharAdapter::click(r, c, 0);
    }
};

struct FiveAdapter : CharAdapter<FiveByFiveBoard, FiveByFiveMinimaxPlayer> {
    FiveAdapter(PlayerInfo p1, PlayerInfo p2)
        : CharAdapter(p1, p2, 'X', 'O', p1.mark == 'O') {}

    std::string info() const override {
        int s0 = board->get_score(swapped ? 'O' : 'X');
        int s1 = board->get_score(swapped ? 'X' : 'O');
        return "Lines: " + std::to_string(s0) + " : " + std::to_string(s1);
    }
};

struct WordAdapter : CharAdapter<WordBoard, WordMinimaxPlayer> {
    bool ok;
    WordAdapter(PlayerInfo p1, PlayerInfo p2) : CharAdapter(p1, p2, '1', '2', false), ok(board->loaded) {}
    char makeSymbol(char extra) const override { return extra; }
};

struct SlideAdapter : CharAdapter<Tic4x4Board, Tic4x4SmartPlayer> {
    SlideAdapter(PlayerInfo p1, PlayerInfo p2)
        : CharAdapter(p1, p2, 'X', 'O', p1.mark == 'O') {}

    bool click(int r, int c, char) override {
        if (!humanTurn() || over()) return false;
        char me = engine.get_current_player().get_symbol();
        if (board->get_cell(r, c) == me) { selR = r; selC = c; return true; }
        if (selR < 0 || !engine.submit_move(Move<char>(r, c, me, selR, selC))) return false;
        selR = selC = -1;
        if (!over()) t = 1 - t;
        return true;
    }
};

class NumAdapter : public IGame {
    std::shared_ptr<NumericalBoard> board = std::make_shared<NumericalBoard>();
    GameEngine<int> engine;
    int t = 0;

    static std::shared_ptr<Player<int>> make(const PlayerInfo& p, int sym) {
        if (p.type == 2) return std::make_shared<RandomPlayer<int>>(p.name, sym);
        return std::make_shared<Player<int>>(p.name, sym, PlayerType::HUMAN);
    }
public:
    NumAdapter(PlayerInfo p1, PlayerInfo p2) : engine(board, { make(p1, 1), make(p2, 2) }) {}
    int rows() const override { return 3; }
    int cols() const override { return 3; }
    char cell(int r, int c) const override { int v = board->get_cell(r, c); return v ? char('0' + v) : ' '; }
    int turn() const override { return t; }
    bool humanTurn() const override { return engine.get_current_player().get_type() == PlayerType::HUMAN; }
    bool over() const override { return engine.get_status() != GameStatus::IN_PROGRESS; }
    int winner() const override { return engine.get_status() == GameStatus::WIN ? t : -1; }
    bool click(int r, int c, char extra) override {
        if (!humanTurn() || !engine.submit_move(Move<int>(r, c, extra - '0'))) return false;
        if (!over()) t = 1 - t;
        return true;
    }
    bool stepAI() override {
        if (!engine.step_ai()) return false;
        if (!over()) t = 1 - t;
        return true;
    }
};

} // namespace

bool hasSmartAI(int id) {
    return id != NUMERICAL && id != MEMORY && id != Game_INFINITY;
}

std::unique_ptr<IGame> createGame(int id, PlayerInfo p1, PlayerInfo p2) {
    bool swapXO = (p1.mark == 'O');
    switch (id) {
    case SUS:           return std::make_unique<SUSAdapter>(p1, p2);
    case FOUR:          return std::make_unique<FourAdapter>(p1, p2);
    case FIVE:          return std::make_unique<FiveAdapter>(p1, p2);
    case Game_WORD:     { auto g = std::make_unique<WordAdapter>(p1, p2); return g->ok ? std::move(g) : nullptr; }
    case MISERE:        return std::make_unique<CharAdapter<MisereBoard, MisereMinimaxPlayer>>(p1, p2, 'X', 'O', swapXO);
    case DIAMOND:       return std::make_unique<CharAdapter<DiamondBoard, DiamondMinimaxPlayer>>(p1, p2, 'X', 'O', swapXO);
    case SLIDE:         return std::make_unique<SlideAdapter>(p1, p2);
    case PYRAMID:       return std::make_unique<CharAdapter<PyramidBoard, PyramidSmartPlayer>>(p1, p2, 'X', 'O', swapXO);
    case NUMERICAL:     return std::make_unique<NumAdapter>(p1, p2);
    case MEMORY:        return std::make_unique<CharAdapter<MemoryBoard>>(p1, p2, 'X', 'O', swapXO);
    case Game_INFINITY: return std::make_unique<CharAdapter<InfinityBoard>>(p1, p2, 'X', 'O', swapXO);
    default:            return nullptr;
    }
}