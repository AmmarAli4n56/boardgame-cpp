#include "Numerical_Game.h"
#include <iostream>
#include <iomanip>

const int BLANK = 0;         // empty cell
const int TARGET_SUM = 15;   // a line must add up to this to win

//NumericalBoard 

NumericalBoard::NumericalBoard()
    : bgf::Board<int>(3, 3, BLANK) {
    for (int i = 0; i < 10; ++i) used[i] = false;
}

bool NumericalBoard::update_board(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();
    int number = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) return false;
    if (number < 1 || number > 9 || used[number]) return false;

    // The odd player plays on even-numbered turns (0, 2, 4...), the even player on odd ones.
    bool odd_players_turn = (n_moves % 2 == 0);
    if ((number % 2 == 1) != odd_players_turn) return false;

    board[x][y] = number;
    used[number] = true;
    history.push_back(std::pair<int, int>(x, y));
    ++n_moves;
    return true;
}

bool NumericalBoard::undo_move(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();

    // Only the most recent move can be undone
    if (history.empty()) return false;
    if (history.back().first != x || history.back().second != y) return false;

    used[board[x][y]] = false;
    board[x][y] = BLANK;
    history.pop_back();
    --n_moves;
    return true;
}

bool NumericalBoard::is_target_line(int r1, int c1, int r2, int c2, int r3, int c3) const {
    int a = board[r1][c1];
    int b = board[r2][c2];
    int c = board[r3][c3];
    return a != BLANK && b != BLANK && c != BLANK && a + b + c == TARGET_SUM;
}

bool NumericalBoard::has_line_with_target_sum() const {
    for (int i = 0; i < 3; ++i) {
        if (is_target_line(i, 0, i, 1, i, 2)) return true;   // row i
        if (is_target_line(0, i, 1, i, 2, i)) return true;   // column i
    }
    return is_target_line(0, 0, 1, 1, 2, 2) || is_target_line(0, 2, 1, 1, 2, 0);
}

bool NumericalBoard::is_win(const bgf::Player<int>& player) const {
    if (history.empty()) return false;

    // A line summing to 15 is always completed by the last move (the game stops right away),
    // so the winner is the player whose parity matches the last number placed.
    std::pair<int, int> last = history.back();
    int last_number = board[last.first][last.second];
    if (last_number % 2 != player.get_symbol() % 2) return false;

    return has_line_with_target_sum();
}

bool NumericalBoard::is_draw(const bgf::Player<int>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::unique_ptr<bgf::Board<int>> NumericalBoard::clone() const {
    return std::unique_ptr<bgf::Board<int>>(new NumericalBoard(*this));
}

std::vector<bgf::Move<int>> NumericalBoard::get_valid_moves(int symbol) const {
    std::vector<bgf::Move<int>> moves;
    int parity = symbol % 2;

    for (int number = 1; number <= 9; ++number) {
        if (number % 2 != parity || used[number]) continue;
        for (int i = 0; i < rows; ++i) {
            for (int j = 0; j < columns; ++j) {
                if (board[i][j] == BLANK) moves.push_back(bgf::Move<int>(i, j, number));
            }
        }
    }
    return moves;
}

//NumericalSmartPlayer 

NumericalSmartPlayer::NumericalSmartPlayer(std::string name, int symbol)
    : bgf::Player<int>(name, symbol, bgf::PlayerType::AI) {
}

std::optional<bgf::Move<int>> NumericalSmartPlayer::choose_move() {
    const bgf::Board<int>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    // Work on a private copy so the real board is never touched
    std::unique_ptr<bgf::Board<int>> sim = board->clone();
    if (!sim) return std::nullopt;

    std::vector<bgf::Move<int>> candidates = sim->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    bgf::Player<int> opponent("Opponent", this->symbol % 2 == 1 ? 2 : 1, bgf::PlayerType::HUMAN);

    for (const bgf::Move<int>& move : candidates) {
        sim->update_board(move);

        if (sim->is_win(*this)) {          // 1) immediate win
            sim->undo_move(move);
            return move;
        }

        // 2) can the opponent win right after this move?
        bool opponent_can_win = false;
        std::vector<bgf::Move<int>> replies = sim->get_valid_moves(opponent.get_symbol());
        for (const bgf::Move<int>& reply : replies) {
            sim->update_board(reply);
            if (sim->is_win(opponent)) opponent_can_win = true;
            sim->undo_move(reply);
        }

        sim->undo_move(move);
        if (!opponent_can_win) return move; // first safe move
    }

    return candidates[0];                   // every move loses: just play the first one
}

//NumericalConsoleUI

NumericalConsoleUI::NumericalConsoleUI()
    : bgf::ConsoleUI<int>(3) {
}

void NumericalConsoleUI::display_board_matrix(const std::vector<std::vector<int>>& matrix) const {
    if (matrix.empty() || matrix[0].empty()) return;

    int rows = static_cast<int>(matrix.size());
    int cols = static_cast<int>(matrix[0].size());
    std::string line = "\n   " + std::string((cell_width + 2) * cols, '-') + "\n";

    std::cout << "\n    ";
    for (int j = 0; j < cols; ++j) std::cout << std::setw(cell_width + 1) << j;
    std::cout << line;

    for (int i = 0; i < rows; ++i) {
        std::cout << std::setw(2) << i << " |";
        for (int j = 0; j < cols; ++j) {
            if (matrix[i][j] == 0) std::cout << std::setw(cell_width) << ' ' << " |";
            else                   std::cout << std::setw(cell_width) << matrix[i][j] << " |";
        }
        std::cout << line;
    }
    std::cout << std::endl;
}

std::shared_ptr<bgf::Player<int>> NumericalConsoleUI::create_player(const std::string& label, int symbol) {
    std::string name = prompt_player_name(label);
    bgf::PlayerType type = prompt_player_type(label);

    if (type == bgf::PlayerType::RANDOM)
        return std::shared_ptr<bgf::Player<int>>(new bgf::RandomPlayer<int>(name, symbol));
    if (type == bgf::PlayerType::AI)
        return std::shared_ptr<bgf::Player<int>>(new NumericalSmartPlayer(name, symbol));
    return std::shared_ptr<bgf::Player<int>>(new bgf::Player<int>(name, symbol, bgf::PlayerType::HUMAN));
}

std::array<std::shared_ptr<bgf::Player<int>>, 2> NumericalConsoleUI::setup_players() {
    std::shared_ptr<bgf::Player<int>> first = create_player("Player 1 (odd numbers: 1 3 5 7 9, plays first)", 1);
    std::shared_ptr<bgf::Player<int>> second = create_player("Player 2 (even numbers: 2 4 6 8)", 2);
    return { first, second };
}

std::optional<bgf::Move<int>> NumericalConsoleUI::get_human_move(const bgf::Player<int>& player) {
    bool odd = (player.get_symbol() % 2 == 1);
    int x, y, number;

    std::cout << "\n" << player.get_name() << ", enter row, column and number ("
        << (odd ? "odd: 1 3 5 7 9" : "even: 2 4 6 8") << "): ";

    while (!(std::cin >> x >> y >> number) || x < 0 || x > 2 || y < 0 || y > 2
        || number < 1 || number > 9 || (number % 2 == 1) != odd) {
        std::cin.clear();
        std::cin.ignore(1000, '\n');
        std::cout << "Invalid input. Row/column 0-2 and a "
            << (odd ? "odd" : "even") << " number: ";
    }

    return bgf::Move<int>(x, y, number);
}

// Entry point

void play_numerical() {
    std::shared_ptr<NumericalConsoleUI> ui(new NumericalConsoleUI());
    std::shared_ptr<NumericalBoard> board(new NumericalBoard());
    std::array<std::shared_ptr<bgf::Player<int>>, 2> players = ui->setup_players();

    bgf::GameEngine<int> game(board, players, ui);
    game.run();
}
