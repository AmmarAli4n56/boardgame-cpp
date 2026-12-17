#pragma once
#include "Draw.h"
#include "GameAdapter.h"
#include <vector>

enum Sound { TICK, MOVE, WIN };
extern bool sfxOn;
void PlayFx(Sound s);            // sounds generated in memory, no files
float EaseOut(float x);          // EaseOutCubic: fast start, soft stop (x from 0 to 1)
struct Line { int r1, c1, r2, c2; };
std::vector<Line> FindLines(const IGame& game, int id, char winnerMark = 0); // lines to strike through