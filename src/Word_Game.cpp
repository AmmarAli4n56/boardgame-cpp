#include "Word_Game.h"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <limits>

WordBoard::WordBoard(std::shared_ptr<const WordSet> dict)
    : bgf::Board<char>(3, 3, BLANK),
      dictionary(dict ? dict : std::make_shared<const WordSet>()) {
}

std::shared_ptr<const WordSet> WordBoard::load_dictionary() {
    const char* paths[] = { "dic.txt", "src/dic.txt", "../src/dic.txt" };
    WordSet words;

    for (const char* path : paths) {
        std::ifstream file(path);
        if (!file.is_open()) {
            continue;
        }

        std::string line;
        while (std::getline(file, line)) {
            std::string word;
            for (char ch : line) {
                if (std::isalpha(static_cast<unsigned char>(ch))) {
                    word += static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
                }
            }
            if (word.size() == 3) {
                words.insert(word);
            }
        }
        break;
    }

    return std::make_shared<const WordSet>(std::move(words));
}

bool WordBoard::is_word(char a, char b, char c) const {
    if (a == BLANK || b == BLANK || c == BLANK) {
        return false;
    }

    std::string forward{ a, b, c };
    if (dictionary->count(forward) > 0) {
        return true;
    }

    if (ALLOW_REVERSE) {
        std::string backward{ c, b, a };
        return dictionary->count(backward) > 0;
    }
    return false;
}

bool WordBoard::has_word() const {
    static const int LINES[8][3][2] = {
        { {0,0}, {0,1}, {0,2} },
        { {1,0}, {1,1}, {1,2} },
        { {2,0}, {2,1}, {2,2} },
        { {0,0}, {1,0}, {2,0} },
        { {0,1}, {1,1}, {2,1} },
        { {0,2}, {1,2}, {2,2} },
        { {0,0}, {1,1}, {2,2} },
        { {0,2}, {1,1}, {2,0} }
    };

    for (const auto& line : LINES) {
        char a = board[line[0][0]][line[0][1]];
        char b = board[line[1][0]][line[1][1]];
        char c = board[line[2][0]][line[2][1]];
        if (is_word(a, b, c)) {
            return true;
        }
    }
    return false;
}

bool WordBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char letter = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    if (!std::isalpha(static_cast<unsigned char>(letter))) {
        return false;
    }

    board[x][y] = static_cast<char>(std::toupper(static_cast<unsigned char>(letter)));
    ++n_moves;
    return true;
}

bool WordBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool WordBoard::is_win(const bgf::Player<char>&) const {
    return has_word();
}

bool WordBoard::is_draw(const bgf::Player<char>&) const {
    return n_moves == 9 && !has_word();
}

std::unique_ptr<bgf::Board<char>> WordBoard::clone() const {
    return std::make_unique<WordBoard>(*this);
}

std::vector<bgf::Move<char>> WordBoard::get_valid_moves(char) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve((9 - n_moves) * 26);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] != BLANK) {
                continue;
            }
            for (char letter = 'A'; letter <= 'Z'; ++letter) {
                moves.emplace_back(i, j, letter);
            }
        }
    }
    return moves;
}

namespace {
    const int AI_LINES[8][3][2] = {
        { {0,0}, {0,1}, {0,2} },
        { {1,0}, {1,1}, {1,2} },
        { {2,0}, {2,1}, {2,2} },
        { {0,0}, {1,0}, {2,0} },
        { {0,1}, {1,1}, {2,1} },
        { {0,2}, {1,2}, {2,2} },
        { {0,0}, {1,1}, {2,2} },
        { {0,2}, {1,1}, {2,0} }
    };
    const char AI_EMPTY_CELL = ' ';
}

WordMinimaxPlayer::WordMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

void WordMinimaxPlayer::build_table(const WordBoard& board) {
    valid_word.assign(26 * 26 * 26, false);
    for (int a = 0; a < 26; ++a) {
        for (int b = 0; b < 26; ++b) {
            for (int c = 0; c < 26; ++c) {
                char la = static_cast<char>('A' + a);
                char lb = static_cast<char>('A' + b);
                char lc = static_cast<char>('A' + c);
                valid_word[a * 676 + b * 26 + c] = board.is_word(la, lb, lc);
            }
        }
    }
}

bool WordMinimaxPlayer::word_ok(char a, char b, char c) const {
    if (a < 'A' || a > 'Z' || b < 'A' || b > 'Z' || c < 'A' || c > 'Z') {
        return false;
    }
    return valid_word[(a - 'A') * 676 + (b - 'A') * 26 + (c - 'A')];
}

std::optional<bgf::Move<char>> WordMinimaxPlayer::find_winning_move(const WordBoard& b) const {
    for (const auto& line : AI_LINES) {
        int blanks = 0;
        int blank_index = -1;
        char cells[3];
        for (int k = 0; k < 3; ++k) {
            cells[k] = b.get_cell(line[k][0], line[k][1]);
            if (cells[k] == AI_EMPTY_CELL) {
                ++blanks;
                blank_index = k;
            }
        }
        if (blanks != 1) {
            continue;
        }
        for (char letter = 'A'; letter <= 'Z'; ++letter) {
            cells[blank_index] = letter;
            if (word_ok(cells[0], cells[1], cells[2])) {
                return bgf::Move<char>(line[blank_index][0], line[blank_index][1], letter);
            }
        }
    }
    return std::nullopt;
}

std::vector<bgf::Move<char>> WordMinimaxPlayer::safe_moves(WordBoard& b) const {
    std::vector<bgf::Move<char>> result;
    for (int i = 0; i < b.get_rows(); ++i) {
        for (int j = 0; j < b.get_columns(); ++j) {
            if (b.get_cell(i, j) != AI_EMPTY_CELL) {
                continue;
            }
            for (char letter = 'A'; letter <= 'Z'; ++letter) {
                bgf::Move<char> move(i, j, letter);
                b.update_board(move);
                bool safe = !find_winning_move(b).has_value();
                b.undo_move(move);
                if (safe) {
                    result.push_back(move);
                }
            }
        }
    }
    return result;
}

int WordMinimaxPlayer::depth_for(int empty_cells) const {
    if (empty_cells >= 6) return 2;
    return empty_cells;
}

int WordMinimaxPlayer::search(WordBoard& b, int depth, int ply, int alpha, int beta, bool ai_turn) const {
    if (find_winning_move(b).has_value()) {
        return ai_turn ? (WIN_VALUE - ply) : (ply - WIN_VALUE);
    }
    if (b.get_n_moves() >= 9) {
        return 0;
    }

    std::vector<bgf::Move<char>> moves = safe_moves(b);
    if (moves.empty()) {
        return ai_turn ? (ply + 1 - WIN_VALUE) : (WIN_VALUE - ply - 1);
    }
    if (depth == 0) {
        return 0;
    }

    if (ai_turn) {
        int best = -INF;
        for (const auto& move : moves) {
            b.update_board(move);
            best = std::max(best, search(b, depth - 1, ply + 1, alpha, beta, false));
            b.undo_move(move);
            alpha = std::max(alpha, best);
            if (alpha >= beta) {
                break;
            }
        }
        return best;
    }

    int best = INF;
    for (const auto& move : moves) {
        b.update_board(move);
        best = std::min(best, search(b, depth - 1, ply + 1, alpha, beta, true));
        b.undo_move(move);
        beta = std::min(beta, best);
        if (alpha >= beta) {
            break;
        }
    }
    return best;
}

std::optional<bgf::Move<char>> WordMinimaxPlayer::choose_move() {
    const bgf::Board<char>* real = this->get_board_ptr();
    if (!real) return std::nullopt;
    const WordBoard* real_word = dynamic_cast<const WordBoard*>(real);
    if (!real_word) return std::nullopt;

    if (!table_ready) {
        build_table(*real_word);
        table_ready = true;
    }

    std::unique_ptr<bgf::Board<char>> copy = real->clone();
    WordBoard* sim = dynamic_cast<WordBoard*>(copy.get());
    if (!sim) return std::nullopt;

    std::optional<bgf::Move<char>> win = find_winning_move(*sim);
    if (win.has_value()) {
        return win;
    }

    std::vector<bgf::Move<char>> moves = safe_moves(*sim);
    if (moves.empty()) {
        std::vector<bgf::Move<char>> any = sim->get_valid_moves(this->symbol);
        if (any.empty()) return std::nullopt;
        std::shuffle(any.begin(), any.end(), rng);
        return any.front();
    }

    std::shuffle(moves.begin(), moves.end(), rng);
    int empty_cells = sim->get_rows() * sim->get_columns() - sim->get_n_moves();
    int depth = depth_for(empty_cells);

    int best_score = -INF;
    std::optional<bgf::Move<char>> best_move = std::nullopt;
    int alpha = -INF;

    for (const auto& move : moves) {
        sim->update_board(move);
        int score = search(*sim, depth - 1, 1, alpha, INF, false);
        sim->undo_move(move);
        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
        alpha = std::max(alpha, best_score);
    }

    return best_move;
}

WordConsoleUI::WordConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> WordConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<WordMinimaxPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player 1", '1'),
        create_player("Player 2", '2')
    };
}

std::optional<bgf::Move<char>> WordConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    char letter;
    std::cout << "\n" << player.get_name()
              << ", enter row, column and a letter (example: 1 1 A): ";

    while (!(std::cin >> x >> y >> letter) ||
           x < 0 || x > 2 || y < 0 || y > 2 ||
           !std::isalpha(static_cast<unsigned char>(letter))) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter row (0-2), column (0-2) and a letter: ";
    }

    return bgf::Move<char>(x, y, static_cast<char>(std::toupper(static_cast<unsigned char>(letter))));
}

void play_word() {
    auto dictionary = WordBoard::load_dictionary();
    if (dictionary->empty()) {
        std::cout << "Could not load dic.txt. Put it next to the program or in the src folder.\n";
        return;
    }

    auto ui = std::make_shared<WordConsoleUI>();
    auto board = std::make_shared<WordBoard>(dictionary);
    auto players = ui->setup_players();

    std::cout << "Place one letter per turn. The first valid 3-letter word on a row, column or diagonal wins.\n";
    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}