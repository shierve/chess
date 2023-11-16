#pragma once
#include <iostream>
#include <string>
#include "utils.cpp"
#include "evaluation.cpp"
#include "board.cpp"
using namespace std;

string pieceString(const int &piece) {
    switch (piece) {
        case PAWN:
            return "P";
        case KNIGHT:
            return "N";
        case BISHOP:
            return "B";
        case ROOK:
            return "R";
        case QUEEN:
            return "Q";
        case KING:
            return "K";
        default:
            return "NP";
    }
}

string moveString(const u32 &move) {
    string moveString = toAlgebraic(Move::from(move)) + toAlgebraic(Move::to(move));
    if (Move::promotedTo(move) != NO_PIECE) {
        moveString += "=" + pieceString(Move::promotedTo(move));
    }
    return moveString;
}

void printMoves(const vector<u32> &moves) {
    for (u32 move : moves) {
        cout << moveString(move) << " ";
    }
    cout << endl;
}

void printEval(const Evaluation &eval, const vector<u32> &moves = vector<u32>()) {
    string evalString;
    if (eval.score > WHITE_CHECKMATE_THRESHOLD) {
        evalString = "M" + to_string((WHITE_WIN - eval.score)/2 + 1);
    }
    else if (eval.score < BLACK_CHECKMATE_THRESHOLD) {
        evalString = "-M" + to_string((WHITE_WIN + eval.score)/2 + 1);
    }
    else {
        evalString = to_string(eval.score);
    }
    cout << "Eval: [" << evalString << "] ";
    if (moves.size() == 0) {
        cout << "Best move: " << moveString(eval.bestMove) << endl;
    } else {
        cout << "Best moves: ";
        printMoves(moves);
    }
}

void printPosition(const Game::Game &game) {
    cout << "FEN: " << getFEN(game) << endl;
    cout << "To Move: " << (game.whiteToMove ? "White" : "Black") << endl;
    cout << "Castling: " << (game.whiteCanCastleKingside ? "K" : "") << (game.whiteCanCastleQueenside ? "Q" : "") << (game.blackCanCastleKingside ? "k" : "") << (game.blackCanCastleQueenside ? "q" : "") << endl;
    cout << "En Passant: " << (game.enPassantSquare == NO_SQUARE ? "-" : toAlgebraic(game.enPassantSquare)) << endl;
    cout << "Halfmove Clock: " << game.halfMoveClock << endl;
    cout << "Fullmove Number: " << game.fullMoveNumber << endl;
}

void printBoard(const Game::Game &game) {
    cout << "  +---+---+---+---+---+---+---+---+" << endl;
    for (int rank = 7; rank >= 0; rank--) {
        cout << rank + 1 << " | ";
        for (int file = 0; file < 8; file++) {
            int square = rank * 8 + file;
            if (get_bit(game.board.WPawn, square)) {
                cout << "P";
            } else if (get_bit(game.board.WRook, square)) {
                cout << "R";
            } else if (get_bit(game.board.WKnight, square)) {
                cout << "N";
            } else if (get_bit(game.board.WBishop, square)) {
                cout << "B";
            } else if (get_bit(game.board.WQueen, square)) {
                cout << "Q";
            } else if (get_bit(game.board.WKing, square)) {
                cout << "K";
            } else if (get_bit(game.board.BPawn, square)) {
                cout << "p";
            } else if (get_bit(game.board.BRook, square)) {
                cout << "r";
            } else if (get_bit(game.board.BKnight, square)) {
                cout << "n";
            } else if (get_bit(game.board.BBishop, square)) {
                cout << "b";
            } else if (get_bit(game.board.BQueen, square)) {
                cout << "q";
            } else if (get_bit(game.board.BKing, square)) {
                cout << "k";
            } else {
                cout << " ";
            }
            cout << " | ";
        }
        cout << endl << "  +---+---+---+---+---+---+---+---+" << endl;
    }
    cout << "    a   b   c   d   e   f   g   h" << endl;
}