# entropy-metrics
Code to accompany my paper, ["Cut-Paste Metrics: A More Natural Approach to Approximate String Matching"](https://arxiv.org/abs/2611.40130).

The first modern implementation is now available, thanks to [@eikeon](https://github.com/eikeon), in the Blood language. This is a new, safe and efficient systems language. The code is in:

* [Blood](https://github.com/paul-burchard/entropy-metrics/tree/main/blood/)

The original release version of the C++ code is from 1995, before the first ISO language standards existed. The language has evolved significantly since then. Welcoming contributions to upgrade the code to current language standards:

* C++ :
  - [BiQueue.C](https://github.com/paul-burchard/entropy-metrics/tree/main/cpp/BiQueue.C)
  - [BiQueue.H](https://github.com/paul-burchard/entropy-metrics/tree/main/cpp/BiQueue.H)
  - [fuzzgrep.C](https://github.com/paul-burchard/entropy-metrics/tree/main/cpp/fuzzgrep.C)
  - [MatchQueue.C](https://github.com/paul-burchard/entropy-metrics/tree/main/cpp/MatchQueue.C)
  - [MatchQueue.H](https://github.com/paul-burchard/entropy-metrics/tree/main/cpp/MatchQueue.H)
  - [misc.C](https://github.com/paul-burchard/entropy-metrics/tree/main/cpp/misc.C)
  - [misc.H](https://github.com/paul-burchard/entropy-metrics/tree/main/cpp/misc.H)
  - [randtext.C](https://github.com/paul-burchard/entropy-metrics/tree/main/cpp/randtext.C)
  - [selfmatch.C](https://github.com/paul-burchard/entropy-metrics/tree/main/cpp/selfmatch.C)
  - [Slice.C](https://github.com/paul-burchard/entropy-metrics/tree/main/cpp/Slice.C)
  - [Slice.H](https://github.com/paul-burchard/entropy-metrics/tree/main/cpp/Slice.H)
  - [SuffixTree.C](https://github.com/paul-burchard/entropy-metrics/tree/main/cpp/SuffixTree.C)
  - [SuffixTree.H](https://github.com/paul-burchard/entropy-metrics/tree/main/cpp/SuffixTree.H)

The original release Python 1.x code is almost modern, except that modern Python uses Exceptions instead of strings for exception handling. The code doesn't include any print statements, so the biggest Python 1-2.x -> 3.x incompatibility is avoided. Again, welcome upgrades from the community:

* Python:
  - [BiQueue.py](https://github.com/paul-burchard/entropy-metrics/tree/main/python/BiQueue.py)
  - [FuzzyMatch.py](https://github.com/paul-burchard/entropy-metrics/tree/main/python/FuzzyMatch.py)
  - [Slice.py](https://github.com/paul-burchard/entropy-metrics/tree/main/python/Slice.py)
  - [SparseList.py](https://github.com/paul-burchard/entropy-metrics/tree/main/python/SparseList.py)
  - [Tree.py](https://github.com/paul-burchard/entropy-metrics/tree/main/python/Tree.py)
