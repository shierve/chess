#pragma once
#include <iostream>
#include <string>
#include "utils.cpp"
using namespace std;

struct Board {
    u64 WPawn; u64 WRook; u64 WKnight; u64 WBishop; u64 WQueen; u64 WKing;
    u64 BPawn; u64 BRook; u64 BKnight; u64 BBishop; u64 BQueen; u64 BKing;

    u64 Black; u64 White; u64 Occupied;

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

    Board& operator=(const Board& other) {
        if (this != &other) {
            WPawn = other.WPawn;
            WRook = other.WRook;
            WKnight = other.WKnight;
            WBishop = other.WBishop;
            WQueen = other.WQueen;
            WKing = other.WKing;
            BPawn = other.BPawn;
            BRook = other.BRook;
            BKnight = other.BKnight;
            BBishop = other.BBishop;
            BQueen = other.BQueen;
            BKing = other.BKing;
            Black = other.Black;
            White = other.White;
            Occupied = other.Occupied;
        }
        return *this;
    }
};

struct Game {
    Board board;
    bool whiteToMove;
    bool whiteCanCastleKingside;
    bool whiteCanCastleQueenside;
    bool blackCanCastleKingside;
    bool blackCanCastleQueenside;
    int enPassantSquare;
    int halfMoveClock;
    int fullMoveNumber;

    Game(
        const Board &board, bool whiteToMove, bool whiteCanCastleKingside, bool whiteCanCastleQueenside,
        bool blackCanCastleKingside, bool blackCanCastleQueenside, int enPassantSquare, int halfMoveClock,
        int fullMoveNumber) :
        board(board), whiteToMove(whiteToMove), whiteCanCastleKingside(whiteCanCastleKingside), whiteCanCastleQueenside(whiteCanCastleQueenside),
        blackCanCastleKingside(blackCanCastleKingside), blackCanCastleQueenside(blackCanCastleQueenside), enPassantSquare(enPassantSquare),
        halfMoveClock(halfMoveClock), fullMoveNumber(fullMoveNumber)
    {}

    Game& operator=(const Game& other) {
        if (this != &other) {
            board = other.board;
            whiteToMove = other.whiteToMove;
            whiteCanCastleKingside = other.whiteCanCastleKingside;
            whiteCanCastleQueenside = other.whiteCanCastleQueenside;
            blackCanCastleKingside = other.blackCanCastleKingside;
            blackCanCastleQueenside = other.blackCanCastleQueenside;
            enPassantSquare = other.enPassantSquare;
            halfMoveClock = other.halfMoveClock;
            fullMoveNumber = other.fullMoveNumber;
        }
        return *this;
    }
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
Game fromFEN(string fen) {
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
    
    return Game(Board(WPawn, WRook, WKnight, WBishop, WQueen, WKing, BPawn, BRook, BKnight, BBishop, BQueen, BKing),
        whiteToMove, whiteCanCastleKingside, whiteCanCastleQueenside, blackCanCastleKingside, blackCanCastleQueenside,
        enPassantSquare, halfMoveClock, fullMoveNumber);
}

int getPieceAt(const Game &game, int square) {
    if (get_bit(game.board.WPawn, square)) {
        return PAWN;
    } else if (get_bit(game.board.WRook, square)) {
        return ROOK;
    } else if (get_bit(game.board.WKnight, square)) {
        return KNIGHT;
    } else if (get_bit(game.board.WBishop, square)) {
        return BISHOP;
    } else if (get_bit(game.board.WQueen, square)) {
        return QUEEN;
    } else if (get_bit(game.board.WKing, square)) {
        return KING;
    } else if (get_bit(game.board.BPawn, square)) {
        return BPAWN;
    } else if (get_bit(game.board.BRook, square)) {
        return BROOK;
    } else if (get_bit(game.board.BKnight, square)) {
        return BKNIGHT;
    } else if (get_bit(game.board.BBishop, square)) {
        return BBISHOP;
    } else if (get_bit(game.board.BQueen, square)) {
        return BQUEEN;
    } else if (get_bit(game.board.BKing, square)) {
        return BKING;
    } else {
        return NO_PIECE;
    }
}

string toAlgebraic(const int &square) {
    string squareStr = "";
    squareStr += 'a' + (square % 8);
    squareStr += '1' + (square / 8);
    return squareStr;
}

int fromAlgebraic(const string &square) {
    return (square[0] - 'a') + 8 * (square[1] - '1');
}

string getFEN(const Game &game) {
    string fen = "";
    int emptySquares = 0;
    for (int rank = 7; rank >= 0; rank--) {
        for (int file = 0; file < 8; file++) {
            int square = rank * 8 + file;
            int piece = getPieceAt(game, square);
            if (piece == NO_PIECE) emptySquares ++;
            else {
                if (emptySquares > 0) {
                    fen += to_string(emptySquares);
                    emptySquares = 0;
                }
                switch (piece) {
                    case PAWN:
                        fen += 'P';
                        break;
                    case ROOK:
                        fen += 'R';
                        break;
                    case KNIGHT:
                        fen += 'N';
                        break;
                    case BISHOP:
                        fen += 'B';
                        break;
                    case QUEEN:
                        fen += 'Q';
                        break;
                    case KING:
                        fen += 'K';
                        break;
                    case BPAWN:
                        fen += 'p';
                        break;
                    case BROOK:
                        fen += 'r';
                        break;
                    case BKNIGHT:
                        fen += 'n';
                        break;
                    case BBISHOP:
                        fen += 'b';
                        break;
                    case BQUEEN:
                        fen += 'q';
                        break;
                    case BKING:
                        fen += 'k';
                        break;
                }
            }
        }
        if (emptySquares > 0) {
            fen += to_string(emptySquares);
            emptySquares = 0;
        }
        if (rank > 0) fen += '/';
    }
    fen += game.whiteToMove ? " w " : " b ";
    if (game.whiteCanCastleKingside) fen += "K";
    if (game.whiteCanCastleQueenside) fen += "Q";
    if (game.blackCanCastleKingside) fen += "k";
    if (game.blackCanCastleQueenside) fen += "q";
    if (!game.whiteCanCastleKingside && !game.whiteCanCastleQueenside && !game.blackCanCastleKingside && !game.blackCanCastleQueenside) fen += "-";
    fen += " ";
    if (game.enPassantSquare != NO_SQUARE) fen += toAlgebraic(game.enPassantSquare);
    else fen += "-";
    fen += " ";
    fen += to_string(game.halfMoveClock);
    fen += " ";
    fen += to_string(game.fullMoveNumber);
    return fen;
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

void printPosition(const Game &game) {
    cout << "FEN: " << getFEN(game) << endl;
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

Game applyMove(const Game &game, const Move &move) {
    u64 WPawn = game.board.WPawn, WRook = game.board.WRook, WKnight = game.board.WKnight, WBishop = game.board.WBishop, WQueen = game.board.WQueen, WKing = game.board.WKing, BPawn = game.board.BPawn, BRook = game.board.BRook, BKnight = game.board.BKnight, BBishop = game.board.BBishop, BQueen = game.board.BQueen, BKing = game.board.BKing;
    bool whiteToMove = !game.whiteToMove;
    bool whiteCanCastleKingside = game.whiteCanCastleKingside;
    bool whiteCanCastleQueenside = game.whiteCanCastleQueenside;
    bool blackCanCastleKingside = game.blackCanCastleKingside;
    bool blackCanCastleQueenside = game.blackCanCastleQueenside;
    int enPassantSquare = NO_SQUARE;
    int halfMoveClock = game.halfMoveClock + 1;
    int fullMoveNumber = game.whiteToMove ? game.fullMoveNumber : game.fullMoveNumber + 1;
    if (move.isEnPassant) {
        halfMoveClock = 0;
        if (game.whiteToMove) {
            clear_bit(BPawn, (move.to - 8));
        } else {
            clear_bit(WPawn, (move.to + 8));
        }
    }
    if (move.pieceMoved == KING) {
        if (game.whiteToMove) {
            whiteCanCastleKingside = false;
            whiteCanCastleQueenside = false;
        } else {
            blackCanCastleKingside = false;
            blackCanCastleQueenside = false;
        }
    }
    if (move.pieceMoved == ROOK) {
        if (game.whiteToMove) {
            if (move.from == H1) {
                whiteCanCastleKingside = false;
            } else if (move.from == A1) {
                whiteCanCastleQueenside = false;
            }
        } else {
            if (move.from == H8) {
                blackCanCastleKingside = false;
            } else if (move.from == A8) {
                blackCanCastleQueenside = false;
            }
        }
    }
    if (move.pieceMoved == PAWN) {
        halfMoveClock = 0;
        if (move.to - move.from == 16) {
            enPassantSquare = move.from + 8;
        } else if (move.from - move.to == 16) {
            enPassantSquare = move.from - 8;
        }
    }
    if (move.pieceCaptured != NO_PIECE) {
        halfMoveClock = 0;
        // Remove captured piece
        switch (move.pieceCaptured) {
            case PAWN:
                if (game.whiteToMove) {
                    clear_bit(BPawn, move.to);
                } else {
                    clear_bit(WPawn, move.to);
                }
                break;
            case ROOK:
                if (game.whiteToMove) {
                    clear_bit(BRook, move.to);
                    if (move.to == H8) {
                        blackCanCastleKingside = false;
                    } else if (move.to == A8) {
                        blackCanCastleQueenside = false;
                    }
                } else {
                    clear_bit(WRook, move.to);
                    if (move.to == H1) {
                        whiteCanCastleKingside = false;
                    } else if (move.to == A1) {
                        whiteCanCastleQueenside = false;
                    }
                }
                break;
            case KNIGHT:
                if (game.whiteToMove) {
                    clear_bit(BKnight, move.to);
                } else {
                    clear_bit(WKnight, move.to);
                }
                break;
            case BISHOP:
                if (game.whiteToMove) {
                    clear_bit(BBishop, move.to);
                } else {
                    clear_bit(WBishop, move.to);
                }
                break;
            case QUEEN:
                if (game.whiteToMove) {
                    clear_bit(BQueen, move.to);
                } else {
                    clear_bit(WQueen, move.to);
                }
                break;
        }
    }
    // Move piece
    switch (move.pieceMoved) {
        case PAWN:
            if (move.promotedTo != NO_PIECE) {
                switch (move.promotedTo) {
                    case ROOK:
                        if (game.whiteToMove) {
                            clear_bit(WPawn, move.from);
                            set_bit(WRook, move.to);
                        } else {
                            clear_bit(BPawn, move.from);
                            set_bit(BRook, move.to);
                        }
                        break;
                    case KNIGHT:
                        if (game.whiteToMove) {
                            clear_bit(WPawn, move.from);
                            set_bit(WKnight, move.to);
                        } else {
                            clear_bit(BPawn, move.from);
                            set_bit(BKnight, move.to);
                        }
                        break;
                    case BISHOP:
                        if (game.whiteToMove) {
                            clear_bit(WPawn, move.from);
                            set_bit(WBishop, move.to);
                        } else {
                            clear_bit(BPawn, move.from);
                            set_bit(BBishop, move.to);
                        }
                        break;
                    case QUEEN:
                        if (game.whiteToMove) {
                            clear_bit(WPawn, move.from);
                            set_bit(WQueen, move.to);
                        } else {
                            clear_bit(BPawn, move.from);
                            set_bit(BQueen, move.to);
                        }
                        break;
                }
            } else {
                if (game.whiteToMove) {
                    clear_bit(WPawn, move.from);
                    set_bit(WPawn, move.to);
                } else {
                    clear_bit(BPawn, move.from);
                    set_bit(BPawn, move.to);
                }
            }
            break;
        case ROOK:
            if (game.whiteToMove) {
                clear_bit(WRook, move.from);
                set_bit(WRook, move.to);
            } else {
                clear_bit(BRook, move.from);
                set_bit(BRook, move.to);
            }
            break;
        case KNIGHT:
            if (game.whiteToMove) {
                clear_bit(WKnight, move.from);
                set_bit(WKnight, move.to);
            } else {
                clear_bit(BKnight, move.from);
                set_bit(BKnight, move.to);
            }
            break;
        case BISHOP:
            if (game.whiteToMove) {
                clear_bit(WBishop, move.from);
                set_bit(WBishop, move.to);
            } else {
                clear_bit(BBishop, move.from);
                set_bit(BBishop, move.to);
            }
            break;
        case QUEEN:
            if (game.whiteToMove) {
                clear_bit(WQueen, move.from);
                set_bit(WQueen, move.to);
            } else {
                clear_bit(BQueen, move.from);
                set_bit(BQueen, move.to);
            }
            break;
        case KING:
            if (game.whiteToMove) {
                clear_bit(WKing, move.from);
                set_bit(WKing, move.to);
            } else {
                clear_bit(BKing, move.from);
                set_bit(BKing, move.to);
            }
            if (move.to - move.from == 2) {
                if (game.whiteToMove) {
                    clear_bit(WRook, H1);
                    set_bit(WRook, F1);
                } else {
                    clear_bit(BRook, H8);
                    set_bit(BRook, F8);
                }
            } else if (move.from - move.to == 2) {
                if (game.whiteToMove) {
                    clear_bit(WRook, A1);
                    set_bit(WRook, D1);
                } else {
                    clear_bit(BRook, A8);
                    set_bit(BRook, D8);
                }
            }
            break;
    }
    return Game(Board(WPawn, WRook, WKnight, WBishop, WQueen, WKing, BPawn, BRook, BKnight, BBishop, BQueen, BKing),
        whiteToMove, whiteCanCastleKingside, whiteCanCastleQueenside, blackCanCastleKingside, blackCanCastleQueenside,
        enPassantSquare, halfMoveClock, fullMoveNumber);
}
