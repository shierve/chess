#pragma once
#include "utils.cpp"
using namespace std;

struct Board {
    const u64 WPawn; const u64 WRook; const u64 WKnight; const u64 WBishop;
    const u64 WQueen; const u64 WKing;
    const u64 BPawn; const u64 BRook; const u64 BKnight; const u64 BBishop;
    const u64 BQueen; const u64 BKing;

    const u64 Black; const u64 White; const u64 Occupied;

    constexpr Board(
        u64 wp, u64 wr, u64 wn, u64 wb, u64 wq, u64 wk,
        u64 bp, u64 br, u64 bn, u64 bb, u64 bq, u64 bk) :
        WPawn(wp), WRook(wr), WKnight(wn), WBishop(wb), WQueen(wq), WKing(wk),
        BPawn(bp), BRook(br), BKnight(bn), BBishop(bb), BQueen(bq), BKing(bk),
        Black(bp | br | bn | bb | bq | bk),
        White(wp | wr | wn | wb | wq | wk),
        Occupied(Black | White)
    {}

    template<bool IsWhite> u64 EnemyOrEmpty(const Board& brd) // removed _Compiletime
    {
        if constexpr (IsWhite) return ~brd.White;
        return ~brd.Black;
    }
};

struct GameState {
    Board board;
    bool whiteToMove;
    bool whiteCanCastleKingside;
    bool whiteCanCastleQueenside;
    bool blackCanCastleKingside;
    bool blackCanCastleQueenside;
    int enPassantSquare;
    int halfMoveClock;
    int fullMoveNumber;

    constexpr GameState(
        const Board& board, bool whiteToMove, bool whiteCanCastleKingside, bool whiteCanCastleQueenside,
        bool blackCanCastleKingside, bool blackCanCastleQueenside, int enPassantSquare, int halfMoveClock,
        int fullMoveNumber) :
        board(board), whiteToMove(whiteToMove), whiteCanCastleKingside(whiteCanCastleKingside), whiteCanCastleQueenside(whiteCanCastleQueenside),
        blackCanCastleKingside(blackCanCastleKingside), blackCanCastleQueenside(blackCanCastleQueenside), enPassantSquare(enPassantSquare),
        halfMoveClock(halfMoveClock), fullMoveNumber(fullMoveNumber)
    {}
};

void setSquare(int square, char piece, u64 &WPawn, u64 &WRook, u64 &WKnight, u64 &WBishop, u64 &WQueen, u64 &WKing, u64 &BPawn, u64 &BRook, u64 &BKnight, u64 &BBishop, u64 &BQueen, u64 &BKing) {
    // sets a square to a piece
    switch (piece) {
        case 'P':
            set_bit(WPawn, square);
            break;
        case 'R':
            set_bit(WRook, square);
            break;
        case 'N':
            set_bit(WKnight, square);
            break;
        case 'B':
            set_bit(WBishop, square);
            break;
        case 'Q':
            set_bit(WQueen, square);
            break;
        case 'K':
            set_bit(WKing, square);
            break;
        case 'p':
            set_bit(BPawn, square);
            break;
        case 'r':
            set_bit(BRook, square);
            break;
        case 'n':
            set_bit(BKnight, square);
            break;
        case 'b':
            set_bit(BBishop, square);
            break;
        case 'q':
            set_bit(BQueen, square);
            break;
        case 'k':
            set_bit(BKing, square);
            break;
    }
}

// Generate a gamestate from a FEN string
GameState fromFEN(string fen) {
    // Pieces
    int i = -1;
    int square = 0;
    int rank = 7;
    u64 WPawn = 0, WRook = 0, WKnight = 0, WBishop = 0, WQueen = 0, WKing = 0, BPawn = 0, BRook = 0, BKnight = 0, BBishop = 0, BQueen = 0, BKing = 0;
    while (fen[i] != ' ') {
        i++;
        while (fen[i] != '/' && fen[i] != ' ') {
            if (fen[i] >= '0' && fen[i] <= '8') {
                square += fen[i] - '0';
            } else {
                setSquare((8*rank) + square, fen[i], WPawn, WRook, WKnight, WBishop, WQueen, WKing, BPawn, BRook, BKnight, BBishop, BQueen, BKing);
                square++;
            }
            i++;
        }
        square = 0;
        rank--;
    }
    // Turn
    bool whiteToMove = fen[++i] == 'w';
    i += 2;
    // Castling
    bool whiteCanCastleKingside = false;
    bool whiteCanCastleQueenside = false;
    bool blackCanCastleKingside = false;
    bool blackCanCastleQueenside = false;
    while (fen[i] != ' ') {
        switch (fen[i]) {
            case 'K':
                whiteCanCastleKingside = true;
                break;
            case 'Q':
                whiteCanCastleQueenside = true;
                break;
            case 'k':
                blackCanCastleKingside = true;
                break;
            case 'q':
                blackCanCastleQueenside = true;
                break;
        }
        i++;
    }
    // En passant
    int enPassantSquare = NO_SQUARE;
    if (fen[++i] != '-') {
        enPassantSquare = (fen[i] - 'a') + 8 * (fen[i + 1] - '1');
        i++;
    }
    i += 2;
    // Halfmove clock
    string halfMoveClockS = "";
    while (fen[i] != ' ') {
        halfMoveClockS += fen[i];
        i++;
    }
    int halfMoveClock = stoi(halfMoveClockS);
    i += 1;
    // Fullmove number
    string fullMoveNumberS = "";
    while (i < fen.length()) {
        fullMoveNumberS += fen[i];
        i++;
    }
    int fullMoveNumber = stoi(fullMoveNumberS);
    
    return GameState(Board(WPawn, WRook, WKnight, WBishop, WQueen, WKing, BPawn, BRook, BKnight, BBishop, BQueen, BKing),
        whiteToMove, whiteCanCastleKingside, whiteCanCastleQueenside, blackCanCastleKingside, blackCanCastleQueenside,
        enPassantSquare, halfMoveClock, fullMoveNumber);
}

struct Move {
    int from;
    int to;
    int pieceMoved;
    int pieceCaptured;
    int promotedTo;
    bool isEnPassant;

    constexpr Move(int from, int to, int pieceMoved, int pieceCaptured, int promotedTo, bool isEnPassant) :
        from(from), to(to), pieceMoved(pieceMoved), pieceCaptured(pieceCaptured), promotedTo(promotedTo),
        isEnPassant(isEnPassant)
    {}
};

string toAlgebraic(const int &square) {
    string squareStr = "";
    squareStr += 'a' + (square % 8);
    squareStr += '1' + (square / 8);
    return squareStr;
}

int fromAlgebraic(const string &square) {
    return (square[0] - 'a') + 8 * (square[1] - '1');
}

void printPositionConsole(const GameState &game) {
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
    cout << "To Move: " << (game.whiteToMove ? "White" : "Black") << endl;
    cout << "Castling: " << (game.whiteCanCastleKingside ? "K" : "") << (game.whiteCanCastleQueenside ? "Q" : "") << (game.blackCanCastleKingside ? "k" : "") << (game.blackCanCastleQueenside ? "q" : "") << endl;
    cout << "En Passant: " << (game.enPassantSquare == NO_SQUARE ? "-" : toAlgebraic(game.enPassantSquare)) << endl;
    cout << "Halfmove Clock: " << game.halfMoveClock << endl;
    cout << "Fullmove Number: " << game.fullMoveNumber << endl;
}

