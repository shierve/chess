# Chess

## TODO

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
