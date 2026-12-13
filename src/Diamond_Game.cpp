#include "Diamond_Game.h"
#include <algorithm>  // std::max و std::min
#include <cstdlib>    // abs
#include <iostream>
#include <limits>

// The 4 directions a line can have:
// 0 horizontal, 1 vertical, 2 diagonal (\), 3 diagonal (/)
// كل اتجاه بنمثله بتغيير الصف (DR) وتغيير العمود (DC) في كل خطوة
const int DR[4] = { 0, 1, 1, 1 };
const int DC[4] = { 1, 0, 1, -1 };

// DiamondBoard

// Constructor: بينده على constructor الـ Board بلوحة 5x5 فاضية
// وبعدين بنقفل الخانات اللي برا المعين بعلامة '#'
DiamondBoard::DiamondBoard()
    : bgf::Board<char>(5, 5, BLANK) {

    for (int r = 0; r < 5; r++) {
        for (int c = 0; c < 5; c++) {
            // A cell is inside the diamond if its distance from the center (2,2) <= 2
            // لو أبعد من كده تبقى ركن، فنقفلها
            if (abs(r - 2) + abs(c - 2) > 2) {
                board[r][c] = OUTSIDE;
            }
        }
    }
}

// has_run: looks for a line of length len made of this symbol in direction dir
// بنجرب كل خانة كبداية للخط ونمشي منها len خطوة في الاتجاه ده
bool DiamondBoard::has_run(char symbol, int len, int dir) const {

    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < columns; c++) {

            bool allMatch = true;  // Assume the line is complete until proven wrong

            for (int k = 0; k < len; k++) {
                int rr = r + DR[dir] * k;   // Row of step k: صف الخطوة رقم k
                int cc = c + DC[dir] * k;   // Column of step k: عمود الخطوة رقم k

                // Outside the board or not our mark -> this line is not complete
                if (!in_bounds(rr, cc) || board[rr][cc] != symbol) {
                    allMatch = false;
                    break;
                }
            }

            if (allMatch) {
                return true;  // Found a full line: لقينا خط كامل
            }
        }
    }
    return false;
}

// update_board: applies the move on the board: بتنفذ الحركة
// Outside cells contain '#' (not BLANK) so they are rejected automatically
// الخانات برا المعين بتترفض لوحدها لأنها مش BLANK
bool DiamondBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char symbol = move.get_symbol();

    // Invalid if outside the board or the cell is not empty (occupied or outside diamond)
    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = symbol;     // Place the mark: نحط العلامة
    n_moves = n_moves + 1;    // Move counter: نزود عداد الحركات
    return true;
}

// undo_move: makes the cell empty again and decreases the counter (used by the AI)
bool DiamondBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    // Can't undo an empty cell, an outside cell, or a cell outside the board
    if (!in_bounds(x, y) || board[x][y] == BLANK || board[x][y] == OUTSIDE) {
        return false;
    }

    board[x][y] = BLANK;
    n_moves = n_moves - 1;
    return true;
}

// is_win: a player wins with a line of 3 in one direction AND a line of 4
// in a different direction. If they share a mark that is allowed (and it is the
// maximum overlap two lines of different directions can have anyway)
bool DiamondBoard::is_win(const bgf::Player<char>& player) const {
    char symbol = player.get_symbol();

    // For each direction: is there a line of 3? a line of 4?
    bool has3[4];
    bool has4[4];
    for (int d = 0; d < 4; d++) {
        has3[d] = has_run(symbol, 3, d);
        has4[d] = has_run(symbol, 4, d);
    }

    // Look for two DIFFERENT directions a and b: line 3 in a and line 4 in b
    for (int a = 0; a < 4; a++) {
        for (int b = 0; b < 4; b++) {
            if (a != b && has3[a] && has4[b]) {
                return true;
            }
        }
    }
    return false;
}

// is_draw: all 13 cells are filled and nobody won -> draw: تعادل
bool DiamondBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == TOTAL_CELLS && !is_win(player);
}

// clone: returns an independent copy of the board: نسخة مستقلة
std::unique_ptr<bgf::Board<char>> DiamondBoard::clone() const {
    return std::make_unique<DiamondBoard>(*this);
}

// get_valid_moves: all empty cells (the '#' corners are not empty so they never appear)
std::vector<bgf::Move<char>> DiamondBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;   // The list we return: القائمة اللي هنرجعها

    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < columns; j++) {
            if (board[i][j] == BLANK) {
                moves.push_back(bgf::Move<char>(i, j, symbol));
            }
        }
    }
    return moves;
}


// DiamondMinimaxPlayer (Smart AI)

// Constructor: بينده على Player ويحدد النوع AI
DiamondMinimaxPlayer::DiamondMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {
}

// opponent_symbol: if I am X the opponent is O and vice versa
char DiamondMinimaxPlayer::opponent_symbol() const {
    return (symbol == 'X') ? 'O' : 'X';
}

// evaluate: heuristic score for a board that is not finished yet
// الفكرة: نعدّ "الفرص" (windows) اللي لسه ينفع تتحول لخط 3 أو 4
// window = أي مجموعة خانات ورا بعض في اتجاه واحد
//   - لو فيها علامات بتاعتي بس (والباقي فاضي): فرصة ليا، كل ما علاماتي أكتر score أعلى
//   - لو فيها علامات الخصم بس: فرصة للخصم، بنخصم من الـ score
//   - لو فيها علامات الاتنين أو خانة '#': مفيش فايدة منها
int DiamondMinimaxPlayer::evaluate(const bgf::Board<char>& sim_board) const {
    char opp = opponent_symbol();
    int score = 0;

    for (int len = 3; len <= 4; len++) {                  // Windows of length 3 and 4
        for (int dir = 0; dir < 4; dir++) {               // In every direction
            for (int r = 0; r < sim_board.get_rows(); r++) {
                for (int c = 0; c < sim_board.get_columns(); c++) {

                    int mine = 0;       // My marks in this window: علاماتي
                    int theirs = 0;     // Opponent marks: علامات الخصم
                    bool valid = true;  // Is the window usable? صالحة للاستخدام؟

                    for (int k = 0; k < len; k++) {
                        int rr = r + DR[dir] * k;
                        int cc = c + DC[dir] * k;

                        if (!sim_board.in_bounds(rr, cc)) {   // Outside the board
                            valid = false;
                            break;
                        }

                        char cell = sim_board.get_cell(rr, cc);
                        if (cell == symbol) {
                            mine++;
                        }
                        else if (cell == opp) {
                            theirs++;
                        }
                        else if (cell != ' ') {               // '#' blocked cell
                            valid = false;
                            break;
                        }
                    }

                    if (!valid) continue;

                    // Open window for me / for the opponent
                    if (theirs == 0 && mine > 0) score += mine * mine;
                    if (mine == 0 && theirs > 0) score -= theirs * theirs;
                }
            }
        }
    }
    return score;
}

// minimax with alpha-beta pruning
// alpha = أحسن score ضمنه الـ AI لحد دلوقتي، beta = أحسن score ضمنه الخصم
// لو beta <= alpha يبقى باقي الحركات في الفرع ده مش هتفرق، فنقطع (break)
int DiamondMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool is_maximizing) const {

    // Probe players: لاعبين مؤقتين بس عشان نسأل الـ board عن النتيجة
    bgf::Player<char> me(name, symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    // Base cases: حالات النهاية (الفوز الأسرع أحسن)
    if (sim_board.is_win(me)) return 1000 - depth;
    if (sim_board.is_win(opp)) return depth - 1000;
    if (sim_board.is_draw(me)) return 0;

    // Depth limit reached: وصلنا لحد العمق، نقيّم اللوحة بالـ heuristic
    if (depth >= MAX_DEPTH) return evaluate(sim_board);

    if (is_maximizing) {
        // AI turn: بيدور على أعلى score
        int best_score = -100000;
        for (const auto& move : sim_board.get_valid_moves(symbol)) {
            sim_board.update_board(move);
            best_score = std::max(best_score, minimax(sim_board, depth + 1, alpha, beta, false));
            sim_board.undo_move(move);

            alpha = std::max(alpha, best_score);
            if (beta <= alpha) break;   // Prune: قطع
        }
        return best_score;
    }
    else {
        // Opponent turn: بيدور على أقل score
        int best_score = 100000;
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(move);
            best_score = std::min(best_score, minimax(sim_board, depth + 1, alpha, beta, true));
            sim_board.undo_move(move);

            beta = std::min(beta, best_score);
            if (beta <= alpha) break;   // Prune: قطع
        }
        return best_score;
    }
}

// choose_move: the AI picks its best move
// بنجرب كل حركة ممكنة على نسخة من اللوحة ونختار اللي ليها أعلى score
std::optional<bgf::Move<char>> DiamondMinimaxPlayer::choose_move() {

    // Read-only pointer to the real board (given by the engine)
    const bgf::Board<char>* real_board = get_board_ptr();
    if (!real_board) return std::nullopt;

    // We work on a copy so the real board is never changed: نشتغل على نسخة
    std::unique_ptr<bgf::Board<char>> sim_board = real_board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = -100000;
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    for (const auto& move : candidates) {
        sim_board->update_board(move);                                    // Try this move
        int score = minimax(*sim_board, 1, -100000, 100000, false);       // Opponent's turn next
        sim_board->undo_move(move);                                       // Undo it

        // Keep the best one: نحتفظ بأحسن حركة
        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }
    return best_move;
}


// DiamondConsoleUI

// Constructor: بينده على ConsoleUI ويقوله عرض الخانة 3 حروف
DiamondConsoleUI::DiamondConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

// make_player: creates one player based on the user's choice
std::shared_ptr<bgf::Player<char>> DiamondConsoleUI::make_player(const std::string& label, char symbol) {

    // Ask for name and type (functions already exist in ConsoleUI)
    std::string name = prompt_player_name(label);
    bgf::PlayerType type = prompt_player_type(label);

    // Human: Player عادي، والـ UI هو اللي هيقرا حركاته
    if (type == bgf::PlayerType::HUMAN) {
        return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    }

    // Smart AI: Minimax player (البونص)
    if (type == bgf::PlayerType::AI) {
        return std::make_shared<DiamondMinimaxPlayer>(name, symbol);
    }

    // Otherwise Random player (جاهز في الـ framework)
    return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
}

// setup_players: creates X player and O player: بتعمل لاعب X ولاعب O
std::array<std::shared_ptr<bgf::Player<char>>, 2> DiamondConsoleUI::setup_players() {
    auto playerX = make_player("Player X", 'X');
    auto playerO = make_player("Player O", 'O');
    return { playerX, playerO };
}

// get_human_move: reads row and column from the user (0 to 4)
std::optional<bgf::Move<char>> DiamondConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x;  // Row: رقم الصف
    int y;  // Column: رقم العمود

    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter row and column (0 to 4): ";

    // Repeat until the input is valid: نكرر لحد ما يدخل رقمين صح
    // A cell outside the diamond is rejected by the board (Invalid move)
    while (!(std::cin >> x >> y) || x < 0 || x > 4 || y < 0 || y > 4) {
        std::cin.clear();  // Fix cin state if letters were typed
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter two numbers between 0 and 4: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}

// play_diamond: sets up everything and runs the game (called from main menu)
void play_diamond() {
    auto ui = std::make_shared<DiamondConsoleUI>();      // Screen: الشاشة
    auto board = std::make_shared<DiamondBoard>();       // Board: اللوحة
    auto players = ui->setup_players();                  // Players: اللاعبين

    bgf::GameEngine<char> game(board, players, ui);      // The manager holds everything
    game.run();                                          // Start the game: تشغيل اللعبة
}
