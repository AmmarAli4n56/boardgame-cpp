#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class SUSBoard : public bgf::Board<char> {
public:
    static constexpr int SIZE = 3;
    static constexpr char BLANK = ' ';
    static constexpr char LETTER_S = 'S';
    static constexpr char LETTER_U = 'U';

    SUSBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;

    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    int get_score(char symbol) const;
    bool is_full() const;

private:
    std::array<int, 2> scores{ 0, 0 };

    static bool is_valid_symbol(char symbol);
    static int score_index(char symbol);
    static char other_symbol(char symbol);

    bool is_sus(char first, char second, char third) const;
    int count_sus_through(int x, int y) const;
    int score_difference(char symbol) const;
};

class SUSMinimaxPlayer : public bgf::Player<char> {
public:
    SUSMinimaxPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;

private:
    char opponent_symbol() const;
    int minimax(SUSBoard& board, int alpha, int beta, bool is_maximizing) const;
};

class SUSConsoleUI : public bgf::ConsoleUI<char> {
public:
    explicit SUSConsoleUI(std::shared_ptr<const SUSBoard> board);

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;

private:
    std::shared_ptr<const SUSBoard> board;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;

    char prompt_symbol(const std::string& player_name);
    std::shared_ptr<bgf::Player<char>> create_player(const std::string& name, char symbol, bgf::PlayerType type) const;
};

void play_sus();