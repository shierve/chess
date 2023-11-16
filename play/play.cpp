#include "../evaluation.cpp"
#include "../movegen.cpp"
#include "../board.cpp"
#include "../print.cpp"
#include <iostream>
using namespace std;

namespace Play {
    class Player {
        protected:
            vector<u32> moves;
        public:
            Player() {
                this->moves = vector<u32>();
            }
            virtual u32 makeMove(const Game::Game &g, bool isRetry = false) = 0;
            virtual void logMove(const Game::Game &g, u32 move) = 0;
    };

    class EnginePlayer : public Player {
        private:
            vector<u32> moves;
            int depth;
            bool log;
        public:
            EnginePlayer(int depth, bool log = false) {
                this->moves = vector<u32>();
                this->depth = depth;
                this->log = log;
            }
            u32 makeMove(const Game::Game &g, bool isRetry = false) {
                Evaluation eval = iterativeDeepening(g, this->depth);
                u32 move = eval.bestMove;
                this->moves.push_back(move);
                return move;
            }
            void logMove(const Game::Game &g, u32 move) {
                this->moves.push_back(move);
                if (log) {
                    cout << "----------" << endl;
                    printBoard(g);
                    printPosition(g);
                    cout << endl << "Engine move: " << moveString(move) << endl << endl;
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
            u32 makeMove(const Game::Game &g, bool isRetry = false) {
                if (isRetry) {
                    cout << "Invalid move. Try again: ";
                } else {
                    printBoard(g);
                    printPosition(g);
                    cout << endl << "Your move: ";
                }
                string moveS;
                cin >> moveS;
                cout << endl;
                try {
                    u32 move = getMoveFromString(g, moveS);
                    return move;
                } catch (int e) {
                    return 0;
                }
            }
            void logMove(const Game::Game &g, u32 move) {
                this->moves.push_back(move);
            }
    };

    Game::Game start(Player &white, Player &black, string fen = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1") {
        vector<u32> moves = vector<u32>();
        Game::Game game = Game::fromFEN(fen);
        bool finished = false;
        while (!finished) {
            auto allowed = getMoves(game);
            u32 move;
            if (game.whiteToMove) {
                move = white.makeMove(game);
                while (move == 0 || find(allowed.begin(), allowed.end(), move) == allowed.end()) {
                    move = white.makeMove(game, true);
                }
                white.logMove(game, move);
            } else {
                move = black.makeMove(game);
                while (move == 0 || find(allowed.begin(), allowed.end(), move) == allowed.end()) {
                    move = black.makeMove(game, true);
                }
                black.logMove(game, move);
            }
            moves.push_back(move);
            game = Move::apply(game, move);
            finished = isFinished(game); // TODO: detect 3-fold repetition
        }
        printBoard(game);
        printPosition(game);
        int result = getResult(game);
        string resultS = (result > 0) ? "1-0" : (result < 0) ? "0-1" : "1/2-1/2";
        cout << endl << "Game finished. Result: " << resultS << endl;
        printMoves(moves);
        return game;
    }
}