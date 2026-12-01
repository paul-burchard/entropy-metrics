/*
Suffix tree for fuzzy sequence matching with both copy/paste and
insertion errors.

Overload the size() function for each type of sequence class S you
want to use as query.

Copyright (c) 1995 by Paul Burchard.
Distributed under terms of the GNU Lesser General Public License, version 2.1 (LGPL 2.1).

$Header: /u/burchard/src/fuzzymatch/c++/RCS/SuffixTree.H,v 1.4 1995/09/18 02:12:02 burchard Exp burchard $
*/

#ifndef _SuffixTree_H
#define _SuffixTree_H

#include "Slice.H"
#include "MatchQueue.H"
#include "misc.H"
extern "C" {
#include <sys/types.h>
#include <string.h>
}
#include <iostream.h>
#include <LEDA/memory.h>
#include <LEDA/_sortseq.h>
#include <LEDA/h_array.h>
#include <LEDA/d_array.h>
#include <LEDA/array.h>

extern char const* InconsistencyError;
extern char const* ValueError;

inline int size(char const* s) { return strlen(s); }


template <class S, class V>
class SuffixNode;


template <class S, class V>
class MatchCallback {
public:
	virtual int callback(Match<S,V> match) = 0;
	virtual ~MatchCallback() {}
};


template <class S, class V>
class BestExactMatchCallback : public MatchCallback<S,V> {
public:
	virtual int callback(Match<S,V> match) {
		if(match.source().size() > best.source().size()) best = match;
		return 0;
	}
	BestExactMatchCallback() : best() {}

	Match<S,V> best;

	LEDA_MEMORY(BestExactMatchCallback<S _COMMA_ V>)
};


//!!! Lame...use iterators in C++.
template <class S, class V>
class DepthFirstCallback {
public:
	virtual void callback(SuffixNode<S,V>* node) = 0;
	virtual DepthFirstCallback* push() = 0;
	virtual DepthFirstCallback* pop() = 0;
	virtual ~DepthFirstCallback() {}
};


template <class S, class V>
class SuffixNode {
	/*
	Suffix tree decomposition of sequence for searching and compression.
	
	Suffix tree nodes use "long keys" of type SuffixSlice for
	assignment and creation operations, and "short keys" of type V
	for lookup.  The short key is always the first "array element"
	of the suffix of the long key, or (V)0 in case the suffix is
	empty.  This requires (V)0 to be a special value that does not
	normally occur as an element of sequence type S.
	
	The prefix part of the long key of a node should be an equal
	sequence to the entire long key of the trunk of that node.
	(However, the grafting methods do not explicitly enforce
	this expensive condition.)
	*/	
public:
	int for_matches_in(S s, MatchCallback<S,V>* state);
	Match<S,V> bestmatch(S s);
	
	V key() const { return key_; }
	SuffixSlice<S,V> longkey() const { return longkey_; }
	Slice<S,V> suffix() const { return longkey_.suffix(); }
	SuffixNode* shift() const { return shift_; }
	void setshift(SuffixNode<S,V>* a_shift) { shift_ = a_shift; }
	SuffixNode* trunk() const { return trunk_; }
	SuffixNode* branch(V a_key) const { return operator[](a_key); }
	SuffixNode* operator[] (V a_key) const { return branch_[a_key]; }

	void prune();
	void graft(SuffixNode<S,V>* a_trunk, SuffixSlice<S,V> a_longkey);
	int depth() const;
	int size() const;  // number of immediate branches
	int breadth() const;
	void depthfirst(DepthFirstCallback<S,V>* state);
	void print(ostream& output, int nest_level = 0) const;

	SuffixNode()
	: key_(0), longkey_(), branch_((SuffixNode<S,V>*)0)
	, refcount_(), partialQ_() {
		trunk_ = shift_ = 0; zerorefcount_ = 0;
	}
	SuffixNode(SuffixNode<S,V>* a_trunk, SuffixSlice<S,V> a_longkey);
	~SuffixNode() { prune(); }

	friend class FullMatchQueue<S,V>;
	friend class PartialMatchQueue<S,V>;
	friend ostream& operator<< (ostream& output, SuffixNode<S,V> const& node);

private:
	V key_;
	SuffixSlice<S,V> longkey_;
	SuffixNode* trunk_;
	h_array<V,SuffixNode<S,V>*> branch_;
	SuffixNode* shift_;

	// for use by associated queue classes
	_sortseq<int,int,skiplist> refcount_;
	int zerorefcount_;
	BiQueue< Match<S,V> > partialQ_;

public:	
	LEDA_MEMORY(SuffixNode<S _COMMA_ V>)
};


template <class S, class V> class SuffixTree;

template <class S, class V>
class BuildTreeCallback : public MatchCallback<S,V> {
public:
	BuildTreeCallback(SuffixTree<S,V>* a_tree) {
		tree = a_tree;
		prevleaf = prevfrag = 0;
		prevtrunc = thisleaf = 0;
	}
	virtual int callback(Match<S,V> match) { return tree->buildtree(this, match); }

	SuffixTree<S,V>* tree;
	SuffixNode<S,V>* prevleaf;
	SuffixNode<S,V>* prevfrag;
	int prevtrunc;
	int thisleaf;
};


template <class S, class V>
class BestFuzzyMatchCallback : public MatchCallback<S,V> {
public:
	BestFuzzyMatchCallback(SuffixTree<S,V> const* a_tree, int max_err_count = 0)
	: best()
	, fullQ((max_err_count + 1)*a_tree->querysize() + 1)
	, partialQ(a_tree->querysize() + 2)
	, pendingQ((max_err_count + 1)*a_tree->querysize() + 1)
	, horiz(max_err_count + 1)
	, hskip(max_err_count + 1) {
		tree = a_tree;
		errgoal = maxerrgoal = max_err_count + 1;
		eof = 0;
	}
	~BestFuzzyMatchCallback() {
		reset();
	}
	void reset() {
		best = Match<S,V>();
		errgoal = maxerrgoal;
		eof = 0;
		horiz.clear(); hskip.clear();
		fullQ.clear(); partialQ.clear(); pendingQ.clear();
	}
	virtual int callback(Match<S,V> match) { return tree->checkbestfuzzy(this, match); }

	SuffixTree<S,V> const* tree;
	Match<S,V> best;
	int maxerrgoal;
	int errgoal;
	int eof;
	FullMatchQueue<S,V> fullQ;
	PartialMatchQueue<S,V> partialQ;
	BiQueue< Match<S,V> > pendingQ;
	BiQueue< Match<S,V> > horiz;
	BiQueue<int> hskip;
};
	

template <class S, class V>
class SuffixTree {
public:	
	Match<S,V> bestmatch(S s, int max_err_count = 0);
	SuffixNode<S,V>* root() const { return root_; }
	int depth() const { return root_->depth(); }
	int querysize() const { return querysize_; }
	S const& query() const { return query_; }
	void parse(S s);
	SuffixTree(S s);
	~SuffixTree();

	friend class BuildTreeCallback<S,V>;
	friend class BestFuzzyMatchCallback<S,V>;
	friend ostream& operator<< (ostream& output, SuffixTree<S,V> const& tree);

private:
	int buildtree(BuildTreeCallback<S,V>* state, Match<S,V> match);
	void buildprevshift(BuildTreeCallback<S,V>* state,
		SuffixNode<S,V>* leaf, SuffixNode<S,V>* frag = 0);
	int checkbestfuzzy(BestFuzzyMatchCallback<S,V>* state, Match<S,V> match) const;

	S query_;
	int querysize_;
	SuffixNode<S,V>* root_;
	array<SuffixNode<S,V>*>* leaf_;
};


#ifdef INCLUDE_TEMPLATE_DEFS
#include "SuffixTree.C"
#endif
#endif /* !defined(_SuffixTree_H) */


