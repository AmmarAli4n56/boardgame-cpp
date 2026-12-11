#include "SUS_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <utility>

SUSBoard::SUSBoard()
    : bgf::Board<char>(SIZE, SIZE, BLANK) {
}

bool SUSBoard::is_valid_symbol(char symbol) {
    return symbol == LETTER_S || symbol == LETTER_U;
}

int SUSBoard::score_index(char symbol) {
    return symbol == LETTER_S ? 0 : 1;
}

char SUSBoard::other_symbol(char symbol) {
    return symbol == LETTER_S ? LETTER_U : LETTER_S;
}

bool SUSBoard::is_sus(char first, char second, char third) const {
    return first == LETTER_S && second == LETTER_U && third == LETTER_S;
}

int SUSBoard::count_sus_through(int x, int y) const {
    int count = 0;

    if (is_sus(board[x][0], board[x][1], board[x][2])) {
        ++count;
    }
    if (is_sus(board[0][y], board[1][y], board[2][y])) {
        ++count;
    }
    if (x == y && is_sus(board[0][0], board[1][1], board[2][2])) {
        ++count;
    }
    if (x + y == SIZE - 1 && is_sus(board[0][2], board[1][1], board[2][0])) {
        ++count;
    }

    return count;
}

bool SUSBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char symbol = move.get_symbol();

    if (!in_bounds(x, y) || !is_valid_symbol(symbol) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = symbol;
    ++n_moves;
    scores[score_index(symbol)] += count_sus_through(x, y);
    return true;
}

bool SUSBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char symbol = move.get_symbol();

    if (!in_bounds(x, y) || !is_valid_symbol(symbol) || board[x][y] != symbol) {
        return false;
    }

    scores[score_index(symbol)] -= count_sus_through(x, y);
    board[x][y] = BLANK;
    --n_moves;
    return true;
}

int SUSBoard::get_score(char symbol) const {
    return is_valid_symbol(symbol) ? scores[score_index(symbol)] : 0;
}

bool SUSBoard::is_full() const {
    return n_moves == SIZE * SIZE;
}

int SUSBoard::score_difference(char symbol) const {
    return get_score(symbol) - get_score(other_symbol(symbol));
}

bool SUSBoard::is_win(const bgf::Player<char>& player) const {
    return is_full() && score_difference(player.get_symbol()) > 0;
}

bool SUSBoard::is_lose(const bgf::Player<char>& player) const {
    return is_full() && score_difference(player.get_symbol()) < 0;
}

bool SUSBoard::is_draw(const bgf::Player<char>& player) const {
    return is_full() && score_difference(player.get_symbol()) == 0;
}

std::unique_ptr<bgf::Board<char>> SUSBoard::clone() const {
    return std::make_unique<SUSBoard>(*this);
}

std::vector<bgf::Move<char>> SUSBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;

    if (!is_valid_symbol(symbol)) {
        return moves;
    }

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

SUSMinimaxPlayer::SUSMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char SUSMinimaxPlayer::opponent_symbol() const {
    return symbol == SUSBoard::LETTER_S ? SUSBoard::LETTER_U : SUSBoard::LETTER_S;
}

int SUSMinimaxPlayer::minimax(SUSBoard& board, int alpha, int beta, bool is_maximizing) const {
    if (board.is_full()) {
        return board.get_score(symbol) - board.get_score(opponent_symbol());
    }

    int best_score = is_maximizing ? std::numeric_limits<int>::min()
        : std::numeric_limits<int>::max();
    char turn_symbol = is_maximizing ? symbol : opponent_symbol();

    for (const auto& move : board.get_valid_moves(turn_symbol)) {
        board.update_board(move);
        int score = minimax(board, alpha, beta, !is_maximizing);
        board.undo_move(move);

        if (is_maximizing) {
            best_score = std::max(best_score, score);
            alpha = std::max(alpha, best_score);
        }
        else {
            best_score = std::min(best_score, score);
            beta = std::min(beta, best_score);
        }

        if (alpha >= beta) {
            break;
        }
    }

    return best_score;
}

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
        int score = minimax(simulation, best_score, std::numeric_limits<int>::max(), false);
        simulation.undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

SUSConsoleUI::SUSConsoleUI(std::shared_ptr<const SUSBoard> board)
    : bgf::ConsoleUI<char>(3), board(std::move(board)) {
}

char SUSConsoleUI::prompt_symbol(const std::string& player_name) {
    std::cout << player_name << ", choose your letter (S or U): ";

    std::string input;
    while (std::getline(std::cin >> std::ws, input)) {
        if (input == "S" || input == "s") {
            return SUSBoard::LETTER_S;
        }
        if (input == "U" || input == "u") {
            return SUSBoard::LETTER_U;
        }
        std::cout << "Invalid letter. Enter S or U: ";
    }

    return SUSBoard::LETTER_S;
}

std::shared_ptr<bgf::Player<char>> SUSConsoleUI::create_player(const std::string& name, char symbol, bgf::PlayerType type) const {
    switch (type) {
    case bgf::PlayerType::RANDOM:
        return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
    case bgf::PlayerType::AI:
        return std::make_shared<SUSMinimaxPlayer>(name, symbol);
    case bgf::PlayerType::HUMAN:
    default:
        return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    }
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> SUSConsoleUI::setup_players() {
    std::string first_name = prompt_player_name("Player 1");
    char first_symbol = prompt_symbol(first_name);
    bgf::PlayerType first_type = prompt_player_type("Player 1");
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

    char second_symbol = first_symbol == SUSBoard::LETTER_S ? SUSBoard::LETTER_U : SUSBoard::LETTER_S;

    std::string second_name = prompt_player_name("Player 2");
    std::cout << second_name << ", your letter is " << second_symbol << ".\n";
    bgf::PlayerType second_type = prompt_player_type("Player 2");
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

    players = {
        create_player(first_name, first_symbol, first_type),
        create_player(second_name, second_symbol, second_type)
    };

    return players;
}

std::optional<bgf::Move<char>> SUSConsoleUI::get_human_move(const bgf::Player<char>& player) {
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter row and column (0 to 2): ";

    int x = 0;
    int y = 0;
    std::string rest;

    while (true) {
        if (std::cin >> x >> y) {
            std::getline(std::cin, rest);
            bool has_extra = rest.find_first_not_of(" \t\r") != std::string::npos;

            if (!has_extra && x >= 0 && x < SUSBoard::SIZE && y >= 0 && y < SUSBoard::SIZE) {
                break;
            }
        }
        else {
            if (std::cin.eof()) {
                return std::nullopt;
            }
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }

        std::cout << "Invalid input. Enter two numbers between 0 and 2: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}

void SUSConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    bgf::ConsoleUI<char>::display_board_matrix(matrix);

    if (!board) {
        return;
    }

    for (const auto& player : players) {
        if (player) {
            std::cout << player->get_name() << " (" << player->get_symbol() << "): "
                << board->get_score(player->get_symbol()) << "\n";
        }
    }
}

void play_sus() {
    auto board = std::make_shared<SUSBoard>();
    auto ui = std::make_shared<SUSConsoleUI>(board);
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}