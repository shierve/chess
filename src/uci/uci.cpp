#pragma once
#include "../utils/utils.cpp"
#include "../utils/print.cpp"
#include "../search/search.cpp"
#include "../search/timeManagement.cpp"
#include <string>
#include <vector>
#include <thread>
#include <mutex>
using namespace std;

const int MAX_TIME = 2500;
const string NAME = "SCv10";

namespace UCI {
    // The search runs on its own thread so "stop" and "isready" are answered while it thinks
    thread searchThread;
    mutex outputMutex;

    void send(const string &line) {
        lock_guard<mutex> lock(outputMutex);
        cout << line << endl;
    }

    vector<string> readCommand() {
        string command;
        if (!getline(cin, command)) {
            return {"quit"}; // stdin closed, e.g. the GUI exited
        }
        vector<string> tokens;
        string token = "";
        for (char c : command) {
            if (c == ' ' || c == '\t' || c == '\r') {
                if (token != "") {
                    tokens.push_back(token);
                    token = "";
                }
            } else {
                token += c;
            }
        }
        tokens.push_back(token);
        return tokens;
    }

    // ******************* RECEIVE *******************

    void uciok() {
        send("uciok");
    }

    void id() {
        send("id name " + NAME);
        send("id author Sergi Canal");
        uciok();
    }

    void uci() {
        id();
    }

    void isReady() {
        send("readyok");
    }

    void setOption(const vector<string> &tokens) {
        // TODO
    }

    void registerUCI() {
        // TODO
    }

    void ucinewgame() {
        Transposition::evalTable.clear();
        Transposition::table.clear();
    }

    void position(const vector<string> &tokens, Game &game) {
        if (tokens.size() < 2) return;
        size_t i;
        if (tokens[1] == "startpos") {
            game = Game::fromFEN(START_POSITION);
            i = 2;
        } else if (tokens[1] == "fen") {
            string fen = "";
            int fields = 0;
            for (i = 2; i < tokens.size() && tokens[i] != "moves"; i++) {
                fen += (fields > 0 ? " " : "") + tokens[i];
                fields++;
            }
            if (fields < 4) return;
            // Some GUIs leave out the halfmove clock and fullmove number
            if (fields == 4) fen += " 0 1";
            else if (fields == 5) fen += " 1";
            game = Game::fromFEN(fen);
        } else {
            return;
        }
        if (i < tokens.size() && tokens[i] == "moves") {
            for (i++; i < tokens.size(); i++) {
                u32 move = game.getMoveFromString(tokens[i]);
                if (move == NO_MOVE) break;
                game.makeMove(move);
            }
        }
    }

    // Score from the side to move's point of view, as UCI expects
    string scoreString(const int &score) {
        // Mate scores are CHECKMATE minus the distance to mate in plies
        if (score > CHECKMATE_THRESHOLD) {
            return "mate " + to_string((CHECKMATE - score + 1) / 2);
        } else if (score < -CHECKMATE_THRESHOLD) {
            return "mate " + to_string(-((CHECKMATE + score) / 2)); // "mate 0" when already mated
        }
        return "cp " + to_string(score);
    }

    void searchInfo(const SearchResult &result) {
        int nps = result.time > 0 ? (int)((long long)result.nodes * 1000 / result.time) : 0;
        send("info depth " + to_string(result.depth) + " score " + scoreString(result.eval.score) +
            " nodes " + to_string(result.nodes) + " time " + to_string(result.time) + " nps " + to_string(nps));
    }

    void bestmove(const u32 &move) {
        send("bestmove " + (move == NO_MOVE ? string("0000") : moveString(move)));
    }

    void waitForSearch() {
        if (searchThread.joinable()) searchThread.join();
    }

    void go(const vector<string> &tokens, const Game &game) {
        TimeControl t;
        bool infinite = false;
        for (size_t i = 1; i < tokens.size(); i++) {
            bool hasValue = i + 1 < tokens.size();
            if (tokens[i] == "wtime" && hasValue) {
                t.wtime = stoi(tokens[i + 1]);
            } else if (tokens[i] == "btime" && hasValue) {
                t.btime = stoi(tokens[i + 1]);
            } else if (tokens[i] == "winc" && hasValue) {
                t.winc = stoi(tokens[i + 1]);
            } else if (tokens[i] == "binc" && hasValue) {
                t.binc = stoi(tokens[i + 1]);
            } else if (tokens[i] == "movestogo" && hasValue) {
                t.movestogo = stoi(tokens[i + 1]);
            } else if (tokens[i] == "depth" && hasValue) {
                t.depth = stoi(tokens[i + 1]);
            } else if (tokens[i] == "nodes" && hasValue) {
                t.nodes = stoi(tokens[i + 1]);
            } else if (tokens[i] == "mate" && hasValue) {
                t.mate = stoi(tokens[i + 1]);
            } else if (tokens[i] == "movetime" && hasValue) {
                t.movetime = stoi(tokens[i + 1]);
            } else if (tokens[i] == "infinite") {
                infinite = true;
            }
        }

        // TODO: nodes, mate (searched with the default time)
        int time = MAX_TIME; // 0 = until "stop"
        int maxDepth = MAX_DEPTH;
        bool hasClock = game.whiteToMove ? t.wtime != -1 : t.btime != -1;
        if (infinite) {
            time = 0;
        } else if (t.movetime != -1) {
            time = t.movetime;
        } else if (t.depth != -1) {
            time = 0;
            maxDepth = t.depth;
        } else if (hasClock) {
            time = chooseSearchTime(game, t, MAX_TIME);
        }

        Search::stopRequested = false;
        searchThread = thread([game = Game(game), time, maxDepth]() mutable {
            SearchResult result = Search::search(game, time, maxDepth);
            searchInfo(result);
            bestmove(result.eval.bestMove);
        });
    }

    void stop() {
        Search::stopRequested = true;
        waitForSearch();
    }

    void ponderHit() {
        // TODO
    }

    void startEngine() {
        vector<string> tokens;
        Game game = Game::fromFEN(START_POSITION);

        while (true) {
            tokens = readCommand();
            if (tokens[0] == "uci") {
                uci();
            } else if (tokens[0] == "isready") {
                isReady();
            } else if (tokens[0] == "setoption") {
                setOption(tokens);
            } else if (tokens[0] == "register") {
                registerUCI();
            } else if (tokens[0] == "ucinewgame") {
                waitForSearch();
                game = Game::fromFEN(START_POSITION);
                ucinewgame();
            } else if (tokens[0] == "position") {
                waitForSearch();
                position(tokens, game);
            } else if (tokens[0] == "go") {
                waitForSearch();
                go(tokens, game);
            } else if (tokens[0] == "stop") {
                stop();
            } else if (tokens[0] == "ponderhit") {
                ponderHit();
            } else if (tokens[0] == "quit") {
                stop();
                break;
            }
        }
    }
}
