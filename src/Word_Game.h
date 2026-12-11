#pragma once
#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <unordered_set>
#include <random>
#include <vector>

using WordSet = std::unordered_set<std::string>;

class WordBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    static constexpr bool ALLOW_REVERSE = true;
    std::shared_ptr<const WordSet> dictionary;

    bool has_word() const;

public:
    explicit WordBoard(std::shared_ptr<const WordSet> dict);
    static std::shared_ptr<const WordSet> load_dictionary();
    bool is_word(char a, char b, char c) const;

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class WordMinimaxPlayer : public bgf::Player<char> {
private:
    static constexpr int INF = 1000000;
    static constexpr int WIN_VALUE = 1000;

    bool table_ready = false;
    std::vector<bool> valid_word;
    std::mt19937 rng{ std::random_device{}() };

    void build_table(const WordBoard& board);
    bool word_ok(char a, char b, char c) const;
    std::optional<bgf::Move<char>> find_winning_move(const WordBoard& b) const;
    std::vector<bgf::Move<char>> safe_moves(WordBoard& b) const;
    int depth_for(int empty_cells) const;
    int search(WordBoard& b, int depth, int ply, int alpha, int beta, bool ai_turn) const;

public:
    WordMinimaxPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class WordConsoleUI : public bgf::ConsoleUI<char> {
public:
    WordConsoleUI();
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};

void play_word();