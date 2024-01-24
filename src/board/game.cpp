#pragma once
#include "board.cpp"
#include "../movegeneration/utils.cpp"
#include "../utils/utils.cpp"

namespace Move {
    inline u32 Move(const u16 from, const u16 to, const int pieceMoved, const int pieceCaptured, const int promotedTo, const bool isEnPassant, const bool isCheck, const bool isEvasion) {
        return (from) | (to << 6) | (pieceMoved << 12) | (pieceCaptured << 16) | (promotedTo << 20) | (isEnPassant << 24) | (isCheck << 25) | (isEvasion << 26);
    }

    inline u16 to(const u32 &move) {
        return (move >> 6) & 0x3F;
    }

    inline u16 from(const u32 &move) {
        return move & 0x3F;
    }

    inline int pieceMoved(const u32 &move) {
        return (move >> 12) & 0xF;
    }

    inline int pieceCaptured(const u32 &move) {
        return (move >> 16) & 0xF;
    }

    inline int promotedTo(const u32 &move) {
        return (move >> 20) & 0xF;
    }

    inline bool isEnPassant(const u32 &move) {
        return get_bit(move, 24);
    }

    inline bool isCheck(const u32 &move) {
        return get_bit(move, 25);
    }

    inline bool isEvasion(const u32 &move) {
        return get_bit(move, 26);
    }

    inline bool isQuiet(const u32 &move) {
        return (move >> 16) == 0;
    }

    inline void setCheck(u32 &move) {
        move |= (1 << 25);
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

const int pawnPhase = 0;
const int knightPhase = 1;
const int bishopPhase = 1;
const int rookPhase = 2;
const int queenPhase = 4;
const int totalPhase = pawnPhase * 16 + knightPhase * 4 + bishopPhase * 4 + rookPhase * 4 + queenPhase * 2;
const int piecePhaseScore[7] = {0, pawnPhase, knightPhase, bishopPhase, rookPhase, queenPhase, 0};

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
        bool isCheck;
        // for evaluation
        int piecePhase;
        int phase;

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
            initCheck();
            calcPhase();
        }

        Game(const Game &other) :
            board(other.board), whiteToMove(other.whiteToMove), whiteCanCastleKingside(other.whiteCanCastleKingside), whiteCanCastleQueenside(other.whiteCanCastleQueenside),
            blackCanCastleKingside(other.blackCanCastleKingside), blackCanCastleQueenside(other.blackCanCastleQueenside), enPassantSquare(other.enPassantSquare),
            halfMoveClock(other.halfMoveClock), fullMoveNumber(other.fullMoveNumber), zobristHash(other.zobristHash), history(other.history), isCheck(other.isCheck),
            piecePhase(other.piecePhase), phase(other.phase)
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
                isCheck = other.isCheck;
                piecePhase = other.piecePhase;
                phase = other.phase;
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

        bool isInCheckForce() const {
            if (whiteToMove) {
                return isInCheck(
                    false, board.BPawn, board.BKnight, board.BBishop, board.BRook,
                    board.BQueen, board.BKing, board.Occupied, board.WKing
                );
            } else {
                return isInCheck(
                    true, board.WPawn, board.WKnight, board.WBishop, board.WRook,
                    board.WQueen, board.WKing, board.Occupied, board.BKing
                );
            }
        }

        void initCheck() {
            isCheck = isInCheckForce();
        }

        void calcPhase() {
            piecePhase = totalPhase;
            // phase -= countSetBits(board.WPawn | board.BPawn) * pawnPhase;
            piecePhase -= countSetBits(board.WKnight | board.BKnight) * knightPhase;
            piecePhase -= countSetBits(board.WBishop | board.BBishop) * bishopPhase;
            piecePhase -= countSetBits(board.WRook | board.BRook) * rookPhase;
            piecePhase -= countSetBits(board.WQueen | board.BQueen) * queenPhase;
            phase = (piecePhase * 256 + (totalPhase / 2)) / totalPhase;
        }

        void subPhase(const int &capturedPiece) {
            if (capturedPiece == PAWN) return;
            piecePhase -= piecePhaseScore[capturedPiece];
            phase = (piecePhase * 256 + (totalPhase / 2)) / totalPhase;
        }

        void addPhase(const int &piece) {
            if (piece == PAWN) return;
            piecePhase += piecePhaseScore[piece];
            phase = (piecePhase * 256 + (totalPhase / 2)) / totalPhase;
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

        const int& getPieceAt(const u16 &square) const {
            return board.getPieceAt(square);
        }

        // Parses a move written as <from><to> e.g e2e4
        // For promotions, add the piece to promote to at the end e.g e7e8q
        u32 getMoveFromString(string move) {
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
            u32 mv;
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
                mv = Move::Move(from, to, pieceMoved, pieceCaptured, piecePromoted, false, false, isCheck);
            } else if (pieceMoved == PAWN && to == enPassantSquare) {
                mv = Move::Move(from, to, pieceMoved, pieceCaptured, NO_PIECE, true, false, isCheck);
            } else {
                mv = Move::Move(from, to, pieceMoved, pieceCaptured, NO_PIECE, false, false, isCheck);
            }
            auto ui = makeMove(mv);
            bool checks = isInCheckForce();
            unmakeMove(mv, ui);
            if (checks) {
                Move::setCheck(mv);
            }
            return mv;
        }

        // MOVE APPLICATION

        void moveSimple(const int &pieceMoved, const u16 &from, const u16 &to, const int &pieceCaptured) {
            board.getBitBoard(pieceMoved) ^= SQUARE_BB[from] | SQUARE_BB[to];
            if (whiteToMove) {
                zobristHash ^= Zobrist::getWhitePieceHash(pieceMoved, from);
                zobristHash ^= Zobrist::getWhitePieceHash(pieceMoved, to);
            } else {
                zobristHash ^= Zobrist::getBlackPieceHash(pieceMoved, from);
                zobristHash ^= Zobrist::getBlackPieceHash(pieceMoved, to);
            }
            if (pieceCaptured) {
                board.getBitBoard(pieceCaptured) ^= SQUARE_BB[to];
                if (pieceCaptured > 0) {
                    zobristHash ^= Zobrist::getWhitePieceHash(pieceCaptured, to);
                } else {
                    zobristHash ^= Zobrist::getBlackPieceHash(pieceCaptured, to);
                }
            }
            board.pieces[to] = pieceMoved;
            board.pieces[from] = NO_PIECE;
        }

        void movePromotion(const int &pieceMoved, const u16 &from, const u16 &to, const int &pieceCaptured, const int &piecePromoted) {
            board.getBitBoard(pieceMoved) ^= SQUARE_BB[from];
            board.getBitBoard(piecePromoted) ^= SQUARE_BB[to];
            if (whiteToMove) {
                zobristHash ^= Zobrist::getWhitePieceHash(PAWN, from);
                zobristHash ^= Zobrist::getWhitePieceHash(piecePromoted, to);
            } else {
                zobristHash ^= Zobrist::getBlackPieceHash(PAWN, from);
                zobristHash ^= Zobrist::getBlackPieceHash(pieceMoved, to);
            }
            if (pieceCaptured) {
                board.getBitBoard(pieceCaptured) ^= SQUARE_BB[to];
                if (pieceCaptured > 0) {
                    zobristHash ^= Zobrist::getWhitePieceHash(pieceCaptured, to);
                } else {
                    zobristHash ^= Zobrist::getBlackPieceHash(pieceCaptured, to);
                }
            }
            board.pieces[to] = piecePromoted;
            board.pieces[from] = NO_PIECE;
        }

        void moveEnPassant(const int &pieceMoved, const u16 &from, const u16 &to) {
            if (whiteToMove) {
                board.getBitBoard(BPAWN) ^= SQUARE_BB[to - 8];
                zobristHash ^= Zobrist::getBlackPieceHash(PAWN, to - 8);
                board.pieces[to - 8] = NO_PIECE;
            } else {
                board.getBitBoard(PAWN) ^= SQUARE_BB[to + 8];
                zobristHash ^= Zobrist::getWhitePieceHash(PAWN, to + 8);
                board.pieces[to + 8] = NO_PIECE;
            }
            moveSimple(pieceMoved, from, to, NO_PIECE);
        }

        void moveCastling(const u16 &from, const u16 &to) {
            if (from == E1) {
                if (to == G1) {
                    moveSimple(KING, E1, G1, NO_PIECE);
                    moveSimple(ROOK, H1, F1, NO_PIECE);
                } else {
                    moveSimple(KING, E1, C1, NO_PIECE);
                    moveSimple(ROOK, A1, D1, NO_PIECE);
                }
            } else {
                if (to == G8) {
                    moveSimple(BKING, E8, G8, NO_PIECE);
                    moveSimple(BROOK, H8, F8, NO_PIECE);
                } else {
                    moveSimple(BKING, E8, C8, NO_PIECE);
                    moveSimple(BROOK, A8, D8, NO_PIECE);
                }
            }
        }

        void updateCastlingRights(const int &pieceMoved, const int &pieceCaptured, const u16 &from, const u16 &to) {
            if (abs(pieceMoved) == KING) {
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
            } else if (abs(pieceMoved) == ROOK) {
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
            if (abs(pieceCaptured) == ROOK) {
                if (whiteToMove) {
                    if (to == H8 && blackCanCastleKingside) {
                        blackCanCastleKingside = false;
                        zobristHash ^= Zobrist::getBlackCastleKingside();
                    } else if (to == A8 && blackCanCastleQueenside) {
                        blackCanCastleQueenside = false;
                        zobristHash ^= Zobrist::getBlackCastleQueenside();
                    }
                } else {
                    if (to == H1 && whiteCanCastleKingside) {
                        whiteCanCastleKingside = false;
                        zobristHash ^= Zobrist::getWhiteCastleKingside();
                    } else if (to == A1 && whiteCanCastleQueenside) {
                        whiteCanCastleQueenside = false;
                        zobristHash ^= Zobrist::getWhiteCastleQueenside();
                    }
                }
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
            int pMoved = Move::pieceMoved(move);
            int pCaptured = Move::pieceCaptured(move);
            int pPromoted = Move::promotedTo(move);
            bool isEnPassant = Move::isEnPassant(move);

            if (whiteToMove) {
                pCaptured = -pCaptured;
            } else {
                pMoved = -pMoved;
                pPromoted = -pPromoted;
            }

            history.push_back(zobristHash);
            if (enPassantSquare != NO_SQUARE) {
                zobristHash ^= Zobrist::getEnPassantFile(enPassantSquare % 8);
            }

            isCheck = Move::isCheck(move);
            fullMoveNumber = whiteToMove ? fullMoveNumber : fullMoveNumber + 1;
            enPassantSquare = NO_SQUARE;
            halfMoveClock = (abs(pMoved) == PAWN || pCaptured != NO_PIECE) ? 0 : halfMoveClock + 1;

            updateCastlingRights(pMoved, pCaptured, from, to);

            if (abs(pMoved) == PAWN) {
                if (to - from == 16) {
                    enPassantSquare = from + 8;
                    zobristHash ^= Zobrist::getEnPassantFile(from % 8);
                } else if (from - to == 16) {
                    enPassantSquare = from - 8;
                    zobristHash ^= Zobrist::getEnPassantFile(from % 8);
                }
                if (isEnPassant) {
                    moveEnPassant(pMoved, from, to);
                } else if (pPromoted != NO_PIECE) {
                    movePromotion(pMoved, from, to, pCaptured, pPromoted);
                } else {
                    moveSimple(pMoved, from, to, pCaptured);
                }
            } else if (abs(pMoved) == KING) {
                if (abs(to - from) == 2) {
                    moveCastling(from, to);
                } else {
                    moveSimple(pMoved, from, to, pCaptured);
                }
            } else {
                moveSimple(pMoved, from, to, pCaptured);
            }
            
            whiteToMove = !whiteToMove;
            board.resetCombined();
            zobristHash ^= Zobrist::getBlackTurn();
            if (pPromoted != NO_PIECE) {
                calcPhase();
            } else if (pCaptured != NO_PIECE) {
                subPhase(pCaptured);
            }
            if (getFEN() == "r1bqkbnr/pppp1ppp/2n5/8/8/3B1N2/PPP3PP/RNB1pK1R w kq - 0 7") {
                cout << "----------------------------" << endl;
                cout << "from: " << from << endl;
                cout << "to: " << to << endl;
                cout << "pCap:" << pCaptured << endl;
                cout << "pProm:" << pPromoted << endl;
                cout << move << endl;
            }
            return unmakeInfo;
        }

        void unmakeMove(const u32 &move, const UnmakeInfo &info) {
            u16 from = Move::from(move);
            u16 to = Move::to(move);
            int pMoved = Move::pieceMoved(move);
            int pCaptured = Move::pieceCaptured(move);
            int pPromoted = Move::promotedTo(move);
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
            isCheck = Move::isEvasion(move);

            if (whiteToMove) {
                pCaptured = -pCaptured;
            } else {
                pMoved = -pMoved;
                pPromoted = -pPromoted;
            }

            if (isEnPassant) {
                if (whiteToMove) {
                    set_bit(board.BPawn, (to - 8));
                    board.pieces[to - 8] = BPAWN;
                } else {
                    set_bit(board.WPawn, (to + 8));
                    board.pieces[to + 8] = PAWN;
                }
            }
            if (pCaptured != NO_PIECE && !isEnPassant) {
                board.getBitBoard(pCaptured) ^= SQUARE_BB[to];
            }
            // Move piece
            if (pPromoted) {
                board.getBitBoard(pPromoted) ^= SQUARE_BB[to];
                board.getBitBoard(pMoved) ^= SQUARE_BB[from];
                board.pieces[from] = pMoved;
                board.pieces[to] = pCaptured;
            } else {
                board.getBitBoard(pMoved) ^= SQUARE_BB[from] | SQUARE_BB[to];
                board.pieces[from] = pMoved;
                board.pieces[to] = isEnPassant ? NO_PIECE : pCaptured;
                if (abs(pMoved) == KING && abs(to - from) == 2) {
                    if (to == G1) {
                        board.WRook ^= SQUARE_BB[H1] | SQUARE_BB[F1];
                        board.pieces[H1] = ROOK;
                        board.pieces[F1] = NO_PIECE;
                    } else if (to == C1) {
                        board.WRook ^= SQUARE_BB[A1] | SQUARE_BB[D1];
                        board.pieces[A1] = ROOK;
                        board.pieces[D1] = NO_PIECE;
                    } else if (to == G8) {
                        board.BRook ^= SQUARE_BB[H8] | SQUARE_BB[F8];
                        board.pieces[H8] = BROOK;
                        board.pieces[F8] = NO_PIECE;
                    } else if (to == C8) {
                        board.BRook ^= SQUARE_BB[A8] | SQUARE_BB[D8];
                        board.pieces[A8] = BROOK;
                        board.pieces[D8] = NO_PIECE;
                    }
                }
            }
            if (pPromoted != NO_PIECE) {
                calcPhase();
            } else if (pCaptured != NO_PIECE) {
                addPhase(pCaptured);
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

        // For SEE purposes
        void makeCapture(const int &from, const int &to, const int &pieceMoved, const int &pieceCaptured) {
            board.pieces[to] = pieceMoved;
            board.pieces[from] = NO_PIECE;
            board.getBitBoard(pieceMoved) ^= SQUARE_BB[from] | SQUARE_BB[to];
            board.getBitBoard(pieceCaptured) ^= SQUARE_BB[to];
            board.resetCombined();
        }

        void makeCaptureEp(const int &from, const int &to, const int &pieceMoved, const int &pieceCaptured) {
            bool whiteMoves = pieceMoved > 0;
            int epSquare = whiteMoves ? to - 8 : to + 8;
            board.pieces[to] = pieceMoved;
            board.pieces[from] = NO_PIECE;
            board.pieces[epSquare] = NO_PIECE;
            board.getBitBoard(pieceMoved) ^= SQUARE_BB[from] | SQUARE_BB[to];
            board.getBitBoard(pieceCaptured) ^= SQUARE_BB[epSquare];
            board.resetCombined();
        }

        void unmakeCapture(const int &from, const int &to, const int &pieceMoved, const int &pieceCaptured) {
            board.pieces[to] = pieceCaptured;
            board.pieces[from] = pieceMoved;
            board.getBitBoard(pieceMoved) ^= SQUARE_BB[from] | SQUARE_BB[to];
            board.getBitBoard(pieceCaptured) ^= SQUARE_BB[to];
            board.resetCombined();
        }

        void unmakeCaptureEp(const int &from, const int &to, const int &pieceMoved, const int &pieceCaptured) {
            bool whiteMoves = pieceMoved > 0;
            int epSquare = whiteMoves ? to - 8 : to + 8;
            board.pieces[epSquare] = pieceCaptured;
            board.pieces[to] = NO_PIECE;
            board.pieces[from] = pieceMoved;
            board.getBitBoard(pieceMoved) ^= SQUARE_BB[from] | SQUARE_BB[to];
            board.getBitBoard(pieceCaptured) ^= SQUARE_BB[epSquare];
            board.resetCombined();
        }

        void makeMoveSimple(const int &from, const int &to, const int &pieceMoved) {
            board.pieces[to] = pieceMoved;
            board.pieces[from] = NO_PIECE;
            board.getBitBoard(pieceMoved) ^= SQUARE_BB[from] | SQUARE_BB[to];
            board.resetCombined();
        }
};
