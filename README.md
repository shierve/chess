# Chess

## TODO

- Material score / piece-square scores (except king) calculated at make/unmake moves
- https://www.chessprogramming.org/Evaluation_Function_Draft
- Lazy evaluation https://www.chessprogramming.org/Lazy_Evaluation
- Try PeSTO eval https://www.chessprogramming.org/PeSTO%27s_Evaluation_Function
- Play against previous versions, Benchmark
- Work on eval function, tune
- Transform pgn book into "tree-like" format
- Use opening book (uci version with book moves and without)
- Fix Mate moves eval in uci messages
- Benchmark and test static eval
- Passed pawn eval tests
- King tropism try
- Attacks around king tests
- Scale king safety to piece diff
- Calculate avg eval change when increasing depth? measure of stability?
- Fix Null move pruning for checkmate?
- Evaluate passed pawn stoppable (by king?)
- better pvs, (pv until a move raises alpha ?)
- Qsearch promotions?
- Search utils in separate file (import from evaluation?)
- better pvs / lmr -> first retest with reduction and full window, then retest at full depth
- upload to lichess?


## Fastchess benchmarking

Navigate to fastchess folder then, as an example:

```
$ ./fastchess -engine cmd=/Users/scanalgarcia/Code/Sergi/Chess/chess/bin/v10 name=V10 -engine cmd=/Users/scanalgarcia/Code/Sergi/Chess/Chess-Coding-Adventure/Chess-Coding-Adventure/bin/Release/net6.0/osx-arm64/publish/Chess-Coding-Adventure name=CCA -openings file=8moves_v3.pgn format=pgn -pgnout file=out.pgn -each tc=10+0.1 -rounds 100 -repeat -log file=stdout level=fatal -concurrency 12
```