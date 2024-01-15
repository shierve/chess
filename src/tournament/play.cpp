#pragma once
#include "../evaluation/evaluation.cpp"
#include "../movegeneration/movegen.cpp"
#include "../board/board.cpp"
#include "../utils/print.cpp"
#include "../search/search.cpp"
#include "../search/timeManagement.cpp"
#include "players.cpp"
#include <iostream>
#include <chrono>
#include <fstream>
using namespace std;

bool isFinished(const Game &g) {
    if (isThreefoldRepetition(g)) {
        return true;
    }
    if (g.halfMoveClock >= 100) {
        return true;
    }
    if (insufficientMaterial(g.board)) {
        return true;
    }
    auto moves = Movegen::getMoves(g);
    return moves.size() == 0;
}

bool insufficientMaterial(bool white, const Board &board) {
    if (white) {
        if (board.WPawn) return false;
        if (board.WRook) return false;
        if (board.WQueen) return false;
        if (board.WKnight && board.WBishop) return false;
        int wBishops = countSetBits(board.WBishop);
        if (wBishops > 1) return false;
        int wKnights = countSetBits(board.WKnight);
        if (wKnights > 1 && (board.BBishop || board.BKnight)) return false;
        if (wKnights > 2) return false;
    } else {
        if (board.BPawn) return false;
        if (board.BRook) return false;
        if (board.BQueen) return false;
        if (board.BKnight && board.BBishop) return false;
        int bBishops = countSetBits(board.BBishop);\
        if (bBishops > 1) return false;
        int bKnights = countSetBits(board.BKnight);
        if (bKnights > 1 && (board.WBishop || board.WKnight)) return false;
        if (bKnights > 2) return false;
    }
    return true; 
}

int getResult(const Game &g, const TimeControl &t) {
    if (isThreefoldRepetition(g)) {
        return DRAW;
    }
    auto moves = Movegen::getMoves(g);
    assert(moves.size() == 0);
    if (g.isCheck) {
        if (g.halfMoveClock < 100 && !insufficientMaterial(g.board)) return g.whiteToMove ? -CHECKMATE : CHECKMATE;
        else return DRAW;
    } else {
        if (t.btimeout) {
            bool insufficientM = insufficientMaterial(true, g.board);
            return insufficientM ? DRAW : CHECKMATE;
        } else if (t.wtimeout) {
            bool insufficientM = insufficientMaterial(false, g.board);
            return insufficientM ? DRAW : -CHECKMATE;
        }
        return DRAW;
    }
}

void savePgn(const string &pgn) {
    auto ts = chrono::system_clock::now().time_since_epoch();
    auto ms = chrono::duration_cast<chrono::milliseconds>(ts).count();
    string path = __FILE__;
    string filename = "games/game_" + to_string(ms) + ".pgn";
    ofstream file(path.substr(0, path.find_last_of("/")) + "/" + filename);
    if (file.is_open()) {
        file << pgn;
    }
    file.close();
}

namespace Play {
    Game start(Player &white, Player &black, TimeControl t, string fen = START_POSITION, bool log = false) {
        vector<u32> moves = vector<u32>();
        Game game = Game::fromFEN(fen);
        bool finished = false;
        while (!finished) {
            auto allowed = Movegen::getMoves(game);
            u32 move;
            if (game.whiteToMove) {
                auto start = chrono::high_resolution_clock::now();
                move = white.makeMove(game, t);
                while (move == 0 || find(allowed.begin(), allowed.end(), move) == allowed.end()) {
                    move = white.makeMove(game, t, true);
                }
                auto stop = chrono::high_resolution_clock::now();
                int time = chrono::duration_cast<chrono::milliseconds>(stop - start).count();
                if (log) white.logMove(game, move, time);
                t.wtime -= time;
                if (t.wtime < 0) {
                    t.wtimeout = true;
                    break;
                } else {
                    t.wtime += t.winc;
                }
            } else {
                auto start = chrono::high_resolution_clock::now();
                move = black.makeMove(game, t);
                while (move == 0 || find(allowed.begin(), allowed.end(), move) == allowed.end()) {
                    move = black.makeMove(game, t, true);
                }
                auto stop = chrono::high_resolution_clock::now();
                int time = chrono::duration_cast<chrono::milliseconds>(stop - start).count();
                if (log) black.logMove(game, move, time);
                t.btime -= time;
                if (t.btime < 0) {
                    t.btimeout = true;
                    break;
                } else {
                    t.btime += t.binc;
                }
            }
            moves.push_back(move);
            game.makeMove(move);
            finished = isFinished(game);
        }
        printBoard(game);
        printPosition(game);
        int result = getResult(game, t);
        string resultS = (result > 0) ? "1-0" : (result < 0) ? "0-1" : "1/2-1/2";
        if (log) cout << endl << "Game finished. Result: " << resultS << endl << endl;
        if (log) cout << "PGN:" << endl << endl;
        string pgn = fen == START_POSITION ? getPgn(moves) : getPgn(moves, fen);
        savePgn(pgn);
        if (log) cout << pgn << endl;
        return game;
    }
}