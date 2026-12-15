#include "Word_Game.h"                                          // our class declarations
#include <cctype>                                               // toupper: turns a letter into a capital letter
#include <fstream>                                              // ifstream: reads a file
#include <iostream>                                             // cout (screen) and cin (keyboard)
using namespace std;                                            // lets us write cout instead of std::cout, vector instead of std::vector, ...
using namespace bgf;                                            // lets us write Move instead of bgf::Move, Player instead of bgf::Player, ...

const int WORD_LINES[8][3][2] = {                               // the 8 lines of the board; every cell is {row, column}. A word is read in the order written here: rows left to right, columns and both diagonals top to bottom
    {{0,0}, {0,1}, {0,2}}, {{1,0}, {1,1}, {1,2}}, {{2,0}, {2,1}, {2,2}},   // the 3 rows
    {{0,0}, {1,0}, {2,0}}, {{0,1}, {1,1}, {2,1}}, {{0,2}, {1,2}, {2,2}},   // the 3 columns
    {{0,0}, {1,1}, {2,2}}, {{0,2}, {1,1}, {2,0}}};              // the 2 diagonals

int word_number(char a, char b, char c) {                       // turns 3 letters into a number from 0 to 17575 (A-A-A = 0, Z-Z-Z = 17575)
    if (a < 'A' || a > 'Z' || b < 'A' || b > 'Z' || c < 'A' || c > 'Z') return -1;   // a blank or another character is not a letter: no number
    return (a - 'A') * 676 + (b - 'A') * 26 + (c - 'A');        // 'A' is 0, 'B' is 1, ... ('C' - 'A' = 2); 676 = 26*26
}                                                               // end of word_number

WordBoard::WordBoard() : Board<char>(3, 3, ' '), valid(26 * 26 * 26, false) {   // ": ..." builds the base class (3 rows, 3 columns, blanks) and a table of 17576 "false"
    for (const char* path : {"dic.txt", "src/dic.txt", "../src/dic.txt"}) {     // the places where dic.txt may be (it depends on where the program is started)
        ifstream file(path);                                    // try to open the file
        string w;                                               // one word read from the file
        while (file >> w) {                                     // read the file word by word (">>" stops at a space or a new line)
            for (char& ch : w) ch = toupper(ch);                // make every letter a capital letter (char& = change the letter inside w itself)
            if (w.size() != 3) continue;                        // only three-letter words matter
            int n = word_number(w[0], w[1], w[2]);              // the number of the word (-1 if it has something that is not a letter)
            if (n >= 0) { valid[n] = true; loaded = true; }     // mark it as a valid word. Only this direction counts: the reversed word (ZOO -> OOZ) is NOT marked
        }                                                       // end of the word loop
        if (loaded) break;                                      // the file was found and read: stop looking
    }                                                           // end of the path loop
}                                                               // end of the constructor

bool WordBoard::is_word(char a, char b, char c) const {         // is a-b-c a valid word?
    int n = word_number(a, b, c);                               // the number of the three letters
    return n >= 0 && valid[n];                                  // they are letters AND the table says yes
}                                                               // end of is_word

optional<Move<char>> WordBoard::find_winning_move() const {     // is there a move that completes a word right now?
    for (const auto& line : WORD_LINES) {                       // look at the 8 lines ("auto" = the compiler works out the type; "for (x : list)" = for every x in the list)
        char cell[3];                                           // the 3 letters of the line
        int blanks = 0, where = 0;                              // how many cells are empty, and which one was the last empty one
        for (int k = 0; k < 3; ++k) {                           // look at the 3 cells of the line
            cell[k] = board[line[k][0]][line[k][1]];            // read the cell
            if (cell[k] == ' ') { ++blanks; where = k; }        // it is empty: count it and remember where
        }                                                       // end of the cell loop
        if (blanks != 1) continue;                              // one move can only complete a line that has exactly one empty cell (continue = go to the next line)
        for (char letter = 'A'; letter <= 'Z'; ++letter) {      // try every letter in the empty cell
            cell[where] = letter;                               // put the letter in the line (only in our small list)
            if (is_word(cell[0], cell[1], cell[2])) return Move<char>(line[where][0], line[where][1], letter);   // a word appears: this move wins
        }                                                       // end of the letter loop
    }                                                           // end of the line loop
    return nullopt;                                             // nullopt = "nothing": no move completes a word
}                                                               // end of find_winning_move

bool WordBoard::update_board(const Move<char>& move) {          // try to place a letter
    int x = move.get_x(), y = move.get_y();                     // the row and column the player chose
    char letter = toupper(move.get_symbol());                   // the letter, as a capital letter
    if (!in_bounds(x, y) || board[x][y] != ' ' || letter < 'A' || letter > 'Z') return false;   // outside the grid, cell taken, or not a letter: illegal
    board[x][y] = letter;                                       // write the letter in the cell
    ++n_moves;                                                  // ++ adds 1 to the number of moves
    return true;                                                // the move was accepted
}                                                               // end of update_board

bool WordBoard::undo_move(const Move<char>& move) {             // take a letter back
    board[move.get_x()][move.get_y()] = ' ';                    // empty the cell
    --n_moves;                                                  // -- subtracts 1 from the number of moves
    return true;                                                // the undo worked
}                                                               // end of undo_move

bool WordBoard::is_win(const Player<char>&) const {             // the player who just moved wins if a word is on the board (the player is not needed, so it has no name)
    for (const auto& line : WORD_LINES) {                       // look at the 8 lines
        if (is_word(board[line[0][0]][line[0][1]], board[line[1][0]][line[1][1]], board[line[2][0]][line[2][1]])) return true;   // the 3 cells of the line spell a word
    }                                                           // end of the line loop
    return false;                                               // no word anywhere
}                                                               // end of is_win

bool WordBoard::is_draw(const Player<char>& player) const {     // is it a draw?
    return n_moves == 9 && !is_win(player);                     // the board is full and there is no word
}                                                               // end of is_draw

unique_ptr<Board<char>> WordBoard::clone() const {              // make a separate copy of the board
    return make_unique<WordBoard>(*this);                       // make_unique builds a new board that is a copy of this one (*this = this board)
}                                                               // end of clone

vector<Move<char>> WordBoard::get_valid_moves(char) const {     // every legal move (the symbol is not needed here, so it has no name)
    vector<Move<char>> moves;                                   // an empty list of moves
    for (int i = 0; i < 3; ++i) {                               // every row
        for (int j = 0; j < 3; ++j) {                           // every column
            if (board[i][j] != ' ') continue;                   // the cell is taken: skip it
            for (char letter = 'A'; letter <= 'Z'; ++letter) moves.push_back(Move<char>(i, j, letter));   // every letter can go in an empty cell (push_back adds at the end of the list)
        }                                                       // end of the column loop
    }                                                           // end of the row loop
    return moves;                                               // RandomPlayer and the AI use this list
}                                                               // end of get_valid_moves

// ==================== the smart player: MINIMAX with ALPHA-BETA PRUNING ====================
// Key idea: whoever can complete a word wins at once, so a move that lets the opponent complete a word is a BAD move.
// The AI never plays a bad move if it has another one. A player with no good move left must give the win away.
// Minimax: try a move, assume the opponent answers with the move that is worst for the AI, and so on a few moves ahead.
// Values: +10 the AI wins, -10 the AI loses, 0 draw or unknown. The AI is the "maximiser", the opponent is the "minimiser".
// Alpha-beta pruning: stop looking at a branch as soon as we know it cannot change the final decision (same answer, much faster).

WordMinimaxPlayer::WordMinimaxPlayer(string name, char symbol) : Player<char>(name, symbol, PlayerType::AI) {}   // build the base Player with type AI

int WordMinimaxPlayer::minimax(WordBoard& b, int depth, int alpha, int beta, bool myTurn) const {   // returns the value of the position b ("WordBoard&" = work on the original board, not a copy)
    if (b.find_winning_move()) return myTurn ? 10 : -10;        // the player to move can complete a word and wins ("a ? b : c" = if a is true use b, otherwise c)
    if (b.get_n_moves() == 9) return 0;                         // the board is full and nobody has a word: a draw
    bool safeMoveExists = false;                                // does the player to move have a move that does not give the win away?
    int best = myTurn ? -100 : 100;                             // the best value found so far: the AI starts as low as possible, the opponent as high as possible
    for (const auto& move : b.get_valid_moves(' ')) {           // try every (cell, letter) move
        b.update_board(move);                                   // play the move on the copy
        if (b.find_winning_move()) { b.undo_move(move); continue; }   // BAD move: the opponent could now complete a word. Take it back and try the next move
        safeMoveExists = true;                                  // this move is safe
        int score = 0;                                          // value of the position after this move (0 = unknown)
        if (depth > 0) score = minimax(b, depth - 1, alpha, beta, !myTurn);   // look further: the function calls itself for the OTHER player ("!" = not)
        b.undo_move(move);                                      // take the move back
        if (myTurn) { best = max(best, score); alpha = max(alpha, best); }    // AI: keep the highest value; alpha = best value the AI is already sure to get
        else { best = min(best, score); beta = min(beta, best); }             // opponent: keep the lowest value; beta = best value the opponent is already sure to force
        if (alpha >= beta) break;                               // pruning: the other side would never allow this branch, so skip the remaining moves
    }                                                           // end of the move loop
    if (!safeMoveExists) return myTurn ? -10 : 10;              // every move gives the win away: the player to move loses
    return best;                                                // the value of this position
}                                                               // end of minimax

optional<Move<char>> WordMinimaxPlayer::choose_move() {         // the engine calls this on the AI's turn
    unique_ptr<Board<char>> copy = get_board_ptr()->clone();    // a private copy of the real board (get_board_ptr() = the board the engine gave us); we never touch the real one
    WordBoard* b = dynamic_cast<WordBoard*>(copy.get());        // dynamic_cast = treat the copy as a Word board so we can use its extra functions
    optional<Move<char>> win = b->find_winning_move();          // step 1: can I complete a word right now?
    if (win) return win;                                        // yes: play it and win
    int emptyCells = 9 - b->get_n_moves();                      // how many cells are still empty
    int depth = 2;                                              // early in the game: look 2 moves ahead (almost every move is safe, so more is too slow)
    if (emptyCells < 6) depth = emptyCells;                     // 5 empty cells or fewer: look all the way to the end (exact)
    optional<Move<char>> best;                                  // the best move so far (it starts as "nothing")
    int bestScore = -100;                                       // the value of the best move so far
    for (const auto& move : b->get_valid_moves(symbol)) {       // step 2: try every move
        b->update_board(move);                                  // play it on the copy
        if (!b->find_winning_move()) {                          // only moves that do not give the win away are worth thinking about
            int score = minimax(*b, depth - 1, bestScore, 100, false);   // value after the opponent's best answer (*b = the board itself)
            if (score > bestScore) { bestScore = score; best = move; }   // better than all the moves tried before: remember it
        }                                                       // end of the safe-move check
        b->undo_move(move);                                     // take the move back
    }                                                           // end of the move loop
    if (!best) best = b->get_valid_moves(symbol)[0];            // no safe move exists (every move loses): just play the first legal move
    return best;                                                // the engine plays this move
}                                                               // end of choose_move

// ==================== screen and keyboard ====================

array<shared_ptr<Player<char>>, 2> WordConsoleUI::setup_players() {   // build both players
    array<shared_ptr<Player<char>>, 2> players;                 // two empty slots for the players
    char symbols[2] = {'1', '2'};                               // players use '1' and '2' (not letters, so they never clash with the letters on the board)
    for (int i = 0; i < 2; ++i) {                               // once for each player
        string label = (i == 0) ? "Player 1" : "Player 2";      // the text shown when asking
        string name = prompt_player_name(label);                // ask for the name (this function comes from ConsoleUI)
        PlayerType type = prompt_player_type(label);            // ask: 1 human, 2 random computer, 3 smart AI (also from ConsoleUI)
        if (type == PlayerType::RANDOM) players[i] = make_shared<RandomPlayer<char>>(name, symbols[i]);        // random computer from the framework
        else if (type == PlayerType::AI) players[i] = make_shared<WordMinimaxPlayer>(name, symbols[i]);        // our smart player (make_shared builds the object and a shared_ptr to it)
        else players[i] = make_shared<Player<char>>(name, symbols[i], PlayerType::HUMAN);                      // a human: the UI will ask for his moves
    }                                                           // end of the player loop
    return players;                                             // give the two players back
}                                                               // end of setup_players

optional<Move<char>> WordConsoleUI::get_human_move(const Player<char>& player) {   // read a move from the keyboard
    int x, y;                                                   // the row and column typed by the player
    char letter;                                                // the letter typed by the player
    cout << "\n" << player.get_name() << ", enter row, column and a letter (example: 1 1 A): ";   // show whose turn it is
    while (!(cin >> x >> y >> letter)) {                        // repeat while what was typed is not two numbers and a letter
        cin.clear();                                            // reset cin after the failed read
        cin.ignore(1000, '\n');                                 // throw away the wrong text (up to the end of the line)
        cout << "Please type row, column and a letter: ";       // ask again
    }                                                           // end of the input loop
    return Move<char>(x, y, letter);                            // the board checks the range and the letter; if it is wrong the engine prints "Invalid move. Try again."
}                                                               // end of get_human_move

void play_word() {                                              // plays one complete game
    auto ui = make_shared<WordConsoleUI>();                     // the screen ("auto" = the compiler works out the type)
    auto board = make_shared<WordBoard>();                      // the empty board (it reads dic.txt)
    if (!board->loaded) { cout << "Could not find dic.txt. Put it next to the program or in the src folder.\n"; return; }   // no dictionary: go back to the menu
    auto players = ui->setup_players();                         // ask for names and player types
    cout << "Place one letter per turn. The first valid 3-letter word on a row, column or diagonal wins.\n";   // short rule reminder
    GameEngine<char> game(board, players, ui);                  // the framework's engine controls the turns
    game.run();                                                 // play until the game is over
}                                                               // end of play_word