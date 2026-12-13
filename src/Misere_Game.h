#pragma once
#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// Misere Tic-Tac-Toe (game #5)
// It is normal X-O but reversed: اللي يكوّن خط من 3 بيخسر!
// If the board fills and nobody made a line -> draw (تعادل).

// 1st class: MisereBoard
// Game rules: Inherits from Board<char> (Inheritance)
// Main difference from X-O: we use is_lose instead of is_win

class MisereBoard : public bgf::Board<char> {
private:
    static const char BLANK = ' ';  // Empty cell: الخانة الفاضية

    // Helper: does this symbol have a line of 3? (هل عامل خط من 3)
    bool has_line(char symbol) const;

public:
    MisereBoard();  // Constructor: بيجهز لوحة 3x3 فاضية

    // Mandatory overrides: الدوال الإجبارية
    bool update_board(const bgf::Move<char>& move) override;      // Apply a move: تنفيذ حركة
    bool is_win(const bgf::Player<char>& player) const override;  // Always false here
    bool is_draw(const bgf::Player<char>& player) const override; // Draw check: هل تعادل؟

    // Optional override used by this game: هل اللاعب خسر؟ (كوّن خط)
    bool is_lose(const bgf::Player<char>& player) const override;

    // Optional overrides for Random player and Smart AI:
    bool undo_move(const bgf::Move<char>& move) override;               // Undo a move: التراجع
    std::unique_ptr<bgf::Board<char>> clone() const override;           // Copy of the board: نسخة
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override; // Available moves
};

// 2nd class: MisereMinimaxPlayer (Smart AI - Bonus)
// Uses the Minimax algorithm: بيجرب كل الحركات المستقبلية على نسخة من اللوحة
// and picks the move with the best score. Inherits from Player<char>.

class MisereMinimaxPlayer : public bgf::Player<char> {
private:
    char opponent_symbol() const;  // The other symbol: رمز الخصم

    // Recursive search: بحث متكرر، is_maximizing = true لما الدور على الـ AI
    int minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const;

public:
    MisereMinimaxPlayer(std::string name, char symbol);  // Constructor

    // Override choose_move: Polymorphism, الـ engine بينادي عليها لو اللاعب AI
    std::optional<bgf::Move<char>> choose_move() override;
};

// 3rd class: MisereConsoleUI
// Console input/output: بيسأل المستخدم عن الأسماء والحركات ويطبع
// Inherits from ConsoleUI (board printing is already there: الطباعة جاهزة)

class MisereConsoleUI : public bgf::ConsoleUI<char> {
private:
    // Helper that creates one player: بتعمل لاعب واحد حسب الاختيار
    std::shared_ptr<bgf::Player<char>> make_player(const std::string& label, char symbol);

public:
    MisereConsoleUI();  // Constructor

    // Creates both players: بيعمل اللاعبين الاتنين
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;

    // Reads a human move: بيقرا حركة اللاعب البشري
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};

// Entry function called from the main menu: بتتنده من المنيو في main.cpp
void play_misere();
