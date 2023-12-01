#pragma once
#include "../utils/utils.cpp"
#include "../utils/print.cpp"
#include "../search/search.cpp"
#include <string>
#include <vector>
using namespace std;

const int DEFAULT_TIME = 2500;
const string NAME = "SCv6-2500ms";

namespace UCI {
    vector<string> readCommand() {
        string command;
        getline(cin, command);
        vector<string> tokens;
        string token = "";
        for (char c : command) {
            if (c == ' ') {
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

    void debug(bool on) {
        if (on) {
            cout << "debug on" << endl;
        } else {
            cout << "debug off" << endl;
        }
    }

    void uciok() {
        cout << "uciok" << endl;
    }

    void id() {
        cout << "id name " << NAME << endl;
        cout << "id author " << "Sergi Canal" << endl;
        uciok();
    }

    void uci() {
        id();
    }

    void isReady() {
        cout << "readyok" << endl;
    }

    void setOption(const vector<string> &tokens) {
        // TODO
    }

    void registerUCI() {
        // TODO
    }

    void ucinewgame() {
        // TODO
    }

    void position(const vector<string> &tokens, Game &game) {
        if (tokens[1] == "startpos") {
            game = Game::fromFEN(START_POSITION);
            if (tokens.size() > 2 && tokens[2] == "moves") {
                for (int i = 3; i < tokens.size(); i++) {
                    u32  move = game.getMoveFromString(tokens[i]);
                    game.makeMove(move);
                }
            }
        } else if (tokens[1] == "fen") {
            string fen = tokens[2];
            for (int i = 3; i < 8; i++) {
                fen += " " + tokens[i];
            }
            game = Game::fromFEN(fen);
            if (tokens.size() > 8 && tokens[8] == "moves") {
                for (int i = 9; i < tokens.size(); i++) {
                    u32 move = game.getMoveFromString(tokens[i]);
                    game.makeMove(move);
                }
            }
        }
    }

    void evalInfo(bool white, Evaluation eval) {
        if (eval.score > CHECKMATE_THRESHOLD) {
            int matemoves = CHECKMATE - eval.score;
            if (!white) {
                matemoves *= -1;
            }
            cout << "info score mate " << CHECKMATE_THRESHOLD - eval.score << endl;
        } else if (eval.score < -CHECKMATE_THRESHOLD) {
            int matemoves = abs(CHECKMATE - eval.score);
            if (white) {
                matemoves *= -1;
            }
            cout << "info depth score mate " << -CHECKMATE_THRESHOLD - eval.score << endl;
        } else {
            cout << "info score cp " << eval.score << endl;
        }
    }

    void evalInfo(bool white, SearchResult eval) {
        if (eval.eval.score > CHECKMATE_THRESHOLD) {
            int matemoves = CHECKMATE - eval.eval.score;
            if (!white) {
                matemoves *= -1;
            }
            cout << "info depth " << eval.depth << " score mate " << CHECKMATE_THRESHOLD - eval.eval.score << endl;
        } else if (eval.eval.score < -CHECKMATE_THRESHOLD) {
            int matemoves = abs(CHECKMATE - eval.eval.score);
            if (white) {
                matemoves *= -1;
            }
            cout << "info depth " << eval.depth << " score mate " << -CHECKMATE_THRESHOLD - eval.eval.score << endl;
        } else {
            cout << "info depth " << eval.depth << " score cp " << eval.eval.score << endl;
        }
    }

    void bestmove(const string &move) {
        cout << "bestmove " << move << endl;
    }

    string go(const vector<string> &tokens, Game &game) {
        int wtime = -1, btime = -1, winc = -1, binc = -1, movestogo = -1, depth = -1, nodes = -1, mate = -1, movetime = -1;
        bool infinite = false;
        for (int i = 1; i < tokens.size(); i++) {
            if (tokens[i] == "wtime") {
                wtime = stoi(tokens[i + 1]);
            } else if (tokens[i] == "btime") {
                btime = stoi(tokens[i + 1]);
            } else if (tokens[i] == "winc") {
                winc = stoi(tokens[i + 1]);
            } else if (tokens[i] == "binc") {
                binc = stoi(tokens[i + 1]);
            } else if (tokens[i] == "movestogo") {
                movestogo = stoi(tokens[i + 1]);
            } else if (tokens[i] == "depth") {
                depth = stoi(tokens[i + 1]);
            } else if (tokens[i] == "nodes") {
                nodes = stoi(tokens[i + 1]);
            } else if (tokens[i] == "mate") {
                mate = stoi(tokens[i + 1]);
            } else if (tokens[i] == "movetime") {
                movetime = stoi(tokens[i + 1]);
            } else if (tokens[i] == "infinite") {
                infinite = true;
            }
        }
        if (infinite) {
            // TODO
        } else if (depth != -1) {
            bool valid = false;
            Evaluation eval = Evaluation(NO_EVAL, NO_MOVE);
            while (!valid) {
                eval = Search::iterativeDeepening(game, depth);
                auto moves = Movegen::getMoves(game);
                if (find(moves.begin(), moves.end(), eval.bestMove) != moves.end()) {
                    valid = true;
                } else {
                    Transposition::table.clear();
                }
            }
            evalInfo(game.whiteToMove, eval);
            bestmove(moveString(eval.bestMove));
            return moveString(eval.bestMove);
        } else if (nodes != -1) {
            // TODO
        } else if (mate != -1) {
            // TODO
        } else if (movetime != -1) {
            bool valid = false;
            SearchResult eval = SearchResult(Evaluation(NO_EVAL, NO_MOVE), 0, 0, 0, 0);
            while (!valid) {
                eval = Search::search(game, 2000);
                // eval = Search::search(game, movetime);
                auto moves = Movegen::getMoves(game);
                if (find(moves.begin(), moves.end(), eval.eval.bestMove) != moves.end()) {
                    valid = true;
                } else {
                    Transposition::table.clear();
                }
            }
            evalInfo(game.whiteToMove, eval);
            bestmove(moveString(eval.eval.bestMove));
            return moveString(eval.eval.bestMove);
        } else {
            bool valid = false;
            SearchResult eval = SearchResult(Evaluation(NO_EVAL, NO_MOVE), 0, 0, 0, 0);
            while (!valid) {
                eval = Search::search(game, DEFAULT_TIME);
                auto moves = Movegen::getMoves(game);
                if (find(moves.begin(), moves.end(), eval.eval.bestMove) != moves.end()) {
                    valid = true;
                } else {
                    Transposition::table.clear();
                }
            }
            evalInfo(game.whiteToMove, eval);
            bestmove(moveString(eval.eval.bestMove));
            return moveString(eval.eval.bestMove);
        }
        return "0000";
    }

    void stop() {
        // TODO
    }

    void ponderHit() {
        // TODO
    }

    void quit() {
        // TODO
    }

    // ******************* SEND *******************

    void readyok() {
        cout << "readyok" << endl;
    }

    void info(const string &info) {
        cout << "info " << info << endl;
    }

    void option(const string &option) {
        cout << "option " << option << endl;
    }

    void startEngine() {
        vector<string> tokens;
        Game game = Game::fromFEN(START_POSITION);

        while (true) {
            tokens = readCommand();
            if (tokens[0] == "uci") {
                uci();
            } else if (tokens[0] == "debug") {
                debug(tokens[1] == "on");
            } else if (tokens[0] == "isready") {
                isReady();
            } else if (tokens[0] == "setoption") {
                setOption(tokens);
            } else if (tokens[0] == "register") {
                registerUCI();
            } else if (tokens[0] == "ucinewgame") {
                game = Game::fromFEN(START_POSITION);
                ucinewgame();
            } else if (tokens[0] == "position") {
                position(tokens, game);
            } else if (tokens[0] == "go") {
                go(tokens, game);
            } else if (tokens[0] == "stop") {
                stop();
            } else if (tokens[0] == "ponderhit") {
                ponderHit();
            } else if (tokens[0] == "quit") {
                quit();
                break;
            }
        }
    }
}