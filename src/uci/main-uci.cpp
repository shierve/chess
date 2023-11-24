#include <chrono>
#include "uci.cpp"
using namespace std;

void init(bool verbose) {
    Masks::init();
    auto start = chrono::high_resolution_clock::now();
    M42::init();
    auto stop = chrono::high_resolution_clock::now();
    if (verbose) cout << "M43 init: " << chrono::duration_cast<chrono::milliseconds>(stop - start).count() << "ms" << endl;
    start = chrono::high_resolution_clock::now();
    Zobrist::init();
    stop = chrono::high_resolution_clock::now();
    if (verbose) cout << "Zobrist init: " << chrono::duration_cast<chrono::milliseconds>(stop - start).count() << "ms" << endl << endl;
}

void uci() {
    UCI::startEngine();
}

int main() {
    init(false);
    uci();
}
