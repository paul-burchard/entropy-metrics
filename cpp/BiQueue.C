/*
An efficient bidirectional single-threaded queue.

Copyright (c) 1995 by Paul Burchard.
Distributed under terms of the GNU Lesser General Public License, version 2.1 (LGPL 2.1).

$Header: /u/burchard/src/fuzzymatch/c++/RCS/BiQueue.C,v 1.3 1995/09/18 02:12:02 burchard Exp burchard $
*/

#ifndef _BiQueue_C
#define _BiQueue_C

#include "BiQueue.H"
#include "misc.H"

char const* IndexError = "IndexError";
char const* EmptyError = "EmptyError";

template <class T>
void BiQueue<T>::copy(BiQueue const& other) {
	lb_ = other.lb_; ub_ = other.ub_; sz_ = other.sz_;
	buflen_ = other.buflen_;
	buf_ = new T[buflen_];
	for(int i=0; i<sz_; i++) {
		int j = true_index(i);
		buf_[j] = other.buf_[j];
	}
}
template <class T>
void BiQueue<T>::destroy() {
	clear();
	delete [] buf_;
}
template <class T>
void BiQueue<T>::expand() {
	int nbuflen = 2*buflen_;
	T* nbuf = new T[nbuflen];
	for(int i=0; i<sz_; i++) nbuf[i] = buf_[true_index(i)];
	delete [] buf_; buf_ = nbuf;
	lb_ = 0; ub_ = sz_;
	buflen_ = nbuflen;
}
template <class T>
T BiQueue<T>::pop() {
	empty_error();
	T x = buf_[lb_];
	lb_ = incr_index(lb_);
	sz_--;
	return dequeueing(x, 0);
}
template <class T>
void BiQueue<T>::push(T x) {
	if(incr_index(ub_) == lb_) expand();
	buf_[ub_] = enqueueing(x, -1);
	ub_ = incr_index(ub_);
	sz_++;
}
template <class T>
T BiQueue<T>::unpush() {
	empty_error();
	ub_ = decr_index(ub_);
	sz_--;
	return dequeueing(buf_[ub_], -1);
}
template <class T>
void BiQueue<T>::unpop(T x) {
	if(incr_index(ub_) == lb_) expand();
	lb_ = decr_index(lb_);
	sz_++;
	buf_[lb_] = enqueueing(x, 0);
}
template <class T>
T BiQueue<T>::min() {
	if(empty()) return T();
	int i = 0;
	int j = lb_;
	T minval = buf_[j];
	for(i++, j=incr_index(j); i<sz_; i++, j=incr_index(j)) {
		if(buf_[j] < minval) minval = buf_[j];
	}
	return minval;
}
template <class T>
T BiQueue<T>::max() {
	if(empty()) return T();
	int i = 0;
	int j = lb_;
	T maxval = buf_[j];
	for(i++, j=incr_index(j); i<sz_; i++, j=incr_index(j)) {
		if(buf_[j] > maxval) maxval = buf_[j];
	}
	return maxval;
}
template <class T>
void BiQueue<T>::delete_entry(int index) {
	dequeueing(buf_[true_index(index)], index);
	int i, j;
	if(index >= 0) {
		for(i=index, j=true_index(i); i<(sz_-1); i++, j=incr_index(j)) {
			buf_[j] = buf_[incr_index(j)];
		}
		sz_--; ub_ = decr_index(ub_);
	} else {
		for(i=index, j=true_index(i); i>(-sz_); i--, j=decr_index(j)) {
			buf_[j] = buf_[decr_index(j)];
		}
		sz_--; lb_ = incr_index(lb_);
	}
}
template <class T>
void BiQueue<T>::replace_entry(int index, T x) {
	dequeueing(buf_[true_index(index)], index);
	buf_[true_index(index)] = enqueueing(x, index);
}
template <class T>
BiQueue<T>::BiQueue(int init_capacity) {
	if(init_capacity < 0) buflen_ = 1;
	else buflen_ = init_capacity + 1;
	buf_ = new T[buflen_];
	lb_ = ub_ = sz_ = 0;
}
template <class T>
BiQueue<T>::~BiQueue() {
	destroy();
}
template <class T>
BiQueue<T>::BiQueue(BiQueue<T> const& other) {
	copy(other);
}
template <class T>
BiQueue<T> const& BiQueue<T>::operator= (BiQueue<T> const& other) {
	if(this != &other) {
		destroy();
		copy(other);
	}
	return *this;
}

#endif /* !defined(_BiQueue_C) */



