#pragma once
#include "../board/game.cpp"

struct TimeControl {
    int wtime;
    int btime;
    int winc;
    int binc;
    int movestogo;
    int depth;
    int nodes;
    int mate;
    int movetime;
    bool wtimeout;
    bool btimeout;

    TimeControl() {
        this->wtime = -1;
        this->btime = -1;
        this->winc = -1;
        this->binc = -1;
        this->movestogo = -1;
        this->depth = -1;
        this->nodes = -1;
        this->mate = -1;
        this->movetime = -1;
        this->wtimeout = false;
        this->btimeout = false;
    }
    TimeControl(int wtime, int btime, int winc, int binc, int movestogo, int depth, int nodes, int mate, int movetime) {
        this->wtime = wtime;
        this->btime = btime;
        this->winc = winc;
        this->binc = binc;
        this->movestogo = movestogo;
        this->depth = depth;
        this->nodes = nodes;
        this->mate = mate;
        this->movetime = movetime;
        this->wtimeout = false;
        this->btimeout = false;
    }

    static TimeControl start(int time, int increment) {
        return TimeControl(time, time, increment, increment, -1, -1, -1, -1, -1);
    }

    static TimeControl min_sec(int time, int increment) {
        return TimeControl(60000*time, 60000*time, 1000*increment, 1000*increment, -1, -1, -1, -1, -1);
    }

    static TimeControl moveTime(int time) {
        return TimeControl(-1, -1, -1, -1, -1, -1, -1, -1, time);
    }
};

int chooseSearchTime(const Game &g, const TimeControl &t, const int &maxTime, const int &minTime = 20) {
    int timeRemaining = g.whiteToMove ? t.wtime : t.btime;
    int increment = g.whiteToMove ? t.winc : t.binc;

    int thinkTime = timeRemaining / 25;

    if (timeRemaining > (increment * 2)) {
        thinkTime += ceil(increment * 0.7);
    }

    int minThinkTime = min(minTime, timeRemaining / 4);
    return max(minThinkTime, min(maxTime, thinkTime));
}