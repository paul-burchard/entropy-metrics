/*
Slice -- a finite subinterval of a (possibly infinite) "array" type.

Copyright (c) 1995 by Paul Burchard.
Distributed under terms of the GNU Lesser General Public License, version 2.1 (LGPL 2.1).

$Header: /u/burchard/src/fuzzymatch/c++/RCS/Slice.H,v 1.4 1995/09/18 02:12:02 burchard Exp burchard $

Intended to be used as an efficient data shuttle (since the search loop
creates lots of Slices).  Does bounds checking within its own coordinates,
but trusts that the bounds themselves define a valid subinterval of the
larger array.  Type S must support operator[] returning type V, and
a default constructor.  Subclasses should not allocate any resources,
since the destructor and assignment operator are not virtual.
*/

#ifndef _Slice_H
#define _Slice_H

#include "misc.H"
#include <iostream.h>
#include <sys/types.h>
#include <LEDA/memory.h>


template <class S, class V>
class Slice {
public:
	S whole() const { return whole_; }
	int size() const { if(ub_ >= lb_) return (ub_ - lb_); else return 0; }
	int lb() const { return lb_; }
	int ub() const { return ub_; }
	void setlb(int a_lb) { setbounds(a_lb, -1); }
	void setub(int a_ub) { setbounds(-1, a_ub); }
	virtual void setbounds(int a_lb = -1, int a_ub = -1) {
		if(a_lb >= 0) lb_ = a_lb;
		if(a_ub >= 0) ub_ = a_ub;
	}
	V const& operator[] (int i) const {
		if(!whole_) raise(IndexError, "Slice of NULL is empty");
		return whole_[true_index(i)];
	}
	Slice operator() (int i, int j) const {
		return Slice(whole_, (i>=0 ? true_index(i, 1) : lb()),
			(j>=0 ? true_index(j, 1) : ub()));
	}
	Slice(S a_seq = S(), int a_lb = -1, int a_ub = -1) {
		whole_ = a_seq;
		lb_ = (a_lb>=0 ? a_lb : 0);
		ub_ = (a_ub>=0 ? a_ub : lb_);
	}

	friend ostream& operator<< (ostream& output, Slice<S,V> const& x);

protected:
	S whole_; //!!!

	int true_index(int i = -1, int allow_ub = 0) const {
		i = lb_ + (i>=0 ? i : 0);
		if(i < lb_ || (!allow_ub && i >= ub_) || (allow_ub && i > ub_)) {
			raise(IndexError, "Invalid Slice index");
		}
		return i;
	}

private:
	int lb_;
	int ub_;

public:
	LEDA_MEMORY(Slice<S _COMMA_ V>)
};


template <class S, class V>
class SuffixSlice : public Slice<S,V> {
public:
	Slice<S,V> suffix() const { return suffix_; }
	int mb() const { return mb_; }
	void setmb(int a_mb) { setbounds(-1, -1, a_mb); }
	virtual void setbounds(int a_lb = -1, int a_ub = -1, int a_mb = -1) {
		Slice<S,V>::setbounds(a_lb, a_ub);
		if(a_mb >= 0) mb_ = (a_mb>=lb() ? (a_mb<=ub() ? a_mb : ub()) : lb());
		suffix_.setbounds(mb_, ub());
	}
	SuffixSlice(S a_seq = S(), int a_lb = -1, int a_ub = -1, int a_mb = -1)
	: Slice<S,V>(a_seq, a_lb, a_ub)
	, suffix_(a_seq, a_mb, a_ub) {
		mb_ = (a_mb>=0 ? (a_mb>=lb() ? (a_mb<=ub() ? a_mb : ub()) : lb()) : ub());
		suffix_.setbounds(mb_, ub());
	}
	SuffixSlice operator() (int i, int j) const {
		return operator() (i, j, -1);
	}
	SuffixSlice operator() (int i, int j, int m) const {
		return SuffixSlice(whole(), (i>=0 ? true_index(i, 1) : lb()),
			(j>=0 ? true_index(j, 1) : ub()), (m>=0 ? true_index(m, 1) : mb_));
	}

	friend ostream& operator<< (ostream& output, SuffixSlice<S,V> const& x);

private:
	int mb_;
	Slice<S,V> suffix_;

public:
	LEDA_MEMORY(SuffixSlice<S _COMMA_ V>)
};


template <class S, class V> class SuffixNode;


template <class S, class V>
class NodeSlice : public SuffixSlice<S,V> {
public:
	int truncation() const { return trunc_; }
	SuffixNode<S,V>* node() const { return node_; }
	NodeSlice(SuffixNode<S,V>* a_node, int a_trunc = 0);
	NodeSlice(S a_seq = S(), int a_lb = -1, int a_ub = -1, int a_mb = -1)
	: SuffixSlice<S,V>(a_seq, a_lb, a_ub, a_mb) {
		node_ = 0; trunc_ = 0;
	}
	NodeSlice operator() (int i, int j) const {
		return operator() (i, j, -1);
	}
	NodeSlice operator() (int i, int j, int m) const {
		if(i <= 0 && (m < 0 || m == mb())) return NodeSlice(node_,
			trunc_ + size() - j);
		else return NodeSlice(whole(), (i>=0 ? true_index(i, 1) : lb()),
			(j>=0 ? true_index(j, 1) : ub()), (m>=0 ? true_index(m, 1) : mb()));
	}

private:
	SuffixNode<S,V>* node_;
	int trunc_;

public:
	LEDA_MEMORY(NodeSlice<S _COMMA_ V>)
};

#ifdef INCLUDE_TEMPLATE_DEFS
#include "Slice.C"
#endif
#endif /* !defined(_Slice_H) */


