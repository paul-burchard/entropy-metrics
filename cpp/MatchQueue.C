/*
Queues which maintain reference counts for substring matches.

Copyright (c) 1995 by Paul Burchard.
Distributed under terms of the GNU Lesser General Public License, version 2.1 (LGPL 2.1).

$Header: /u/burchard/src/fuzzymatch/c++/RCS/MatchQueue.C,v 1.5 1995/09/18 02:12:02 burchard Exp burchard $
*/

#ifndef _MatchQueue_C
#define _MatchQueue_C

#include "MatchQueue.H"
#include <LEDA/_sortseq.h>


template <class S, class V>
ostream& operator<< (ostream& output, Match<S,V> const& m) {
	return output << m.source_ << " => " << m.target_;
}


template <class S, class V>
Match<S,V> FullMatchQueue<S,V>::enqueueing(Match<S,V> m, int where) const {
	SuffixNode<S,V>* node = m.source().node();
	int t = m.source().truncation();
	while(node->trunk()) {
		if(t <= 0) {
			++node->zerorefcount_;
		} else {
			_sortseq<int,int,skiplist>& c = node->refcount_;
			seq_item it = c.lookup(t);
			if(it) c.change_inf(it, c.inf(it) + 1);
			else c.insert(t, 1);
		}
		node = node->trunk();
		t = 0;
	}
	return m;
}
template <class S, class V>
Match<S,V> FullMatchQueue<S,V>::dequeueing(Match<S,V> m, int where) const {
	SuffixNode<S,V>* node = m.source().node();
	int t = m.source().truncation();
	while(node->trunk()) {
		if(t <= 0) {
			if(--node->zerorefcount_ < 0) {
				node->zerorefcount_ = 0;
				raise(InconsistencyError, "Bad refcount for FullMatchQueue entry");
			}
		} else {
			_sortseq<int,int,skiplist>& c = node->refcount_;
			seq_item it = c.lookup(t);
			int n = 0;
			if(!it || (n = c.inf(it) - 1) < 0)
				raise(InconsistencyError, "Bad refcount for FullMatchQueue entry");
			if(n > 0) c.change_inf(it, n);
			else c.del_item(it);
		}
		node = node->trunk();
		t = 0;
	}
	return m;
}
template <class S, class V>
int FullMatchQueue<S,V>::bestmatchlen(SuffixNode<S,V> const* node) const {
	while(node->trunk()) {
		if(node->zerorefcount_ > 0) {
			return node->longkey().size();
		} else if(node->refcount_.size() > 0) {
			return node->longkey().size() -
				node->refcount_.key(node->refcount_.min());
		}
		node = node->trunk();
	}
	return 0;
}


template <class S, class V>
Match<S,V> PartialMatchQueue<S,V>::enqueueing(Match<S,V> m, int where) const {
	SuffixNode<S,V>* node = m.source().node();
	while(node->trunk()) {
		// Enqueueing into middle not supported.
		if(where == 0) node->partialQ_.unpop(m);
		else node->partialQ_.push(m);
		node = node->trunk();
	}
	return m;
}
template <class S, class V>
Match<S,V> PartialMatchQueue<S,V>::dequeueing(Match<S,V> m, int where) const {
	SuffixNode<S,V>* node = m.source().node();
	while(node->trunk()) {
		// Dequeueing from middle not supported.
		if(where == 0) node->partialQ_.pop();
		else node->partialQ_.unpush();
		node = node->trunk();
	}
	return m;
}
template <class S, class V>
int PartialMatchQueue<S,V>::bestmatchlen(SuffixNode<S,V> const* node) const {
	if(empty()) return 0;
	int maxlen = 0;
	int ub = last().target().lb() + 1;
	while(node->trunk()) {
		if(node->zerorefcount_ > 0) {
			return ::max(maxlen, node->longkey().size());
		} else if(!node->partialQ_.empty()) {
			int nodelen = node->longkey().size();
			int lb = node->partialQ_.first().target().lb();
			if(ub - lb >= nodelen) return ::max(maxlen, nodelen);
			else maxlen = ::max(maxlen, ub - lb);
		}
		node = node->trunk();
	}
	return maxlen;
}

#endif /* !defined(_MatchQueue_C) */


