#pragma once
#include <random>
#include <vector>
#include "../../utils/utils.cpp"
using namespace std;

namespace Zobrist {
    vector<u64> random_numbers = vector<u64>();

    void init() {
        random_device rd;
        mt19937_64 gen(rd());
        uniform_int_distribution<u64> dist(0, UINT64_MAX);
        for (int i = 0; i < 781; i++) {
            random_numbers.push_back(dist(gen));
        }
    }

    u64& getWhitePieceHash(const int &piece, const u16 &square) {
        return random_numbers[64 * (piece - 1) + square];
    }

    u64& getBlackPieceHash(const int &piece, const u16 &square) {
        return random_numbers[64 * (abs(piece)-1) + 384 + square];
    }

    u64& getBlackTurn() {
        return random_numbers[768];
    }

    u64& getWhiteCastleKingside() {
        return random_numbers[769];
    }

    u64& getWhiteCastleQueenside() {
        return random_numbers[770];
    }

    u64& getBlackCastleKingside() {
        return random_numbers[771];
    }

    u64& getBlackCastleQueenside() {
        return random_numbers[772];
    }

    // file 0-7
    u64& getEnPassantFile(const int &file) {
        return random_numbers[773 + file];
    }
}
