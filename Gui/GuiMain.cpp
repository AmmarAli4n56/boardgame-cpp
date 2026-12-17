#include "Draw.h"
#include "Fx.h"
#include "GameAdapter.h"
#include "Word_Game.h"
#include <windowsx.h>
#include <mmsystem.h>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <functional>
#include <map>
#include <sstream>
#include <vector>
#include <future>
#include <atomic>
#include <cmath>
#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "winmm.lib")
using namespace Gdiplus;

enum Screen { INTRO, MENU, SETUP, ARENA };
static const wchar_t* NAMES[GAME_COUNT] = { L"SUS", L"FOUR-IN-A-ROW", L"5x5 TIC-TAC-TOE", L"WORD TIC-TAC-TOE",
    L"MISERE TIC-TAC-TOE", L"DIAMOND TIC-TAC-TOE", L"4x4 TIC-TAC-TOE", L"PYRAMID TIC-TAC-TOE",
    L"NUMERICAL TIC-TAC-TOE", L"MEMORY TIC-TAC-TOE", L"INFINITY TIC-TAC-TOE" };
static const Theme THEMES[3] = {
    { Color(255, 255, 85, 0),   Color(255, 255, 170, 0) },   // EMBER
    { Color(255, 168, 85, 247), Color(255, 244, 114, 182) }, // VOID
    { Color(255, 16, 185, 129), Color(255, 163, 230, 53) } };// TOXIC
static const Color WHITE(255, 240, 240, 240), GREY(255, 150, 150, 160);

struct Button { RectF area; std::function<void()> action; };

static std::vector<Button> buttons;
static Screen screen = INTRO;
static int theme = 0, gameId = 0, field = 0;

// Roll animation state (fast -> slow -> lock-in flash -> fate modal)
static int rollSteps = 0, rollWait = 0;
static float rollLockUntil = -1.0f;
static bool fatePick = false;

static float anim = -1, menuFade = 1.0f, mouseX = 640, mouseY = 300;
static PlayerInfo info[2] = { { "Player 1", 0, 'X' }, { "Player 2", 1, 'O' } };
static char typed = 'A';
static std::unique_ptr<IGame> game;
static int wins[2] = { 0, 0 }, draws = 0;
static bool recorded = false, showLines = true, showAbout = false;
static int lbScroll = 0;
static bool lbDirty = true;
static float now = 0, lockNoticeUntil = -1.0f;
static float hover[GAME_COUNT] = {};
static float sx = 1, sy = 1;
static int winW = 1280, winH = 720;
static std::unique_ptr<Bitmap> layer;
static std::unique_ptr<CachedBitmap> cached;
static int cachedKey = -1;
static std::string before;

static int lastR = -1, lastC = -1;
static int badR = -1, badC = -1;
static float badUntil = -1.0f;
static int dropR = -1, dropC = -1;
static float dropStart = -1.0f;

static std::future<bool> aiTask;
static std::atomic<bool> aiThinking{ false };
static bool isPainting = false;

struct ActiveLine { Line l; float start; };
static std::vector<ActiveLine> activeLines;
static std::vector<std::pair<int, int>> winCells;
static float winCellsStart = -1.0f;
struct Popup { int r, c; float start; };
static std::vector<Popup> popups;
static int rules = -1;

static const wchar_t* GAME_HINTS[GAME_COUNT] = {
    L"1. SUS  —  Form S-U-S sequences on a 3x3 grid to score points.",
    L"2. Four-in-a-Row  —  Drop tokens into columns; connect 4 to win.",
    L"3. 5x5 Tic-Tac-Toe  —  24 moves total; score the most 3-in-a-row lines.",
    L"4. Word Tic-Tac-Toe  —  Place letters to spell a valid 3-letter word.",
    L"5. Misere Tic-Tac-Toe  —  Inverse XO: force your opponent to make 3 in a row.",
    L"6. Diamond Tic-Tac-Toe  —  Complete a 3-line & 4-line simultaneously.",
    L"7. 4x4 Tic-Tac-Toe  —  Slide your tokens step-by-step to align 3.",
    L"8. Pyramid Tic-Tac-Toe  —  Battle on a 3-tier pyramid grid for 3 in a row.",
    L"9. Numerical Tic-Tac-Toe  —  Odd vs Even numbers; align 3 summing to 15.",
    L"10. Memory Tic-Tac-Toe  —  Marks vanish after placement; rely on memory.",
    L"11. Infinity Tic-Tac-Toe  —  Only 6 marks stay alive; oldest mark fades."
};

struct GameGuide {
    const wchar_t* how;
    const wchar_t* win;
    const wchar_t* lose;
    const wchar_t* draw;
};

static const GameGuide GUIDES[GAME_COUNT] = {
    { L"Pick 'S' or 'U' before starting; place your fixed letter in empty cells.",
      L"Have more S-U-S sequences than your opponent when the 3x3 board fills.",
      L"Finish the match with fewer S-U-S sequences than your opponent.",
      L"Both players finish with the exact same number of S-U-S lines." },
    { L"Click any column; your mark drops to the lowest available slot.",
      L"First player to connect 4 marks horizontally, vertically, or diagonally.",
      L"Your opponent connects 4 of their marks in a line before you.",
      L"All 42 cells on the 6x7 board fill up with no 4-in-a-row." },
    { L"Take turns placing X or O on the 5x5 grid (12 moves per player).",
      L"Have more 3-in-a-row sequences after 24 total moves are played.",
      L"Finish with fewer 3-in-a-row sequences when 1 empty square remains.",
      L"Both players have an equal count of 3-in-a-row lines after 24 moves." },
    { L"Type a letter on your keyboard, then click an empty cell to place it.",
      L"Be the first to complete a valid 3-letter dictionary word in any line.",
      L"Your opponent completes a valid 3-letter word on their turn.",
      L"All 9 squares are filled without forming any valid 3-letter word." },
    { L"Standard 3x3 placement, but the objective is completely reversed!",
      L"Force your opponent into completing a line of 3 of their own marks.",
      L"You accidentally align 3 of your own marks horizontally, vertically, or diagonally.",
      L"All 9 cells fill up without either player making 3 in a row." },
    { L"Place X or O inside the 25 valid cells of the 7x7 diamond grid.",
      L"Simultaneously hold a line of 3 AND a line of 4 in different directions.",
      L"Your opponent achieves the 3-line + 4-line combo before you.",
      L"All 25 diamond cells fill up without anyone completing both lines." },
    { L"Click one of your 4 tokens, then click an adjacent empty square (no diagonals).",
      L"Align 3 of your tokens horizontally, vertically, or diagonally.",
      L"Your opponent maneuvers 3 of their tokens into a straight line.",
      L"A player has no legal adjacent moves left, or 100 moves are reached." },
    { L"Place X or O inside the 9 cells of the pyramid (base 5, mid 3, top 1).",
      L"First player to align 3 marks horizontally, vertically, or diagonally.",
      L"Your opponent connects 3 marks inside the pyramid first.",
      L"All 9 pyramid cells are filled with no 3-in-a-row line." },
    { L"Odd (1,3,5,7,9) vs Even (2,4,6,8); pick any unused number from your set.",
      L"Complete any row, column, or diagonal whose 3 numbers sum to 15.",
      L"Your opponent completes a line summing to 15 on their turn.",
      L"All 9 numbers are placed on the board with no line summing to 15." },
    { L"Click an empty cell to place your mark; it hides immediately after placement!",
      L"Align 3 of your hidden marks horizontally, vertically, or diagonally.",
      L"Your opponent secretly completes 3 of their hidden marks in a row.",
      L"All 9 cells are occupied without either player getting 3 in a row." },
    { L"Place marks on a 3x3 grid; from move 7 onward, the oldest mark vanishes.",
      L"Align 3 active marks in a row before your oldest mark disappears.",
      L"Your opponent aligns 3 active marks on the board first.",
      L"Never ends in a draw since old marks vanish—play continues until a win!" }
};

static std::wstring W(const std::string& s) { return std::wstring(s.begin(), s.end()); }

static const wchar_t* TypeLabel(int t) {
    return t == 0 ? L"HUMAN" : t == 1 ? L"SMART AI" : L"RANDOM AI";
}

static bool HasMarkChoice(int id) {
    return id != Game_WORD && id != NUMERICAL;
}

static std::pair<char, char> MarkPair(int id) {
    if (id == SUS) return { 'S', 'U' };
    return { 'X', 'O' };
}

static void StartRoll() {
    fatePick = false;
    rollLockUntil = -1.0f;
    rollSteps = 16;
    rollWait = 1;
}

static int RollStepDelay(int stepsLeft) {
    if (stepsLeft > 10) return 5;   // clear, comfortable start (~150ms per card)
    if (stepsLeft > 6)  return 8;   // gentle slowdown
    if (stepsLeft > 3)  return 13;  // steady deceleration
    if (stepsLeft > 1)  return 18;  // suspenseful ticks
    return 24;                      // final slow landing
}

static void PlaySoftClick() {
    if (!sfxOn) return;
    static std::vector<unsigned char> wav;
    if (wav.empty()) {
        const int rate = 22050;
        const int samples = rate * 18 / 1000;
        const int dataSize = samples * 2;
        wav.resize(44 + dataSize);
        auto put32 = [&](int off, unsigned int v) {
            wav[off] = v & 0xFF; wav[off + 1] = (v >> 8) & 0xFF;
            wav[off + 2] = (v >> 16) & 0xFF; wav[off + 3] = (v >> 24) & 0xFF;
        };
        auto put16 = [&](int off, unsigned short v) {
            wav[off] = v & 0xFF; wav[off + 1] = (v >> 8) & 0xFF;
        };
        memcpy(&wav[0], "RIFF", 4); put32(4, 36 + dataSize);
        memcpy(&wav[8], "WAVEfmt ", 8); put32(16, 16); put16(20, 1); put16(22, 1);
        put32(24, rate); put32(28, rate * 2); put16(32, 2); put16(34, 16);
        memcpy(&wav[36], "data", 4); put32(40, dataSize);
        for (int i = 0; i < samples; ++i) {
            double t = static_cast<double>(i) / samples;
            double env = exp(-t * 9.0);
            double s = sin(2.0 * 3.14159265 * 420.0 * (static_cast<double>(i) / rate)) * env * 2600.0;
            short v = static_cast<short>(s);
            put16(44 + i * 2, static_cast<unsigned short>(v));
        }
    }
    PlaySoundW(reinterpret_cast<LPCWSTR>(wav.data()), nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT | SND_NOSTOP);
}

static void DrawDiceIcon(Graphics& g, float x, float y, float s, Color col) {
    Pen pen(col, 1.8f);
    SolidBrush dot(col);
    g.DrawRectangle(&pen, x, y, s, s);
    float r = 2.0f;
    float p1 = x + s * 0.28f - r, p2 = x + s * 0.50f - r, p3 = x + s * 0.72f - r;
    float q1 = y + s * 0.28f - r, q2 = y + s * 0.50f - r, q3 = y + s * 0.72f - r;
    g.FillEllipse(&dot, p1, q1, r * 2, r * 2);
    g.FillEllipse(&dot, p3, q1, r * 2, r * 2);
    g.FillEllipse(&dot, p2, q2, r * 2, r * 2);
    g.FillEllipse(&dot, p1, q3, r * 2, r * 2);
    g.FillEllipse(&dot, p3, q3, r * 2, r * 2);
}

static void PlayWelcome() {
    if (!sfxOn) return;
    if (GetFileAttributesW(L"welcome.wav") != INVALID_FILE_ATTRIBUTES)
        PlaySoundW(L"welcome.wav", nullptr, SND_FILENAME | SND_ASYNC | SND_NODEFAULT);
    else if (GetFileAttributesW(L"sounds\\welcome.wav") != INVALID_FILE_ATTRIBUTES)
        PlaySoundW(L"sounds\\welcome.wav", nullptr, SND_FILENAME | SND_ASYNC | SND_NODEFAULT);
}

static void EnsureBgCache(Graphics& g, const Theme& t, bool isMenuLayer) {
    int key = (winW * 10000 + winH) * 8 + theme * 2 + (isMenuLayer ? 1 : 0);
    if (key == cachedKey && cached) return;
    cachedKey = key;
    layer = std::make_unique<Bitmap>(winW, winH, PixelFormat32bppPARGB);
    Graphics lg(layer.get());
    lg.SetSmoothingMode(SmoothingModeHighQuality);
    lg.Clear(Color(255, 5, 5, 7));
    lg.ScaleTransform(sx, sy);
    Background(lg, t, 0);
    Guardian(lg, t, isMenuLayer ? 1.0f : 0.5f, 0);
    cached = std::make_unique<CachedBitmap>(layer.get(), &g);
}

static std::string Snapshot() {
    std::string cells;
    for (int r = 0; r < game->rows(); ++r)
        for (int c = 0; c < game->cols(); ++c) cells += game->cell(r, c);
    return cells;
}

static char CurrentMarkChar() {
    if (!game) return 'X';
    if (gameId == Game_WORD || gameId == NUMERICAL) return typed;
    return info[game->turn()].mark;
}

static bool IsNumUsed(int d) {
    if (!game) return false;
    for (int r = 0; r < game->rows(); ++r)
        for (int c = 0; c < game->cols(); ++c)
            if (game->cell(r, c) == static_cast<char>('0' + d)) return true;
    return false;
}

static void SyncNumTyped() {
    if (gameId != NUMERICAL || !game || game->over()) return;
    int wantParity = (game->turn() == 0) ? 1 : 0;
    int cur = (typed >= '1' && typed <= '9') ? (typed - '0') : 0;
    if (cur >= 1 && cur <= 9 && !IsNumUsed(cur) && (cur % 2 == wantParity)) return;
    for (int d = (wantParity == 1 ? 1 : 2); d <= 9; d += 2) {
        if (!IsNumUsed(d)) { typed = static_cast<char>('0' + d); return; }
    }
}

static void UpdateWinCells() {
    if (!game) return;
    if (gameId == Game_WORD && game->over() && game->winner() >= 0 && winCells.empty()) {
        static WordBoard dictBoard;
        static const int L[8][3][2] = {
            {{0,0},{0,1},{0,2}}, {{1,0},{1,1},{1,2}}, {{2,0},{2,1},{2,2}},
            {{0,0},{1,0},{2,0}}, {{0,1},{1,1},{2,1}}, {{0,2},{1,2},{2,2}},
            {{0,0},{1,1},{2,2}}, {{0,2},{1,1},{2,0}}
        };
        for (const auto& line : L) {
            char a = game->cell(line[0][0], line[0][1]);
            char b = game->cell(line[1][0], line[1][1]);
            char c = game->cell(line[2][0], line[2][1]);
            if (dictBoard.is_word(a, b, c)) {
                for (int k = 0; k < 3; ++k)
                    winCells.push_back({ line[k][0], line[k][1] });
                winCellsStart = now;
            }
        }
        return;
    }

    if (gameId == NUMERICAL && game->over() && game->winner() >= 0 && winCells.empty()) {
        static const int L[8][3][2] = {
            {{0,0},{0,1},{0,2}}, {{1,0},{1,1},{1,2}}, {{2,0},{2,1},{2,2}},
            {{0,0},{1,0},{2,0}}, {{0,1},{1,1},{2,1}}, {{0,2},{1,2},{2,2}},
            {{0,0},{1,1},{2,2}}, {{0,2},{1,1},{2,0}}
        };
        for (const auto& line : L) {
            char a = game->cell(line[0][0], line[0][1]);
            char b = game->cell(line[1][0], line[1][1]);
            char c = game->cell(line[2][0], line[2][1]);
            if (a != ' ' && b != ' ' && c != ' ' &&
                (a - '0') + (b - '0') + (c - '0') == 15) {
                for (int k = 0; k < 3; ++k)
                    winCells.push_back({ line[k][0], line[k][1] });
                winCellsStart = now;
            }
        }
        return;
    }

    for (const ActiveLine& al : activeLines) {
        int dr = (al.l.r2 > al.l.r1) ? 1 : (al.l.r2 < al.l.r1 ? -1 : 0);
        int dc = (al.l.c2 > al.l.c1) ? 1 : (al.l.c2 < al.l.c1 ? -1 : 0);
        int steps = std::max(std::abs(al.l.r2 - al.l.r1), std::abs(al.l.c2 - al.l.c1));
        for (int k = 0; k <= steps; ++k) {
            std::pair<int, int> cellPos = { al.l.r1 + k * dr, al.l.c1 + k * dc };
            bool exists = false;
            for (const auto& wc : winCells)
                if (wc == cellPos) { exists = true; break; }
            if (!exists) {
                if (winCells.empty()) winCellsStart = now;
                winCells.push_back(cellPos);
            }
        }
    }
}

static bool IsWinCell(int r, int c) {
    for (const auto& wc : winCells)
        if (wc.first == r && wc.second == c) return true;
    return false;
}

static void Btn(Graphics& g, const std::wstring& label, float x, float y, float w, float h,
                bool active, std::function<void()> action, bool disabled = false) {
    Color border = disabled ? Color(45, 255, 255, 255) : (active ? THEMES[theme].gold : Color(90, 255, 255, 255));
    Color fg = disabled ? Color(120, 160, 160, 175) : (active ? THEMES[theme].gold : WHITE);
    Panel(g, x, y, w, h, border, disabled ? 130 : (active ? 240 : 190));
    Text(g, label, x, y, w, h, disabled ? 12.0f : 14.0f, fg);
    buttons.push_back({ RectF(x, y, w, h), action });
}

static void OpenSetup(int id) {
    gameId = id;
    field = 0;
    fatePick = false;
    rollSteps = 0;
    rollLockUntil = -1.0f;
    lockNoticeUntil = -1.0f;
    auto pair = MarkPair(id);
    if (info[0].mark != pair.first && info[0].mark != pair.second) {
        info[0].mark = pair.first;
        info[1].mark = pair.second;
    }
    for (auto& p : info)
        if (p.type == 1 && !hasSmartAI(id)) p.type = 2;
    screen = SETUP;
}

static void StartMatch() {
    if (aiThinking) return;
    game = createGame(gameId, info[0], info[1]);
    if (!game) { MessageBoxW(nullptr, L"dic.txt was not found", L"Error", MB_OK); return; }
    recorded = false;
    typed = gameId == NUMERICAL ? '1' : 'A';
    screen = ARENA;
    before = Snapshot();
    activeLines.clear();
    winCells.clear();
    winCellsStart = -1.0f;
    popups.clear();
    lastR = lastC = badR = badC = dropR = dropC = -1;
    badUntil = dropStart = -1.0f;
}

static void Record() {
    if (!game || !game->over() || recorded) return;
    recorded = true;
    int w = game->winner();
    if (w < 0) ++draws; else ++wins[w];
    std::ofstream("results.txt", std::ios::app) << info[0].name << '\t' << info[1].name << '\t' << w << '\n';
    lbDirty = true;
}

static void AfterMove() {
    if (screen != ARENA || !game) return;
    std::string after = Snapshot();
    if (after == before) return;
    int at = -1;
    for (size_t i = 0; i < after.size(); ++i)
        if (before[i] == ' ' && after[i] != ' ') at = static_cast<int>(i);
    before = after;

    if (at >= 0) {
        lastR = at / game->cols();
        lastC = at % game->cols();
        if (gameId == FOUR) {
            dropR = lastR;
            dropC = lastC;
            dropStart = now;
        }
    }

    int w = game->winner();
    char winMark = (w >= 0 && HasMarkChoice(gameId)) ? info[w].mark : 0;
   char wm = (game->over() && game->winner() >= 0) ? info[game->winner()].mark : 0;
   auto found = FindLines(*game, gameId, wm);
    size_t prevCount = activeLines.size();
    for (const auto& f : found) {
        bool exists = false;
        for (const auto& al : activeLines)
            if (al.l.r1 == f.r1 && al.l.c1 == f.c1 && al.l.r2 == f.r2 && al.l.c2 == f.c2) { exists = true; break; }
        if (!exists) activeLines.push_back({ f, now });
    }
    UpdateWinCells();

    size_t gained = activeLines.size() > prevCount ? activeLines.size() - prevCount : 0;
    if (gained > 0 && (gameId == SUS || gameId == FIVE) && at >= 0) {
        for (size_t k = 0; k < gained; ++k)
            popups.push_back({ at / game->cols(), at % game->cols(), now + k * 0.15f });
    }
    SyncNumTyped();
    bool wonOrScored = (game->over() && game->winner() >= 0) || gained > 0;
    PlayFx(wonOrScored ? WIN : MOVE);
    Record();
}

static void DrawTopControls(Graphics& g, bool includeAbout = false) {
    float leftX = 20.0f;
    if (screen != INTRO) {
        Btn(g, L"< INTRO", leftX, 12, 100, 28, false, [] {
            if (aiThinking) return;
            screen = INTRO;
            anim = -1;
            menuFade = 1.0f;
            showAbout = false;
            rules = -1;
            fatePick = false;
            rollSteps = 0;
            rollLockUntil = -1.0f;
            wins[0] = wins[1] = draws = 0;
        });
        leftX += 110.0f;
    }

    const wchar_t* themeName[3] = { L"EMBER", L"VOID", L"TOXIC" };
    for (int i = 0; i < 3; ++i)
        Btn(g, themeName[i], leftX + i * 92, 12, 86, 28, theme == i, [i] { theme = i; });

    float rightX = includeAbout ? 1018.0f : 1060.0f;
    Btn(g, sfxOn ? L"SFX: ON" : L"SFX: OFF", rightX, 12, 92, 28, sfxOn, [] {
        sfxOn = !sfxOn;
        if (!sfxOn) PlaySoundW(nullptr, nullptr, 0);
    });
    Btn(g, showLines ? L"LINES: ON" : L"LINES: OFF", rightX + 98, 12, 102, 28, showLines, [] { showLines = !showLines; });
    if (includeAbout)
        Btn(g, L"?", rightX + 206, 12, 36, 28, showAbout, [] { showAbout = !showAbout; });
}

static int LiveScore(int playerIdx) {
    std::string inf = game->info();
    if (inf.empty()) return -1;
    size_t c1 = inf.find(':');
    if (c1 == std::string::npos) return -1;
    size_t c2 = inf.find(':', c1 + 1);
    if (c2 == std::string::npos) return -1;
    try {
        int s0 = std::stoi(inf.substr(c1 + 1));
        int s1 = std::stoi(inf.substr(c2 + 1));
        return playerIdx == 0 ? s0 : s1;
    } catch (...) {
        return -1;
    }
}

static void DrawLeaderboard(Graphics& g) {
    static std::vector<std::pair<std::string, std::pair<int, int>>> top;
    static std::string lastSummary;

    if (lbDirty) {
        lbDirty = false;
        top.clear();
        lastSummary.clear();
        std::map<std::string, std::pair<int, int>> stats;
        std::ifstream file("results.txt");
        std::string a, b, w;
        while (std::getline(file, a, '\t') && std::getline(file, b, '\t') && std::getline(file, w)) {
            ++stats[a].second;
            ++stats[b].second;
            if (w == "0") ++stats[a].first;
            if (w == "1") ++stats[b].first;
            lastSummary = (w == "0") ? (a + " beat " + b) : (w == "1") ? (b + " beat " + a) : (a + " draw " + b);
        }
        top.assign(stats.begin(), stats.end());
        std::sort(top.begin(), top.end(), [](const auto& x, const auto& y) {
            if (x.second.first != y.second.first) return x.second.first > y.second.first;
            return x.second.second < y.second.second;
        });
    }

    Panel(g, 920, 56, 340, 185, THEMES[theme].main, 225);
    Text(g, L"HALL OF CHAMPIONS", 932, 62, 240, 24, 15, THEMES[theme].gold, false, L"Georgia");
    Btn(g, L"CLEAR", 1180, 62, 70, 24, false, [] {
        DeleteFileW(L"results.txt");
        lbScroll = 0;
        lbDirty = true;
    });

    int maxRows = 4;
    if (lbScroll > static_cast<int>(top.size()) - maxRows) lbScroll = std::max(0, static_cast<int>(top.size()) - maxRows);
    if (lbScroll < 0) lbScroll = 0;

    float y = 90;
    for (int idx = lbScroll; idx < static_cast<int>(top.size()) && idx < lbScroll + maxRows; ++idx, y += 23) {
        int rank = 1;
        for (int j = 0; j < idx; ++j)
            if (top[j].second.first > top[idx].second.first) ++rank;
        bool tied = (idx > 0 && top[idx - 1].second.first == top[idx].second.first) ||
                    (idx + 1 < static_cast<int>(top.size()) && top[idx + 1].second.first == top[idx].second.first);

        float textX = 932.0f;
        if (rank == 1) {
            SolidBrush crownBrush(Color(255, 255, 200, 40));
            PointF crown[] = {
                PointF(932, y + 15), PointF(932, y + 5),  PointF(937, y + 10),
                PointF(941, y + 3),  PointF(945, y + 10), PointF(950, y + 5),
                PointF(950, y + 15)
            };
            g.FillPolygon(&crownBrush, crown, 7);
            textX = 956.0f;
        }

        std::string line = "#" + std::to_string(rank) + (tied ? " (TIE) " : " ") + top[idx].first +
                           "  " + std::to_string(top[idx].second.first) + "W/" + std::to_string(top[idx].second.second) + "M";
        Text(g, W(line), textX, y, 1255 - textX, 20, 12.5f, rank == 1 ? THEMES[theme].gold : WHITE, false, L"Consolas");
    }
    if (top.size() > static_cast<size_t>(maxRows))
        Text(g, L"scroll wheel for more (" + std::to_wstring(top.size()) + L" players)", 932, 180, 316, 16, 11, GREY, false);

    if (!lastSummary.empty())
        Text(g, L"Last: " + W(lastSummary), 932, 212, 316, 18, 12, GREY, false);
}

static void DrawCardGlow(Graphics& g, float x, float y, float w, float h, Color glowCol, int fillAlpha) {
    // 3 soft outer aura layers around the card
    for (int layerIdx = 3; layerIdx >= 1; --layerIdx) {
        float pad = layerIdx * 5.0f;
        float rx = x - pad, ry = y - pad, rw = w + pad * 2, rh = h + pad * 2;
        float d = 24.0f + pad;
        GraphicsPath auraPath;
        auraPath.AddArc(rx, ry, d, d, 180, 90);
        auraPath.AddArc(rx + rw - d, ry, d, d, 270, 90);
        auraPath.AddArc(rx + rw - d, ry + rh - d, d, d, 0, 90);
        auraPath.AddArc(rx, ry + rh - d, d, d, 90, 90);
        auraPath.CloseFigure();
        int alpha = (layerIdx == 3) ? 28 : (layerIdx == 2) ? 62 : 115;
        Pen auraPen(Fade(glowCol, alpha), layerIdx * 2.5f);
        g.DrawPath(&auraPen, &auraPath);
    }

    // Inner themed luminescence fill so text & preview remain crisp
    float d = 24.0f;
    GraphicsPath innerPath;
    innerPath.AddArc(x + 2, y + 2, d, d, 180, 90);
    innerPath.AddArc(x + w - 2 - d, y + 2, d, d, 270, 90);
    innerPath.AddArc(x + w - 2 - d, y + h - 2 - d, d, d, 0, 90);
    innerPath.AddArc(x + 2, y + h - 2 - d, d, d, 90, 90);
    innerPath.CloseFigure();
    LinearGradientBrush wash(PointF(x, y), PointF(x, y + h),
        Fade(glowCol, fillAlpha), Fade(glowCol, fillAlpha / 2));
    g.FillPath(&wash, &innerPath);
}

static void DrawMenu(Graphics& g) {
    Theme t = THEMES[theme];
    DrawTopControls(g, false);
    Text(g, L"CHOOSE YOUR", 40, 80, 500, 50, 40, WHITE, false, L"Georgia");
    Text(g, L"ARENA", 40, 128, 500, 50, 40, t.gold, false, L"Georgia");

    bool rolling = (rollSteps > 0);
    bool lockedCard = (now < rollLockUntil);

    Panel(g, 40, 204, 240, 38, rolling ? t.main : t.gold, 225);
    DrawDiceIcon(g, 56, 213, 20, rolling ? t.main : t.gold);
    Text(g, rolling ? L"ROLLING FATE..." : L"ROLL RANDOM GAME", 82, 204, 188, 38, 13.5f,
         rolling ? t.main : t.gold, true, L"Consolas");
    buttons.push_back({ RectF(40, 204, 240, 38), [] { StartRoll(); } });

    DrawLeaderboard(g);
    for (int i = 0; i < GAME_COUNT; ++i) {
        float x = 40.0f + (i % 4) * 305, y = 258.0f + (i / 4) * 150;
        bool isRollTarget = (rolling || lockedCard || fatePick) && (gameId == i);
        bool lit = (rolling || lockedCard || fatePick) ? isRollTarget
                 : mouseX >= x && mouseX <= x + 290 && mouseY >= y && mouseY <= y + 140;

        float targetHover = isRollTarget ? (lockedCard ? 1.6f : 1.25f) : (lit ? 1.0f : 0.0f);
        hover[i] += (targetHover - hover[i]) * (isRollTarget ? 0.45f : 0.25f);
        float grow = 6 * hover[i];
        float cx = x - grow, cy = y - grow, cw = 290 + 2 * grow, ch = 140 + 2 * grow;

        // Dim non-active cards slightly during roll so the glowing card pops out
        int panelAlpha = (rolling || lockedCard) && !isRollTarget ? 140 : 225;
        Color borderCol = isRollTarget ? (lockedCard ? t.gold : t.main)
                        : lit          ? t.gold
                                       : Fade(t.main, 110);

        Panel(g, cx, cy, cw, ch, borderCol, panelAlpha);

        if (isRollTarget) {
            Color glowCol = lockedCard ? t.gold : t.main;
            int washAlpha = lockedCard ? 95 : 70;
            DrawCardGlow(g, cx, cy, cw, ch, glowCol, washAlpha);
        }

        Text(g, NAMES[i], x + 14, y + 12, 234, 26, 15.0f, WHITE, false, L"Georgia");
        Preview(g, i, x + 65, y + 44, 160, 66, t);
        Text(g, isRollTarget && lockedCard ? L"SELECTED!" : L"LAUNCH  >", x + 14, y + 114, 262, 20, 11.5f,
             isRollTarget && !lockedCard ? t.main : t.gold, false, L"Consolas");
        Btn(g, L"?", x + 252, y + 8, 28, 24, false, [i] { rules = i; });
        buttons.push_back({ RectF(x, y, 290, 140), [i] { OpenSetup(i); } });
    }

    if (menuFade < 1.0f) {
        int veilAlpha = static_cast<int>(235 * (1.0f - EaseOut(menuFade)));
        SolidBrush veil(Color(static_cast<BYTE>(std::max(0, std::min(255, veilAlpha))), 5, 5, 7));
        g.FillRectangle(&veil, 0.0f, 165.0f, 1280.0f, 555.0f);
    }

    if (fatePick) {
        buttons.clear();
        Panel(g, 370, 225, 540, 260, t.gold, 250);
        Text(g, L"FATE HAS CHOSEN", 370, 242, 540, 24, 13, GREY, true, L"Consolas");
        Text(g, NAMES[gameId], 370, 268, 540, 42, 28, t.gold, true, L"Georgia");
        Text(g, GUIDES[gameId].how, 405, 316, 470, 44, 13.5f, WHITE, true);
        Preview(g, gameId, 560, 362, 160, 52, t);
        Btn(g, L"START ARENA", 395, 426, 175, 40, true, [] { OpenSetup(gameId); });
        Btn(g, L"REROLL", 582, 426, 150, 40, false, [] { StartRoll(); });
        Btn(g, L"CANCEL", 744, 426, 140, 40, false, [] { fatePick = false; });
    }

    if (rules >= 0) {
        buttons.clear();
        Panel(g, 330, 175, 620, 395, t.gold, 252);
        Text(g, NAMES[rules], 330, 192, 620, 38, 24, t.gold, true, L"Georgia");

        const GameGuide& gd = GUIDES[rules];
        struct Row { const wchar_t* title; const wchar_t* desc; Color col; };
        Row rows[4] = {
            { L"HOW TO PLAY",    gd.how,  WHITE },
            { L"WIN CONDITION",  gd.win,  Color(255, 74, 222, 128) },
            { L"LOSE CONDITION", gd.lose, Color(255, 248, 113, 113) },
            { L"DRAW CONDITION", gd.draw, Color(255, 250, 204, 21) }
        };
        float ry = 242.0f;
        for (const auto& r : rows) {
            Text(g, r.title, 360, ry, 560, 18, 11.5f, r.col, false, L"Consolas");
            Text(g, r.desc,  360, ry + 18, 560, 38, 13.5f, WHITE, false);
            ry += 68.0f;
        }
        Text(g, L"click anywhere to close", 330, 530, 620, 24, 12, GREY, true);
        buttons.push_back({ RectF(0, 0, 1280, 720), [] { rules = -1; } });
    }
}

static void DrawSetup(Graphics& g) {
    Theme t = THEMES[theme];
    DrawTopControls(g, false);
    Panel(g, 390, 92, 500, 540, t.main, 235);
    Text(g, NAMES[gameId], 390, 108, 500, 40, 26, WHITE, true, L"Georgia");

    bool hasMarks = HasMarkChoice(gameId);
    auto pair = MarkPair(gameId);
    const wchar_t* types[3] = { L"HUMAN", L"SMART AI", L"RANDOM AI" };

    for (int p = 0; p < 2; ++p) {
        float y = 165.0f + p * 155;
        Text(g, p == 0 ? L"PLAYER 1" : L"PLAYER 2", 420, y, 250, 22, 14, t.gold, false, L"Consolas");

        if (hasMarks) {
            Text(g, L"MARK:", 695, y, 55, 22, 12, GREY, false, L"Consolas");
            char opts[2] = { pair.first, pair.second };
            for (int m = 0; m < 2; ++m) {
                char sym = opts[m];
                bool chosen = (info[p].mark == sym);
                Btn(g, std::wstring(1, static_cast<wchar_t>(sym)), 752.0f + m * 56, y - 4, 50, 26, chosen,
                    [p, sym, pair] {
                        info[p].mark = sym;
                        info[1 - p].mark = (sym == pair.first) ? pair.second : pair.first;
                    });
            }
        } else if (gameId == NUMERICAL) {
            Text(g, p == 0 ? L"ODD (1,3,5,7,9)" : L"EVEN (2,4,6,8)", 690, y, 170, 22, 12, t.gold, false, L"Consolas");
        }

        Btn(g, W(info[p].name + (field == p ? "_" : "")), 420, y + 28, 440, 36, field == p, [p] { field = p; });
        for (int k = 0; k < 3; ++k) {
            bool locked = (k == 1 && !hasSmartAI(gameId));
            std::wstring label = locked ? L"[LOCKED] SMART AI" : types[k];
            Btn(g, label, 420.0f + k * 150, y + 74, 140, 34, info[p].type == k,
                [p, k, locked] {
                    if (locked) {
                        lockNoticeUntil = now + 3.0f;
                    } else {
                        info[p].type = k;
                        lockNoticeUntil = -1.0f;
                    }
                }, locked);
        }
    }

    if (now < lockNoticeUntil) {
        Panel(g, 420, 474, 440, 32, Color(255, 248, 113, 113), 235);
        Text(g, L"This game has no Smart AI — choose Human or Random AI.", 420, 474, 440, 32, 12.5f,
             Color(255, 254, 202, 202), true);
    }

    Btn(g, L"START MATCH", 420, 518, 440, 44, true, StartMatch);
    Btn(g, L"BACK", 420, 574, 440, 34, false, [] { screen = MENU; });
}

static void DrawArena(Graphics& g) {
    Theme t = THEMES[theme];
    DrawTopControls(g, false);
    Panel(g, 180, 70, 920, 600, t.main, 225);
    Text(g, NAMES[gameId], 210, 85, 600, 36, 26, WHITE, false, L"Georgia");
    int rows = game->rows(), cols = game->cols();
    float size = std::min(520.0f / cols, 440.0f / rows);
    float left = 460 - size * cols / 2, top = 360 - size * rows / 2;

    int hovR = -1, hovC = -1, dropTargetR = -1;
    if (game->humanTurn() && !aiThinking &&
        mouseX >= left && mouseX < left + cols * size &&
        mouseY >= top  && mouseY < top  + rows * size) {
        hovC = static_cast<int>((mouseX - left) / size);
        hovR = static_cast<int>((mouseY - top) / size);
        if (gameId == FOUR) {
            for (int rr = rows - 1; rr >= 0; --rr) {
                if (game->cell(rr, hovC) == ' ') { dropTargetR = rr; break; }
            }
        }
    }

    if (gameId == FOUR && hovC >= 0 && dropTargetR >= 0) {
        SolidBrush colTint(Fade(t.gold, 22));
        g.FillRectangle(&colTint, left + hovC * size + 2, top + 2, size - 4, rows * size - 4);
    }

    float winProg = (winCellsStart >= 0.0f) ? EaseOut((now - winCellsStart) / 0.35f) : 0.0f;

    for (int r = 0; r < rows; ++r)
        for (int c = 0; c < cols; ++c) {
            char v = game->cell(r, c);
            if (v == '#') continue;
            float x = left + c * size, y = top + r * size;
            bool sel = game->selR == r && game->selC == c;
            bool isLast = (lastR == r && lastC == c && v != ' ');
            bool isBad  = (badR == r && badC == c && now < badUntil);
            bool wonTile = (v != ' ') && IsWinCell(r, c);

            Color cellBorder = isBad   ? Color(255, 248, 113, 113)
                             : wonTile ? t.gold
                             : sel     ? t.gold
                             : isLast  ? Fade(t.gold, 200)
                                       : Color(60, 255, 255, 255);
            Panel(g, x + 3, y + 3, size - 6, size - 6, cellBorder, 255);

            if (wonTile && winProg > 0.0f) {
                float pulse = 0.88f + 0.12f * sinf(now * 5.0f);
                BYTE fillA = static_cast<BYTE>(120 * winProg * pulse);
                SolidBrush boxGlow(Fade(t.gold, fillA));
                g.FillRectangle(&boxGlow, x + 4, y + 4, size - 8, size - 8);

                Pen brightEdge(Fade(t.gold, static_cast<int>(235 * winProg)), 2.5f);
                g.DrawRectangle(&brightEdge, x + 4, y + 4, size - 8, size - 8);
            }

            if (isBad) {
                float k = (badUntil - now) / 0.45f;
                SolidBrush badFill(Color(static_cast<BYTE>(95 * std::max(0.0f, k)), 239, 68, 68));
                g.FillRectangle(&badFill, x + 4, y + 4, size - 8, size - 8);
            }

            if (v != ' ') {
                float drawY = y;
                if (gameId == FOUR && dropR == r && dropC == c && dropStart >= 0.0f) {
                    float tDrop = (now - dropStart) / 0.28f;
                    if (tDrop < 1.0f) {
                        float startY = top - size * 0.4f;
                        drawY = startY + (y - startY) * EaseOut(tDrop);
                    }
                }
                Color glyphCol = wonTile ? Color(255, 255, 255, 255)
                               : (v == 'O' || v == 'U') ? t.main : t.gold;
                Text(g, std::wstring(1, static_cast<wchar_t>(v)), x, drawY, size, size, size * 0.5f,
                     glyphCol, true, L"Georgia");
            }
            else if (game->humanTurn() && !aiThinking) {
                bool showGhost = (gameId == FOUR) ? (hovC == c && dropTargetR == r)
                               : (gameId == SLIDE) ? (hovR == r && hovC == c && game->selR >= 0)
                                                   : (hovR == r && hovC == c);
                if (showGhost) {
                    char gm = CurrentMarkChar();
                    Color ghostCol = Fade((gm == 'O' || gm == 'U') ? t.main : t.gold, 95);
                    Text(g, std::wstring(1, static_cast<wchar_t>(gm)), x, y, size, size, size * 0.5f,
                         ghostCol, true, L"Georgia");
                }
            }

            buttons.push_back({ RectF(x, y, size, size), [r, c] {
                if (!game->humanTurn() || aiThinking) return;
                if (!game->click(r, c, typed)) {
                    badR = r;
                    badC = c;
                    badUntil = now + 0.45f;
                    if (sfxOn) MessageBeep(MB_ICONWARNING);
                } else {
                    badUntil = -1.0f;
                }
            } });
        }

    bool drawLaser = showLines && (gameId != Game_WORD && gameId != NUMERICAL);
    if (drawLaser) {
        for (const ActiveLine& al : activeLines) {
            float draw = EaseOut((now - al.start) / 0.35f);
            PointF a(left + (al.l.c1 + 0.5f) * size, top + (al.l.r1 + 0.5f) * size);
            PointF b(left + (al.l.c2 + 0.5f) * size, top + (al.l.r2 + 0.5f) * size);
            PointF end(a.X + (b.X - a.X) * draw, a.Y + (b.Y - a.Y) * draw);
            for (int i = 0; i < 3; ++i) {
                Pen pen(Fade(i == 2 ? Color(255, 255, 255, 255) : t.gold, i == 0 ? 50 : i == 1 ? 140 : 230),
                        i == 0 ? 18.0f : i == 1 ? 8.0f : 3.0f);
                pen.SetStartCap(LineCapRound);
                pen.SetEndCap(LineCapRound);
                g.DrawLine(&pen, a, end);
            }
        }
    }

    for (const Popup& p : popups) {
        float k = (now - p.start) / 1.1f;
        if (k < 0 || k > 1) continue;
        Text(g, L"+1", left + p.c * size, top + p.r * size - 45 * EaseOut(k), size, size, 32,
             Fade(t.gold, static_cast<int>(255 * (1 - k))), true, L"Georgia");
    }

    for (int p = 0; p < 2; ++p) {
        float y = 135.0f + p * 92;
        bool activeTurn = !game->over() && game->turn() == p;
        Panel(g, 760, y, 310, 82, activeTurn ? t.gold : Color(60, 255, 255, 255));
        Text(g, W(info[p].name), 775, y + 6, 185, 28, 18, WHITE, false);

        std::wstring sub = TypeLabel(info[p].type);
        if (HasMarkChoice(gameId)) {
            sub += L"  [";
            sub += static_cast<wchar_t>(info[p].mark);
            sub += L"]";
        } else if (gameId == NUMERICAL) {
            sub += (p == 0) ? L"  [ODD]" : L"  [EVEN]";
        }
        Text(g, sub, 775, y + 34, 185, 20, 12, activeTurn ? t.gold : GREY, false, L"Consolas");
        Text(g, L"Series: " + std::to_wstring(wins[p]) + L" W", 775, y + 54, 185, 20, 12, GREY, false, L"Consolas");

        int live = LiveScore(p);
        if (live >= 0) {
            Text(g, std::to_wstring(live), 960, y + 6, 100, 48, 32, t.gold, true, L"Georgia");
            Text(g, L"PTS", 960, y + 52, 100, 20, 11, GREY, true, L"Consolas");
        } else {
            Text(g, std::to_wstring(wins[p]) + L" W", 960, y, 100, 82, 24, t.gold);
        }
    }

    Text(g, L"DRAWS: " + std::to_wstring(draws), 760, 328, 310, 24, 14, GREY);
    if (aiThinking)
        Text(g, L"AI IS THINKING...", 760, 360, 310, 30, 15, t.gold);
    else if (gameId == Game_WORD)
        Text(g, std::wstring(L"Type any letter A-Z: ") + static_cast<wchar_t>(typed), 760, 360, 310, 30, 17, t.gold);
    else if (gameId == NUMERICAL && !game->over()) {
        Text(g, game->turn() == 0 ? L"Pick any Odd number:" : L"Pick any Even number:", 760, 356, 310, 24, 14, t.gold);
        int startNum = (game->turn() == 0) ? 1 : 2;
        int idx = 0;
        for (int d = startNum; d <= 9; d += 2, ++idx) {
            char ch = static_cast<char>('0' + d);
            bool used = IsNumUsed(d);
            bool selected = (!used && typed == ch);
            Btn(g, std::wstring(1, static_cast<wchar_t>(ch)), 760.0f + idx * 62, 386, 54, 42, selected,
                [ch, used] { if (!used) typed = ch; }, used);
        }
    }
    else if (gameId == SLIDE)
        Text(g, L"Click your token, then the target", 760, 360, 310, 30, 14, GREY);

    if (game->over()) {
        int w = game->winner();
        Panel(g, 210, 600, 520, 55, t.gold, 240);
        Text(g, w < 0 ? L"DRAW!" : W(info[w].name) + L" CONQUERS THE ARENA!", 210, 600, 520, 55, 22, t.gold, true, L"Georgia");
    }
    Btn(g, L"REMATCH", 760, 540, 150, 44, true, StartMatch);
    Btn(g, L"ARENA HUB", 920, 540, 150, 44, false, [] {
        if (aiThinking) return;
        screen = MENU;
        wins[0] = wins[1] = draws = 0;
    });
}

static void Render(Graphics& g) {
    buttons.clear();
    g.Clear(Color(255, 5, 5, 7));
    Theme t = THEMES[theme];
    float a = std::max(0.0f, anim);
    if (screen == INTRO) {
        Background(g, t, now);
        if (anim >= 0) {
            Guardian(g, t, EaseOut(a), now);
            EnsureBgCache(g, t, true);
        }
    }
    else {
        EnsureBgCache(g, t, screen == MENU);
        Matrix old;
        g.GetTransform(&old);
        g.ResetTransform();
        g.DrawCachedBitmap(cached.get(), 0, static_cast<int>(3 * sinf(now * 2)));
        g.SetTransform(&old);
    }
    Embers(g, t, now);
    if (screen == INTRO) {
        DrawTopControls(g, true);
        float ease = EaseOut(a);
        Eyes(g, 640, 270 - 150 * ease, 1.0f - 0.65f * ease, mouseX, mouseY, t);
        if (anim < 0) {
            Text(g, L"SHADOW ARENA AWAKENS", 0, 420, 1280, 60, 44, WHITE, true, L"Georgia");
            Btn(g, L"ENTER ARENA", 540, 520, 200, 48, true, [] {
                anim = 0;
                PlayWelcome();
            });
        }
        if (showAbout) {
            buttons.clear();
            Panel(g, 240, 75, 800, 580, t.gold, 252);
            Text(g, L"SHADOW ARENA — GAMES CODEX", 240, 92, 800, 38, 24, t.gold, true, L"Georgia");
            Text(g, L"11 Strategy Board Games  |  Human vs Human, Smart AI & Random AI",
                 240, 128, 800, 22, 13, GREY, true, L"Consolas");

            Pen divider(Fade(t.gold, 110), 1.0f);
            g.DrawLine(&divider, 280, 158, 1000, 158);

            float hy = 172.0f;
            for (int i = 0; i < GAME_COUNT; ++i) {
                bool isGroup = (i > 7);
                Text(g, GAME_HINTS[i], 280, hy, 730, 28, 13.5f, isGroup ? t.gold : WHITE, false);
                hy += 38.0f;
            }

            Text(g, L"click anywhere to close", 240, 612, 800, 24, 12, GREY, true);
            buttons.push_back({ RectF(0, 0, 1280, 720), [] { showAbout = false; } });
        }
        return;
    }
    Eyes(g, 640, 120 + 4 * sinf(now * 2), 0.35f, mouseX, mouseY, t);
    if (screen == MENU) DrawMenu(g);
    else if (screen == SETUP) DrawSetup(g);
    else DrawArena(g);
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    RECT rc;
    GetClientRect(hwnd, &rc);
    winW = std::max(1L, rc.right);
    winH = std::max(1L, rc.bottom);
    sx = winW / 1280.0f;
    sy = winH / 720.0f;

    switch (msg) {
    case WM_PAINT: {
        isPainting = true;
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        HDC memDC = CreateCompatibleDC(dc);
        HBITMAP hBmp = CreateCompatibleBitmap(dc, winW, winH);
        HGDIOBJ oldBmp = SelectObject(memDC, hBmp);

        {
            Graphics g(memDC);
            g.SetSmoothingMode(SmoothingModeAntiAlias);
            g.SetTextRenderingHint(TextRenderingHintAntiAlias);
            g.ScaleTransform(sx, sy);
            Render(g);
        }

        BitBlt(dc, 0, 0, winW, winH, memDC, 0, 0, SRCCOPY);
        SelectObject(memDC, oldBmp);
        DeleteObject(hBmp);
        DeleteDC(memDC);
        EndPaint(hwnd, &ps);
        isPainting = false;
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_MOUSEMOVE:
        mouseX = GET_X_LPARAM(lp) / sx;
        mouseY = GET_Y_LPARAM(lp) / sy;
        return 0;
    case WM_MOUSEWHEEL: {
        if (screen == MENU) {
            int delta = GET_WHEEL_DELTA_WPARAM(wp);
            lbScroll += (delta > 0) ? -1 : 1;
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;
    }
    case WM_LBUTTONDOWN: {
        if (aiThinking || rollSteps > 0 || now < rollLockUntil) return 0;
        PointF p(GET_X_LPARAM(lp) / sx, GET_Y_LPARAM(lp) / sy);
        for (const Button& b : buttons)
            if (b.area.Contains(p)) {
                auto action = b.action;
                PlaySoftClick();
                action();
                if (screen == ARENA) AfterMove();
                InvalidateRect(hwnd, nullptr, FALSE);
                break;
            }
        return 0;
    }
    case WM_CHAR:
        if (screen == SETUP) {
            std::string& name = info[field].name;
            if (wp == VK_BACK && !name.empty()) name.pop_back();
            else if (wp == VK_TAB) field = 1 - field;
            else if (wp >= 32 && wp < 127 && name.size() < 16) name += static_cast<char>(wp);
        }
        else if (screen == ARENA && wp < 127) {
            if (gameId == Game_WORD && isalpha(static_cast<int>(wp)))
                typed = static_cast<char>(toupper(static_cast<int>(wp)));
            else if (gameId == NUMERICAL && wp >= '1' && wp <= '9') {
                int d = static_cast<int>(wp - '0');
                int wantParity = (game->turn() == 0) ? 1 : 0;
                if ((d % 2 == wantParity) && !IsNumUsed(d))
                    typed = static_cast<char>(wp);
            }
        }
        break;
    case WM_TIMER:
        if (wp == 1) {
            now += 0.030f;
            if (screen == INTRO && anim >= 0 && (anim += 0.022f) >= 1.0f) {
                anim = 1.0f;
                screen = MENU;
                menuFade = 0.0f;
            }
            if (screen == MENU && menuFade < 1.0f) {
                menuFade = std::min(1.0f, menuFade + 0.055f);
            }
            if (rollSteps > 0) {
                if (--rollWait <= 0) {
                    int nextId = rand() % GAME_COUNT;
                    if (nextId == gameId) nextId = (gameId + 1) % GAME_COUNT;
                    gameId = nextId;
                    --rollSteps;
                    if (rollSteps > 0) {
                        PlaySoftClick();
                        rollWait = RollStepDelay(rollSteps);
                    } else {
                        PlayFx(TICK);
                        rollLockUntil = now + 0.55f;
                    }
                }
            }
            else if (rollLockUntil > 0.0f && now >= rollLockUntil) {
                rollLockUntil = -1.0f;
                fatePick = true;
            }
            if (aiThinking && aiTask.valid() &&
                aiTask.wait_for(std::chrono::milliseconds(0)) == std::future_status::ready) {
                aiTask.get();
                aiThinking = false;
                AfterMove();
            }
            if (!isPainting) InvalidateRect(hwnd, nullptr, FALSE);
        }
        else if (wp == 2 && screen == ARENA && game && !game->over() && !game->humanTurn() && !aiThinking) {
            aiThinking = true;
            aiTask = std::async(std::launch::async, []() {
                return game->stepAI();
            });
        }
        return 0;
    case WM_DESTROY:
        if (aiTask.valid()) aiTask.wait();
        PostQuitMessage(0);
        return 0;
    default:
        return DefWindowProcW(hwnd, msg, wp, lp);
    }
    InvalidateRect(hwnd, nullptr, FALSE);
    return 0;
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int show) {
    SetProcessDPIAware();
    srand(static_cast<unsigned>(time(nullptr)));
    GdiplusStartupInput input;
    ULONG_PTR token;
    GdiplusStartup(&token, &input, nullptr);

    WNDCLASSW wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = instance;
    wc.lpszClassName = L"ShadowArena";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassW(&wc);
    RECT size = { 0, 0, 1280, 720 };
    AdjustWindowRect(&size, WS_OVERLAPPEDWINDOW, FALSE);
    HWND hwnd = CreateWindowW(wc.lpszClassName, L"Shadow Arena - CS213", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, size.right - size.left, size.bottom - size.top,
        nullptr, nullptr, instance, nullptr);
    ShowWindow(hwnd, show);
    SetTimer(hwnd, 1, 30, nullptr);
    SetTimer(hwnd, 2, 550, nullptr);

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    game.reset();
    cached.reset();
    layer.reset();
    GdiplusShutdown(token);
    return 0;
}