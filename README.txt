================================================================================
                        BOARD GAMES COLLECTION (C++)
================================================================================

1. OVERVIEW
--------------------------------------------------------------------------------
This project is a C++ object-oriented collection of classic and variant board
games built on top of a unified framework (BoardGame_Framework.h). It supports
both a Console interface (src/main.cpp) and a Graphical User Interface
(Gui/GuiMain.cpp) with audio support (welcome.wav).

Each game separates game state/rules (Board), player/AI decision-making
(Player), and user interaction (UI), demonstrating core OOP principles
(Abstraction, Polymorphism, Inheritance, and Encapsulation).


2. INCLUDED GAMES
--------------------------------------------------------------------------------
The src/ directory includes 11 board game implementations:
1.  SUS Game              (SUS_Game.h / SUS_Game.cpp)
2.  Four in a Row         (FourInRow_Game.h / FourInRow_Game.cpp)
3.  5x5 Tic-Tac-Toe       (FiveByFive_Game.h / FiveByFive_Game.cpp)
4.  Word Tic-Tac-Toe      (Word_Game.h / Word_Game.cpp) - uses dic.txt
5.  Misere Tic-Tac-Toe    (Misere_Game.h / Misere_Game.cpp)
6.  Diamond Tic-Tac-Toe   (Diamond_Game.h / Diamond_Game.cpp)
7.  4x4 Tic-Tac-Toe       (FourByFour_Game.h / FourByFour_Game.cpp)
8.  Pyramid Tic-Tac-Toe   (Pyramid_Game.h / Pyramid_Game.cpp)
9.  Numerical Tic-Tac-Toe (Numerical_Game.h / Numerical_Game.cpp)
10. Infinity Tic-Tac-Toe  (Infinity_Game.h / Infinity_Game.cpp)
11. Memory Tic-Tac-Toe    (Memory_Game.h / Memory_Game.cpp)


3. PROJECT STRUCTURE
--------------------------------------------------------------------------------
Board Games/
|-- src/
|   |-- BoardGame_Framework.h   # Core base classes (Board, Player, UI, Engine)
|   |-- main.cpp                # Console application entry point
|   |-- dic.txt                 # Dictionary file for Word Tic-Tac-Toe
|   |-- *_Game.h / *_Game.cpp   # Individual and group game implementations
|
|-- Gui/
|   |-- GuiMain.cpp             # Graphical interface entry point
|   |-- GameAdapter.h / .cpp    # Adapter connecting games to the GUI
|   |-- Draw.h / .cpp           # Rendering utilities
|   |-- Fx.h / .cpp             # Visual/audio effects helpers
|
|-- dic.txt                     # Root copy of the dictionary file
|-- welcome.wav                 # Welcome sound effect


4. HOW TO BUILD & RUN (CONSOLE VERSION)
--------------------------------------------------------------------------------
Ensure you have a C++17 (or newer) compiler such as g++ installed.

From inside the Board Games/ directory:

  g++ -std=c++17 src/*.cpp -o board_games

Run the executable:

  Linux / macOS:  ./board_games
  Windows:        board_games.exe

Note: Make sure dic.txt is in the working directory when running the Word
Tic-Tac-Toe game so the dictionary loads properly.


5. HOW TO BUILD & RUN (GUI VERSION - WINDOWS)
--------------------------------------------------------------------------------
The Gui/ directory contains the Win32 + GDI+ graphical frontend
(GuiMain.cpp), which bridges to the game logic via GameAdapter.cpp.

From inside the Board Games/ directory in PowerShell:

  $srcFiles = Get-ChildItem src/*.cpp | Where-Object { $.Name -notin @("main.cpp", "XO-Windows.cpp") } | ForEach-Object { $.FullName }
  g++ -std=c++17 -O2 -pthread -Isrc -IGui Gui/*.cpp $srcFiles -o ShadowArena.exe -lgdiplus -lwinmm -mwindows
  ./ShadowArena.exe

Notes:
- Keep welcome.wav and dic.txt in the executable's working directory so
  audio and Word Tic-Tac-Toe load properly.
- -lgdiplus, -lwinmm, and -mwindows are required Win32 libraries for
  graphics and sound support.