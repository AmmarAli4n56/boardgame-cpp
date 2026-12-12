#include "BoardGame_Framework.h"
#include "XO_Game.h"
#include <iomanip>
#include <iostream>
#include <limits>

#if __has_include("SUS_Game.h")
#include "SUS_Game.h"
#define PLAY_SUS play_sus
#else
#define PLAY_SUS nullptr
#endif

#if __has_include("FourInRow_Game.h")
#include "FourInRow_Game.h"
#define PLAY_FOUR_IN_ROW play_four_in_row
#else
#define PLAY_FOUR_IN_ROW nullptr
#endif

#if __has_include("FiveByFive_Game.h")
#include "FiveByFive_Game.h"
#define PLAY_FIVE_BY_FIVE play_five_by_five
#else
#define PLAY_FIVE_BY_FIVE nullptr
#endif

#if __has_include("Word_Game.h")
#include "Word_Game.h"
#define PLAY_WORD play_word
#else
#define PLAY_WORD nullptr
#endif

#if __has_include("Misere_Game.h")
#include "Misere_Game.h"
#define PLAY_MISERE play_misere
#else
#define PLAY_MISERE nullptr
#endif

#if __has_include("Diamond_Game.h")
#include "Diamond_Game.h"
#define PLAY_DIAMOND play_diamond
#else
#define PLAY_DIAMOND nullptr
#endif

#if __has_include("FourByFour_Game.h")
#include "FourByFour_Game.h"
#define PLAY_FOUR_BY_FOUR play_four_by_four
#else
#define PLAY_FOUR_BY_FOUR nullptr
#endif

#if __has_include("Pyramid_Game.h")
#include "Pyramid_Game.h"
#define PLAY_PYRAMID play_pyramid
#else
#define PLAY_PYRAMID nullptr
#endif

#if __has_include("Numerical_Game.h")
#include "Numerical_Game.h"
#define PLAY_NUMERICAL play_numerical
#else
#define PLAY_NUMERICAL nullptr
#endif

#if __has_include("Obstacles_Game.h")
#include "Obstacles_Game.h"
#define PLAY_OBSTACLES play_obstacles
#else
#define PLAY_OBSTACLES nullptr
#endif

#if __has_include("Infinity_Game.h")
#include "Infinity_Game.h"
#define PLAY_INFINITY play_infinity
#else
#define PLAY_INFINITY nullptr
#endif

#if __has_include("Ultimate_Game.h")
#include "Ultimate_Game.h"
#define PLAY_ULTIMATE play_ultimate
#else
#define PLAY_ULTIMATE nullptr
#endif

#if __has_include("Memory_Game.h")
#include "Memory_Game.h"
#define PLAY_MEMORY play_memory
#else
#define PLAY_MEMORY nullptr
#endif

#ifndef SHOW_COMING_SOON
#define SHOW_COMING_SOON 0
#endif

void play_xo() {
    auto ui = std::make_shared<XOConsoleUI>();
    auto board = std::make_shared<XOBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

struct MenuItem {
    int id;
    const char* title;
    void (*play)();
};

static const MenuItem MENU[] = {
    { 1,  "SUS",                      PLAY_SUS },
    { 2,  "Four-in-a-row",            PLAY_FOUR_IN_ROW },
    { 3,  "5x5 Tic-Tac-Toe",          PLAY_FIVE_BY_FIVE },
    { 4,  "Word Tic-Tac-Toe",         PLAY_WORD },
    { 5,  "Misere Tic-Tac-Toe",       PLAY_MISERE },
    { 6,  "Diamond Tic-Tac-Toe",      PLAY_DIAMOND },
    { 7,  "4x4 Tic-Tac-Toe",          PLAY_FOUR_BY_FOUR },
    { 8,  "Pyramid Tic-Tac-Toe",      PLAY_PYRAMID },
    { 9,  "Numerical Tic-Tac-Toe",    PLAY_NUMERICAL },
    { 10, "Obstacles Tic-Tac-Toe",    PLAY_OBSTACLES },
    { 11, "Infinity Tic-Tac-Toe",     PLAY_INFINITY },
    { 12, "Ultimate Tic-Tac-Toe",     PLAY_ULTIMATE },
    { 13, "Memory Tic-Tac-Toe",       PLAY_MEMORY },
    { 14, "Classic X-O (demo)",       play_xo }
};

static void print_menu() {
    std::cout << "\n==============================\n"
              << "   FCAI Board Games Menu\n"
              << "==============================\n";

    for (const MenuItem& item : MENU) {
        if (item.play != nullptr) {
            std::cout << std::setw(2) << item.id << ". " << item.title << "\n";
        } else if (SHOW_COMING_SOON) {
            std::cout << std::setw(2) << item.id << ". " << item.title << "  (coming soon)\n";
        }
    }

    std::cout << " 0. Exit\n"
              << "Choose a game: ";
}

int main() {
    while (true) {
        print_menu();

        int choice;
        if (!(std::cin >> choice)) {
            if (std::cin.eof()) break;
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        if (choice == 0) break;

        const MenuItem* selected = nullptr;
        for (const MenuItem& item : MENU) {
            if (item.id == choice) {
                selected = &item;
            }
        }

        if (selected == nullptr) {
            std::cout << "Invalid choice. Try again.\n";
        } else if (selected->play == nullptr) {
            std::cout << "This game is not available yet.\n";
        } else {
            selected->play();
        }
    }
    return 0;
}
