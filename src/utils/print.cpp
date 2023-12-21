#pragma once
#include <iostream>
#include <string>
#include "utils.cpp"
#include "../evaluation/evaluation.cpp"
#include "../movegeneration/movegen.cpp"
#include "../board/board.cpp"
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

char pieceChar(const int &piece) {
    switch (piece) {
        case PAWN:
            return 'p';
        case KNIGHT:
            return 'n';
        case BISHOP:
            return 'b';
        case ROOK:
            return 'r';
        case QUEEN:
            return 'q';
        case KING:
            return 'k';
        default:
            return '-';
    }
}

string moveString(const u32 &move) {
    string moveString = toAlgebraic(Move::from(move)) + toAlgebraic(Move::to(move));
    if (Move::promotedTo(move) != NO_PIECE) {
        moveString += pieceChar(Move::promotedTo(move));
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
    if (eval.score > CHECKMATE_THRESHOLD) {
        evalString = "M" + to_string((CHECKMATE - eval.score - 1)/2 + 1);
    }
    else if (eval.score < -CHECKMATE_THRESHOLD) {
        evalString = "-M" + to_string((CHECKMATE + eval.score - 1)/2 + 1);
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

void printPosition(Game game) {
    cout << "FEN: " << game.getFEN() << endl;
    cout << "To Move: " << (game.whiteToMove ? "White" : "Black") << endl;
    cout << "Castling: " << (game.whiteCanCastleKingside ? "K" : "") << (game.whiteCanCastleQueenside ? "Q" : "") << (game.blackCanCastleKingside ? "k" : "") << (game.blackCanCastleQueenside ? "q" : "") << endl;
    cout << "En Passant: " << (game.enPassantSquare == NO_SQUARE ? "-" : toAlgebraic(game.enPassantSquare)) << endl;
    cout << "Halfmove Clock: " << game.halfMoveClock << endl;
    cout << "Fullmove Number: " << game.fullMoveNumber << endl;
}

void printBoard(const Game &game) {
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

void printBitboard(const u64 &bb) {
    cout << "  +---+---+---+---+---+---+---+---+" << endl;
    for (int rank = 7; rank >= 0; rank--) {
        cout << rank + 1 << " | ";
        for (int file = 0; file < 8; file++) {
            int square = rank * 8 + file;
            if (get_bit(bb, square)) {
                cout << "X";
            } else {
                cout << " ";
            }
            cout << " | ";
        }
        cout << endl << "  +---+---+---+---+---+---+---+---+" << endl;
    }
    cout << "    a   b   c   d   e   f   g   h" << endl;
}

string getSanMove(Game game, const u32 &move) {
    u16 from = Move::from(move);
    u16 to = Move::to(move);
    u16 pieceMoved = Move::pieceMoved(move);
    u16 pieceCaptured = Move::pieceCaptured(move);
    u16 piecePromoted = Move::promotedTo(move);
    bool isEnPassant = Move::isEnPassant(move);
    auto ui = game.makeMove(move);
    bool isCheck = game.isCheck;
    bool isCheckmate = isCheck && Movegen::getMoves(game).size() == 0 && game.halfMoveClock < 100;
    game.unmakeMove(move, ui);

    auto moves = Movegen::getMoves(game);

    string san = "";
    if (pieceMoved == KING) {
        if (to - from == 2) {
            return "O-O";
        } else if (from - to == 2) {
            return "O-O-O";
        }
    }
    if (pieceMoved != PAWN) {
        san += pieceString(pieceMoved);
    }
    // detect ambiguity
    bool ambiguous = false;
    bool differentFile = true;
    bool differentRank = true;
    for (u32 move2 : moves) {
        if (move2 != move && Move::pieceMoved(move2) == pieceMoved && Move::to(move2) == to) {
            u16 f = Move::from(move2);
            if (f % 8 == from % 8) {
                differentFile = false;
            }
            if (f / 8 == from / 8) {
                differentRank = false;
            }
            ambiguous = true;
        }
    }
    if (ambiguous && pieceMoved != PAWN) {
        if (differentFile) {
            san += from % 8 + 'a';
        } else if (differentRank) {
            san += from / 8 + '1';
        } else {
            san += toAlgebraic(from);
        }
    }
    if (pieceCaptured != NO_PIECE) {
        if (pieceMoved == PAWN) {
            san += from % 8 + 'a';
        }
        san += "x";
    }
    san += toAlgebraic(to);
    if (piecePromoted != NO_PIECE) {
        san += "=";
        san += pieceString(piecePromoted);
    }
    if (isCheckmate) {
        san += "#";
    } else if (isCheck) {
        san += "+";
    }
    return san;
}

u32 getMoveFromSan(Game game, string san) {
    auto moves = Movegen::getMoves(game);
    for (u32 move : moves) {
        string sanMove = getSanMove(game, move);
        if (sanMove == san) {
            return move;
        }
        if (sanMove[sanMove.size() - 1] == '+') {
            sanMove = sanMove.substr(0, sanMove.size() - 1);
            if (sanMove == san) {
                return move;
            }
        }
        if (Move::promotedTo(move)) {
            // Try Without '='
            string sanMove2 = "";
            for (int i = 0; i < sanMove.size(); i++) {
                if (sanMove[i] != '=') sanMove2 += sanMove[i];
            }
            if (sanMove2 == san) {
                return move;
            }
        }
    }
    return NO_MOVE;
}

string getPgn(vector<u32> moves, string initialFEN = "") {
    Game game = Game::fromFEN((initialFEN == "") ? START_POSITION : initialFEN);
    string pgn = "";
    pgn += "[Event \"?\"]\n";
    pgn += "[Site \"?\"]\n";
    pgn += "[Date \"????.??.??\"]\n";
    pgn += "[Round \"?\"]\n";
    pgn += "[White \"?\"]\n";
    pgn += "[Black \"?\"]\n";
    pgn += "[Result \"*\"]\n";
    if (initialFEN != "") {
        pgn += "[SetUp \"1\"]\n";
        pgn += "[FEN \"" + initialFEN + "\"]\n";
    }
    pgn += "\n";
    int moveNum = 1;
    for (int i = 0; i < moves.size(); i++) {
        if (i % 2 == 0) {
            pgn += to_string(moveNum) + ". ";
            moveNum++;
        }
        pgn += getSanMove(game, moves[i]);
        if (i % 2 == 0) {
            pgn += " ";
        } else {
            pgn += "\n";
        }
        game.makeMove(moves[i]);
    }
    return pgn;
}
