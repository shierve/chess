#pragma once
#include <iostream>
#include <string>
#include <cassert>
#include "utils.cpp"
#include "zobrist/zobrist.cpp"
using namespace std;

int times = 0;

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

int getPieceAt(const Board &board, u16 square) {
        if (get_bit(board.WPawn, square)) {
            return PAWN;
        } else if (get_bit(board.WRook, square)) {
            return ROOK;
        } else if (get_bit(board.WKnight, square)) {
            return KNIGHT;
        } else if (get_bit(board.WBishop, square)) {
            return BISHOP;
        } else if (get_bit(board.WQueen, square)) {
            return QUEEN;
        } else if (get_bit(board.WKing, square)) {
            return KING;
        } else if (get_bit(board.BPawn, square)) {
            return BPAWN;
        } else if (get_bit(board.BRook, square)) {
            return BROOK;
        } else if (get_bit(board.BKnight, square)) {
            return BKNIGHT;
        } else if (get_bit(board.BBishop, square)) {
            return BBISHOP;
        } else if (get_bit(board.BQueen, square)) {
            return BQUEEN;
        } else if (get_bit(board.BKing, square)) {
            return BKING;
        } else {
            return NO_PIECE;
        }
    }

void setSquare(u16 square, char piece, u64 &WPawn, u64 &WRook, u64 &WKnight, u64 &WBishop, u64 &WQueen, u64 &WKing, u64 &BPawn, u64 &BRook, u64 &BKnight, u64 &BBishop, u64 &BQueen, u64 &BKing) {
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

string toAlgebraic(const u16 &square) {
    string squareStr = "";
    squareStr += 'a' + (square % 8);
    squareStr += '1' + (square / 8);
    return squareStr;
}

u16 fromAlgebraic(const string &square) {
    return (square[0] - 'a') + 8 * (square[1] - '1');
}

namespace Game {
    struct Game {
        Board board;
        bool whiteToMove;
        bool whiteCanCastleKingside;
        bool whiteCanCastleQueenside;
        bool blackCanCastleKingside;
        bool blackCanCastleQueenside;
        u16 enPassantSquare;
        u16 halfMoveClock;
        u16 fullMoveNumber;
        u64 zobristHash;
        vector<u64> lastPositions; // for 3-fold repetition

        // copy constructor
        Game(const Game &other) :
            board(other.board), whiteToMove(other.whiteToMove), whiteCanCastleKingside(other.whiteCanCastleKingside), whiteCanCastleQueenside(other.whiteCanCastleQueenside),
            blackCanCastleKingside(other.blackCanCastleKingside), blackCanCastleQueenside(other.blackCanCastleQueenside), enPassantSquare(other.enPassantSquare),
            halfMoveClock(other.halfMoveClock), fullMoveNumber(other.fullMoveNumber), zobristHash(other.zobristHash), lastPositions(other.lastPositions)
        {}

        Game(
            const Board &board, bool whiteToMove, bool whiteCanCastleKingside, bool whiteCanCastleQueenside,
            bool blackCanCastleKingside, bool blackCanCastleQueenside, u16 enPassantSquare, u16 halfMoveClock,
            u16 fullMoveNumber, u64 zobristHash = 0, vector<u64> lastPositions = vector<u64>()) :
            board(board), whiteToMove(whiteToMove), whiteCanCastleKingside(whiteCanCastleKingside), whiteCanCastleQueenside(whiteCanCastleQueenside),
            blackCanCastleKingside(blackCanCastleKingside), blackCanCastleQueenside(blackCanCastleQueenside), enPassantSquare(enPassantSquare),
            halfMoveClock(halfMoveClock), fullMoveNumber(fullMoveNumber), zobristHash(zobristHash), lastPositions(lastPositions)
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
                zobristHash = other.zobristHash;
                lastPositions = other.lastPositions;
            }
            return *this;
        }

        void initZobrist() {
            zobristHash = 0;
            for (int i = 0; i < 64; i++) {
                int piece = getPieceAt(board, i);
                if (piece != NO_PIECE) {
                    if (piece > 0) {
                        zobristHash ^= Zobrist::getWhitePieceHash(piece, i);
                    } else {
                        zobristHash ^= Zobrist::getBlackPieceHash(piece, i);
                    }
                }
            }
            if (!whiteToMove) {
                zobristHash ^= Zobrist::getBlackTurn();
            }
            if (whiteCanCastleKingside) {
                zobristHash ^= Zobrist::getWhiteCastleKingside();
            }
            if (whiteCanCastleQueenside) {
                zobristHash ^= Zobrist::getWhiteCastleQueenside();
            }
            if (blackCanCastleKingside) {
                zobristHash ^= Zobrist::getBlackCastleKingside();
            }
            if (blackCanCastleQueenside) {
                zobristHash ^= Zobrist::getBlackCastleQueenside();
            }
            if (enPassantSquare != NO_SQUARE) {
                zobristHash ^= Zobrist::getEnPassantFile(enPassantSquare % 8);
            }
        }
    };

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
        
        auto g = Game(Board(WPawn, WRook, WKnight, WBishop, WQueen, WKing, BPawn, BRook, BKnight, BBishop, BQueen, BKing),
            whiteToMove, whiteCanCastleKingside, whiteCanCastleQueenside, blackCanCastleKingside, blackCanCastleQueenside,
            enPassantSquare, halfMoveClock, fullMoveNumber);
        g.initZobrist();
        return g;
    }

    int getPieceAt(const Game &game, u16 square) {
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
}

namespace Move {
    u32 Move(const u16 &from, const u16 &to, const int &pieceMoved, const int &pieceCaptured, const int &promotedTo, const bool &isEnPassant) {
        return (from) | (to << 6) | (pieceMoved << 12) | (pieceCaptured << 16) | (promotedTo << 20) | (isEnPassant << 24);
    }

    u16 to(const u32 &move) {
        return (move >> 6) & 0x3F;
    }

    u16 from(const u32 &move) {
        return move & 0x3F;
    }

    int pieceMoved(const u32 &move) {
        return (move >> 12) & 0xF;
    }

    int pieceCaptured(const u32 &move) {
        return (move >> 16) & 0xF;
    }

    int promotedTo(const u32 &move) {
        return (move >> 20) & 0xF;
    }

    bool isEnPassant(const u32 &move) {
        return (move >> 24);
    }

    Game::Game apply(const Game::Game &game, const u32 &move) {
        u16 from = Move::from(move);
        u16 to = Move::to(move);
        u16 pMoved = Move::pieceMoved(move);
        u16 pCaptured = Move::pieceCaptured(move);
        u16 pPromoted = Move::promotedTo(move);
        bool isEnPassant = Move::isEnPassant(move);

        u64 WPawn = game.board.WPawn, WRook = game.board.WRook, WKnight = game.board.WKnight, WBishop = game.board.WBishop, WQueen = game.board.WQueen, WKing = game.board.WKing, BPawn = game.board.BPawn, BRook = game.board.BRook, BKnight = game.board.BKnight, BBishop = game.board.BBishop, BQueen = game.board.BQueen, BKing = game.board.BKing;
        bool whiteToMove = !game.whiteToMove;
        bool whiteCanCastleKingside = game.whiteCanCastleKingside;
        bool whiteCanCastleQueenside = game.whiteCanCastleQueenside;
        bool blackCanCastleKingside = game.blackCanCastleKingside;
        bool blackCanCastleQueenside = game.blackCanCastleQueenside;
        u16 enPassantSquare = NO_SQUARE;
        u16 halfMoveClock = game.halfMoveClock + 1;
        u16 fullMoveNumber = game.whiteToMove ? game.fullMoveNumber : game.fullMoveNumber + 1;
        u64 zobristHash = game.zobristHash;
        auto lastPositions = game.lastPositions;
        lastPositions.push_back(zobristHash);

        zobristHash ^= Zobrist::getBlackTurn();
        if (game.enPassantSquare != NO_SQUARE) {
            zobristHash ^= Zobrist::getEnPassantFile(game.enPassantSquare % 8);
        }

        if (isEnPassant) {
            halfMoveClock = 0;
            lastPositions.clear();
            if (game.whiteToMove) {
                clear_bit(BPawn, (to - 8));
                zobristHash ^= Zobrist::getBlackPieceHash(PAWN, (to - 8));
            } else {
                clear_bit(WPawn, (to + 8));
                zobristHash ^= Zobrist::getWhitePieceHash(PAWN, (to + 8));
            }
        }
        if (pMoved == KING) {
            if (game.whiteToMove) {
                if (whiteCanCastleKingside) {
                    whiteCanCastleKingside = false;
                    zobristHash ^= Zobrist::getWhiteCastleKingside();
                }
                if (whiteCanCastleQueenside) {
                    whiteCanCastleQueenside = false;
                    zobristHash ^= Zobrist::getWhiteCastleQueenside();
                }
            } else {
                if (blackCanCastleKingside) {
                    blackCanCastleKingside = false;
                    zobristHash ^= Zobrist::getBlackCastleKingside();
                }
                if (blackCanCastleQueenside) {
                    blackCanCastleQueenside = false;
                    zobristHash ^= Zobrist::getBlackCastleQueenside();
                }
            }
        }
        if (pMoved == ROOK) {
            if (game.whiteToMove) {
                if (from == H1 && whiteCanCastleKingside) {
                    whiteCanCastleKingside = false;
                    zobristHash ^= Zobrist::getWhiteCastleKingside();
                } else if (from == A1 && whiteCanCastleQueenside) {
                    whiteCanCastleQueenside = false;
                    zobristHash ^= Zobrist::getWhiteCastleQueenside();
                }
            } else {
                if (from == H8 && blackCanCastleKingside) {
                    blackCanCastleKingside = false;
                    zobristHash ^= Zobrist::getBlackCastleKingside();
                } else if (from == A8 && blackCanCastleQueenside) {
                    blackCanCastleQueenside = false;
                    zobristHash ^= Zobrist::getBlackCastleQueenside();
                }
            }
        }
        if (pMoved == PAWN) {
            halfMoveClock = 0;
            lastPositions.clear();
            if (to - from == 16) {
                enPassantSquare = from + 8;
                zobristHash ^= Zobrist::getEnPassantFile(from % 8);
            } else if (from - to == 16) {
                enPassantSquare = from - 8;
                zobristHash ^= Zobrist::getEnPassantFile(from % 8);
            }
        }
        if (pCaptured != NO_PIECE) {
            halfMoveClock = 0;
            lastPositions.clear();
            // Remove captured piece
            switch (pCaptured) {
                case PAWN:
                    if (isEnPassant) break;
                    if (game.whiteToMove) {
                        clear_bit(BPawn, to);
                        zobristHash ^= Zobrist::getBlackPieceHash(PAWN, to);
                    } else {
                        clear_bit(WPawn, to);
                        zobristHash ^= Zobrist::getWhitePieceHash(PAWN, to);
                    }
                    break;
                case ROOK:
                    if (game.whiteToMove) {
                        clear_bit(BRook, to);
                        zobristHash ^= Zobrist::getBlackPieceHash(ROOK, to);
                        if (to == H8 && blackCanCastleKingside) {
                            blackCanCastleKingside = false;
                            zobristHash ^= Zobrist::getBlackCastleKingside();
                        } else if (to == A8 && blackCanCastleQueenside) {
                            blackCanCastleQueenside = false;
                            zobristHash ^= Zobrist::getBlackCastleQueenside();
                        }
                    } else {
                        clear_bit(WRook, to);
                        zobristHash ^= Zobrist::getWhitePieceHash(ROOK, to);
                        if (to == H1) {
                            whiteCanCastleKingside = false;
                            zobristHash ^= Zobrist::getWhiteCastleKingside();
                        } else if (to == A1) {
                            whiteCanCastleQueenside = false;
                            zobristHash ^= Zobrist::getWhiteCastleQueenside();
                        }
                    }
                    break;
                case KNIGHT:
                    if (game.whiteToMove) {
                        clear_bit(BKnight, to);
                        zobristHash ^= Zobrist::getBlackPieceHash(KNIGHT, to);
                    } else {
                        clear_bit(WKnight, to);
                        zobristHash ^= Zobrist::getWhitePieceHash(KNIGHT, to);
                    }
                    break;
                case BISHOP:
                    if (game.whiteToMove) {
                        clear_bit(BBishop, to);
                        zobristHash ^= Zobrist::getBlackPieceHash(BISHOP, to);
                    } else {
                        clear_bit(WBishop, to);
                        zobristHash ^= Zobrist::getWhitePieceHash(BISHOP, to);
                    }
                    break;
                case QUEEN:
                    if (game.whiteToMove) {
                        clear_bit(BQueen, to);
                        zobristHash ^= Zobrist::getBlackPieceHash(QUEEN, to);
                    } else {
                        clear_bit(WQueen, to);
                        zobristHash ^= Zobrist::getWhitePieceHash(QUEEN, to);
                    }
                    break;
            }
        }
        // Move piece
        switch (pMoved) {
            case PAWN:
                if (pPromoted != NO_PIECE) {
                    switch (pPromoted) {
                        case ROOK:
                            if (game.whiteToMove) {
                                clear_bit(WPawn, from);
                                set_bit(WRook, to);
                                zobristHash ^= Zobrist::getWhitePieceHash(PAWN, from);
                                zobristHash ^= Zobrist::getWhitePieceHash(ROOK, to);
                            } else {
                                clear_bit(BPawn, from);
                                set_bit(BRook, to);
                                zobristHash ^= Zobrist::getBlackPieceHash(PAWN, from);
                                zobristHash ^= Zobrist::getBlackPieceHash(ROOK, to);
                            }
                            break;
                        case KNIGHT:
                            if (game.whiteToMove) {
                                clear_bit(WPawn, from);
                                set_bit(WKnight, to);
                                zobristHash ^= Zobrist::getWhitePieceHash(PAWN, from);
                                zobristHash ^= Zobrist::getWhitePieceHash(KNIGHT, to);
                            } else {
                                clear_bit(BPawn, from);
                                set_bit(BKnight, to);
                                zobristHash ^= Zobrist::getBlackPieceHash(PAWN, from);
                                zobristHash ^= Zobrist::getBlackPieceHash(KNIGHT, to);
                            }
                            break;
                        case BISHOP:
                            if (game.whiteToMove) {
                                clear_bit(WPawn, from);
                                set_bit(WBishop, to);
                                zobristHash ^= Zobrist::getWhitePieceHash(PAWN, from);
                                zobristHash ^= Zobrist::getWhitePieceHash(BISHOP, to);
                            } else {
                                clear_bit(BPawn, from);
                                set_bit(BBishop, to);
                                zobristHash ^= Zobrist::getBlackPieceHash(PAWN, from);
                                zobristHash ^= Zobrist::getBlackPieceHash(BISHOP, to);
                            }
                            break;
                        case QUEEN:
                            if (game.whiteToMove) {
                                clear_bit(WPawn, from);
                                set_bit(WQueen, to);
                                zobristHash ^= Zobrist::getWhitePieceHash(PAWN, from);
                                zobristHash ^= Zobrist::getWhitePieceHash(QUEEN, to);
                            } else {
                                clear_bit(BPawn, from);
                                set_bit(BQueen, to);
                                zobristHash ^= Zobrist::getBlackPieceHash(PAWN, from);
                                zobristHash ^= Zobrist::getBlackPieceHash(QUEEN, to);
                            }
                            break;
                    }
                } else {
                    if (game.whiteToMove) {
                        clear_bit(WPawn, from);
                        set_bit(WPawn, to);
                        zobristHash ^= Zobrist::getWhitePieceHash(PAWN, from);
                        zobristHash ^= Zobrist::getWhitePieceHash(PAWN, to);
                    } else {
                        clear_bit(BPawn, from);
                        set_bit(BPawn, to);
                        zobristHash ^= Zobrist::getBlackPieceHash(PAWN, from);
                        zobristHash ^= Zobrist::getBlackPieceHash(PAWN, to);
                    }
                }
                break;
            case ROOK:
                if (game.whiteToMove) {
                    clear_bit(WRook, from);
                    set_bit(WRook, to);
                    zobristHash ^= Zobrist::getWhitePieceHash(ROOK, from);
                    zobristHash ^= Zobrist::getWhitePieceHash(ROOK, to);
                } else {
                    clear_bit(BRook, from);
                    set_bit(BRook, to);
                    zobristHash ^= Zobrist::getBlackPieceHash(ROOK, from);
                    zobristHash ^= Zobrist::getBlackPieceHash(ROOK, to);
                }
                break;
            case KNIGHT:
                if (game.whiteToMove) {
                    clear_bit(WKnight, from);
                    set_bit(WKnight, to);
                    zobristHash ^= Zobrist::getWhitePieceHash(KNIGHT, from);
                    zobristHash ^= Zobrist::getWhitePieceHash(KNIGHT, to);
                } else {
                    clear_bit(BKnight, from);
                    set_bit(BKnight, to);
                    zobristHash ^= Zobrist::getBlackPieceHash(KNIGHT, from);
                    zobristHash ^= Zobrist::getBlackPieceHash(KNIGHT, to);
                }
                break;
            case BISHOP:
                if (game.whiteToMove) {
                    clear_bit(WBishop, from);
                    set_bit(WBishop, to);
                    zobristHash ^= Zobrist::getWhitePieceHash(BISHOP, from);
                    zobristHash ^= Zobrist::getWhitePieceHash(BISHOP, to);
                } else {
                    clear_bit(BBishop, from);
                    set_bit(BBishop, to);
                    zobristHash ^= Zobrist::getBlackPieceHash(BISHOP, from);
                    zobristHash ^= Zobrist::getBlackPieceHash(BISHOP, to);
                }
                break;
            case QUEEN:
                if (game.whiteToMove) {
                    clear_bit(WQueen, from);
                    set_bit(WQueen, to);
                    zobristHash ^= Zobrist::getWhitePieceHash(QUEEN, from);
                    zobristHash ^= Zobrist::getWhitePieceHash(QUEEN, to);
                } else {
                    clear_bit(BQueen, from);
                    set_bit(BQueen, to);
                    zobristHash ^= Zobrist::getBlackPieceHash(QUEEN, from);
                    zobristHash ^= Zobrist::getBlackPieceHash(QUEEN, to);
                }
                break;
            case KING:
                if (game.whiteToMove) {
                    clear_bit(WKing, from);
                    set_bit(WKing, to);
                    zobristHash ^= Zobrist::getWhitePieceHash(KING, from);
                    zobristHash ^= Zobrist::getWhitePieceHash(KING, to);
                } else {
                    clear_bit(BKing, from);
                    set_bit(BKing, to);
                    zobristHash ^= Zobrist::getBlackPieceHash(KING, from);
                    zobristHash ^= Zobrist::getBlackPieceHash(KING, to);
                }
                if (to - from == 2) {
                    if (game.whiteToMove) {
                        clear_bit(WRook, H1);
                        set_bit(WRook, F1);
                        zobristHash ^= Zobrist::getWhitePieceHash(ROOK, H1);
                        zobristHash ^= Zobrist::getWhitePieceHash(ROOK, F1);
                    } else {
                        clear_bit(BRook, H8);
                        set_bit(BRook, F8);
                        zobristHash ^= Zobrist::getBlackPieceHash(ROOK, H8);
                        zobristHash ^= Zobrist::getBlackPieceHash(ROOK, F8);
                    }
                } else if (from - to == 2) {
                    if (game.whiteToMove) {
                        clear_bit(WRook, A1);
                        set_bit(WRook, D1);
                        zobristHash ^= Zobrist::getWhitePieceHash(ROOK, A1);
                        zobristHash ^= Zobrist::getWhitePieceHash(ROOK, D1);
                    } else {
                        clear_bit(BRook, A8);
                        set_bit(BRook, D8);
                        zobristHash ^= Zobrist::getBlackPieceHash(ROOK, A8);
                        zobristHash ^= Zobrist::getBlackPieceHash(ROOK, D8);
                    }
                }
                break;
        }
        return Game::Game(Board(WPawn, WRook, WKnight, WBishop, WQueen, WKing, BPawn, BRook, BKnight, BBishop, BQueen, BKing),
            whiteToMove, whiteCanCastleKingside, whiteCanCastleQueenside, blackCanCastleKingside, blackCanCastleQueenside,
            enPassantSquare, halfMoveClock, fullMoveNumber, zobristHash, lastPositions);
    }
}

// Parses a move written as <from><to> e.g e2e4
// For promotions, add the piece to promote to at the end e.g e7e8=Q
u32 getMoveFromString(const Game::Game &g, string move) {
    if (move.length() < 4) {
        return 0;
    }
    if (move[0] < 'a' || move[0] > 'h' || move[1] < '1' || move[1] > '8' || move[2] < 'a' || move[2] > 'h' || move[3] < '1' || move[3] > '8') {
        return 0;
    }
    u16 from = fromAlgebraic(move.substr(0, 2));
    u16 to = fromAlgebraic(move.substr(2, 2));
    u16 pieceMoved = abs(getPieceAt(g, from));
    u16 pieceCaptured = abs(getPieceAt(g, to));
    if (pieceMoved == PAWN && ((to >= A8) || (to <= H1))) {
        if (move.length() < 5) {
            return 0;
        }
        string piecePromotedS = move.substr(5, 1);
        int piecePromoted = NO_PIECE;
        switch (piecePromotedS[0]) {
            case 'Q':
                piecePromoted = QUEEN;
                break;
            case 'R':
                piecePromoted = ROOK;
                break;
            case 'N':
                piecePromoted = KNIGHT;
                break;
            case 'B':
                piecePromoted = BISHOP;
                break;
        }
        return Move::Move(from, to, pieceMoved, pieceCaptured, piecePromoted, false);
    } else if (pieceMoved == PAWN && to == g.enPassantSquare) {
        return Move::Move(from, to, pieceMoved, pieceCaptured, NO_PIECE, true);
    } else {
        return Move::Move(from, to, pieceMoved, pieceCaptured, NO_PIECE, false);
    }
}
