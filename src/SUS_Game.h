#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// Board class: holds the rules of SUS and the score of each letter.
class SUSBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';

    // scores[0] is the score of 'S' and scores[1] is the score of 'U'.
    std::array<int, 2> scores{ 0, 0 };

    // Counts the S-U-S sequences that pass through the cell (x, y).
    int count_sus_through(int x, int y) const;

    // Returns (score of this symbol) - (score of the other symbol).
    int score_difference(char symbol) const;

public:
    static constexpr int SIZE = 3;

    SUSBoard();

    // Framework functions that every board must implement.
    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    // Used by the Random player and the Smart AI.
    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    // Returns the current score of the given letter.
    int get_score(char symbol) const;
};

// Smart AI player: uses Minimax to pick the move with the best final score difference.
class SUSMinimaxPlayer : public bgf::Player<char> {
private:
    char opponent_symbol() const;
    int minimax(SUSBoard& board, bool is_maximizing) const;

public:
    SUSMinimaxPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

// Console UI: sets up the players, reads human moves and prints the board with the scores.
class SUSConsoleUI : public bgf::ConsoleUI<char> {
private:
    std::shared_ptr<const SUSBoard> board;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;

    // Asks Player 1 to choose his letter (S or U).
    char prompt_symbol();

public:
    explicit SUSConsoleUI(std::shared_ptr<const SUSBoard> board);

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;
};

// Starts a full game of SUS in the console (called from the main menu).
void play_sus();