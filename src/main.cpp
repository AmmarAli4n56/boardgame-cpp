#include "BoardGame_Framework.h"
#include "XO_Game.h"
// #include "SUS_Game.h"
// #include "FourInRow_Game.h"
#include "FiveByFive_Game.h"
#include "Word_Game.h"
// #include "Misere_Game.h"
// #include "Diamond_Game.h"
// #include "FourByFour_Game.h"
// #include "Pyramid_Game.h"
#include "Numerical_Game.h"
// #include "Infinity_Game.h"
#include "Memory_Game.h"
#include <iostream>
#include <limits>

void play_xo() {
    auto ui = std::make_shared<XOConsoleUI>();
    auto board = std::make_shared<XOBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

int main() {
    int choice = -1;

    while (choice != 0) {
        std::cout << "\n==============================\n"
                  << "   FCAI Board Games Menu\n"
                  << "==============================\n"
                  << " 1. SUS\n"
                  << " 2. Four-in-a-row\n"
                  << " 3. 5x5 Tic-Tac-Toe\n"
                  << " 4. Word Tic-Tac-Toe\n"
                  << " 5. Misere Tic-Tac-Toe\n"
                  << " 6. Diamond Tic-Tac-Toe\n"
                  << " 7. 4x4 Tic-Tac-Toe\n"
                  << " 8. Pyramid Tic-Tac-Toe\n"
                  << " 9. Numerical Tic-Tac-Toe\n"
                  << "10. Infinity Tic-Tac-Toe\n"
                  << "11. Memory Tic-Tac-Toe\n"
                  << "12. Classic X-O (demo)\n"
                  << " 0. Exit\n"
                  << "Choose a game: ";

        if (!(std::cin >> choice)) {
            if (std::cin.eof()) break;
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            choice = -1;
            std::cout << "Invalid choice. Please type a number.\n";
            continue;
        }

        switch (choice) {
        case 1:
            // play_sus();
            break;
        case 2:
            // play_four_in_row();
            break;
        case 3:
            play_five_by_five();
            break;
        case 4:
            play_word();
            break;
        case 5:
            // play_misere();
            break;
        case 6:
            // play_diamond();
            break;
        case 7:
            // play_four_by_four();
            break;
        case 8:
            // play_pyramid();
            break;
        case 9:
            play_numerical();
            break;
        case 10:
            // play_infinity();
            break;
        case 11:
            play_memory();
            break;
        case 12:
            play_xo();
            break;
        case 0:
            std::cout << "Goodbye!\n";
            break;
        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }

    return 0;
}
