#include "FiveByFive_Game.h"                                    // our class declarations
#include <iostream>                                             // cout (screen) and cin (keyboard)
using namespace std;                                            // lets us write cout instead of std::cout, vector instead of std::vector, ...
using namespace bgf;                                            // lets us write Move instead of bgf::Move, Player instead of bgf::Player, ...

const int DR[4] = {0, 1, 1, 1};                                 // row step of the 4 directions: right, down, down-right, down-left
const int DC[4] = {1, 0, 1, -1};                                // column step of the same 4 directions

FiveByFiveBoard::FiveByFiveBoard() : Board<char>(5, 5, ' ') {}  // ": Board<char>(5, 5, ' ')" builds the base class first: 5 rows, 5 columns, all cells blank

bool FiveByFiveBoard::update_board(const Move<char>& move) {    // try to place a mark
    int x = move.get_x(), y = move.get_y();                     // the row and column the player chose
    if (is_finished() || !in_bounds(x, y) || board[x][y] != ' ') return false;   // game over, outside the grid, or cell already taken: illegal
    board[x][y] = move.get_symbol();                            // write the mark in the cell
    ++n_moves;                                                  // ++ adds 1 to the number of moves
    return true;                                                // the move was accepted
}                                                               // end of update_board

bool FiveByFiveBoard::undo_move(const Move<char>& move) {       // take a mark back
    board[move.get_x()][move.get_y()] = ' ';                    // empty the cell
    --n_moves;                                                  // -- subtracts 1 from the number of moves
    return true;                                                // the undo worked
}                                                               // end of undo_move

int FiveByFiveBoard::get_score(char symbol) const {             // counts the three-in-a-row sequences of this symbol
    int total = 0;                                              // number of sequences found so far
    for (int r = 0; r < 5; ++r) {                               // every row as a starting cell
        for (int c = 0; c < 5; ++c) {                           // every column as a starting cell
            for (int d = 0; d < 4; ++d) {                       // every one of the 4 directions
                int r2 = r + 2 * DR[d], c2 = c + 2 * DC[d];     // the third cell of the window of three
                if (in_bounds(r2, c2) && board[r][c] == symbol && board[r + DR[d]][c + DC[d]] == symbol && board[r2][c2] == symbol) ++total;   // all three cells are mine: one more sequence
            }                                                   // end of the direction loop
        }                                                       // end of the column loop
    }                                                           // end of the row loop
    return total;                                               // the number of sequences
}                                                               // end of get_score

bool FiveByFiveBoard::is_win(const Player<char>& player) const {    // does this player win?
    char me = player.get_symbol(), opp = (me == 'X') ? 'O' : 'X';   // "a ? b : c" means: if a is true use b, otherwise use c. So the opponent is O if I am X
    return is_finished() && get_score(me) > get_score(opp);     // game over and I have more sequences
}                                                               // end of is_win

bool FiveByFiveBoard::is_lose(const Player<char>& player) const {   // does this player lose?
    char me = player.get_symbol(), opp = (me == 'X') ? 'O' : 'X';   // my mark and the opponent's mark
    return is_finished() && get_score(me) < get_score(opp);     // game over and I have fewer sequences
}                                                               // end of is_lose

bool FiveByFiveBoard::is_draw(const Player<char>& player) const {   // is it a draw?
    char me = player.get_symbol(), opp = (me == 'X') ? 'O' : 'X';   // my mark and the opponent's mark
    return is_finished() && get_score(me) == get_score(opp);    // game over and equal sequences
}                                                               // end of is_draw

unique_ptr<Board<char>> FiveByFiveBoard::clone() const {        // make a separate copy of the board
    return make_unique<FiveByFiveBoard>(*this);                 // make_unique builds a new board that is a copy of this one (*this = this board)
}                                                               // end of clone

vector<Move<char>> FiveByFiveBoard::get_valid_moves(char symbol) const {   // every legal move for this symbol
    vector<Move<char>> moves;                                   // an empty list of moves
    for (int i = 0; i < 5; ++i) {                               // every row
        for (int j = 0; j < 5; ++j) {                           // every column
            if (!is_finished() && board[i][j] == ' ') moves.push_back(Move<char>(i, j, symbol));   // an empty cell is a legal move: add it to the list (push_back adds at the end)
        }                                                       // end of the column loop
    }                                                           // end of the row loop
    return moves;                                               // RandomPlayer and the AI use this list
}                                                               // end of get_valid_moves

int FiveByFiveBoard::evaluate_for(char symbol) const {          // estimate how good the position is for this symbol (positive = good for it)
    if (is_finished()) return 1000 * (get_score(symbol) - get_score(symbol == 'X' ? 'O' : 'X'));   // game over: the exact result, a bigger lead is better
    char opp = (symbol == 'X') ? 'O' : 'X';                     // the opponent's mark
    int weight[4] = {0, 1, 10, 100};                            // a window holding 0, 1, 2 or 3 marks of ONE side is worth 0, 1, 10 or 100
    int value = 0;                                              // running total of the estimate
    for (int r = 0; r < 5; ++r) {                               // every row as a starting cell
        for (int c = 0; c < 5; ++c) {                           // every column as a starting cell
            for (int d = 0; d < 4; ++d) {                       // every one of the 4 directions
                if (!in_bounds(r + 2 * DR[d], c + 2 * DC[d])) continue;   // the window of three leaves the board: skip it (continue = go to the next loop turn)
                int mine = 0, theirs = 0;                       // how many of the three cells are mine / the opponent's
                for (int k = 0; k < 3; ++k) {                   // look at the three cells of the window
                    char cell = board[r + k * DR[d]][c + k * DC[d]];   // the content of the k-th cell
                    if (cell == symbol) ++mine; else if (cell == opp) ++theirs;   // count it (blank cells count for nobody)
                }                                               // end of the window loop
                if (theirs == 0) value += weight[mine];         // only my marks (or blanks) here: good for me
                else if (mine == 0) value -= weight[theirs];    // only their marks here: good for the opponent
            }                                                   // end of the direction loop
        }                                                       // end of the column loop
    }                                                           // end of the row loop
    return value;                                               // positive = good for symbol
}                                                               // end of evaluate_for

// ==================== the smart player: MINIMAX with ALPHA-BETA PRUNING ====================
// Minimax: the AI tries a move, then assumes the opponent answers with the move that is WORST for the AI, and so on a few moves ahead.
// The AI picks the move whose result is best. The AI is the "maximiser" (wants a high value), the opponent is the "minimiser" (wants a low value).
// Alpha-beta pruning: stop looking at a branch as soon as we know it cannot change the final decision (same answer, much faster).

FiveByFiveMinimaxPlayer::FiveByFiveMinimaxPlayer(string name, char symbol) : Player<char>(name, symbol, PlayerType::AI) {}   // build the base Player with type AI

int FiveByFiveMinimaxPlayer::minimax(FiveByFiveBoard& b, int depth, int alpha, int beta, bool myTurn) const {   // returns the value of the position b ("FiveByFiveBoard&" = work on the original board, not a copy)
    if (b.is_finished() || depth == 0) return b.evaluate_for(symbol);   // game over or looked far enough: stop and estimate the position (symbol = my mark)
    char opp = (symbol == 'X') ? 'O' : 'X';                     // the opponent's mark
    char mover = myTurn ? symbol : opp;                         // whose turn is it in this position?
    int best = myTurn ? -1000000 : 1000000;                     // the best value found so far: the AI starts as low as possible, the opponent as high as possible
    for (const auto& move : b.get_valid_moves(mover)) {         // try every legal move ("auto" = the compiler works out the type; "for (x : list)" = for every x in the list)
        b.update_board(move);                                   // play the move on the copy
        int score = minimax(b, depth - 1, alpha, beta, !myTurn);    // the value after the OTHER player's best answer (the function calls itself; "!" = not)
        b.undo_move(move);                                      // take the move back
        if (myTurn) { best = max(best, score); alpha = max(alpha, best); }     // AI: keep the highest value; alpha = best value the AI is already sure to get
        else { best = min(best, score); beta = min(beta, best); }              // opponent: keep the lowest value; beta = best value the opponent is already sure to force
        if (alpha >= beta) break;                               // pruning: the other side would never allow this branch, so skip the remaining moves
    }                                                           // end of the move loop
    return best;                                                // the value of this position
}                                                               // end of minimax

optional<Move<char>> FiveByFiveMinimaxPlayer::choose_move() {   // the engine calls this on the AI's turn
    unique_ptr<Board<char>> copy = get_board_ptr()->clone();    // a private copy of the real board (get_board_ptr() = the board the engine gave us); we never touch the real one
    FiveByFiveBoard* b = dynamic_cast<FiveByFiveBoard*>(copy.get());   // dynamic_cast = treat the copy as a 5x5 board so we can use its extra functions
    int movesLeft = 24 - b->get_n_moves();                      // how many moves remain in the game
    int depth = movesLeft;                                      // 8 moves or fewer left: look all the way to the end (exact)
    if (movesLeft > 18) depth = 3;                              // many moves left: only 3 moves ahead, otherwise it is too slow
    else if (movesLeft > 14) depth = 4;                         // fewer moves left: 4 moves ahead
    else if (movesLeft > 12) depth = 5;                         // fewer still: 5 moves ahead
    else if (movesLeft > 8) depth = 6;                          // 9 to 12 moves left: 6 moves ahead
    optional<Move<char>> best;                                  // the best move so far (it starts as "nothing")
    int bestScore = -1000000;                                   // the value of the best move so far
    for (const auto& move : b->get_valid_moves(symbol)) {       // try each of my legal moves
        b->update_board(move);                                  // play it on the copy
        int score = minimax(*b, depth - 1, bestScore, 1000000, false);   // value after the opponent's best answer (*b = the board itself)
        b->undo_move(move);                                     // take it back
        if (score > bestScore) { bestScore = score; best = move; }   // better than all the moves tried before: remember it
    }                                                           // end of the move loop
    return best;                                                // the engine plays this move
}                                                               // end of choose_move

// ==================== screen and keyboard ====================

array<shared_ptr<Player<char>>, 2> FiveByFiveConsoleUI::setup_players() {   // build both players
    array<shared_ptr<Player<char>>, 2> players;                 // two empty slots for the players
    char symbols[2] = {'X', 'O'};                               // player 1 plays X, player 2 plays O
    for (int i = 0; i < 2; ++i) {                               // once for each player
        string label = (i == 0) ? "Player X" : "Player O";      // the text shown when asking
        string name = prompt_player_name(label);                // ask for the name (this function comes from ConsoleUI)
        PlayerType type = prompt_player_type(label);            // ask: 1 human, 2 random computer, 3 smart AI (also from ConsoleUI)
        if (type == PlayerType::RANDOM) players[i] = make_shared<RandomPlayer<char>>(name, symbols[i]);          // random computer from the framework
        else if (type == PlayerType::AI) players[i] = make_shared<FiveByFiveMinimaxPlayer>(name, symbols[i]);    // our smart player (make_shared builds the object and a shared_ptr to it)
        else players[i] = make_shared<Player<char>>(name, symbols[i], PlayerType::HUMAN);                         // a human: the UI will ask for his moves
    }                                                           // end of the player loop
    return players;                                             // give the two players back
}                                                               // end of setup_players

optional<Move<char>> FiveByFiveConsoleUI::get_human_move(const Player<char>& player) {   // read a move from the keyboard
    int x, y;                                                   // the row and column typed by the player
    cout << "\n" << player.get_name() << " (" << player.get_symbol() << "), enter row and column (0 to 4): ";   // show whose turn it is
    while (!(cin >> x >> y)) {                                  // repeat while what was typed is not two numbers
        cin.clear();                                            // reset cin after the failed read
        cin.ignore(1000, '\n');                                 // throw away the wrong text (up to the end of the line)
        cout << "Please type two numbers: ";                    // ask again
    }                                                           // end of the input loop
    return Move<char>(x, y, player.get_symbol());               // the board checks the range; if it is wrong the engine prints "Invalid move. Try again."
}                                                               // end of get_human_move

void play_five_by_five() {                                      // plays one complete game
    auto ui = make_shared<FiveByFiveConsoleUI>();               // the screen ("auto" = the compiler works out the type)
    auto board = make_shared<FiveByFiveBoard>();                // the empty board
    auto players = ui->setup_players();                         // ask for names and player types
    GameEngine<char> game(board, players, ui);                  // the framework's engine controls the turns
    game.run();                                                 // play until the game is over
    cout << "Final score -> X: " << board->get_score('X') << "   O: " << board->get_score('O') << "\n";   // show the sequences of both players
}                                                               // end of play_five_by_five