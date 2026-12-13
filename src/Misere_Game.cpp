#include "Misere_Game.h"
#include <algorithm>  // std::max و std::min
#include <iostream>
#include <limits>

// MisereBoard

// Constructor: بينده على constructor الـ Board ويقوله:
// 3 rows, 3 columns, وكل الخانات BLANK (فاضية)
MisereBoard::MisereBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

// has_line: does this symbol have a line of 3? (هل عامل خط من 3؟)
// We check: 3 rows, 3 columns, and 2 diagonals
bool MisereBoard::has_line(char symbol) const {

    // Rows: لو الخانات التلاتة في الصف r كلها symbol -> فيه خط
    for (int r = 0; r < 3; r++) {
        if (board[r][0] == symbol && board[r][1] == symbol && board[r][2] == symbol) {
            return true;
        }
    }

    // Columns: نفس الفكرة بس بنثبت العمود ونغير الصف
    for (int c = 0; c < 3; c++) {
        if (board[0][c] == symbol && board[1][c] == symbol && board[2][c] == symbol) {
            return true;
        }
    }

    // First diagonal: من فوق الشمال لتحت اليمين
    if (board[0][0] == symbol && board[1][1] == symbol && board[2][2] == symbol) {
        return true;
    }

    // Second diagonal: من فوق اليمين لتحت الشمال
    if (board[0][2] == symbol && board[1][1] == symbol && board[2][0] == symbol) {
        return true;
    }

    return false;  // No line: مفيش أي خط
}

// update_board: applies the move on the board: بتنفذ الحركة
// Returns true if the move is valid, false otherwise: false لو الحركة غلط
bool MisereBoard::update_board(const bgf::Move<char>& move) {

    // Read move data: الصف x والعمود y والرمز
    int x = move.get_x();
    int y = move.get_y();
    char symbol = move.get_symbol();

    // Invalid if outside the board or the cell is not empty
    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = symbol;     // Place the mark: نحط العلامة
    n_moves = n_moves + 1;    // Move counter (inherited from Board): نزود العداد
    return true;
}

// undo_move: makes the cell empty again and decreases the counter
// مهمة للـ AI عشان يجرب حركة ويرجع فيها
bool MisereBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    // Can't undo an empty or out-of-board cell
    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    n_moves = n_moves - 1;
    return true;
}

// is_win: in Misere nobody wins by making a line, so it is always false
// الفوز بيحصل لما الخصم يخسر (الـ engine بيتصرف في الحالة دي)
bool MisereBoard::is_win(const bgf::Player<char>&) const {
    return false;
}

// is_lose: the player LOSES if he made a line of 3 of his own marks
// الـ GameEngine بيفحصها بعد كل حركة، ولو true بيعلن إن الخصم هو الفايز
bool MisereBoard::is_lose(const bgf::Player<char>& player) const {
    return has_line(player.get_symbol());
}

// is_draw: the board is full (9 moves) and nobody made a line -> draw
bool MisereBoard::is_draw(const bgf::Player<char>&) const {
    return n_moves == 9 && !has_line('X') && !has_line('O');
}

// clone: returns an independent copy of the board: نسخة مستقلة
std::unique_ptr<bgf::Board<char>> MisereBoard::clone() const {
    return std::make_unique<MisereBoard>(*this);
}

// get_valid_moves: all empty cells are possible moves: كل الخانات الفاضية
std::vector<bgf::Move<char>> MisereBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;   // The list we return: القائمة اللي هنرجعها

    // Loop over every cell: نلف على كل خانة
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < columns; j++) {
            if (board[i][j] == BLANK) {
                moves.push_back(bgf::Move<char>(i, j, symbol));
            }
        }
    }
    return moves;
}


// MisereMinimaxPlayer (Smart AI)

// Constructor: بينده على Player ويحدد النوع AI
MisereMinimaxPlayer::MisereMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {
}

// opponent_symbol: if I am X the opponent is O and vice versa
char MisereMinimaxPlayer::opponent_symbol() const {
    return (symbol == 'X') ? 'O' : 'X';
}

// minimax: recursive search on the cloned board
// الفكرة: نجرب كل الحركات الممكنة للاعبين بالدور، ونحسب نتيجة كل نهاية:
//   - اللعبة انتهت بخسارة الخصم  -> score موجب (كويس للـ AI)
//   - اللعبة انتهت بخسارة الـ AI -> score سالب (وحش للـ AI)
//   - تعادل -> 0
// depth بيخلي الـ AI يفضل الفوز الأسرع والخسارة الأبطأ
// is_maximizing = true يعني دور الـ AI (بيحاول يزود الـ score)
// false يعني دور الخصم (بيحاول يقلل الـ score)
int MisereMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const {

    // Probe players: لاعبين مؤقتين بس عشان نسأل الـ board عن النتيجة
    bgf::Player<char> me(name, symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    // Base cases: حالات النهاية
    if (sim_board.is_lose(me)) return depth - 10;    // I made a line, I lost
    if (sim_board.is_lose(opp)) return 10 - depth;   // Opponent made a line, I win
    if (sim_board.is_draw(me)) return 0;             // Draw

    if (is_maximizing) {
        // AI turn: بيدور على أعلى score
        int best_score = std::numeric_limits<int>::min();
        for (const auto& move : sim_board.get_valid_moves(symbol)) {
            sim_board.update_board(move);                                 // Try the move
            best_score = std::max(best_score, minimax(sim_board, depth + 1, false));
            sim_board.undo_move(move);                                    // Undo it: نرجع اللوحة
        }
        return best_score;
    }
    else {
        // Opponent turn: بيدور على أقل score (أحسن حاجة للخصم)
        int best_score = std::numeric_limits<int>::max();
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(move);
            best_score = std::min(best_score, minimax(sim_board, depth + 1, true));
            sim_board.undo_move(move);
        }
        return best_score;
    }
}

// choose_move: the AI picks its best move
// بنجرب كل حركة ممكنة على نسخة من اللوحة ونختار اللي ليها أعلى score
std::optional<bgf::Move<char>> MisereMinimaxPlayer::choose_move() {

    // Read-only pointer to the real board (given by the engine)
    const bgf::Board<char>* real_board = get_board_ptr();
    if (!real_board) return std::nullopt;

    // We work on a copy so the real board is never changed: نشتغل على نسخة
    std::unique_ptr<bgf::Board<char>> sim_board = real_board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    for (const auto& move : candidates) {
        sim_board->update_board(move);                    // Try this move
        int score = minimax(*sim_board, 1, false);        // Next turn is the opponent's
        sim_board->undo_move(move);                       // Undo it

        // Keep the best one: نحتفظ بأحسن حركة
        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }
    return best_move;
}


// MisereConsoleUI

// Constructor: بينده على ConsoleUI ويقوله عرض الخانة 3 حروف
MisereConsoleUI::MisereConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

// make_player: creates one player based on the user's choice
std::shared_ptr<bgf::Player<char>> MisereConsoleUI::make_player(const std::string& label, char symbol) {

    // Ask for name and type (functions already exist in ConsoleUI)
    std::string name = prompt_player_name(label);
    bgf::PlayerType type = prompt_player_type(label);

    // Human: Player عادي، والـ UI هو اللي هيقرا حركاته
    if (type == bgf::PlayerType::HUMAN) {
        return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    }

    // Smart AI: Minimax player (البونص)
    if (type == bgf::PlayerType::AI) {
        return std::make_shared<MisereMinimaxPlayer>(name, symbol);
    }

    // Otherwise Random player (جاهز في الـ framework)
    return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
}

// setup_players: creates X player and O player: بتعمل لاعب X ولاعب O
std::array<std::shared_ptr<bgf::Player<char>>, 2> MisereConsoleUI::setup_players() {
    auto playerX = make_player("Player X", 'X');
    auto playerO = make_player("Player O", 'O');
    return { playerX, playerO };
}

// get_human_move: reads row and column from the user (0 to 2)
std::optional<bgf::Move<char>> MisereConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x;  // Row: رقم الصف
    int y;  // Column: رقم العمود

    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter row and column (0 to 2): ";

    // Repeat until the input is valid: نكرر لحد ما يدخل رقمين صح
    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        std::cin.clear();  // Fix cin state if letters were typed: نصلح حالة الـ cin
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter two numbers between 0 and 2: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}

// play_misere: sets up everything and runs the game (called from main menu)
void play_misere() {
    auto ui = std::make_shared<MisereConsoleUI>();       // Screen: الشاشة
    auto board = std::make_shared<MisereBoard>();        // Board: اللوحة
    auto players = ui->setup_players();                  // Players: اللاعبين

    bgf::GameEngine<char> game(board, players, ui);      // The manager holds everything
    game.run();                                          // Start the game: تشغيل اللعبة
}
