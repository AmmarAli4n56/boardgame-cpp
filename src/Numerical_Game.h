#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

// Numerical Tic-Tac-Toe
//  - T = int. A cell holds a number 1..9 (0 = blank).
//  - Player symbol: 1 = odd player (numbers 1,3,5,7,9), 2 = even player (2,4,6,8).
//    Only the parity of the symbol matters. The odd player moves first.
//  - Move<int>::get_symbol() carries the NUMBER the player wants to place.
//  - A player wins by completing a row/column/diagonal whose three numbers sum to 15.

class NumericalBoard : public bgf::Board<int> {
private:
    bool used[10];                                 // used[n] = number n is already on the board
    std::vector<std::pair<int, int>> history;      // cells in the order they were played (for undo / last mover)

    bool is_target_line(int r1, int c1, int r2, int c2, int r3, int c3) const;
    bool has_line_with_target_sum() const;

public:
    NumericalBoard();

    bool update_board(const bgf::Move<int>& move) override;
    bool undo_move(const bgf::Move<int>& move) override;
    bool is_win(const bgf::Player<int>& player) const override;
    bool is_draw(const bgf::Player<int>& player) const override;

    std::unique_ptr<bgf::Board<int>> clone() const override;
    std::vector<bgf::Move<int>> get_valid_moves(int symbol) const override;
};

// Simple "smart" player: plays a winning move if one exists, otherwise the first
// move that does not let the opponent win on the next turn.
class NumericalSmartPlayer : public bgf::Player<int> {
public:
    NumericalSmartPlayer(std::string name, int symbol);

    std::optional<bgf::Move<int>> choose_move() override;
};

class NumericalConsoleUI : public bgf::ConsoleUI<int> {
private:
    std::shared_ptr<bgf::Player<int>> create_player(const std::string& label, int symbol);

public:
    NumericalConsoleUI();

    void display_board_matrix(const std::vector<std::vector<int>>& matrix) const override;
    std::array<std::shared_ptr<bgf::Player<int>>, 2> setup_players() override;
    std::optional<bgf::Move<int>> get_human_move(const bgf::Player<int>& player) override;
};

// Entry point used by the menu in main.cpp
void play_numerical();
