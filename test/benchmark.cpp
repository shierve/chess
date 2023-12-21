#include "../src/utils/utils.cpp"
#include "../src/utils/print.cpp"
#include "../src/board/game.cpp"
#include "../src/search/search.cpp"
#include <fstream>
using namespace std;

struct TestPosition {
    string fen;
    string id;
    vector<string> bestMoves;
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

    return {fen, id, bestMoves};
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

void testFile(string filename, int msPerLine = 1000, bool logAll = false, bool bar = true) {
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
        vector<u32> bestMoves;
        for (string bestMove : testPosition.bestMoves) {
            u32 move = getMoveFromSan(game, bestMove);
            if (move == NO_MOVE) {
                cout << "********************" << endl;
                cout << "PARSE ERROR: " << endl;
                cout << "  - ID: " << testPosition.id << endl;
                cout << "  - FEN: " << testPosition.fen << endl;
                cout << "  - Move: " << bestMove << endl;
                cout << "********************" << endl;
            }
            bestMoves.push_back(move);
        }
        Transposition::table.clear();
        auto s = Search::search(game, msPerLine);
        results.push_back(s);
        bool c = false;
        for (auto move : bestMoves) {
            if (move == s.eval.bestMove) {
                c = true;
            }
        }
        if (c) {
            correct++;
            if (logAll) cout << testPosition.id << " OK" << endl;
        } else if (logAll) {
            cout << testPosition.id << " FAIL" << endl;
            cout << "  - Expected: ";
            for (auto move : bestMoves) {
                cout << getSanMove(game, move) << " ";
            }
            cout << endl;
            cout << "  - Got: " << getSanMove(game, s.eval.bestMove) << endl;
            cout << "  - FEN: " << testPosition.fen << endl;
        }
        total++;
        if (bar) updateProgressBar((int)((float)total / testPositions.size() * 100));
    }

    cout << endl;
    cout << "Correct: " << correct << endl;
    cout << "Total: " << total << endl;
    cout << "Percentage: " << (float)correct / total * 100 << "%" << endl;
}

int main() {
    Masks::init();
    M42::init();
    Zobrist::init();

    // testFile("test-suites/winatchess.txt", 2500);
    // testFile("test-suites/ERET.txt", 2500, true, false);
    testFile("test-suites/sbd.txt", 1000, true, false);
}