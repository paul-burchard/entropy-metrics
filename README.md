# entropy-metrics
Code to accompany my paper, ["Cut-Paste Metrics: A More Natural Approach to Approximate String Matching"](https://arxiv.org/abs/2611.40130).

The first modern implementation is now available, thanks to @eikeon, in the Blood language. This is a new, safe and efficient systems language. The code is in:

* [Blood](https://githubusercontent.com/paul-burchard/entropy-metrics/main/blood/)

The original release version of the C++ code is from 1995, before the first ISO language standards existed. The language has evolved significantly since then. Welcoming contributions to upgrade the code to current language standards.

The original release Python 1.x code is almost modern, except that modern Python uses Exceptions instead of strings for exception handling. The code doesn't include any print statements, so the biggest Python 1-2.x -> 3.x incompatibility is avoided. Again, welcome upgrades from the community.

The original code:

* C++ :
  - [BiQueue.C](https://githubusercontent.com/paul-burchard/entropy-metrics/main/cpp/BiQueue.C)
  - [BiQueue.H](https://githubusercontent.com/paul-burchard/entropy-metrics/main/cpp/BiQueue.H)
  - [fuzzgrep.C](https://githubusercontent.com/paul-burchard/entropy-metrics/main/cpp/fuzzgrep.C)
  - [MatchQueue.C](https://githubusercontent.com/paul-burchard/entropy-metrics/main/cpp/MatchQueue.C)
  - [MatchQueue.H](https://githubusercontent.com/paul-burchard/entropy-metrics/main/cpp/MatchQueue.H)
  - [misc.C](https://githubusercontent.com/paul-burchard/entropy-metrics/main/cpp/misc.C)
  - [misc.H](https://githubusercontent.com/paul-burchard/entropy-metrics/main/cpp/misc.H)
  - [randtext.C](https://githubusercontent.com/paul-burchard/entropy-metrics/main/cpp/randtext.C)
  - [selfmatch.C](https://githubusercontent.com/paul-burchard/entropy-metrics/main/cpp/selfmatch.C)
  - [Slice.C](https://githubusercontent.com/paul-burchard/entropy-metrics/main/cpp/Slice.C)
  - [Slice.H](https://githubusercontent.com/paul-burchard/entropy-metrics/main/cpp/Slice.H)
  - [SuffixTree.C](https://githubusercontent.com/paul-burchard/entropy-metrics/main/cpp/SuffixTree.C)
  - [SuffixTree.H](https://githubusercontent.com/paul-burchard/entropy-metrics/main/cpp/SuffixTree.H)
* Python:
  - [BiQueue.py](https://githubusercontent.com/paul-burchard/entropy-metrics/main/python/BiQueue.py)
  - [FuzzyMatch.py](https://githubusercontent.com/paul-burchard/entropy-metrics/main/python/FuzzyMatch.py)
  - [Slice.py](https://githubusercontent.com/paul-burchard/entropy-metrics/main/python/Slice.py)
  - [SparseList.py](https://githubusercontent.com/paul-burchard/entropy-metrics/main/python/SparseList.py)
  - [Tree.py](https://githubusercontent.com/paul-burchard/entropy-metrics/main/python/Tree.py)
