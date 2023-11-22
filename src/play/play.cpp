#pragma once
#include "../evaluation.cpp"
#include "../movegen.cpp"
#include "../board.cpp"
#include "../print.cpp"
#include "../search.cpp"
#include <iostream>
#include <chrono>
using namespace std;

namespace Play {
    class Player {
        protected:
            vector<u32> moves;
        public:
            Player() {
                this->moves = vector<u32>();
            }
            virtual u32 makeMove(Game g, bool isRetry = false) = 0;
            virtual void logMove(const Game &g, u32 move, int time) = 0;
    };

    class EnginePlayer : public Player {
        private:
            vector<u32> moves;
            int time;
            int lastDepth;
            bool log;
        public:
            EnginePlayer(int time_ms, bool log = false) {
                this->moves = vector<u32>();
                this->time = time_ms;
                this->log = log;
                this->lastDepth = 0;
            }
            u32 makeMove(Game g, bool isRetry = false) {
                auto search = Search::search(g, this->time);
                u32 move = search.eval.bestMove;
                if (isRetry) {
                    cout << endl;
                    cout << "******************************" << endl;
                    cout << "invalid move:" << getSanMove(g, move) << endl;
                    // auto transEntry = Transposition::table.getEntry(g.zobristHash);
                    // cout << "transposition entry: " << endl;
                    // cout << "- best move: " << transEntry->bestMove << endl;
                    // cout << "- depth: " << transEntry->depth << endl;
                    // cout << "- score: " << transEntry->score << endl;
                    cout << "******************************" << endl;
                    cout << endl;
                    Transposition::table.clear();
                    search = Search::search(g, this->time);
                    u32 move = search.eval.bestMove;
                }
                this->lastDepth = search.depth;
                return move;
            }
            void logMove(const Game &g, u32 move, int time) {
                this->moves.push_back(move);
                if (log) {
                    // cout << "----------" << endl;
                    // printBoard(g);
                    printPosition(g);
                    cout << endl << "Engine move: " << moveString(move) << endl;
                    cout << "Depth: " << this->lastDepth << endl;
                    cout << "Played in " << time << "ms" << endl << endl;
                    cout << "----------" << endl;
                }
            }
    };

    class ConsolePlayer : public Player {
        private:
            vector<u32> moves;
        public:
            ConsolePlayer() {
                this->moves = vector<u32>();
            }
            u32 makeMove(Game g, bool isRetry = false) {
                if (isRetry) {
                    cout << "Invalid move. Try again: ";
                } else {
                    printBoard(g);
                    printPosition(g);
                    cout << endl << "Your move: ";
                }
                string moveS;
                cin >> moveS;
                try {
                    u32 move = getMoveFromSan(g, moveS);
                    // u32 move = g.getMoveFromString(moveS);
                    return move;
                } catch (int e) {
                    return 0;
                }
            }
            void logMove(const Game &g, u32 move, int time) {
                cout << "Played in " << time << "ms" << endl;
                this->moves.push_back(move);
            }
    };

    Game start(Player &white, Player &black, string fen = START_POSITION) {
        vector<u32> moves = vector<u32>();
        Game game = Game::fromFEN(fen);
        bool finished = false;
        while (!finished) {
            auto allowed = Movegen::getMoves(game);
            Transposition::table.clear();
            u32 move;
            if (game.whiteToMove) {
                auto start = chrono::high_resolution_clock::now();
                move = white.makeMove(game);
                while (move == 0 || find(allowed.begin(), allowed.end(), move) == allowed.end()) {
                    move = white.makeMove(game, true);
                }
                auto stop = chrono::high_resolution_clock::now();
                int time = chrono::duration_cast<chrono::milliseconds>(stop - start).count();
                white.logMove(game, move, time);
            } else {
                auto start = chrono::high_resolution_clock::now();
                move = black.makeMove(game);
                while (move == 0 || find(allowed.begin(), allowed.end(), move) == allowed.end()) {
                    move = black.makeMove(game, true);
                }
                auto stop = chrono::high_resolution_clock::now();
                int time = chrono::duration_cast<chrono::milliseconds>(stop - start).count();
                black.logMove(game, move, time);
            }
            moves.push_back(move);
            game.makeMove(move);
            finished = Search::isFinished(game);
        }
        printBoard(game);
        printPosition(game);
        int result = Search::getResult(game);
        string resultS = (result > 0) ? "1-0" : (result < 0) ? "0-1" : "1/2-1/2";
        cout << endl << "Game finished. Result: " << resultS << endl << endl;
        cout << "PGN:" << endl << endl;
        string pgn = fen == START_POSITION ? getPgn(moves) : getPgn(moves, fen);
        cout << pgn << endl;
        return game;
    }
}