#pragma once                                                    // include this file only once, even if several files include it
#include "BoardGame_Framework.h"                                // the doctor's framework: Board, Player, Move, UI, ConsoleUI, GameEngine
#include <array>                                                // std::array = a list with a fixed size (we need exactly 2 players)
#include <memory>                                               // smart pointers (unique_ptr, shared_ptr): they delete their object by themselves
#include <optional>                                             // std::optional = "a value, or nothing" (the AI may have no move to return)
#include <string>                                               // std::string = text, used for the player's name
#include <vector>                                               // std::vector = a list that can grow (we use it for a list of moves)

// "bgf::" means "inside the doctor's bgf namespace" (a namespace is a named box that keeps names from clashing).
// "<char>" after a class name means every cell of the board is a char: 'X', 'O' or ' '.
class FiveByFiveBoard : public bgf::Board<char> {               // the game rules; "public bgf::Board<char>" = it inherits everything from the framework's Board
public:                                                         // everything below can be used by other files
    FiveByFiveBoard();                                          // constructor: builds an empty 5x5 board
    bool update_board(const bgf::Move<char>& move) override;    // places a mark. "override" = replaces the framework's version (the compiler checks the name); "const X&" = look at the original, no copy, no change
    bool undo_move(const bgf::Move<char>& move) override;       // removes a mark (the AI places a mark to test it, then takes it back)
    bool is_win(const bgf::Player<char>& player) const override;    // game over and this player has MORE sequences ("const" after the brackets = this function does not change the board)
    bool is_lose(const bgf::Player<char>& player) const override;   // game over and this player has FEWER sequences
    bool is_draw(const bgf::Player<char>& player) const override;   // game over and both have the same number of sequences
    std::unique_ptr<bgf::Board<char>> clone() const override;       // returns a separate copy of the board. unique_ptr = a smart pointer with ONE owner
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;   // the list of every legal move
    int get_score(char symbol) const;                           // how many three-in-a-row sequences this symbol owns
    int evaluate_for(char symbol) const;                        // an estimate of how good the position is for this symbol (the AI uses it)
    bool is_finished() const { return n_moves >= 24; }          // true when all 24 moves are played (n_moves is counted by the framework's Board)
};                                                              // end of FiveByFiveBoard

class FiveByFiveMinimaxPlayer : public bgf::Player<char> {      // the smart computer player; it inherits name, symbol and the board pointer from Player
    int minimax(FiveByFiveBoard& b, int depth, int alpha, int beta, bool myTurn) const;   // looks ahead and returns a value for the position (members of a class are private unless we write "public:")
public:                                                         // everything below can be used by other files
    FiveByFiveMinimaxPlayer(std::string name, char symbol);     // constructor: creates a player of type AI
    std::optional<bgf::Move<char>> choose_move() override;      // the engine calls this when it is the AI's turn
};                                                              // end of FiveByFiveMinimaxPlayer

class FiveByFiveConsoleUI : public bgf::ConsoleUI<char> {       // screen and keyboard; ConsoleUI already knows how to print the grid
public:                                                         // everything below can be used by other files
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;   // asks for names and types, returns the 2 players. shared_ptr = a smart pointer that can have several owners
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;   // reads a move from the keyboard
};                                                              // end of FiveByFiveConsoleUI

void play_five_by_five();                                       // starts one game; main.cpp calls it