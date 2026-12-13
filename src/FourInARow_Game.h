#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// Board class: holds the rules of Four-in-a-row.
// A move uses x as the row and y as the column.
class FourInRowBoard : public bgf::Board<char> {
public:
    static constexpr int ROWS = 6;
    static constexpr int COLUMNS = 7;
    static constexpr int CONNECT = 4;
    static constexpr char BLANK = ' ';

    FourInRowBoard();

    // Framework functions that every board must implement.
    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    // Used by the Random player and the Smart AI.
    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    // Returns the row where a mark dropped in this column will land, or -1 if the column is full.
    int lowest_empty_row(int column) const;

    // Returns true if the symbol has four marks in a row anywhere on the board.
    bool has_four(char symbol) const;

private:
    // Checks four cells in a line starting from (row, column) in the given direction.
    bool is_line_from(int row, int column, int row_step, int column_step, char symbol) const;
};

// Smart AI player: uses Minimax with Alpha-Beta pruning and looks MAX_DEPTH moves ahead.
class FourInRowMinimaxPlayer : public bgf::Player<char> {
private:
    static constexpr int MAX_DEPTH = 7;
    static constexpr int WIN_SCORE = 1000000;

    char opponent_symbol() const;

    // Returns the valid moves ordered from the center column to the sides.
    std::vector<bgf::Move<char>> ordered_moves(const FourInRowBoard& board, char turn_symbol) const;

    // Gives a score to a board that is not finished yet.
    int evaluate(const FourInRowBoard& board) const;

    int minimax(FourInRowBoard& board, int depth, int alpha, int beta, bool is_maximizing) const;

public:
    FourInRowMinimaxPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

// Console UI: sets up the players and reads the column from a human player.
class FourInRowConsoleUI : public bgf::ConsoleUI<char> {
public:
    FourInRowConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};

// Starts a full game of Four-in-a-row in the console (called from the main menu).
void play_four_in_row();