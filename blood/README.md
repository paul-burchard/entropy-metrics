# entropy-metrics in Blood

A rewrite in [Blood](https://blood-lang.org) of the programs in Paul Burchard's
[entropy-metrics](https://github.com/paul-burchard/entropy-metrics), the original
1995 C++ (LEDA 3.2.2) and Python 1.x code.

- `fuzzgrep`: fuzzy string matching that allows copy/paste and insertion errors
- `selfmatch`: suffix-tree breadth, depth and branching against substring length
- `randtext`: random text generator

## Run

With `blood` 0.0.23 on your `PATH` (it installs to `~/.blood/bin`), from this
folder:

```sh
blood run entropy_metrics.fuzzgrep.main -- 3 'A Natural Approach to Aproximate String Matching' ../README.md
blood run entropy_metrics.selfmatch.main -- ../README.md
printf banana | blood run entropy_metrics.selfmatch.main
blood run entropy_metrics.randtext.main -- 7 | head
```

`fuzzgrep` takes an error count, or a fraction of the search string's length if
it is below 1, then the search string and any files. `fuzzgrep` and `selfmatch`
read stdin when no file is given. `randtext` takes an optional seed and runs
until its reader stops.

Build a binary, and run the tests:

```sh
blood build entropy_metrics.fuzzgrep.main -o fuzzgrep
blood test
```

## Differences from the C++

- `randtext` prints `z` and newline at random, as the original does, but not in
  the same order for a given seed: LEDA's generator is not reproduced.
- `selfmatch` visits branches in byte order. The original's order is that of
  LEDA's hash table.
- A file that cannot be opened is reported and skipped. The original has the
  message but its check never fires, so it treats the file as empty.
- As in the original, `fuzzgrep` with 0 errors stops with a `ValueError` at the
  first paragraph that has no exact match.
