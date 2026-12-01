/*
An efficient bidirectional single-threaded queue.

Copyright (c) 1995 by Paul Burchard.
Distributed under terms of the GNU Lesser General Public License, version 2.1 (LGPL 2.1).

$Header: /u/burchard/src/fuzzymatch/c++/RCS/BiQueue.H,v 1.4 1995/09/17 20:04:49 burchard Exp $

Bidirectionality means you can push on and pop off the
"wrong ends" in constant time using the unpop(x) and unpush()
methods, respectively.

Implemented as circular array; doubles in size when reallocation
is necessary.  All operations are expected constant time (truly
constant time as long as the total number of elements never exceeds
the previous record), except for assigment, copy, destruction, min/max,
and entry deletion.  Destructor clears the queue before deleting it,
in case push and pop have external semantics and/or T is not an
object type.
*/

#ifndef _BiQueue_H
#define _BiQueue_H

#include <sys/types.h>
#include "LEDA/memory.h"

extern char const* IndexError;
extern char const* EmptyError;

template <class T>
class BiQueue {
public:
	void push(T x);
	T unpush();
	T pop();
	void unpop(T x);
	void clear() { while(!empty()) pop(); }
	int empty() const { return (sz_ <= 0); }
	int size() const { return sz_; }
	T first(int index = 0) const { return buf_[true_index(index)]; }
	T last(int rev_index = 1) const { return buf_[true_index(-rev_index)]; }
	T max();
	T min();
	void delete_entry(int index);
	void replace_entry(int index, T x);
	BiQueue(int init_capacity = 0);
	BiQueue(BiQueue<T> const& other);
	virtual ~BiQueue();
	T operator[] (int index) const { return buf_[true_index(index)]; }
	BiQueue const& operator= (BiQueue<T> const& other); //!!!!!!!!!!!!! should this be virtual?

	// These methods are called upon any insertion or removal.
	// The "where" argument is 0 for entry location at the head
	// of the queue, -1 for the tail, and other values for the middle.
	virtual T enqueueing(T x, int where = -1) const { return x; }
	virtual T dequeueing(T x, int where = 0) const { return x; }

private:
	T* buf_;
	int buflen_;
	int lb_;
	int ub_;
	int sz_;

	void copy(BiQueue<T> const& other);
	void destroy();
	void expand();
	void empty_error() const { if(ub_==lb_) raise(EmptyError, "BiQueue empty"); }
	int incr_index(int i) const { return (i + 1) % buflen_; }
	int decr_index(int i) const { return (i - 1 + buflen_) % buflen_; }
	int true_index(int i) const {
		int offset = (ub_ < lb_ ? buflen_ : 0);
		if(i >= 0) {
			i += lb_;
			if(i >= ub_ + offset) { raise(IndexError); return 0; }
			else { return i % buflen_; }
		} else {
			i += ub_;
			if(i < lb_ - offset) { raise(IndexError); return 0; }
			else { return (i + buflen_) % buflen_; }
		}
		return 0;
	}

public:
	LEDA_MEMORY(BiQueue<T>)
};


#ifdef INCLUDE_TEMPLATE_DEFS
#include "BiQueue.C"
#endif
#endif /* !defined(_BiQueue_H) */


