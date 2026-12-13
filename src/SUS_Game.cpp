#include "SUS_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <sstream>
#include <utility>

// ==================== SUSBoard ====================

// Creates an empty 3x3 board.
SUSBoard::SUSBoard()
    : bgf::Board<char>(SIZE, SIZE, BLANK) {
}

// Checks the row, the column and the two diagonals of the cell (x, y)
// and counts how many of them spell S-U-S.
int SUSBoard::count_sus_through(int x, int y) const {
    auto is_sus = [](char a, char b, char c) { return a == 'S' && b == 'U' && c == 'S'; };
    int count = 0;

    if (is_sus(board[x][0], board[x][1], board[x][2])) {
        ++count;
    }
    if (is_sus(board[0][y], board[1][y], board[2][y])) {
        ++count;
    }
    // The main diagonal is only checked if the cell is on it.
    if (x == y && is_sus(board[0][0], board[1][1], board[2][2])) {
        ++count;
    }
    // The anti-diagonal is only checked if the cell is on it.
    if (x + y == SIZE - 1 && is_sus(board[0][2], board[1][1], board[2][0])) {
        ++count;
    }
    return count;
}

// Returns the score of the letter 'S' or 'U'.
int SUSBoard::get_score(char symbol) const {
    return symbol == 'S' ? scores[0] : scores[1];
}

// Positive means this symbol is winning, negative means losing, zero means equal.
int SUSBoard::score_difference(char symbol) const {
    char other = symbol == 'S' ? 'U' : 'S';
    return get_score(symbol) - get_score(other);
}

// Places the letter on the board, then adds the new sequences to the score
// of the player who made the move. Returns false if the move is not valid.
bool SUSBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char symbol = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK || (symbol != 'S' && symbol != 'U')) {
        return false;
    }

    board[x][y] = symbol;
    ++n_moves;
    scores[symbol == 'S' ? 0 : 1] += count_sus_through(x, y);
    return true;
}

// Removes a move. The points of this move must be subtracted first,
// otherwise the Minimax calculations will be wrong.
bool SUSBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char symbol = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != symbol || (symbol != 'S' && symbol != 'U')) {
        return false;
    }

    scores[symbol == 'S' ? 0 : 1] -= count_sus_through(x, y);
    board[x][y] = BLANK;
    --n_moves;
    return true;
}

// The result is decided only when the board is full (all 9 cells are used).
// Win: more points than the opponent.
bool SUSBoard::is_win(const bgf::Player<char>& player) const {
    return n_moves == SIZE * SIZE && score_difference(player.get_symbol()) > 0;
}

// Lose: fewer points than the opponent.
bool SUSBoard::is_lose(const bgf::Player<char>& player) const {
    return n_moves == SIZE * SIZE && score_difference(player.get_symbol()) < 0;
}

// Draw: both players have the same number of points.
bool SUSBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == SIZE * SIZE && score_difference(player.get_symbol()) == 0;
}

// Returns a copy of the board (used by the AI to simulate the moves).
std::unique_ptr<bgf::Board<char>> SUSBoard::clone() const {
    return std::make_unique<SUSBoard>(*this);
}

// Returns one move for every empty cell.
std::vector<bgf::Move<char>> SUSBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

// ==================== SUSMinimaxPlayer ====================

SUSMinimaxPlayer::SUSMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

// The opponent plays with the other letter.
char SUSMinimaxPlayer::opponent_symbol() const {
    return symbol == 'S' ? 'U' : 'S';
}
int SUSMinimaxPlayer::minimax(SUSBoard& board, bool is_maximizing) const {
    // Base case: the board is full, so the game is over.
    if (board.get_n_moves() == SUSBoard::SIZE * SUSBoard::SIZE) {
        return board.get_score(symbol) - board.get_score(opponent_symbol());
    }

    int best_score = is_maximizing ? std::numeric_limits<int>::min()
        : std::numeric_limits<int>::max();
    char turn_symbol = is_maximizing ? symbol : opponent_symbol();

    for (const auto& move : board.get_valid_moves(turn_symbol)) {
        board.update_board(move);
        int score = minimax(board, !is_maximizing);
        board.undo_move(move);

        best_score = is_maximizing ? std::max(best_score, score)
            : std::min(best_score, score);
    }
    return best_score;
}

// Simulates every possible move on a copy of the board and returns the best one.
std::optional<bgf::Move<char>> SUSMinimaxPlayer::choose_move() {
    const auto* current = dynamic_cast<const SUSBoard*>(get_board_ptr());
    if (!current) {
        return std::nullopt;
    }

    SUSBoard simulation = *current;
    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move;

    for (const auto& move : simulation.get_valid_moves(symbol)) {
        simulation.update_board(move);
        int score = minimax(simulation, false);
        simulation.undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }
    return best_move;
}

// ==================== SUSConsoleUI ====================

SUSConsoleUI::SUSConsoleUI(std::shared_ptr<const SUSBoard> board)
    : bgf::ConsoleUI<char>(3), board(std::move(board)) {
}

// Keeps asking until Player 1 enters S or U (upper or lower case).
char SUSConsoleUI::prompt_symbol() {
    std::cout << "Player 1, choose your letter (S or U): ";

    std::string input;
    while (std::getline(std::cin >> std::ws, input)) {
        if (input == "S" || input == "s") {
            return 'S';
        }
        if (input == "U" || input == "u") {
            return 'U';
        }
        std::cout << "Invalid letter. Enter S or U: ";
    }
    return 'S';
}

// Player 1 chooses a letter and Player 2 gets the other one.
// Then each player chooses a name and a type (Human, Random or Smart AI).
std::array<std::shared_ptr<bgf::Player<char>>, 2> SUSConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<SUSMinimaxPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        };

    char first_symbol = prompt_symbol();
    char second_symbol = first_symbol == 'S' ? 'U' : 'S';
    std::cout << "Player 1 plays " << first_symbol << ", Player 2 plays " << second_symbol << ".\n";

    players = {
        create_player("Player 1", first_symbol),
        create_player("Player 2", second_symbol)
    };
    return players;
}

// Reads "row column" (0-2) and checks there are no extra characters.
std::optional<bgf::Move<char>> SUSConsoleUI::get_human_move(const bgf::Player<char>& player) {
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter row and column (0 to 2): ";

    std::string line;
    while (std::getline(std::cin >> std::ws, line)) {
        std::istringstream input(line);
        int x, y;
        char extra;

        // The "extra" read makes sure there is nothing after the two numbers.
        if (input >> x >> y && !(input >> extra) && x >= 0 && x < SUSBoard::SIZE && y >= 0 && y < SUSBoard::SIZE) {
            return bgf::Move<char>(x, y, player.get_symbol());
        }
        std::cout << "Invalid input. Enter two numbers between 0 and 2: ";
    }
    return std::nullopt;
}

// Prints the board, then the name, letter and score of each player.
void SUSConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    bgf::ConsoleUI<char>::display_board_matrix(matrix);

    for (const auto& player : players) {
        if (player) {
            std::cout << player->get_name() << " (" << player->get_symbol() << "): "
                << board->get_score(player->get_symbol()) << "\n";
        }
    }
}

// Creates the board, the UI and the players, then runs the game loop.
void play_sus() {
    auto board = std::make_shared<SUSBoard>();
    auto ui = std::make_shared<SUSConsoleUI>(board);
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}