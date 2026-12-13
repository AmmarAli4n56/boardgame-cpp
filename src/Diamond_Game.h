#pragma once    // Include guard: يمنع إن الملف يتضاف أكتر من مرة
#include "BoardGame_Framework.h"  // The given framework: الـ framework الجاهز
#include <array>     // std::array for the two players
#include <memory>    // shared_ptr و unique_ptr
#include <optional>  // std::optional اللي بيرجع الحركة
#include <string>    // Player names: أسماء اللاعبين
#include <vector>    // Lists of moves: قوائم الحركات

// Diamond Tic-Tac-Toe (Game #6)
// 5x5 board shaped like a diamond (الأركان مش بتتلعب).
// Win: the player needs a line of 3 AND a line of 4 in different directions
// (they can share one mark): خط من 3 وخط من 4 في اتجاهين مختلفين.

// 1st class: DiamondBoard
// Game rules: قواعد اللعبة. Inherits from Board<char> (Inheritance)

class DiamondBoard : public bgf::Board<char> {
private:
    static const char BLANK = ' ';      // Empty cell: خانة فاضية
    static const char OUTSIDE = '#';    // Outside the diamond: برا شكل المعين (ممنوع)
    static const int TOTAL_CELLS = 13;  // Playable cells: عدد الخانات اللي بتتلعب

    // Helper: is there a run of length len for this symbol in direction dir?
    // Directions: 0 horizontal, 1 vertical, 2 diagonal (\), 3 diagonal (/)
    bool has_run(char symbol, int len, int dir) const;

public:
    DiamondBoard();  // Constructor: بيجهز اللوحة وبيقفل الأركان

    // Mandatory overrides: الدوال الإجبارية
    bool update_board(const bgf::Move<char>& move) override;      // Apply a move: تنفيذ حركة
    bool is_win(const bgf::Player<char>& player) const override;  // Line 3 + line 4
    bool is_draw(const bgf::Player<char>& player) const override; // Draw check: هل تعادل؟

    // Optional overrides for Random player and Smart AI:
    bool undo_move(const bgf::Move<char>& move) override;               // Undo a move: التراجع
    std::unique_ptr<bgf::Board<char>> clone() const override;           // Copy of the board: نسخة
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override; // Available moves
};

// 2nd class: DiamondMinimaxPlayer (Smart AI - Bonus)
// Minimax with Alpha-Beta pruning and a depth limit.
// اللوحة فيها 13 خانة بس، لكن البحث الكامل بطيء، فبنحدد عمق (depth)
// وعند الحد ده بنقيّم اللوحة بدالة evaluate (heuristic).

class DiamondMinimaxPlayer : public bgf::Player<char> {
private:
    static const int MAX_DEPTH = 4;   // How many moves ahead: كام حركة قدام بيفكر

    char opponent_symbol() const;     // The other symbol: رمز الخصم

    // Heuristic score for a non-final board: تقييم اللوحة لما نوصل لحد العمق
    int evaluate(const bgf::Board<char>& sim_board) const;

    // Recursive search with alpha-beta pruning: بحث متكرر مع قطع الفروع الوحشة
    int minimax(bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool is_maximizing) const;

public:
    DiamondMinimaxPlayer(std::string name, char symbol);  // Constructor

    // Override choose_move: Polymorphism, الـ engine بينادي عليها لو اللاعب AI
    std::optional<bgf::Move<char>> choose_move() override;
};

// 3rd class: DiamondConsoleUI
// Console input/output: بيسأل المستخدم عن الأسماء والحركات ويطبع

class DiamondConsoleUI : public bgf::ConsoleUI<char> {
private:
    // Helper that creates one player: بتعمل لاعب واحد حسب الاختيار
    std::shared_ptr<bgf::Player<char>> make_player(const std::string& label, char symbol);

public:
    DiamondConsoleUI();  // Constructor

    // Creates both players: بيعمل اللاعبين الاتنين
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;

    // Reads a human move: بيقرا حركة اللاعب البشري
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};

// Entry function called from the main menu: بتتنده من المنيو في main.cpp
void play_diamond();
