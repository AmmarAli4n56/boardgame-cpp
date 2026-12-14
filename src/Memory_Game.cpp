#include "Memory_Game.h"                                        // our class declarations
#include <iostream>                                             // cout (screen) and cin (keyboard)
using namespace std;                                            // lets us write cout instead of std::cout, vector instead of std::vector, ...
using namespace bgf;                                            // lets us write Move instead of bgf::Move, Player instead of bgf::Player, ...

MemoryBoard::MemoryBoard() : Board<char>(3, 3, ' ') {}          // ": Board<char>(3, 3, ' ')" builds the base class first: 3 rows, 3 columns, all cells blank

bool MemoryBoard::update_board(const Move<char>& move) {        // try to place a mark
    int x = move.get_x(), y = move.get_y();                     // the row and column the player chose
    if (!in_bounds(x, y) || board[x][y] != ' ') return false;   // outside the grid or the cell already holds a (hidden) mark: illegal
    board[x][y] = move.get_symbol();                            // write the REAL mark on the board (it is only hidden on the screen)
    ++n_moves;                                                  // ++ adds 1 to the number of moves
    return true;                                                // the move was accepted
}                                                               // end of update_board

bool MemoryBoard::undo_move(const Move<char>& move) {           // take a mark back
    board[move.get_x()][move.get_y()] = ' ';                    // empty the cell
    --n_moves;                                                  // -- subtracts 1 from the number of moves
    return true;                                                // the undo worked
}                                                               // end of undo_move

bool MemoryBoard::has_line(char s) const {                      // does symbol s have three in a row?
    for (int i = 0; i < 3; ++i) {                               // check row i and column i together
        if (board[i][0] == s && board[i][1] == s && board[i][2] == s) return true;   // row i is all mine
        if (board[0][i] == s && board[1][i] == s && board[2][i] == s) return true;   // column i is all mine
    }                                                           // end of the loop
    return (board[0][0] == s && board[1][1] == s && board[2][2] == s) || (board[0][2] == s && board[1][1] == s && board[2][0] == s);   // one of the two diagonals ("||" = or)
}                                                               // end of has_line

bool MemoryBoard::is_win(const Player<char>& player) const {    // does this player win?
    return has_line(player.get_symbol());                       // yes if the player's mark has three in a row
}                                                               // end of is_win

bool MemoryBoard::is_draw(const Player<char>& player) const {   // is it a draw?
    return n_moves == 9 && !is_win(player);                     // the board is full and this player has no line (the engine checks the win first)
}                                                               // end of is_draw

unique_ptr<Board<char>> MemoryBoard::clone() const {            // make a separate copy of the board
    return make_unique<MemoryBoard>(*this);                     // make_unique builds a new board that is a copy of this one (*this = this board)
}                                                               // end of clone

vector<Move<char>> MemoryBoard::get_valid_moves(char symbol) const {   // every legal move for this symbol
    vector<Move<char>> moves;                                   // an empty list of moves
    for (int i = 0; i < 3; ++i) {                               // every row
        for (int j = 0; j < 3; ++j) {                           // every column
            if (board[i][j] == ' ') moves.push_back(Move<char>(i, j, symbol));   // an empty cell is a legal move: add it to the list (push_back adds at the end)
        }                                                       // end of the column loop
    }                                                           // end of the row loop
    return moves;                                               // RandomPlayer uses this list
}                                                               // end of get_valid_moves

vector<vector<char>> MemoryBoard::get_display_matrix() const {  // the picture of the board that the players are allowed to see
    bool over = n_moves == 9 || has_line('X') || has_line('O'); // is the game finished?
    if (over) return board;                                     // finished: show the real marks so everybody can see the result
    vector<vector<char>> shown = board;                         // otherwise start from a copy of the real board
    for (auto& row : shown) {                                   // every row of the copy ("auto&" = work on the real row inside the copy, and the compiler works out its type)
        for (char& cell : row) {                                // every cell of the row (char& = change the cell itself)
            if (cell != ' ') cell = '?';                        // a mark is hidden: show '?' instead
        }                                                       // end of the cell loop
    }                                                           // end of the row loop
    return shown;                                               // the real board is untouched; only the copy is hidden
}                                                               // end of get_display_matrix

array<shared_ptr<Player<char>>, 2> MemoryConsoleUI::setup_players() {   // build both players
    array<shared_ptr<Player<char>>, 2> players;                 // two empty slots for the players
    char symbols[2] = {'X', 'O'};                               // player 1 plays X, player 2 plays O
    for (int i = 0; i < 2; ++i) {                               // once for each player
        string label = (i == 0) ? "Player X" : "Player O";      // the text shown when asking ("a ? b : c" = if a is true use b, otherwise c)
        string name = prompt_player_name(label);                // ask for the name (this function comes from ConsoleUI)
        PlayerType type = prompt_player_type(label);            // ask: 1 human, 2 random computer, 3 smart AI (also from ConsoleUI)
        if (type == PlayerType::HUMAN) players[i] = make_shared<Player<char>>(name, symbols[i], PlayerType::HUMAN);   // a human: the UI will ask for his moves (make_shared builds the object and a shared_ptr to it)
        else {                                                  // random computer (this game has no smart AI)
            if (type == PlayerType::AI) cout << "Smart AI is not available for this game. Using a random computer.\n";   // tell the user
            players[i] = make_shared<RandomPlayer<char>>(name, symbols[i]);   // random computer from the framework
        }                                                       // end of the else
    }                                                           // end of the player loop
    return players;                                             // give the two players back
}                                                               // end of setup_players

optional<Move<char>> MemoryConsoleUI::get_human_move(const Player<char>& player) {   // read a move from the keyboard
    int x, y;                                                   // the row and column typed by the player
    cout << "\n" << player.get_name() << " (" << player.get_symbol() << "), enter row and column (0 to 2): ";   // show whose turn it is
    while (!(cin >> x >> y)) {                                  // repeat while what was typed is not two numbers
        cin.clear();                                            // reset cin after the failed read
        cin.ignore(1000, '\n');                                 // throw away the wrong text (up to the end of the line)
        cout << "Please type two numbers: ";                    // ask again
    }                                                           // end of the input loop
    return Move<char>(x, y, player.get_symbol());               // the board checks the range; if it is wrong the engine prints "Invalid move. Try again."
}                                                               // end of get_human_move

void play_memory() {                                            // plays one complete game
    auto ui = make_shared<MemoryConsoleUI>();                   // the screen ("auto" = the compiler works out the type)
    auto board = make_shared<MemoryBoard>();                    // the empty board
    auto players = ui->setup_players();                         // ask for names and player types
    cout << "Marks are hidden ('?') after they are placed. Remember where everything is!\n";   // short rule reminder
    GameEngine<char> game(board, players, ui);                  // the framework's engine controls the turns
    game.run();                                                 // play until the game is over
}                                                               // end of play_memory