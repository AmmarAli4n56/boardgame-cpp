#pragma once    // يمنع إن الملف ده يتضاف أكتر من مرة في نفس البرنامج
#include "BoardGame_Framework.h"  // الـ framework الجاهز (Board, Player, ConsoleUI, ...)
#include <array>  // للـ std::array اللي بيرجع اللاعبين
#include <deque>  // الطابور اللي هنحفظ فيه ترتيب الحركات
#include <memory>  // للـ shared_ptr و unique_ptr
#include <optional> // للـ std::optional اللي بيرجع الحركة
#include <string>  // للنصوص (أسماء اللاعبين)
#include <vector>   // للقوائم

// 1st class: InfinityBoard
// ده "قواعد اللعبة". بيورث من Board<char> يعني بياخد كل اللي في Board
// وإحنا بنكتب بس الحاجات الخاصة بلعبتنا (Inheritance)

class InfinityBoard : public bgf::Board<char> {
    private:
    static const char BLANK = ' ';  // الرمز اللي معناه "الخانة فاضية"
    static const int MAX_MARKS = 6;    // أقصى عدد علامات مسموح على اللوحة
    // طابور بنسجل فيه مكان كل علامة بالترتيب اللي اتحطت بيه.
    // الأقدم بتبقى في الأول، والأحدث في الآخر.
    // كل مكان بنخزنه كرقم واحد من 0 لـ 8:  الرقم = صف * 3 + عمود
    // مثال: الخانة (صف 1، عمود 2) بتتخزن 1*3+2 = 5
    std::deque<int> history;

    // دالة مساعدة: بتشوف هل الرمز symbol عامل خط من 3 علامات ولا لأ
    bool has_line(char symbol) const;

    public:

    InfinityBoard();  // الـ constructor: بيجهز اللوحة الفاضية

    // الدوال التلاتة دي إجبارية في أي لعبة (الـ framework بيطلبهم):
    bool update_board(const bgf::Move<char>& move) override;   // تنفيذ حركة
    bool is_win(const bgf::Player<char>& player) const override; // هل اللاعب كسب؟
    bool is_draw(const bgf::Player<char>& player) const override; // هل تعادل؟

    // الدوال دي اختيارية، بنكتبهم عشان اللاعب العشوائي (RandomPlayer) يشتغل:
    std::unique_ptr<bgf::Board<char>> clone() const override;           // نسخة من اللوحة
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override; // الحركات المتاحة


};

// 2nd class: InfinityConsoleUI
// ده "الشاشة": بيسأل user عن الأسماء والحركات ويطبع على الكونسول
// بيورث من ConsoleUI اللي فيها طباعة اللوحة جاهزة

class InfinityConsoleUI : public bgf::ConsoleUI<char> {
    private:

    // دالة مساعدة بتعمل لاعب واحد (بتسأل عن الاسم والنوع)
    std::shared_ptr<bgf::Player<char>> make_player(const std::string& label, char symbol);

    public:
    InfinityConsoleUI(); //constructor

    //بيعمل اللعيبة الاتنين
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;

    // بيقرا حركة اللاعب البشري من الكيبورد
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;

};

