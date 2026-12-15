#include "Infinity_Game.h"
#include <iostream>
#include <limits>

// InfinityBoard
//
// الـ constructor: بينده على constructor الـ Board ويقوله:
// اللوحة 3 صفوف، 3 أعمدة، وكل الخانات فيها BLANK (فاضية)
InfinityBoard::InfinityBoard()
    : bgf::Board<char>(3, 3, BLANK) {
    // مفيش حاجة تانية نعملها، الطابور history بيبدأ فاضي لوحده
}

// has_line: هل الرمز symbol عامل خط من 3؟
// بنفحص: 3 صفوف، 3 أعمدة، وقطرين

bool InfinityBoard::has_line(char symbol) const {

    // نفحص الصفوف: لو الخانات التلاتة في الصف r كلها symbol -> يبقى فيه خط
    for (int r = 0; r < 3; r++) {
        if (board[r][0] == symbol && board[r][1] == symbol && board[r][2] == symbol) {
            return true;  // لقينا صف كامل
        }
    }

    // نفحص الأعمدة: نفس الفكرة بس بنثبت العمود ونغير الصف
    for (int c = 0; c < 3; c++) {
        if (board[0][c] == symbol && board[1][c] == symbol && board[2][c] == symbol) {
            return true;  // لقينا عمود كامل
        }
    }

    // القطر الأول: من فوق الشمال لتحت اليمين
    if (board[0][0] == symbol && board[1][1] == symbol && board[2][2] == symbol) {
        return true;
    }

    // القطر التاني: من فوق اليمين لتحت الشمال
    if (board[0][2] == symbol && board[1][1] == symbol && board[2][0] == symbol) {
        return true;
    }

    return false;  // مفيش أي خط
}

// update_board: بتنفذ الحركة على اللوحة (أهم دالة في اللعبة)
// بترجع true لو الحركة اتنفذت، و false لو الحركة غلط

bool InfinityBoard::update_board(const bgf::Move<char>& move) {

    // ناخد بيانات الحركة: الصف x والعمود y والرمز اللي هيتحط
    int x = move.get_x();
    int y = move.get_y();
    char symbol = move.get_symbol();

    // بتأكد إن الحركة صح
    // 1) المكان جوه اللوحة
    // 2) الخانة فاضية
    // لو أي حاجة منهم غلط نرجع false، والـ engine هيطلب حركة تانية
    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    // الخطوة 1: نحط العلامة على اللوحة
    board[x][y] = symbol;

    // الخطوة 2: نسجل مكانها في آخر الطابور (الرقم = صف*3 + عمود)
    history.push_back(x * 3 + y);

    // الخطوة 3: نزود عداد الحركات (متغير موروث من Board)
    n_moves = n_moves + 1;

    // الخطوة 4: لو العلامات بقت أكتر من 6 يبقى لازم نمسح أقدم علامة
    // بس فيه شرط: نمسح فقط لو اللاعب ده مكسبش بالحركة دي.
    //  لأن القاعدة بتقول إن اللي يعمل خط قبل ما العلامة تختفي بيكسب.
    // والـ engine بيفحص الفوز بعد ما الدالة دي تخلص، فلو مسحنا الأول
    // ممكن نمسح علامة من الخط ونضيع الفوز على اللاعب.
    if ((int)history.size() > MAX_MARKS && !has_line(symbol)) {

        int oldest = history.front();   // أقدم علامة (أول واحد في الطابور)
        history.pop_front();            // نشيلها من الطابور

        int oldRow = oldest / 3;        // نرجّع الصف من الرقم (القسمة الصحيحة)
        int oldCol = oldest % 3;        // ونرجّع العمود (باقي القسمة)

        board[oldRow][oldCol] = BLANK;  // نفضّي الخانة على اللوحة
    }

    return true;  // الحركة اتعملت بنجاح
}

// is_win: هل اللاعب ده كسب؟ (يعني عنده خط من 3)

bool InfinityBoard::is_win(const bgf::Player<char>& player) const {
    return has_line(player.get_symbol());  // نفحص رمز اللاعب (X أو O)
}

// is_draw: مفيش تعادل في اللعبة دي أبداً، لأن الخانات بتتفضى باستمرار

bool InfinityBoard::is_draw(const bgf::Player<char>&) const {
    return false;
}

// clone: بترجع نسخة جديدة مستقلة من اللوحة (بنفس العلامات والطابور)

std::unique_ptr<bgf::Board<char>> InfinityBoard::clone() const {
    return std::make_unique<InfinityBoard>(*this);  // نسخ كل الأعضاء بما فيهم history
}

// ---------------------------------------------------------------------
// get_valid_moves: بترجع كل الحركات الممكنة = كل الخانات الفاضية
// اللاعب العشوائي بيختار واحدة منها
// ---------------------------------------------------------------------


std::vector<bgf::Move<char>> InfinityBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;   // القائمة اللي هنرجعها

    // نلف على كل خانة في اللوحة
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < columns; j++) {
            if (board[i][j] == BLANK) {                 // لو الخانة فاضية
                moves.push_back(bgf::Move<char>(i, j, symbol));  // نضيفها كحركة ممكنة
            }
        }
    }
    return moves;
}


// =====================================================================
//                        InfinityConsoleUI
// =====================================================================


// الـ constructor: بينده على ConsoleUI ويقوله عرض الخانة 3 حروف
InfinityConsoleUI::InfinityConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

// ---------------------------------------------------------------------
// make_player: بتعمل لاعب واحد حسب اختيار المستخدم
// ---------------------------------------------------------------------


std::shared_ptr<bgf::Player<char>> InfinityConsoleUI::make_player(const std::string& label, char symbol) {

    // نسأل عن الاسم (الدالة جاهزة في ConsoleUI)
    std::string name = prompt_player_name(label);

    // نسأل عن النوع: إنسان / عشوائي / ذكي (الدالة جاهزة في ConsoleUI)
    bgf::PlayerType type = prompt_player_type(label);

    // لو اختار إنسان: نعمل Player عادي، والـ UI هو اللي هيقرا حركاته
    if (type == bgf::PlayerType::HUMAN) {
        return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    }

    // لو اختار الذكي: لسه معملناهوش للعبة دي، فنقوله وبنديله عشوائي
    if (type == bgf::PlayerType::AI) {
        std::cout << "Smart AI is not available for this game. Using Random player.\n";
    }

    // اللاعب العشوائي جاهز في الـ framework وبيشتغل بدالة get_valid_moves بتاعتنا
    return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
}

// ---------------------------------------------------------------------
// setup_players: بتعمل لاعب X ولاعب O وترجعهم
// ---------------------------------------------------------------------

std::array<std::shared_ptr<bgf::Player<char>>, 2> InfinityConsoleUI::setup_players() {
    auto playerX = make_player("Player X", 'X');  // اللاعب الأول
    auto playerO = make_player("Player O", 'O');  // اللاعب التاني
    return { playerX, playerO };
}

// ---------------------------------------------------------------------
// get_human_move: بتقرا من المستخدم رقم الصف ورقم العمود
// ---------------------------------------------------------------------


std::optional<bgf::Move<char>> InfinityConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x;  // رقم الصف
    int y;  // رقم العمود

    // نطلب الإدخال من المستخدم
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter row and column (0 to 2): ";

    // نكرر السؤال لحد ما يدخل رقمين صح (من 0 لـ 2)
    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        std::cin.clear();  // نصلح حالة الـ cin لو دخل حروف بدل أرقام
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');  // نمسح اللي اتكتب غلط
        std::cout << "Invalid input. Enter two numbers between 0 and 2: ";
    }

    // نرجع الحركة: مكانها + رمز اللاعب
    return bgf::Move<char>(x, y, player.get_symbol());
}

// play_infinity: starts one complete game (main.cpp calls this)
void play_infinity() {
    auto ui = std::make_shared<InfinityConsoleUI>();   // the screen
    auto board = std::make_shared<InfinityBoard>();    // the empty board
    auto players = ui->setup_players();                // ask for names and player types

    bgf::GameEngine<char> game(board, players, ui);    // the engine that controls the turns
    game.run();                                        // play until the game is over
}