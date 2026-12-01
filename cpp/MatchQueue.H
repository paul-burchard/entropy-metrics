/*
Queues which maintain reference counts for substring matches.

Copyright (c) 1995 by Paul Burchard.
Distributed under terms of the GNU Lesser General Public License, version 2.1 (LGPL 2.1).

$Header: /u/burchard/src/fuzzymatch/c++/RCS/MatchQueue.H,v 1.4 1995/09/18 02:12:02 burchard Exp burchard $

These are specialized queues designed to dynamically invert substring
matching statistics.  We want to be able to travel up the suffix tree
and determine the longest substring at a given point of the search string
which also occurs in the text.  Therefore, the reference counts for each text
match must be propagated from its suffix node to all the ancestors and shifts
in the search tree.  (Shifts come automatically through the queueing process.)
*/
	
#ifndef _MatchQueue_H
#define _MatchQueue_H

#include "BiQueue.H"
#include "Slice.H"
#include "misc.H"
#include <iostream.h>
#include <sys/types.h>
#include <LEDA/memory.h>

template <class S, class V> class SuffixNode;

template <class S, class V>
class Match {
	/*
	Match is a data shuttle for substring matching information.
	*/
public:
	NodeSlice<S,V> source() const { return source_; }
	Slice<S,V> target() const { return target_; }
	float distance() const { return distance_; }
	Match()
	: source_()
	, target_() {
		distance_ = 0;
	}
	Match(NodeSlice<S,V> a_source, Slice<S,V> a_target, float a_dist = 0)
	: source_(a_source)
	, target_(a_target) {
		distance_ = a_dist;
	}
	
	// Better matches (smaller distance) are "greater".
	friend inline int operator< (Match<S,V> const& x, Match<S,V> const& y);
	friend inline int operator<= (Match<S,V> const& x, Match<S,V> const& y);
	friend inline int operator> (Match<S,V> const& x, Match<S,V> const& y);
	friend inline int operator>= (Match<S,V> const& x, Match<S,V> const& y);

	friend ostream& operator<< (ostream& output, Match<S,V> const& m);

private:
	NodeSlice<S,V> source_;
	Slice<S,V> target_;
	float distance_;

public:
	LEDA_MEMORY(Match<S _COMMA_ V>)
};


template <class S, class V>
class MatchQueue : public BiQueue< Match<S,V> > {
public:
	virtual int bestmatchlen(SuffixNode<S,V> const* node) const = 0;
	MatchQueue(int init_capacity = 0) : BiQueue< Match<S,V> >(init_capacity) {}

	LEDA_MEMORY(MatchQueue<S _COMMA_ V>)
};


template <class S, class V>
class FullMatchQueue : public MatchQueue<S,V> {
	/*
	Queue which maintains reference counts for full exact matches.
	
	At the exact node corresponding to a full text match
	(and its shifts), we must be able to quickly determine
	the smallest truncation of that node achieved by text matches
	occurring within the current search window.  Thus, for full matches,
	more detailed refcounts by truncation are required.  We also assume
	the minimum nonzero truncation can be determined in constant time.
	Thus, these truncation refcounts should be stored in a sparse
	array, to keep insertion time (with caching of minimum) from
	becoming linear, or storage from becoming quadratic, in the
	length of the search string.
	*/
public:
	virtual int bestmatchlen(SuffixNode<S,V> const* node) const;
	FullMatchQueue(int init_capacity = 0) : MatchQueue<S,V>(init_capacity) {}

	virtual Match<S,V> enqueueing(Match<S,V> m, int where = -1) const;
	virtual Match<S,V> dequeueing(Match<S,V> m, int where = 0) const;

public:
	LEDA_MEMORY(FullMatchQueue<S _COMMA_ V>)
};

template <class S, class V>
class PartialMatchQueue : public MatchQueue<S,V> {
	/*
	Queue which maintains reference counts for partial exact matches.
	
	Partial text matches by definition extend at least to the end
	of the search window, and so their truncation at a node is not fixed,
	but	instead controlled solely by the current location of the end of
	the search window.  Thus, the smallest truncation will come from
	the leftmost partial match queue entry, and we simply need to keep
	a subqueue of relevant partial matches at each node.  (Since refcounts
	are propagated to ancestors, we may even get negative truncations,
	which should be clamped to zero.)
	
	Note that travel up the suffix tree can yield longer and longer best
	matches, until zero truncation is achieved.  Therefore, when checking,
	we must travel until zero truncation is found (either due to the
	full or partial match queues).
	*/
public:
	virtual int bestmatchlen(SuffixNode<S,V> const* node) const;
	PartialMatchQueue(int init_capacity = 0) : MatchQueue<S,V>(init_capacity) {}

	virtual Match<S,V> enqueueing(Match<S,V> m, int where = -1) const;
	virtual Match<S,V> dequeueing(Match<S,V> m, int where = 0) const;

public:
	LEDA_MEMORY(PartialMatchQueue<S _COMMA_ V>)
};


template <class S, class V>
inline int operator< (Match<S,V> const& x, Match<S,V> const& y) {
	return (x.distance > y.distance);
}
template <class S, class V>
inline int operator<= (Match<S,V> const& x, Match<S,V> const& y) {
	return (x.distance >= y.distance);
}
template <class S, class V>
inline int operator> (Match<S,V> const& x, Match<S,V> const& y) {
	return (x.distance < y.distance);
}
template <class S, class V>
inline int operator>= (Match<S,V> const& x, Match<S,V> const& y) {
	return (x.distance <= y.distance);
}


#ifdef INCLUDE_TEMPLATE_DEFS
#include "MatchQueue.C"
#endif
#endif /* !defined(_MatchQueue_H) */


