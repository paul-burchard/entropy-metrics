# entropy-metrics
Code to accompany my paper, ["Cut-Paste Metrics: A More Natural Approach to Approximate String Matching"](https://arxiv.org/abs/2611.40130).

Note the original release version of the C++ code is from 1995, before the first ISO language standards existed. The language has evolved significantly since then. Welcoming contributions to upgrade the code to current language standards.

The original release Python 1.x code is almost modern, except that modern Python uses Exceptions instead of strings for exception handling. The code doesn't include any print statements, so the biggest Python 1-2.x -> 3.x incompatibility is avoided. Again, welcome upgrades from the community.

The code:

* C++ :
  - [BiQueue.C](cpp/BiQueue.C)
  - [BiQueue.H](cpp/BiQueue.H)
  - [fuzzgrep.C](cpp/fuzzgrep.C)
  - [MatchQueue.C](cpp/MatchQueue.C)
  - [MatchQueue.H](cpp/MatchQueue.H)
  - [misc.C](cpp/misc.C)
  - [misc.H](cpp/misc.H)
  - [randtext.C](cpp/randtext.C)
  - [selfmatch.C](cpp/selfmatch.C)
  - [Slice.C](cpp/Slice.C)
  - [Slice.H](cpp/Slice.H)
  - [SuffixTree.C](cpp/SuffixTree.C)
  - [SuffixTree.H](cpp/SuffixTree.H)
* Python:
  - [BiQueue.py](python/BiQueue.py)
  - [FuzzyMatch.py](python/FuzzyMatch.py)
  - [Slice.py](python/Slice.py)
  - [SparseList.py](python/SparseList.py)
  - [Tree.py](python/Tree.py)
