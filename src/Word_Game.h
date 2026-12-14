#pragma once                                                    // include this file only once, even if several files include it
#include "BoardGame_Framework.h"                                // the doctor's framework: Board, Player, Move, UI, ConsoleUI, GameEngine
#include <array>                                                // std::array = a list with a fixed size (we need exactly 2 players)
#include <memory>                                               // smart pointers (unique_ptr, shared_ptr): they delete their object by themselves
#include <optional>                                             // std::optional = "a value, or nothing" (a move may not exist)
#include <string>                                               // std::string = text, used for the player's name
#include <vector>                                               // std::vector = a list that can grow (we use it for lists)

// "bgf::" means "inside the doctor's bgf namespace" (a namespace is a named box that keeps names from clashing).
// "<char>" after a class name means every cell of the board is a char (here a letter or ' ').
// In this game a Move carries the cell (x, y) AND the letter, which is stored in the move's "symbol".
class WordBoard : public bgf::Board<char> {                     // the game rules; "public bgf::Board<char>" = it inherits everything from the framework's Board
    std::vector<bool> valid;                                    // a table of 26*26*26 yes/no answers: is this group of 3 letters a word? (members of a class are private unless we write "public:")
public:                                                         // everything below can be used by other files
    bool loaded = false;                                        // true if dic.txt was found and read
    WordBoard();                                                // constructor: builds an empty 3x3 board and reads dic.txt
    bool is_word(char a, char b, char c) const;                 // is a-b-c a valid word? ("const" after the brackets = this function does not change the board)
    std::optional<bgf::Move<char>> find_winning_move() const;   // a move that completes a word right now, or "nothing" if there is none
    bool update_board(const bgf::Move<char>& move) override;    // places a letter. "override" = replaces the framework's version (the compiler checks the name); "const X&" = look at the original, no copy, no change
    bool undo_move(const bgf::Move<char>& move) override;       // removes a letter (the AI places a letter to test it, then takes it back)
    bool is_win(const bgf::Player<char>& player) const override;    // true if a valid word is on the board
    bool is_draw(const bgf::Player<char>& player) const override;   // true if the board is full and there is no word
    std::unique_ptr<bgf::Board<char>> clone() const override;       // returns a separate copy of the board. unique_ptr = a smart pointer with ONE owner
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;   // the list of every legal move (every empty cell with every letter)
};                                                              // end of WordBoard

class WordMinimaxPlayer : public bgf::Player<char> {            // the smart computer player; it inherits name, symbol and the board pointer from Player
    int minimax(WordBoard& b, int depth, int alpha, int beta, bool myTurn) const;   // looks ahead and returns a value for the position
public:                                                         // everything below can be used by other files
    WordMinimaxPlayer(std::string name, char symbol);           // constructor: creates a player of type AI
    std::optional<bgf::Move<char>> choose_move() override;      // the engine calls this when it is the AI's turn
};                                                              // end of WordMinimaxPlayer

class WordConsoleUI : public bgf::ConsoleUI<char> {             // screen and keyboard; ConsoleUI already knows how to print the grid
public:                                                         // everything below can be used by other files
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;   // asks for names and types, returns the 2 players. shared_ptr = a smart pointer that can have several owners
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;   // reads row, column and letter from the keyboard
};                                                              // end of WordConsoleUI

void play_word();                                               // starts one game; main.cpp calls it