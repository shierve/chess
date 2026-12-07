# SCv10 Chess Engine

A UCI chess engine written from scratch in C++20. I started it to learn how chess engines work and to see how strong I could make one.

## Features

**Board and move generation**
- Bitboards with a piece array kept alongside them
- Slider attacks from [M42](https://github.com/syedfahad/M42) (MIT licence)
- Fully legal move generation using check and pin masks, including en passant edge cases
- Moves carry check and evasion flags, set when they are generated
- Zobrist hashing that is updated incrementally on make and unmake

**Search**
- Negamax with alpha-beta and iterative deepening
- Principal variation search and aspiration windows
- Transposition table with exact and bound entries
- Null-move pruning
- Futility and extended futility pruning
- Late move reductions
- Check, evasion and near-promotion extensions
- Quiescence search with SEE pruning and delta pruning
- Move ordering by TT move, SEE, killer moves and the history heuristic
- Repetition and 50-move rule detection, and insufficient-material draws
- Time management: about 1/25 of the remaining clock plus most of the increment, capped at 2.5 s per move

**Evaluation**
- Tapered middlegame/endgame scores with piece-square tables
- Mobility, passed pawns and king safety
- Mop-up evaluation for won endgames

## Building

You need a C++20 compiler. The Makefile uses `g++`; on macOS that is Apple clang.

```
make uci         # engine binary at bin/uci
make test        # build and run the test suite
make test-asan   # the tests under AddressSanitizer and UBSan
make benchmark   # run the EPD test suites in test/test-suites (takes a while)
make main        # scratch program in main.cpp
```

## Using it

`bin/uci` speaks UCI, so you can load it into any UCI GUI, such as Cute Chess, En Croissant or Arena. Here is a session by hand on an Apple M1:

```
$ ./bin/uci
uci
id name SCv10
id author Sergi Canal
uciok
isready
readyok
position startpos moves e2e4 e7e5
go movetime 1000
info depth 10 score cp 15 nodes 1233090 time 1000 nps 1233090
bestmove g1f3
position fen 4k2r/1R3R2/p3p1pp/4b3/1BnNr3/8/P1P5/5K2 w - - 1 1
go depth 6
info depth 2 score mate 4 nodes 9172 time 7 nps 1310285
bestmove f7e7
quit
```

These `go` options are supported:
- `wtime`, `btime`, `winc` and `binc` (`movestogo` is accepted but ignored)
- `movetime`
- `depth`
- `infinite`

The search runs on its own thread, so `stop` and `isready` are answered while the engine is thinking. Scores are given from the side to move's point of view, and mates are reported in moves, as UCI expects.

Without a time limit the engine searches for 2.5 seconds per move. It has no `setoption` options. The transposition table and evaluation cache have a fixed size of 2²⁵ entries each, which is about 1.3 GB of memory, so lower `SIZE` in `src/board/zobrist/transpositiontable.cpp` if that is too much.

## Tests

`make test` runs these checks:
- Move generation and make/unmake on hand-picked positions
- Perft on the standard positions, including Kiwipete and positions 3–6, plus a colour-mirrored copy of position 4
- A tree walk to depth 3 over several positions and their colour mirrors. At every node it checks that the incremental hash, the check flags and the piece array match the same state rebuilt from scratch, and that unmaking a move restores the position exactly.
- Regression tests for bugs that perft didn't catch, such as en passant along a pin and black promotion hashing
- Static exchange evaluation
- Evaluation symmetry: a position and its colour mirror must evaluate the same
- Mirrored search: the engine must find the same mate in 4 as white and as black
- The search must always return a legal move, even with almost no time or in drawn positions

## Measuring strength

For engine-vs-engine matches I use [fastchess](https://github.com/Disservin/fastchess). For example, from the fastchess folder:

```
./fastchess -engine cmd=/path/to/chess/bin/uci name=SCv10 \
            -engine cmd=/path/to/other-engine name=Other \
            -openings file=/path/to/chess/src/opening/books/8moves_v3.pgn format=pgn \
            -each tc=10+0.1 -rounds 100 -repeat -concurrency 8 \
            -pgnout file=out.pgn
```

`-repeat` plays every opening with both colours, which cancels out most of the opening bias.

`make benchmark` runs the engine on four EPD suites (Win at Chess, ERET, SBD and Kaufman) for 2 seconds per position. V10 solved 400 of the 570 positions (70%).

## Project layout

```
src/board/            board, game state, make/unmake, Zobrist hashing, transposition table
src/movegeneration/   legal move generation (and the M42 attack tables)
src/evaluation/       static evaluation, piece-square tables, SEE, move ordering
src/search/           search, time management, draw detection
src/uci/              UCI protocol and the engine entry point
src/tournament/       code for playing games between engine versions
src/opening/books/    opening positions for matches
test/                 tests, benchmark and EPD suites
```

## Ideas for the future

- Update material and piece-square scores incrementally on make/unmake
- Try the [PeSTO](https://www.chessprogramming.org/PeSTO%27s_Evaluation_Function) evaluation, and tune the evaluation
- Lazy evaluation
- Better king safety: king tropism, attacks around the king, scaling by material
- Detect unstoppable passed pawns
- Smarter PVS and LMR re-searches
- Promotions in quiescence search
- `setoption` support, such as a configurable hash size
- Use `movestogo` in time management
- A Lichess bot
