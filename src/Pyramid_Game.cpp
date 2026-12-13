#include "Pyramid_Game.h"
#include <iostream>

const char BLANK = ' ';       // empty playable cell
const char OUTSIDE = '#';     // cell that is not part of the pyramid
const int PYRAMID_ROWS = 3;
const int PYRAMID_COLS = 5;

//PyramidBoard 

PyramidBoard::PyramidBoard()
    : bgf::Board<char>(PYRAMID_ROWS, PYRAMID_COLS, OUTSIDE) {
    // open only the cells that belong to the pyramid
    board[0][2] = BLANK;
    for (int j = 1; j <= 3; ++j) board[1][j] = BLANK;
    for (int j = 0; j <= 4; ++j) board[2][j] = BLANK;
}

bool PyramidBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    // '#' cells are never equal to BLANK, so they are rejected here as well
    if (!in_bounds(x, y) || board[x][y] != BLANK) return false;

    board[x][y] = move.get_symbol();
    ++n_moves;
    return true;
}

bool PyramidBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK || board[x][y] == OUTSIDE) return false;

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool PyramidBoard::is_line(int r1, int c1, int r2, int c2, int r3, int c3, char s) const {
    return board[r1][c1] == s && board[r2][c2] == s && board[r3][c3] == s;
}

bool PyramidBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    // row 1 (the middle row has exactly 3 cells)
    if (is_line(1, 1, 1, 2, 1, 3, s)) return true;

    // row 2 (the base has 5 cells -> 3 possible groups of three)
    for (int j = 0; j <= 2; ++j) {
        if (is_line(2, j, 2, j + 1, 2, j + 2, s)) return true;
    }

    // the only vertical line of 3 is column 2
    if (is_line(0, 2, 1, 2, 2, 2, s)) return true;

    // the two diagonals starting at the top
    if (is_line(0, 2, 1, 1, 2, 0, s)) return true;
    if (is_line(0, 2, 1, 3, 2, 4, s)) return true;

    return false;
}

bool PyramidBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> PyramidBoard::clone() const {
    return std::unique_ptr<bgf::Board<char>>(new PyramidBoard(*this));
}

std::vector<bgf::Move<char>> PyramidBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) moves.push_back(bgf::Move<char>(i, j, symbol));
        }
    }
    return moves;
}

//  PyramidSmartPlayer  

PyramidSmartPlayer::PyramidSmartPlayer(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {
}

char PyramidSmartPlayer::opponent_symbol() const {
    if (symbol == 'X') return 'O';
    return 'X';
}

int PyramidSmartPlayer::minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const {
    bgf::Player<char> me("me", symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp("opp", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(me)) return 10 - depth;
    if (sim_board.is_win(opp)) return depth - 10;
    if (sim_board.is_draw(me)) return 0;

    char who = is_maximizing ? symbol : opponent_symbol();
    int best = is_maximizing ? -100 : 100;

    std::vector<bgf::Move<char>> moves = sim_board.get_valid_moves(who);
    for (const bgf::Move<char>& m : moves) {
        sim_board.update_board(m);
        int score = minimax(sim_board, depth + 1, !is_maximizing);
        sim_board.undo_move(m);

        if (is_maximizing && score > best) best = score;
        if (!is_maximizing && score < best) best = score;
    }
    return best;
}

std::optional<bgf::Move<char>> PyramidSmartPlayer::choose_move() {
    const bgf::Board<char>* real_board = get_board_ptr();
    if (real_board == nullptr) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = real_board->clone();
    std::vector<bgf::Move<char>> moves = sim_board->get_valid_moves(symbol);
    if (moves.empty()) return std::nullopt;

    int best_score = -100;
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    for (const bgf::Move<char>& m : moves) {
        sim_board->update_board(m);
        int score = minimax(*sim_board, 1, false);
        sim_board->undo_move(m);

        if (score > best_score) {
            best_score = score;
            best_move = m;
        }
    }
    return best_move;
}

//  PyramidConsoleUI 

PyramidConsoleUI::PyramidConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::shared_ptr<bgf::Player<char>> PyramidConsoleUI::create_player(const std::string& label, char symbol) {
    std::string name = prompt_player_name(label);
    bgf::PlayerType type = prompt_player_type(label);

    if (type == bgf::PlayerType::RANDOM)
        return std::shared_ptr<bgf::Player<char>>(new bgf::RandomPlayer<char>(name, symbol));
    if (type == bgf::PlayerType::AI)
        return std::shared_ptr<bgf::Player<char>>(new PyramidSmartPlayer(name, symbol));
    return std::shared_ptr<bgf::Player<char>>(new bgf::Player<char>(name, symbol, bgf::PlayerType::HUMAN));
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> PyramidConsoleUI::setup_players() {
    std::shared_ptr<bgf::Player<char>> first = create_player("Player X", 'X');
    std::shared_ptr<bgf::Player<char>> second = create_player("Player O", 'O');
    return { first, second };
}

std::optional<bgf::Move<char>> PyramidConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;

    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter row (0-2) and column (0-4): ";

    while (!(std::cin >> x >> y) || x < 0 || x >= PYRAMID_ROWS || y < 0 || y >= PYRAMID_COLS) {
        std::cin.clear();
        std::cin.ignore(1000, '\n');
        std::cout << "Invalid input. Row 0-2 and column 0-4: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}

//  Entry point 

void play_pyramid() {
    std::shared_ptr<PyramidConsoleUI> ui(new PyramidConsoleUI());
    std::shared_ptr<PyramidBoard> board(new PyramidBoard());
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
