#pragma once
#include "board.cpp"
#include "utils.cpp"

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
}

struct UnmakeInfo {
    bool whiteCanCastleKingside;
    bool whiteCanCastleQueenside;
    bool blackCanCastleKingside;
    bool blackCanCastleQueenside;
    u16 enPassantSquare;
    u16 halfMoveClock;
    u64 zobristHash;
};

class Game {
    private:
    public:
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
        vector<u64> history; // Zobrist hash of previous positions

        Game(const Board &board, bool whiteToMove, bool whiteCanCastleKingside, bool whiteCanCastleQueenside,
            bool blackCanCastleKingside, bool blackCanCastleQueenside, u16 enPassantSquare, u16 halfMoveClock,
            u16 fullMoveNumber, u64 zobristHash = 0, vector<u64> history = vector<u64>()) :
            board(board), whiteToMove(whiteToMove), whiteCanCastleKingside(whiteCanCastleKingside), whiteCanCastleQueenside(whiteCanCastleQueenside),
            blackCanCastleKingside(blackCanCastleKingside), blackCanCastleQueenside(blackCanCastleQueenside), enPassantSquare(enPassantSquare),
            halfMoveClock(halfMoveClock), fullMoveNumber(fullMoveNumber), zobristHash(zobristHash), history(history)
        {
            if (zobristHash == 0) {
                initZobrist();
            }
        }

        Game(const Game &other) :
            board(other.board), whiteToMove(other.whiteToMove), whiteCanCastleKingside(other.whiteCanCastleKingside), whiteCanCastleQueenside(other.whiteCanCastleQueenside),
            blackCanCastleKingside(other.blackCanCastleKingside), blackCanCastleQueenside(other.blackCanCastleQueenside), enPassantSquare(other.enPassantSquare),
            halfMoveClock(other.halfMoveClock), fullMoveNumber(other.fullMoveNumber), zobristHash(other.zobristHash), history(other.history)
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
                history = other.history;
            }
            return *this;
        }

        void initZobrist() {
            zobristHash = 0;
            for (int i = 0; i < 64; i++) {
                int piece = getPieceAt(i);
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

        // From FEN string
        static Game fromFEN(string fen) {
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
            return g;
        }

        string getFEN() const {
            string fen = "";
            int emptySquares = 0;
            for (int rank = 7; rank >= 0; rank--) {
                for (int file = 0; file < 8; file++) {
                    int square = rank * 8 + file;
                    int piece = getPieceAt(square);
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
            fen += whiteToMove ? " w " : " b ";
            if (whiteCanCastleKingside) fen += "K";
            if (whiteCanCastleQueenside) fen += "Q";
            if (blackCanCastleKingside) fen += "k";
            if (blackCanCastleQueenside) fen += "q";
            if (!whiteCanCastleKingside && !whiteCanCastleQueenside && !blackCanCastleKingside && !blackCanCastleQueenside) fen += "-";
            fen += " ";
            if (enPassantSquare != NO_SQUARE) fen += toAlgebraic(enPassantSquare);
            else fen += "-";
            fen += " ";
            fen += to_string(halfMoveClock);
            fen += " ";
            fen += to_string(fullMoveNumber);
            return fen;
        }

        int getPieceAt(const u16 &square) const {
            return board.getPieceAt(square);
        }

        // Parses a move written as <from><to> e.g e2e4
        // For promotions, add the piece to promote to at the end e.g e7e8q
        u32 getMoveFromString(string move) const {
            if (move.length() < 4) {
                return 0;
            }
            if (move[0] < 'a' || move[0] > 'h' || move[1] < '1' || move[1] > '8' || move[2] < 'a' || move[2] > 'h' || move[3] < '1' || move[3] > '8') {
                return 0;
            }
            u16 from = fromAlgebraic(move.substr(0, 2));
            u16 to = fromAlgebraic(move.substr(2, 2));
            u16 pieceMoved = abs(getPieceAt(from));
            u16 pieceCaptured = abs(getPieceAt(to));
            if (pieceMoved == PAWN && ((to >= A8) || (to <= H1))) {
                if (move.length() < 5) {
                    return 0;
                }
                char piecePromotedC = move[4];
                int piecePromoted = NO_PIECE;
                switch (piecePromotedC) {
                    case 'q':
                        piecePromoted = QUEEN;
                        break;
                    case 'r':
                        piecePromoted = ROOK;
                        break;
                    case 'n':
                        piecePromoted = KNIGHT;
                        break;
                    case 'b':
                        piecePromoted = BISHOP;
                        break;
                }
                return Move::Move(from, to, pieceMoved, pieceCaptured, piecePromoted, false);
            } else if (pieceMoved == PAWN && to == enPassantSquare) {
                return Move::Move(from, to, pieceMoved, pieceCaptured, NO_PIECE, true);
            } else {
                return Move::Move(from, to, pieceMoved, pieceCaptured, NO_PIECE, false);
            }
        }

        UnmakeInfo makeMove(const u32 &move) {
            UnmakeInfo unmakeInfo = {
                whiteCanCastleKingside,
                whiteCanCastleQueenside,
                blackCanCastleKingside,
                blackCanCastleQueenside,
                enPassantSquare,
                halfMoveClock,
                zobristHash
            };

            u16 from = Move::from(move);
            u16 to = Move::to(move);
            u16 pMoved = Move::pieceMoved(move);
            u16 pCaptured = Move::pieceCaptured(move);
            u16 pPromoted = Move::promotedTo(move);
            bool isEnPassant = Move::isEnPassant(move);

            history.push_back(zobristHash);
            if (enPassantSquare != NO_SQUARE) {
                zobristHash ^= Zobrist::getEnPassantFile(enPassantSquare % 8);
            }

            fullMoveNumber = whiteToMove ? fullMoveNumber : fullMoveNumber + 1;
            enPassantSquare = NO_SQUARE;
            halfMoveClock = halfMoveClock + 1;

            if (isEnPassant) {
                halfMoveClock = 0;
                if (whiteToMove) {
                    clear_bit(board.BPawn, (to - 8));
                    zobristHash ^= Zobrist::getBlackPieceHash(PAWN, (to - 8));
                } else {
                    clear_bit(board.WPawn, (to + 8));
                    zobristHash ^= Zobrist::getWhitePieceHash(PAWN, (to + 8));
                }
            }
            if (pMoved == KING) {
                if (whiteToMove) {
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
                if (whiteToMove) {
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
                // Remove captured piece
                switch (pCaptured) {
                    case PAWN:
                        if (isEnPassant) break;
                        if (whiteToMove) {
                            clear_bit(board.BPawn, to);
                            zobristHash ^= Zobrist::getBlackPieceHash(PAWN, to);
                        } else {
                            clear_bit(board.WPawn, to);
                            zobristHash ^= Zobrist::getWhitePieceHash(PAWN, to);
                        }
                        break;
                    case ROOK:
                        if (whiteToMove) {
                            clear_bit(board.BRook, to);
                            zobristHash ^= Zobrist::getBlackPieceHash(ROOK, to);
                            if (to == H8 && blackCanCastleKingside) {
                                blackCanCastleKingside = false;
                                zobristHash ^= Zobrist::getBlackCastleKingside();
                            } else if (to == A8 && blackCanCastleQueenside) {
                                blackCanCastleQueenside = false;
                                zobristHash ^= Zobrist::getBlackCastleQueenside();
                            }
                        } else {
                            clear_bit(board.WRook, to);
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
                        if (whiteToMove) {
                            clear_bit(board.BKnight, to);
                            zobristHash ^= Zobrist::getBlackPieceHash(KNIGHT, to);
                        } else {
                            clear_bit(board.WKnight, to);
                            zobristHash ^= Zobrist::getWhitePieceHash(KNIGHT, to);
                        }
                        break;
                    case BISHOP:
                        if (whiteToMove) {
                            clear_bit(board.BBishop, to);
                            zobristHash ^= Zobrist::getBlackPieceHash(BISHOP, to);
                        } else {
                            clear_bit(board.WBishop, to);
                            zobristHash ^= Zobrist::getWhitePieceHash(BISHOP, to);
                        }
                        break;
                    case QUEEN:
                        if (whiteToMove) {
                            clear_bit(board.BQueen, to);
                            zobristHash ^= Zobrist::getBlackPieceHash(QUEEN, to);
                        } else {
                            clear_bit(board.WQueen, to);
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
                                if (whiteToMove) {
                                    clear_bit(board.WPawn, from);
                                    set_bit(board.WRook, to);
                                    zobristHash ^= Zobrist::getWhitePieceHash(PAWN, from);
                                    zobristHash ^= Zobrist::getWhitePieceHash(ROOK, to);
                                } else {
                                    clear_bit(board.BPawn, from);
                                    set_bit(board.BRook, to);
                                    zobristHash ^= Zobrist::getBlackPieceHash(PAWN, from);
                                    zobristHash ^= Zobrist::getBlackPieceHash(ROOK, to);
                                }
                                break;
                            case KNIGHT:
                                if (whiteToMove) {
                                    clear_bit(board.WPawn, from);
                                    set_bit(board.WKnight, to);
                                    zobristHash ^= Zobrist::getWhitePieceHash(PAWN, from);
                                    zobristHash ^= Zobrist::getWhitePieceHash(KNIGHT, to);
                                } else {
                                    clear_bit(board.BPawn, from);
                                    set_bit(board.BKnight, to);
                                    zobristHash ^= Zobrist::getBlackPieceHash(PAWN, from);
                                    zobristHash ^= Zobrist::getBlackPieceHash(KNIGHT, to);
                                }
                                break;
                            case BISHOP:
                                if (whiteToMove) {
                                    clear_bit(board.WPawn, from);
                                    set_bit(board.WBishop, to);
                                    zobristHash ^= Zobrist::getWhitePieceHash(PAWN, from);
                                    zobristHash ^= Zobrist::getWhitePieceHash(BISHOP, to);
                                } else {
                                    clear_bit(board.BPawn, from);
                                    set_bit(board.BBishop, to);
                                    zobristHash ^= Zobrist::getBlackPieceHash(PAWN, from);
                                    zobristHash ^= Zobrist::getBlackPieceHash(BISHOP, to);
                                }
                                break;
                            case QUEEN:
                                if (whiteToMove) {
                                    clear_bit(board.WPawn, from);
                                    set_bit(board.WQueen, to);
                                    zobristHash ^= Zobrist::getWhitePieceHash(PAWN, from);
                                    zobristHash ^= Zobrist::getWhitePieceHash(QUEEN, to);
                                } else {
                                    clear_bit(board.BPawn, from);
                                    set_bit(board.BQueen, to);
                                    zobristHash ^= Zobrist::getBlackPieceHash(PAWN, from);
                                    zobristHash ^= Zobrist::getBlackPieceHash(QUEEN, to);
                                }
                                break;
                        }
                    } else {
                        if (whiteToMove) {
                            clear_bit(board.WPawn, from);
                            set_bit(board.WPawn, to);
                            zobristHash ^= Zobrist::getWhitePieceHash(PAWN, from);
                            zobristHash ^= Zobrist::getWhitePieceHash(PAWN, to);
                        } else {
                            clear_bit(board.BPawn, from);
                            set_bit(board.BPawn, to);
                            zobristHash ^= Zobrist::getBlackPieceHash(PAWN, from);
                            zobristHash ^= Zobrist::getBlackPieceHash(PAWN, to);
                        }
                    }
                    break;
                case ROOK:
                    if (whiteToMove) {
                        clear_bit(board.WRook, from);
                        set_bit(board.WRook, to);
                        zobristHash ^= Zobrist::getWhitePieceHash(ROOK, from);
                        zobristHash ^= Zobrist::getWhitePieceHash(ROOK, to);
                    } else {
                        clear_bit(board.BRook, from);
                        set_bit(board.BRook, to);
                        zobristHash ^= Zobrist::getBlackPieceHash(ROOK, from);
                        zobristHash ^= Zobrist::getBlackPieceHash(ROOK, to);
                    }
                    break;
                case KNIGHT:
                    if (whiteToMove) {
                        clear_bit(board.WKnight, from);
                        set_bit(board.WKnight, to);
                        zobristHash ^= Zobrist::getWhitePieceHash(KNIGHT, from);
                        zobristHash ^= Zobrist::getWhitePieceHash(KNIGHT, to);
                    } else {
                        clear_bit(board.BKnight, from);
                        set_bit(board.BKnight, to);
                        zobristHash ^= Zobrist::getBlackPieceHash(KNIGHT, from);
                        zobristHash ^= Zobrist::getBlackPieceHash(KNIGHT, to);
                    }
                    break;
                case BISHOP:
                    if (whiteToMove) {
                        clear_bit(board.WBishop, from);
                        set_bit(board.WBishop, to);
                        zobristHash ^= Zobrist::getWhitePieceHash(BISHOP, from);
                        zobristHash ^= Zobrist::getWhitePieceHash(BISHOP, to);
                    } else {
                        clear_bit(board.BBishop, from);
                        set_bit(board.BBishop, to);
                        zobristHash ^= Zobrist::getBlackPieceHash(BISHOP, from);
                        zobristHash ^= Zobrist::getBlackPieceHash(BISHOP, to);
                    }
                    break;
                case QUEEN:
                    if (whiteToMove) {
                        clear_bit(board.WQueen, from);
                        set_bit(board.WQueen, to);
                        zobristHash ^= Zobrist::getWhitePieceHash(QUEEN, from);
                        zobristHash ^= Zobrist::getWhitePieceHash(QUEEN, to);
                    } else {
                        clear_bit(board.BQueen, from);
                        set_bit(board.BQueen, to);
                        zobristHash ^= Zobrist::getBlackPieceHash(QUEEN, from);
                        zobristHash ^= Zobrist::getBlackPieceHash(QUEEN, to);
                    }
                    break;
                case KING:
                    if (whiteToMove) {
                        clear_bit(board.WKing, from);
                        set_bit(board.WKing, to);
                        zobristHash ^= Zobrist::getWhitePieceHash(KING, from);
                        zobristHash ^= Zobrist::getWhitePieceHash(KING, to);
                    } else {
                        clear_bit(board.BKing, from);
                        set_bit(board.BKing, to);
                        zobristHash ^= Zobrist::getBlackPieceHash(KING, from);
                        zobristHash ^= Zobrist::getBlackPieceHash(KING, to);
                    }
                    if (to - from == 2) {
                        if (whiteToMove) {
                            clear_bit(board.WRook, H1);
                            set_bit(board.WRook, F1);
                            zobristHash ^= Zobrist::getWhitePieceHash(ROOK, H1);
                            zobristHash ^= Zobrist::getWhitePieceHash(ROOK, F1);
                        } else {
                            clear_bit(board.BRook, H8);
                            set_bit(board.BRook, F8);
                            zobristHash ^= Zobrist::getBlackPieceHash(ROOK, H8);
                            zobristHash ^= Zobrist::getBlackPieceHash(ROOK, F8);
                        }
                    } else if (from - to == 2) {
                        if (whiteToMove) {
                            clear_bit(board.WRook, A1);
                            set_bit(board.WRook, D1);
                            zobristHash ^= Zobrist::getWhitePieceHash(ROOK, A1);
                            zobristHash ^= Zobrist::getWhitePieceHash(ROOK, D1);
                        } else {
                            clear_bit(board.BRook, A8);
                            set_bit(board.BRook, D8);
                            zobristHash ^= Zobrist::getBlackPieceHash(ROOK, A8);
                            zobristHash ^= Zobrist::getBlackPieceHash(ROOK, D8);
                        }
                    }
                    break;
            }
            whiteToMove = !whiteToMove;
            zobristHash ^= Zobrist::getBlackTurn();
            board.resetCombined();
            return unmakeInfo;
        }

        void unmakeMove(const u32 &move, const UnmakeInfo &info) {
            u16 from = Move::from(move);
            u16 to = Move::to(move);
            u16 pMoved = Move::pieceMoved(move);
            u16 pCaptured = Move::pieceCaptured(move);
            u16 pPromoted = Move::promotedTo(move);
            bool isEnPassant = Move::isEnPassant(move);

            history.pop_back();
            whiteToMove = !whiteToMove;
            fullMoveNumber = whiteToMove ? fullMoveNumber : fullMoveNumber - 1;
            zobristHash = info.zobristHash;
            halfMoveClock = info.halfMoveClock;
            whiteCanCastleKingside = info.whiteCanCastleKingside;
            whiteCanCastleQueenside = info.whiteCanCastleQueenside;
            blackCanCastleKingside = info.blackCanCastleKingside;
            blackCanCastleQueenside = info.blackCanCastleQueenside;
            enPassantSquare = info.enPassantSquare;

            if (isEnPassant) {
                if (whiteToMove) {
                    set_bit(board.BPawn, (to - 8));
                } else {
                    set_bit(board.WPawn, (to + 8));
                }
            }
            if (pCaptured != NO_PIECE) {
                switch (pCaptured) {
                    case PAWN:
                        if (isEnPassant) break;
                        if (whiteToMove) {
                            set_bit(board.BPawn, to);
                        } else {
                            set_bit(board.WPawn, to);
                        }
                        break;
                    case ROOK:
                        if (whiteToMove) {
                            set_bit(board.BRook, to);
                        } else {
                            set_bit(board.WRook, to);
                        }
                        break;
                    case KNIGHT:
                        if (whiteToMove) {
                            set_bit(board.BKnight, to);
                        } else {
                            set_bit(board.WKnight, to);
                        }
                        break;
                    case BISHOP:
                        if (whiteToMove) {
                            set_bit(board.BBishop, to);
                        } else {
                            set_bit(board.WBishop, to);
                        }
                        break;
                    case QUEEN:
                        if (whiteToMove) {
                            set_bit(board.BQueen, to);
                        } else {
                            set_bit(board.WQueen, to);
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
                                if (whiteToMove) {
                                    set_bit(board.WPawn, from);
                                    clear_bit(board.WRook, to);
                                } else {
                                    set_bit(board.BPawn, from);
                                    clear_bit(board.BRook, to);
                                }
                                break;
                            case KNIGHT:
                                if (whiteToMove) {
                                    set_bit(board.WPawn, from);
                                    clear_bit(board.WKnight, to);
                                } else {
                                    set_bit(board.BPawn, from);
                                    clear_bit(board.BKnight, to);
                                }
                                break;
                            case BISHOP:
                                if (whiteToMove) {
                                    set_bit(board.WPawn, from);
                                    clear_bit(board.WBishop, to);
                                } else {
                                    set_bit(board.BPawn, from);
                                    clear_bit(board.BBishop, to);
                                }
                                break;
                            case QUEEN:
                                if (whiteToMove) {
                                    set_bit(board.WPawn, from);
                                    clear_bit(board.WQueen, to);
                                } else {
                                    set_bit(board.BPawn, from);
                                    clear_bit(board.BQueen, to);
                                }
                                break;
                        }
                    } else {
                        if (whiteToMove) {
                            set_bit(board.WPawn, from);
                            clear_bit(board.WPawn, to);
                        } else {
                            set_bit(board.BPawn, from);
                            clear_bit(board.BPawn, to);
                        }
                    }
                    break;
                case ROOK:
                    if (whiteToMove) {
                        set_bit(board.WRook, from);
                        clear_bit(board.WRook, to);
                    } else {
                        set_bit(board.BRook, from);
                        clear_bit(board.BRook, to);
                    }
                    break;
                case KNIGHT:
                    if (whiteToMove) {
                        set_bit(board.WKnight, from);
                        clear_bit(board.WKnight, to);
                    } else {
                        set_bit(board.BKnight, from);
                        clear_bit(board.BKnight, to);
                    }
                    break;
                case BISHOP:
                    if (whiteToMove) {
                        set_bit(board.WBishop, from);
                        clear_bit(board.WBishop, to);
                    } else {
                        set_bit(board.BBishop, from);
                        clear_bit(board.BBishop, to);
                    }
                    break;
                case QUEEN:
                    if (whiteToMove) {
                        set_bit(board.WQueen, from);
                        clear_bit(board.WQueen, to);
                    } else {
                        set_bit(board.BQueen, from);
                        clear_bit(board.BQueen, to);
                    }
                    break;
                case KING:
                    if (whiteToMove) {
                        set_bit(board.WKing, from);
                        clear_bit(board.WKing, to);
                    } else {
                        set_bit(board.BKing, from);
                        clear_bit(board.BKing, to);
                    }
                    if (to - from == 2) {
                        if (whiteToMove) {
                            set_bit(board.WRook, H1);
                            clear_bit(board.WRook, F1);
                        } else {
                            set_bit(board.BRook, H8);
                            clear_bit(board.BRook, F8);
                        }
                    } else if (from - to == 2) {
                        if (whiteToMove) {
                            set_bit(board.WRook, A1);
                            clear_bit(board.WRook, D1);
                        } else {
                            set_bit(board.BRook, A8);
                            clear_bit(board.BRook, D8);
                        }
                    }
                    break;
            }
            board.resetCombined();
        }

        UnmakeInfo makeNullMove() {
            UnmakeInfo unmakeInfo = {
                whiteCanCastleKingside,
                whiteCanCastleQueenside,
                blackCanCastleKingside,
                blackCanCastleQueenside,
                enPassantSquare,
                halfMoveClock,
                zobristHash
            };

            history.push_back(zobristHash);
            if (enPassantSquare != NO_SQUARE) {
                zobristHash ^= Zobrist::getEnPassantFile(enPassantSquare % 8);
            }

            fullMoveNumber = whiteToMove ? fullMoveNumber : fullMoveNumber + 1;
            enPassantSquare = NO_SQUARE;
            halfMoveClock = halfMoveClock + 1;
            whiteToMove = !whiteToMove;
            zobristHash ^= Zobrist::getBlackTurn();
            return unmakeInfo;
        }

        void unmakeNullMove(const UnmakeInfo &info) {
            history.pop_back();
            whiteToMove = !whiteToMove;
            fullMoveNumber = whiteToMove ? fullMoveNumber : fullMoveNumber - 1;
            zobristHash = info.zobristHash;
            enPassantSquare = info.enPassantSquare;
            halfMoveClock = info.halfMoveClock;
        }
};
