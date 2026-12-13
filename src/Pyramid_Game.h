#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// Pyramid Tic-Tac-Toe
//  - Board: 3 rows x 5 columns, only 9 cells are playable:
//        row 0:          (0,2)
//        row 1:     (1,1) (1,2) (1,3)
//        row 2: (2,0) (2,1) (2,2) (2,3) (2,4)
//  - Cells outside the pyramid hold '#', empty playable cells hold ' '.
//  - Win: 3 symbols in a row (horizontal, vertical or diagonal) inside the pyramid.
//  - Draw: all 9 cells are filled and nobody has won.

class PyramidBoard : public bgf::Board<char> {
private:
    bool is_line(int r1, int c1, int r2, int c2, int r3, int c3, char s) const;

public:
    PyramidBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

// Smart AI (minimax) - used for the individual-game bonus
class PyramidSmartPlayer : public bgf::Player<char> {
private:
    char opponent_symbol() const;
    int minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const;

public:
    PyramidSmartPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

class PyramidConsoleUI : public bgf::ConsoleUI<char> {
private:
    std::shared_ptr<bgf::Player<char>> create_player(const std::string& label, char symbol);

public:
    PyramidConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};

// Entry point used by the menu in main.cpp
void play_pyramid();
