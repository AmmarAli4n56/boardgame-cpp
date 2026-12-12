#include "FiveByFive_Game.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>

FiveByFiveBoard::FiveByFiveBoard()
    : bgf::Board<char>(SIZE, SIZE, BLANK) {
}

bool FiveByFiveBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (n_moves >= MAX_MOVES) {
        return false;
    }

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool FiveByFiveBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

int FiveByFiveBoard::count_sequences(char symbol) const {
    static const int DR[4] = { 0, 1, 1, 1 };
    static const int DC[4] = { 1, 0, 1, -1 };
    int total = 0;

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            for (int d = 0; d < 4; ++d) {
                int r2 = r + 2 * DR[d];
                int c2 = c + 2 * DC[d];
                if (!in_bounds(r2, c2)) {
                    continue;
                }
                if (board[r][c] == symbol &&
                    board[r + DR[d]][c + DC[d]] == symbol &&
                    board[r2][c2] == symbol) {
                    ++total;
                }
            }
        }
    }
    return total;
}

bool FiveByFiveBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();
    if (n_moves < MAX_MOVES) {
        return false;
    }
    return count_sequences(s) > count_sequences(other(s));
}

bool FiveByFiveBoard::is_lose(const bgf::Player<char>& player) const {
    char s = player.get_symbol();
    if (n_moves < MAX_MOVES) {
        return false;
    }
    return count_sequences(s) < count_sequences(other(s));
}

bool FiveByFiveBoard::is_draw(const bgf::Player<char>& player) const {
    char s = player.get_symbol();
    if (n_moves < MAX_MOVES) {
        return false;
    }
    return count_sequences(s) == count_sequences(other(s));
}

int FiveByFiveBoard::evaluate_for(char symbol) const {
    static const int DR[4] = { 0, 1, 1, 1 };
    static const int DC[4] = { 1, 0, 1, -1 };
    static const int WEIGHT[4] = { 0, 1, 10, 100 };
    char opp = other(symbol);
    int value = 0;

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            for (int d = 0; d < 4; ++d) {
                if (!in_bounds(r + 2 * DR[d], c + 2 * DC[d])) {
                    continue;
                }
                int mine = 0;
                int theirs = 0;
                for (int k = 0; k < 3; ++k) {
                    char cell = board[r + k * DR[d]][c + k * DC[d]];
                    if (cell == symbol) {
                        ++mine;
                    } else if (cell == opp) {
                        ++theirs;
                    }
                }
                if (theirs == 0) {
                    value += WEIGHT[mine];
                } else if (mine == 0) {
                    value -= WEIGHT[theirs];
                }
            }
        }
    }
    return value;
}

std::unique_ptr<bgf::Board<char>> FiveByFiveBoard::clone() const {
    return std::make_unique<FiveByFiveBoard>(*this);
}

std::vector<bgf::Move<char>> FiveByFiveBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    if (n_moves >= MAX_MOVES) {
        return moves;
    }
    moves.reserve(SIZE * SIZE - n_moves);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

FiveByFiveMinimaxPlayer::FiveByFiveMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char FiveByFiveMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int FiveByFiveMinimaxPlayer::depth_for(int moves_left) const {
    if (moves_left > 18) return 3;
    if (moves_left > 14) return 4;
    if (moves_left > 12) return 5;
    if (moves_left > 10) return 6;
    return moves_left;
}

int FiveByFiveMinimaxPlayer::leaf_value(const FiveByFiveBoard& b) const {
    if (b.is_finished()) {
        int diff = b.get_score(this->symbol) - b.get_score(opponent_symbol());
        if (diff > 0) return WIN_VALUE + diff;
        if (diff < 0) return -WIN_VALUE + diff;
        return 0;
    }
    return b.evaluate_for(this->symbol);
}

void FiveByFiveMinimaxPlayer::order_moves(std::vector<bgf::Move<char>>& moves) {
    std::stable_sort(moves.begin(), moves.end(),
        [](const bgf::Move<char>& a, const bgf::Move<char>& b) {
            int da = std::abs(a.get_x() - 2) + std::abs(a.get_y() - 2);
            int db = std::abs(b.get_x() - 2) + std::abs(b.get_y() - 2);
            return da < db;
        });
}

int FiveByFiveMinimaxPlayer::minimax(FiveByFiveBoard& b, int depth, int alpha, int beta, bool maximizing) const {
    if (b.is_finished() || depth == 0) {
        return leaf_value(b);
    }

    char mover = maximizing ? this->symbol : opponent_symbol();
    std::vector<bgf::Move<char>> moves = b.get_valid_moves(mover);
    if (moves.empty()) {
        return leaf_value(b);
    }
    order_moves(moves);

    if (maximizing) {
        int best = -INF;
        for (const auto& move : moves) {
            b.update_board(move);
            best = std::max(best, minimax(b, depth - 1, alpha, beta, false));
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
        best = std::min(best, minimax(b, depth - 1, alpha, beta, true));
        b.undo_move(move);
        beta = std::min(beta, best);
        if (alpha >= beta) {
            break;
        }
    }
    return best;
}

std::optional<bgf::Move<char>> FiveByFiveMinimaxPlayer::choose_move() {
    const bgf::Board<char>* real = this->get_board_ptr();
    if (!real) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> copy = real->clone();
    FiveByFiveBoard* sim = dynamic_cast<FiveByFiveBoard*>(copy.get());
    if (!sim) return std::nullopt;

    std::vector<bgf::Move<char>> moves = sim->get_valid_moves(this->symbol);
    if (moves.empty()) return std::nullopt;
    order_moves(moves);

    int moves_left = sim->get_rows() * sim->get_columns() - 1 - sim->get_n_moves();
    int depth = depth_for(moves_left); //depth_for(moves_left) decides how many moves ahead the AI searches. Fewer moves left means it can look further, and with 10 or fewer left it looks to the end of the game.

    int best_score = -INF;
    std::optional<bgf::Move<char>> best_move = std::nullopt;
    int alpha = -INF;

    for (const auto& move : moves) {
        sim->update_board(move);
        int score = minimax(*sim, depth - 1, alpha, INF, false);
        sim->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
        alpha = std::max(alpha, best_score);
    }

    return best_move;
}

FiveByFiveConsoleUI::FiveByFiveConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

void FiveByFiveConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    bgf::ConsoleUI<char>::display_board_matrix(matrix);
    if (board_ref) {
        std::cout << "Score -> X: " << board_ref->get_score('X')
                  << "   O: " << board_ref->get_score('O') << "\n\n";
    }
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FiveByFiveConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<FiveByFiveMinimaxPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> FiveByFiveConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter row and column (0 to 4): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 4 || y < 0 || y > 4) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 4: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}

void play_five_by_five() {
    auto ui = std::make_shared<FiveByFiveConsoleUI>();
    auto board = std::make_shared<FiveByFiveBoard>();
    ui->set_board(board);
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}