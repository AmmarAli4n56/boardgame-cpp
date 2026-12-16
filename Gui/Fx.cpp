#include "Fx.h"
#include <mmsystem.h>
#include <cmath>
#include <cstring>

bool sfxOn = true;

float EaseOut(float x) {
    x = std::max(0.0f, std::min(1.0f, x));
    return 1 - (1 - x) * (1 - x) * (1 - x);
}

static std::vector<BYTE> MakeWav(const std::vector<float>& notes, float noteSeconds, float volume) {
    const int rate = 44100;
    int perNote = static_cast<int>(rate * noteSeconds);
    DWORD bytes = static_cast<DWORD>(notes.size() * perNote * 2);
    std::vector<BYTE> wav(44 + bytes);
    auto put = [&](int at, DWORD value, int size) { std::memcpy(&wav[at], &value, size); };
    std::memcpy(&wav[0], "RIFF", 4); put(4, 36 + bytes, 4);
    std::memcpy(&wav[8], "WAVEfmt ", 8); put(16, 16, 4);
    put(20, 1, 2); put(22, 1, 2);
    put(24, rate, 4); put(28, rate * 2, 4);
    put(32, 2, 2); put(34, 16, 2);
    std::memcpy(&wav[36], "data", 4); put(40, bytes, 4);
    int at = 44;
    for (float freq : notes)
        for (int i = 0; i < perNote; ++i, at += 2) {
            float fade = 1.0f - static_cast<float>(i) / perNote;
            float attack = std::min(1.0f, i / 200.0f);
            float wave = std::sin(6.28318f * freq * i / rate);
            put(at, static_cast<WORD>(static_cast<short>(32000 * volume * fade * attack * wave)), 2);
        }
    return wav;
}

void PlayFx(Sound s) {
    if (!sfxOn) return;
    static const std::vector<BYTE> sounds[3] = {
        MakeWav({ 1100 }, 0.025f, 0.16f),
        MakeWav({ 330, 220 }, 0.05f, 0.40f),
        MakeWav({ 523, 659, 784, 1047, 784, 1047 }, 0.12f, 0.45f) };
    PlaySoundW(reinterpret_cast<LPCWSTR>(sounds[s].data()), nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
}

std::vector<Line> FindLines(const IGame& game, int id, char winnerMark) {
    std::vector<Line> lines;
    bool live = id == SUS || id == FIVE;
    if (id == Game_WORD || id == NUMERICAL || (!live && game.winner() < 0)) return lines;
    int len = id == FOUR ? 4 : 3;
    const int D[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };
    for (int r = 0; r < game.rows(); ++r)
        for (int c = 0; c < game.cols(); ++c)
            for (auto& d : D) {
                int er = r + d[0] * (len - 1), ec = c + d[1] * (len - 1);
                if (er < 0 || er >= game.rows() || ec < 0 || ec >= game.cols()) continue;
                char first = game.cell(r, c);
                if (first == ' ' || first == '#') continue;
                if (id == SUS && first != 'S') continue;
                if (id == DIAMOND && winnerMark != 0 && first != winnerMark) continue;
                bool ok = true;
                for (int k = 1; k < len; ++k) {
                    char want = (id == SUS && k == 1) ? 'U' : first;
                    if (game.cell(r + d[0] * k, c + d[1] * k) != want) ok = false;
                }
                if (ok) lines.push_back({ r, c, er, ec });
            }
    return lines;
}