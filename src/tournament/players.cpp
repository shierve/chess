#pragma once
#include "../board/game.cpp"
#include "../search/search.cpp"
#include "../search/timeManagement.cpp"
#include <fstream>
using namespace std;

class Player {
    protected:
        vector<u32> moves;
    public:
        Player() {
            this->moves = vector<u32>();
        }
        virtual u32 makeMove(Game g, TimeControl t, bool isRetry = false) = 0;
        virtual void logMove(const Game &g, u32 move, int time) = 0;
};

class EnginePlayer : public Player {
    private:
        vector<u32> moves;
        int time;
        int lastDepth;
        int lastNodes;
        int lastqNodes;
        u32 lastMove;
        bool log;
        bool exactTime;
    public:
        EnginePlayer(int time_ms, bool exactTime = false, bool log = false) {
            this->moves = vector<u32>();
            this->time = time_ms;
            this->exactTime = exactTime;
            this->log = log;
            this->lastDepth = 0;
            this->lastNodes = 0;
            this->lastqNodes = 0;
            this->lastMove = NO_MOVE;
        }
        u32 makeMove(Game g, TimeControl t, bool isRetry = false) {
            SearchResult search;
            u32 move;
            int searchTime = exactTime ? time : chooseSearchTime(g, t, time);
            if (isRetry) {
                cout << endl;
                cout << "******************************" << endl;
                cout << g.getFEN() << endl;
                cout << "invalid move: " << moveString(this->lastMove) << "(" << getSanMove(g, this->lastMove) << ")" << endl;
                cout << "******************************" << endl;
                cout << endl;
                Transposition::table.clear();
                search = Search::search(g, searchTime);
                move = search.eval.bestMove;
            } else {
                search = Search::search(g, searchTime);
                move = search.eval.bestMove;
            }
            this->lastDepth = search.depth;
            this->lastNodes = search.nodes;
            this->lastqNodes = search.qnodes;
            this->lastMove = move;
            return move;
        }
        void logMove(const Game &g, u32 move, int time) {
            this->moves.push_back(move);
            if (log) {
                // cout << "----------" << endl;
                // printBoard(g);
                // printPosition(g);
                cout << g.getFEN() << endl;
                cout << "Depth: " << this->lastDepth << endl;
                cout << "Nodes: " << this->lastNodes << endl;
                cout << "q-Nodes: " << this->lastqNodes << endl;
                cout << "Played in " << time << "ms" << endl << endl;
                cout << endl << "Engine move: " << moveString(move) << endl;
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
        u32 makeMove(Game g, TimeControl t, bool isRetry = false) {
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

// class UciPlayer : public Player {
//     private:
//         FILE* engineProcess;
//         vector<u32> moves;
//     public:
//         UciPlayer(const string &command) {
//             engineProcess = popen(command.c_str(), "w+");
//             this->moves = vector<u32>();
//         }
//         ~UciPlayer() {
//             if (engineProcess) {
//                 sendCommand("quit");
//                 pclose(engineProcess);
//             }
//         }
//         u32 makeMove(Game g, TimeControl t, bool isRetry = false) {
//             string fen = g.getFEN();
//             sendCommand("position fen " + fen);
//             // TODO: change according to time control
//             sendCommand("go movetime " + to_string(t.wtime));
//             string bestMove = getBestMove();
//             u32 move = g.getMoveFromString(bestMove);
//             return move;
//         }
//     private:
//         void sendCommand(const string &command) {
//             if (engineProcess) {
//                 fprintf(engineProcess, "%s\n", command.c_str());
//                 fflush(engineProcess);
//             }
//         }
//         string getBestMove() {
//             char buffer[4096];
//             string bestMove;
//             while (fgets(buffer, sizeof(buffer), engineProcess) != nullptr) {
//                 std::string line(buffer);
//                 std::istringstream iss(line);
//                 std::string token;

//                 if (iss >> token && token == "bestmove" && iss >> bestMove) {
//                     break;  // Found the best move
//                 }
//             }
//             return bestMove;
//         }
// };
