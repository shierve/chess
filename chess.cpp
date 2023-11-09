#include <iostream>
#include <string>
#include <vector>
#include "moves.cpp"
#include "m42/m42.cpp"
using namespace std;

int main() {
    M42::init();
    // cout << "{" << endl;
    // for (int i = 0; i < 64; i++) {
    //     u64 b = 0;
    //     set_bit(b, i);
    //     u64 km = GenerateKingMoves(b);
    //     // cout << dec << i << ": ";
    //     cout << "0x" << hex << km << "ULL, ";
    // }
    // cout << endl << "}" << endl;
    u64 qa = M42::rook_attacks(56, 0x10000ULL);
    cout << "0x" << hex << qa << endl;
}

// chess engine


// 2. move generation
// 3. move ordering
// 4. search
// 5. evaluation