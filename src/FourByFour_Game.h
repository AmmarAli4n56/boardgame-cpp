#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// 4x4 Tic-Tac-Toe (moving tokens)
//  - Board 4x4. Each player has 4 tokens placed at the start:
//        row 0:  X O X O
//        row 3:  O X O X
//    (the assignment does not give the exact layout - this is the chosen one)
//  - A move = take one of your tokens and move it ONE step up/down/left/right to an empty cell.
//    No diagonal steps and no jumping.
//  - Win: 3 of your tokens in a row (horizontal, vertical or diagonal).
//  - Draw: the opponent cannot move, or MAX_MOVES moves were played with no winner
//    (the game could otherwise go on forever).
//  - A Move uses the framework's origin: (x, y) = destination, (from_x, from_y) = origin.

class Tic4x4Board : public bgf::Board<char> {
private:
    bool is_line(int r1, int c1, int r2, int c2, int r3, int c3, char s) const;

public:
    Tic4x4Board();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

// Smart AI (depth-limited minimax + board evaluation) - used for the individual-game bonus
class Tic4x4SmartPlayer : public bgf::Player<char> {
private:
    char opponent_symbol() const;
    int evaluate(const std::vector<std::vector<char>>& b) const;
    int minimax(bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool is_maximizing) const;

public:
    Tic4x4SmartPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

class Tic4x4ConsoleUI : public bgf::ConsoleUI<char> {
private:
    std::shared_ptr<bgf::Player<char>> create_player(const std::string& label, char symbol);

public:
    Tic4x4ConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};

// Entry point used by the menu in main.cpp
void play_four_by_four();
