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
            virtual u32 makeMove(Game::Game g) = 0;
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
            u32 makeMove(Game::Game g) {
                if (log) {
                    cout << "----------" << endl;
                    printBoard(g);
                    printPosition(g);
                }
                Evaluation eval = searchEval(g, this->depth);
                u32 move = eval.bestMoves[eval.bestMoves.size() - 1];
                this->moves.push_back(move);
                if (log) {
                    cout << endl << "Engine move: " << moveString(move) << endl << endl;
                    cout << "----------" << endl;
                }
                return move;
            }
    };

    class ConsolePlayer : public Player {
        private:
            vector<u32> moves;
        public:
            ConsolePlayer() {
                this->moves = vector<u32>();
            }
            u32 makeMove(Game::Game g) {
                printBoard(g);
                printPosition(g);
                string moveS;
                cout << endl << "Your move: ";
                cin >> moveS;
                cout << endl;
                u32 move = getMoveFromString(g, moveS);
                cout << move << endl;
                this->moves.push_back(move);
                return move;
            }
    };

    Game::Game start(Player &white, Player &black, string fen = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1") {
        vector<u32> moves = vector<u32>();
        Game::Game game = Game::fromFEN(fen);
        bool finished = false;
        while (!finished) {
            u32 move;
            if (game.whiteToMove) {
                move = white.makeMove(game);
            } else {
                move = black.makeMove(game);
            }
            moves.push_back(move);
            game = Move::apply(game, move);
            finished = isFinished(game);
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