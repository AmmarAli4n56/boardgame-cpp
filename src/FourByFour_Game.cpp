#include "FourByFour_Game.h"
#include <iostream>
#include <cstdlib>
#include <ctime>

const char BLANK = ' ';
const int SIZE = 4;
const int MAX_MOVES = 100;       // draw limit (assumption, see header)
const int SEARCH_DEPTH = 4;      // how many moves ahead the Smart AI looks

// direction steps: up, down, left, right
const int DX[4] = { -1, 1, 0, 0 };
const int DY[4] = { 0, 0, -1, 1 };

//   Tic4x4Board  

Tic4x4Board::Tic4x4Board()
    : bgf::Board<char>(SIZE, SIZE, BLANK) {
    board[0][0] = 'X'; board[0][1] = 'O'; board[0][2] = 'X'; board[0][3] = 'O';
    board[3][0] = 'O'; board[3][1] = 'X'; board[3][2] = 'O'; board[3][3] = 'X';
}

bool Tic4x4Board::update_board(const bgf::Move<char>& move) {
    if (!move.has_origin()) return false;

    int to_x = move.get_x();
    int to_y = move.get_y();
    int from_x = move.get_from_x().value();
    int from_y = move.get_from_y().value();
    char s = move.get_symbol();

    if (!in_bounds(to_x, to_y) || !in_bounds(from_x, from_y)) return false;
    if (board[from_x][from_y] != s) return false;        // must move one of your own tokens
    if (board[to_x][to_y] != BLANK) return false;        // destination must be empty

    // exactly one step, horizontally or vertically
    int distance = abs(to_x - from_x) + abs(to_y - from_y);
    if (distance != 1) return false;

    board[from_x][from_y] = BLANK;
    board[to_x][to_y] = s;
    ++n_moves;
    return true;
}

bool Tic4x4Board::undo_move(const bgf::Move<char>& move) {
    if (!move.has_origin()) return false;

    int to_x = move.get_x();
    int to_y = move.get_y();
    int from_x = move.get_from_x().value();
    int from_y = move.get_from_y().value();
    char s = move.get_symbol();

    if (!in_bounds(to_x, to_y) || !in_bounds(from_x, from_y)) return false;
    if (board[to_x][to_y] != s || board[from_x][from_y] != BLANK) return false;

    board[to_x][to_y] = BLANK;
    board[from_x][from_y] = s;
    --n_moves;
    return true;
}

bool Tic4x4Board::is_line(int r1, int c1, int r2, int c2, int r3, int c3, char s) const {
    return board[r1][c1] == s && board[r2][c2] == s && board[r3][c3] == s;
}

bool Tic4x4Board::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    for (int i = 0; i < SIZE; ++i) {
        for (int j = 0; j < SIZE; ++j) {
            // three in a row starting at (i, j) going right, down, down-right, down-left
            if (j + 2 < SIZE && is_line(i, j, i, j + 1, i, j + 2, s)) return true;
            if (i + 2 < SIZE && is_line(i, j, i + 1, j, i + 2, j, s)) return true;
            if (i + 2 < SIZE && j + 2 < SIZE && is_line(i, j, i + 1, j + 1, i + 2, j + 2, s)) return true;
            if (i + 2 < SIZE && j - 2 >= 0 && is_line(i, j, i + 1, j - 1, i + 2, j - 2, s)) return true;
        }
    }
    return false;
}

bool Tic4x4Board::is_draw(const bgf::Player<char>& player) const {
    if (is_win(player)) return false;
    if (n_moves >= MAX_MOVES) return true;

    // the next player to move must have at least one legal move
    char other = (player.get_symbol() == 'X') ? 'O' : 'X';
    return get_valid_moves(other).empty();
}

std::unique_ptr<bgf::Board<char>> Tic4x4Board::clone() const {
    return std::unique_ptr<bgf::Board<char>>(new Tic4x4Board(*this));
}

std::vector<bgf::Move<char>> Tic4x4Board::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;

    for (int i = 0; i < SIZE; ++i) {
        for (int j = 0; j < SIZE; ++j) {
            if (board[i][j] != symbol) continue;

            for (int d = 0; d < 4; ++d) {
                int ni = i + DX[d];
                int nj = j + DY[d];
                if (in_bounds(ni, nj) && board[ni][nj] == BLANK)
                    moves.push_back(bgf::Move<char>(ni, nj, symbol, i, j));
            }
        }
    }
    return moves;
}

//   Tic4x4SmartPlayer  

Tic4x4SmartPlayer::Tic4x4SmartPlayer(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {
    srand((unsigned)time(0));
}

char Tic4x4SmartPlayer::opponent_symbol() const {
    if (symbol == 'X') return 'O';
    return 'X';
}

// How good is the board for me? Look at every group of 3 cells in a line.
// A group with only my tokens is good (more tokens = better),
// a group with only the opponent's tokens is bad.
int Tic4x4SmartPlayer::evaluate(const std::vector<std::vector<char>>& b) const {
    const int WEIGHT[4] = { 0, 1, 10, 100 };
    char opp = opponent_symbol();
    int dx[4] = { 0, 1, 1, 1 };
    int dy[4] = { 1, 0, 1, -1 };
    int value = 0;

    for (int i = 0; i < SIZE; ++i) {
        for (int j = 0; j < SIZE; ++j) {
            for (int d = 0; d < 4; ++d) {
                int end_x = i + 2 * dx[d];
                int end_y = j + 2 * dy[d];
                if (end_x < 0 || end_x >= SIZE || end_y < 0 || end_y >= SIZE) continue;

                int mine = 0;
                int theirs = 0;
                for (int k = 0; k < 3; ++k) {
                    char cell = b[i + k * dx[d]][j + k * dy[d]];
                    if (cell == symbol) ++mine;
                    else if (cell == opp) ++theirs;
                }
                if (theirs == 0) value += WEIGHT[mine];
                else if (mine == 0) value -= WEIGHT[theirs];
            }
        }
    }
    return value;
}

int Tic4x4SmartPlayer::minimax(bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool is_maximizing) const {
    bgf::Player<char> me("me", symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp("opp", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(me)) return 1000 - depth;
    if (sim_board.is_win(opp)) return depth - 1000;
    if (depth >= SEARCH_DEPTH) return evaluate(sim_board.get_display_matrix());

    char who = is_maximizing ? symbol : opponent_symbol();
    std::vector<bgf::Move<char>> moves = sim_board.get_valid_moves(who);
    if (moves.empty()) return 0;

    int best = is_maximizing ? -100000 : 100000;
    for (const bgf::Move<char>& m : moves) {
        sim_board.update_board(m);
        int score = minimax(sim_board, depth + 1, alpha, beta, !is_maximizing);
        sim_board.undo_move(m);

        if (is_maximizing) {
            if (score > best) best = score;
            if (best > alpha) alpha = best;
        }
        else {
            if (score < best) best = score;
            if (best < beta) beta = best;
        }
        if (alpha >= beta) break;     // the other player would never allow this branch
    }
    return best;
}

std::optional<bgf::Move<char>> Tic4x4SmartPlayer::choose_move() {
    const bgf::Board<char>* real_board = get_board_ptr();
    if (real_board == nullptr) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = real_board->clone();
    std::vector<bgf::Move<char>> moves = sim_board->get_valid_moves(symbol);
    if (moves.empty()) return std::nullopt;

    int best_score = -100000;
    std::vector<bgf::Move<char>> best_moves;

    for (const bgf::Move<char>& m : moves) {
        sim_board->update_board(m);
        int score = minimax(*sim_board, 1, -100000, 100000, false);
        sim_board->undo_move(m);

        if (score > best_score) {
            best_score = score;
            best_moves.clear();
            best_moves.push_back(m);
        }
        else if (score == best_score) {
            best_moves.push_back(m);
        }
    }

    // several moves can be equally good: pick one at random so the game does not repeat itself
    return best_moves[rand() % best_moves.size()];
}

//   Tic4x4ConsoleUI  

Tic4x4ConsoleUI::Tic4x4ConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::shared_ptr<bgf::Player<char>> Tic4x4ConsoleUI::create_player(const std::string& label, char symbol) {
    std::string name = prompt_player_name(label);
    bgf::PlayerType type = prompt_player_type(label);

    if (type == bgf::PlayerType::RANDOM)
        return std::shared_ptr<bgf::Player<char>>(new bgf::RandomPlayer<char>(name, symbol));
    if (type == bgf::PlayerType::AI)
        return std::shared_ptr<bgf::Player<char>>(new Tic4x4SmartPlayer(name, symbol));
    return std::shared_ptr<bgf::Player<char>>(new bgf::Player<char>(name, symbol, bgf::PlayerType::HUMAN));
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> Tic4x4ConsoleUI::setup_players() {
    std::shared_ptr<bgf::Player<char>> first = create_player("Player X", 'X');
    std::shared_ptr<bgf::Player<char>> second = create_player("Player O", 'O');
    return { first, second };
}

std::optional<bgf::Move<char>> Tic4x4ConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int from_x, from_y, to_x, to_y;

    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter: from_row from_col to_row to_col (0-3): ";

    while (!(std::cin >> from_x >> from_y >> to_x >> to_y)
        || from_x < 0 || from_x >= SIZE || from_y < 0 || from_y >= SIZE
        || to_x < 0 || to_x >= SIZE || to_y < 0 || to_y >= SIZE) {
        std::cin.clear();
        std::cin.ignore(1000, '\n');
        std::cout << "Invalid input. Enter four numbers from 0 to 3: ";
    }

    return bgf::Move<char>(to_x, to_y, player.get_symbol(), from_x, from_y);
}

//   Entry point  

void play_four_by_four() {
    std::shared_ptr<Tic4x4ConsoleUI> ui(new Tic4x4ConsoleUI());
    std::shared_ptr<Tic4x4Board> board(new Tic4x4Board());
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
