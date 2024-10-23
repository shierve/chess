#include "../src/utils/utils.cpp"
#include "../src/utils/print.cpp"
#include "../src/board/game.cpp"
#include "../src/search/search.cpp"
#include <fstream>
using namespace std;

struct TestPosition {
    string fen;
    string id;
    vector<u32> bestMoves;
    vector<u32> avoidMoves;

    bool isCorrect(u32 move) {
        for (auto bestMove : bestMoves) {
            if (bestMove == move) {
                return true;
            }
        }
        for (auto avoidMove : avoidMoves) {
            if (avoidMove == move) {
                return false;
            }
        }
        return bestMoves.empty();
    }
};

vector<string> tokenize(string s) {
    vector<string> tokens;
    string token = "";
    bool inQuotes = false;
    for (char c : s) {
        if (c == '"') {
            inQuotes = !inQuotes;
        } else if (c == ' ' && !inQuotes) {
            if (token != "") {
                tokens.push_back(token);
                token = "";
            }
        } else if (c == ',' && !inQuotes) {
            if (token != "") {
                tokens.push_back(token);
                tokens.push_back(",");
                token = "";
            }
        } else if (c != ';') {
            token += c;
        }
    }
    if (token != "") {
        tokens.push_back(token);
    }
    return tokens;
}

TestPosition parseEPD(string epd) {
    // FEN
    string fen = "";
    int i = 0;
    while (epd[i] != ' ') {
        fen += epd[i];
        i++;
    }
    i++;
    // turn
    fen += ' ';
    fen += epd[i];
    i += 2;
    // castling rights
    fen += ' ';
    while (epd[i] != ' ') {
        fen += epd[i];
        i++;
    }
    i++;
    // en passant
    fen += ' ';
    while (epd[i] != ' ') {
        fen += epd[i];
        i++;
    }
    i++;

    // TOKENS
    string rest = "";
    while (i < epd.size()) {
        rest += epd[i];
        i++;
    }
    vector<string> tokens = tokenize(rest);
    // find token id
    string id = "";
    for (int i = 0; i < tokens.size(); i++) {
        if (tokens[i] == "id") {
            id = tokens[i + 1];
            break;
        }
    }
    // find token bm
    vector<string> bestMoves;
    for (int i = 0; i < tokens.size(); i++) {
        if (tokens[i] == "bm") {
            bestMoves.push_back(tokens[i + 1]);
            i++;
            while (i + 2 < tokens.size() && tokens[i + 1] == ",") {
                bestMoves.push_back(tokens[i + 2]);
                i += 2;
            }
            break;
        }
    }
    // find token am
    vector<string> avoidMoves;
    for (int i = 0; i < tokens.size(); i++) {
        if (tokens[i] == "am") {
            avoidMoves.push_back(tokens[i + 1]);
            i++;
            while (i + 2 < tokens.size() && tokens[i + 1] == ",") {
                avoidMoves.push_back(tokens[i + 2]);
                i += 2;
            }
            break;
        }
    }
    // hmvc 0; fmvn 1;
    string hmvc = "0";
    string fmvn = "1";
    for (int i = 0; i < tokens.size(); i++) {
        if (tokens[i] == "hmvc") {
            hmvc = tokens[i + 1];
        } else if (tokens[i] == "fmvn") {
            fmvn = tokens[i + 1];
        }
    }

    fen += " " + hmvc + " " + fmvn;

    // Parse moves
    vector<u32> bestMovesU32;
    for (string bestMove : bestMoves) {
        u32 move = getMoveFromSan(Game::fromFEN(fen), bestMove);
        if (move == NO_MOVE) {
            cout << "********************" << endl;
            cout << "PARSE ERROR: " << endl;
            cout << "  - ID: " << id << endl;
            cout << "  - FEN: " << fen << endl;
            cout << "  - Move: " << bestMove << endl;
            cout << "********************" << endl;
        }
        bestMovesU32.push_back(move);
    }
    vector<u32> avoidMovesU32;
    for (string avoidMove : avoidMoves) {
        u32 move = getMoveFromSan(Game::fromFEN(fen), avoidMove);
        if (move == NO_MOVE) {
            cout << "********************" << endl;
            cout << "PARSE ERROR: " << endl;
            cout << "  - ID: " << id << endl;
            cout << "  - FEN: " << fen << endl;
            cout << "  - Move: " << avoidMove << endl;
            cout << "********************" << endl;
        }
        avoidMovesU32.push_back(move);
    }

    return {fen, id, bestMovesU32, avoidMovesU32};
}

void updateProgressBar(int progress) {
    constexpr int barWidth = 50;
    float fraction = static_cast<float>(progress) / 100.0f;
    int barLength = static_cast<int>(fraction * barWidth);

    std::cout << "[";
    for (int i = 0; i < barWidth; ++i) {
        if (i < barLength) {
            std::cout << "=";
        } else {
            std::cout << " ";
        }
    }
    std::cout << "] " << std::setw(3) << progress << "%\r" << std::flush;
}

pair<int, int> testFile(string filename, int msPerLine = 1000, bool logAll = false) {
    bool bar = !logAll; // progress bar
    cout << "Testing " << filename << endl;
    string path = __FILE__;
    ifstream file(path.substr(0, path.find_last_of("/")) + "/" + filename);
    string line;
    vector<TestPosition> testPositions;
    vector<SearchResult> results;
    int correct = 0;
    int total = 0;

    while (getline(file, line)) {
        TestPosition testPosition = parseEPD(line);
        testPositions.push_back(testPosition);
    }

    if (bar) updateProgressBar(0);

    for (auto testPosition : testPositions) {
        Game game = Game::fromFEN(testPosition.fen);
        Transposition::table.clear();
        auto s = Search::search(game, msPerLine);
        results.push_back(s);

        bool c = testPosition.isCorrect(s.eval.bestMove);
        if (c) {
            correct++;
            if (logAll) cout << testPosition.id << " OK" << endl;
        } else if (logAll) {
            cout << testPosition.id << " FAIL" << endl;
            cout << "  - Expected: ";
            for (auto move : testPosition.bestMoves) {
                cout << getSanMove(game, move) << " ";
            }
            for (auto move : testPosition.avoidMoves) {
                cout << "!" << getSanMove(game, move) << " ";
            }
            cout << endl;
            cout << "  - Got: " << getSanMove(game, s.eval.bestMove) << endl;
            cout << "  - FEN: " << testPosition.fen << endl;
        }
        total++;
        if (bar) updateProgressBar((int)((float)total / testPositions.size() * 100));
    }

    Transposition::table.clear();

    cout << endl;
    cout << "Correct: " << correct << endl;
    cout << "Total: " << total << endl;
    cout << "Percentage: " << ((float)correct / total) * 100. << "%" << endl;

    return {correct, total};
}

void puzzleBenchmark() {
    // Solution: [M4] f7e7 e8d8 d4c6 d8c8 c6a7 c8d8 b7d7
    Game game = Game::fromFEN("4k2r/1R3R2/p3p1pp/4b3/1BnNr3/8/P1P5/5K2 w - - 1 0");
    auto start = chrono::high_resolution_clock::now();
    auto search = Search::search(game, 10000);
    auto stop = chrono::high_resolution_clock::now();
    Evaluation eval = search.eval;
    auto moves = Transposition::bestMoves(game);
    assert(eval.score == whiteMateIn(4));
    assert(moveString(eval.bestMove) == "f7e7");
    cout << "Puzzle Benchmark time: " << chrono::duration_cast<chrono::milliseconds>(stop - start).count() << "ms" << endl;
}

void puzzleBenchmark2() {
    // Solution: [M3] g7g8n b6b5 g8e7 a3b4 e7c6
    Game game = Game::fromFEN("5B2/6P1/1p6/8/1N6/kP6/2K5/8 w - - 0 1");
    auto start = chrono::high_resolution_clock::now();
    // auto search = Search::search(game, 10000);
    auto search = Search::searchDepth(game, 6);
    auto stop = chrono::high_resolution_clock::now();
    Evaluation eval = search.eval;
    assert(eval.score == whiteMateIn(3));
}

void kaufman1Benchmark() {
    // Best move e4f6 (Nf6+)
    Game game = Game::fromFEN("1rbq1rk1/p1b1nppp/1p2p3/8/1B1pN3/P2B4/1P3PPP/2RQ1R1K w - - 0 1");
    auto r = Search::searchDepth(game, 11);
    cout << "----- Kaufman 1 Benchmark -----" << endl;
    cout << "Score: " << r.eval.score << endl;
    cout << "Best move: " << moveString(r.eval.bestMove) << endl;
    cout << "Nodes: " << r.nodes << endl;
    cout << "qNodes: " << r.qnodes << endl;
    cout << "Time: " << r.time << "ms" << endl;
    cout << "NPS: " << int(ceil(r.nodes / (r.time / 1000.0))) << endl;
    cout << "------------------------------" << endl;

    /* TIMES:
        Fixed Null move pruning:
            Score: 379
            Best move: e4f6
            Nodes: 42871967
            qNodes: 22610055
            Time: 29549ms
            NPS: 1478343
        PVS:
            Score: 103
            Best move: e4f6
            Nodes: 17918576
            qNodes: 9291218
            Time: 10357ms
            NPS: 1791857
        Futility Pruning:
            Score: 79
            Best move: e4f6
            Nodes: 2325261
            qNodes: 1061257
            Time: 2325ms
            NPS: 1162630
        
        -------- Depth 11

        Better NMP:
            Score: 339
            Best move: e4f6
            Nodes: 3776925
            qNodes: 1585350
            Time: 4286ms
            NPS: 944231
        Fixed Phase calc:
            Score: 248
            Best move: e4f6
            Nodes: 1231185
            qNodes: 613230
            Time: 543ms
            NPS: 2267376
    */
}

void suitesBenchmark() {
    /* SCORES:
        v10: Correct: [400 / 570] 70.17%
    */
    auto r1 = testFile("test-suites/winatchess.epd", 2000);
    auto r2 = testFile("test-suites/ERET.epd", 2000);
    auto r3 = testFile("test-suites/sbd.epd", 2000);
    auto r4 = testFile("test-suites/kaufman.epd", 2000);

    int correct = r1.first + r2.first + r3.first + r4.first;
    int total = r1.second + r2.second + r3.second + r4.second;

    cout << "Correct: [" << correct << " / " << total << "] " << (correct / total)*100 << "%" << endl;
}

int main() {
    Masks::init();
    M42::init();
    Zobrist::init();

    // tt size
    int tt_Size = sizeof(Transposition::table);
    int et_Size = sizeof(Transposition::evalTable);
    cout << "TT size: " << tt_Size / (1024*1024) << " MB" << endl;
    cout << "ET size: " << et_Size / (1024*1024) << " MB" << endl;

    suitesBenchmark();

    // kaufman1Benchmark();
    // puzzleBenchmark();
    // puzzleBenchmark2();
}
