#pragma once                                                    // include this file only once, even if several files include it
#include "BoardGame_Framework.h"                                // the doctor's framework: Board, Player, Move, UI, ConsoleUI, GameEngine
#include <array>                                                // std::array = a list with a fixed size (we need exactly 2 players)
#include <memory>                                               // smart pointers (unique_ptr, shared_ptr): they delete their object by themselves
#include <optional>                                             // std::optional = "a value, or nothing" (a move may be missing)
#include <vector>                                               // std::vector = a list that can grow (lists of moves and rows)

// "bgf::" means "inside the doctor's bgf namespace" (a namespace is a named box that keeps names from clashing).
// "<char>" after a class name means every cell of the board is a char: 'X', 'O' or ' '.
// Memory Tic-Tac-Toe is normal Tic-Tac-Toe, but the marks are HIDDEN on the screen. The board still stores the real marks.
class MemoryBoard : public bgf::Board<char> {                   // the game rules; "public bgf::Board<char>" = it inherits everything from the framework's Board
public:                                                         // everything below can be used by other files
    MemoryBoard();                                              // constructor: builds an empty 3x3 board
    bool has_line(char symbol) const;                           // true if this symbol has three in a row ("const" after the brackets = this function does not change the board)
    bool update_board(const bgf::Move<char>& move) override;    // places a mark. "override" = replaces the framework's version (the compiler checks the name); "const X&" = look at the original, no copy, no change
    bool undo_move(const bgf::Move<char>& move) override;       // removes a mark
    bool is_win(const bgf::Player<char>& player) const override;    // true if this player has three in a row
    bool is_draw(const bgf::Player<char>& player) const override;   // true if the board is full and this player did not win
    std::unique_ptr<bgf::Board<char>> clone() const override;       // returns a separate copy of the board. unique_ptr = a smart pointer with ONE owner
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;   // the list of every legal move (vector = a list that can grow)
    std::vector<std::vector<char>> get_display_matrix() const override;         // the grid the players SEE: marks are hidden (a vector of vectors = a table of rows)
};                                                              // end of MemoryBoard

class MemoryConsoleUI : public bgf::ConsoleUI<char> {           // screen and keyboard; ConsoleUI already knows how to print the grid
public:                                                         // everything below can be used by other files
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;   // asks for names and types, returns the 2 players. shared_ptr = a smart pointer that can have several owners
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;   // reads a move from the keyboard
};                                                              // end of MemoryConsoleUI

void play_memory();                                             // starts one game; main.cpp calls it