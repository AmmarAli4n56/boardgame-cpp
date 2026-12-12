#pragma once
#include "BoardGame_Framework.h"
#include <array>  //setup_players() returns exactly 2 players
#include <memory>
#include <optional> //when a move may be missing gives:(invalid input)
#include <string>
#include <vector>

class FiveByFiveBoard : public bgf::Board<char> {  // the rules of the game; inherits the grid from Board<char>, bgf:: A namespace that keeps names from clashing.
private:
    static constexpr char BLANK = ' '; //static(on variables:BLANK, SIZE, MAX_MOVES) means: there is one copy shared by the whole class, not one per board object.
    static constexpr int SIZE = 5;
    static constexpr int MAX_MOVES = 24;  //constexpr means the value is a constant known at compile time
    int count_sequences(char symbol) const;  // counts every three-in-a-row that belongs to this symbol
    static char other(char symbol) {  // static on functions: it doesn't use any board data, so you can call it without an object. It's just a helper.
        return symbol == 'X' ? 'O' : 'X';  // if I am X the opponent is O, otherwise the opponent is X
    }

public:
    FiveByFiveBoard();
    bool update_board(const bgf::Move<char>& move) override; //override: replaces the same-named function of the base class. The compiler complains if the name or parameters don't match.
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::unique_ptr<bgf::Board<char>> clone() const override; // unique_ptr is a pointer with one owner that deletes the object automatically and it can't be copied, so you never call delete. clone() it creates a brand-new board and hands full ownership to the caller. There is no manual delete, so no memory leaks
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override; //get_valid_moves(symbol) returns the list of every move that is allowed now, which is every empty cell.
    int get_score(char symbol) const { return count_sequences(symbol); } //count_sequences(symbol) counts how many groups of 3 in a row (horizontal, vertical or diagonal) belong to that symbol. Four in a row counts as 2.
    int evaluate_for(char symbol) const;
    bool is_finished() const { return n_moves >= MAX_MOVES; } //return n_moves >= MAX_MOVES; gives true when 24 or more moves have been played, meaning the game is over.
};

class FiveByFiveMinimaxPlayer : public bgf::Player<char> {
private:
    static constexpr int INF = 1000000;
    static constexpr int WIN_VALUE = 100000;

    char opponent_symbol() const;
    int depth_for(int moves_left) const;
    int leaf_value(const FiveByFiveBoard& b) const;
    int minimax(FiveByFiveBoard& b, int depth, int alpha, int beta, bool maximizing) const;
    static void order_moves(std::vector<bgf::Move<char>>& moves);

public:
    FiveByFiveMinimaxPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class FiveByFiveConsoleUI : public bgf::ConsoleUI<char> {
private:
    std::shared_ptr<const FiveByFiveBoard> board_ref; //shared_ptr is a pointer that several places can share. The object is deleted when the last one stops using it.

public:
    FiveByFiveConsoleUI();
    void set_board(std::shared_ptr<const FiveByFiveBoard> b) { board_ref = b; }
    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};

void play_five_by_five();