#include "FourInARow_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <utility>

// Creates an empty 6x7 board.
FourInRowBoard::FourInRowBoard()
    : bgf::Board<char>(ROWS, COLUMNS, BLANK) {
}

// Searches from the bottom row upwards for the first empty cell in the column.
int FourInRowBoard::lowest_empty_row(int column) const {
    if (column < 0 || column >= COLUMNS) {
        return -1;
    }
    for (int row = ROWS - 1; row >= 0; --row) {
        if (board[row][column] == BLANK) {
            return row;
        }
    }
    return -1;
}

// A move is valid only if it is placed in the lowest empty cell of its column.
bool FourInRowBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char symbol = move.get_symbol();

    if ((symbol != 'X' && symbol != 'O') || x < 0 || x != lowest_empty_row(y)) {
        return false;
    }

    board[x][y] = symbol;
    ++n_moves;
    return true;
}

// Removes the top mark from the column.
bool FourInRowBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] != move.get_symbol() || x != lowest_empty_row(y) + 1) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

// Checks if there are four cells with the same symbol in a line
// starting at (row, column) and moving in the given direction.
bool FourInRowBoard::is_line_from(int row, int column, int row_step, int column_step, char symbol) const {
    for (int i = 0; i < CONNECT; ++i) {
        int r = row + i * row_step;
        int c = column + i * column_step;
        if (!in_bounds(r, c) || board[r][c] != symbol) {
            return false;
        }
    }
    return true;
}

// Tries every cell as the start of a line in 4 directions:
// horizontal, vertical, diagonal down-right and diagonal down-left.
bool FourInRowBoard::has_four(char symbol) const {
    if (symbol == BLANK) {
        return false;
    }

    const int directions[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };
    for (int row = 0; row < ROWS; ++row) {
        for (int column = 0; column < COLUMNS; ++column) {
            for (const auto& d : directions) {
                if (is_line_from(row, column, d[0], d[1], symbol)) {
                    return true;
                }
            }
        }
    }
    return false;
}

// The player wins when he has four marks in a row.
bool FourInRowBoard::is_win(const bgf::Player<char>& player) const {
    return has_four(player.get_symbol());
}

// Draw: the board is full (42 moves) and nobody has four in a row.
bool FourInRowBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == ROWS * COLUMNS && !is_win(player);
}

// Returns a copy of the board (used by the AI to simulate moves).
std::unique_ptr<bgf::Board<char>> FourInRowBoard::clone() const {
    return std::make_unique<FourInRowBoard>(*this);
}

// Returns one move for every column that is not full.
std::vector<bgf::Move<char>> FourInRowBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int column = 0; column < COLUMNS; ++column) {
        int row = lowest_empty_row(column);
        if (row >= 0) {
            moves.emplace_back(row, column, symbol);
        }
    }
    return moves;
}

FourInRowMinimaxPlayer::FourInRowMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char FourInRowMinimaxPlayer::opponent_symbol() const {
    return symbol == 'X' ? 'O' : 'X';
}

// Checks center columns first since they are stronger and speed up pruning.
std::vector<bgf::Move<char>> FourInRowMinimaxPlayer::ordered_moves(const FourInRowBoard& board, char turn_symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int column : { 3, 2, 4, 1, 5, 0, 6 }) {
        int row = board.lowest_empty_row(column);
        if (row >= 0) {
            moves.emplace_back(row, column, turn_symbol);
        }
    }
    return moves;
}

// Scores the board based on center control and open lines of 2 or 3 marks.
int FourInRowMinimaxPlayer::evaluate(const FourInRowBoard& board) const {
    const int directions[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };
    char other = opponent_symbol();
    int score = 0;

    // Center column bonus.
    for (int row = 0; row < FourInRowBoard::ROWS; ++row) {
        char center = board.get_cell(row, FourInRowBoard::COLUMNS / 2);
        if (center == symbol) {
            score += 6;
        }
        else if (center == other) {
            score -= 6;
        }
    }

    // Score every group of 4 cells.
    for (int row = 0; row < FourInRowBoard::ROWS; ++row) {
        for (int column = 0; column < FourInRowBoard::COLUMNS; ++column) {
            for (const auto& d : directions) {
                int mine = 0;
                int theirs = 0;
                bool inside = true;

                for (int i = 0; i < FourInRowBoard::CONNECT; ++i) {
                    int r = row + i * d[0];
                    int c = column + i * d[1];
                    if (!board.in_bounds(r, c)) {
                        inside = false;
                        break;
                    }
                    if (board.get_cell(r, c) == symbol) {
                        ++mine;
                    }
                    else if (board.get_cell(r, c) == other) {
                        ++theirs;
                    }
                }

                if (!inside || (mine > 0 && theirs > 0)) {
                    continue;
                }
                if (mine == 3) {
                    score += 50;
                }
                else if (mine == 2) {
                    score += 10;
                }
                else if (theirs == 3) {
                    score -= 80;
                }
                else if (theirs == 2) {
                    score -= 10;
                }
            }
        }
    }

    return score;
}

// Minimax search with Alpha-Beta pruning up to MAX_DEPTH.
int FourInRowMinimaxPlayer::minimax(FourInRowBoard& board, int depth, int alpha, int beta, bool is_maximizing) const {
    // Base cases: someone won, the board is full, or the depth limit is reached.
    if (is_maximizing && board.has_four(opponent_symbol())) {
        return -WIN_SCORE - depth;
    }
    if (!is_maximizing && board.has_four(symbol)) {
        return WIN_SCORE + depth;
    }
    if (board.get_n_moves() == FourInRowBoard::ROWS * FourInRowBoard::COLUMNS) {
        return 0;
    }
    if (depth == 0) {
        return evaluate(board);
    }

    int best_score = is_maximizing ? std::numeric_limits<int>::min()
        : std::numeric_limits<int>::max();
    char turn_symbol = is_maximizing ? symbol : opponent_symbol();

    for (const auto& move : ordered_moves(board, turn_symbol)) {
        board.update_board(move);
        int score = minimax(board, depth - 1, alpha, beta, !is_maximizing);
        board.undo_move(move);

        if (is_maximizing) {
            best_score = std::max(best_score, score);
            alpha = std::max(alpha, best_score);
        }
        else {
            best_score = std::min(best_score, score);
            beta = std::min(beta, best_score);
        }

        // Prune: the other side will never allow this branch.
        if (alpha >= beta) {
            break;
        }
    }
    return best_score;
}

// Simulates each possible move on a copy of the board and picks the best one.
std::optional<bgf::Move<char>> FourInRowMinimaxPlayer::choose_move() {
    const auto* current = dynamic_cast<const FourInRowBoard*>(get_board_ptr());
    if (!current) {
        return std::nullopt;
    }

    FourInRowBoard simulation = *current;
    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move;

    for (const auto& move : ordered_moves(simulation, symbol)) {
        simulation.update_board(move);
        int score = minimax(simulation, MAX_DEPTH - 1, best_score, std::numeric_limits<int>::max(), false);
        simulation.undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }
    return best_move;
}


FourInRowConsoleUI::FourInRowConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

// Player X plays first and Player O plays second.
// Each player chooses a name and a type (Human, Random or Smart AI).
std::array<std::shared_ptr<bgf::Player<char>>, 2> FourInRowConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<FourInRowMinimaxPlayer>(name, symbol);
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
// Reads column (0-6) and drops the mark into its lowest empty row.
std::optional<bgf::Move<char>> FourInRowConsoleUI::get_human_move(const bgf::Player<char>& player) {
    const auto* board = dynamic_cast<const FourInRowBoard*>(player.get_board_ptr());
    if (!board) {
        return std::nullopt;
    }

    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter column (0 to 6): ";

    std::string line;
    while (std::getline(std::cin >> std::ws, line)) {
        if (line.size() == 1 && line[0] >= '0' && line[0] <= '6') {
            int column = line[0] - '0';
            return bgf::Move<char>(board->lowest_empty_row(column), column, player.get_symbol());
        }
        std::cout << "Invalid input. Enter a number between 0 and 6: ";
    }
    return std::nullopt;
}

// Creates the board, the UI and the players, then runs the game loop.
void play_four_in_row() {
    auto board = std::make_shared<FourInRowBoard>();
    auto ui = std::make_shared<FourInRowConsoleUI>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}