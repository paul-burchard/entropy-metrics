/*
Slice -- a finite subinterval of a (possibly infinite) "array" type.

Copyright (c) 1995 by Paul Burchard.
Distributed under terms of the GNU Lesser General Public License, version 2.1 (LGPL 2.1).

$Header: /u/burchard/src/fuzzymatch/c++/RCS/Slice.C,v 1.4 1995/09/18 02:12:02 burchard Exp burchard $
*/

#ifndef _Slice_C
#define _Slice_C

#include "Slice.H"
#include "misc.H"

template <class S, class V>
ostream& operator<< (ostream& output, Slice<S,V> const& x) {
	output << "\"";
	if(x.whole()) for(int i=x.lb(); i<x.ub(); i++) output << x.whole_[i];
	output << "\"";
	return output;
}

template <class S, class V>
ostream& operator<< (ostream& output, SuffixSlice<S,V> const& x) {
	output << "\"";
	if(x.whole()) for(int i=x.lb(); i<x.mb(); i++) output << x.whole_[i];
	output << "\"+\"";
	if(x.whole()) for(int i=x.mb(); i<x.ub(); i++) output << x.whole()[i];
	output << "\"";
	return output;
}

template <class S, class V>
NodeSlice<S,V>::NodeSlice(SuffixNode<S,V>* a_node, int a_trunc)
: SuffixSlice<S,V>() {
	// Unwind overtruncation back toward the root of tree.
	node_ = a_node; trunc_ = a_trunc;
	if(trunc_ < 0) {
		raise(IndexError, "NodeSlice with negative truncation");
	} else {
		while(node_ && node_->trunk() && trunc_ > 0
			&& trunc_ >= node_->longkey().suffix().size()) {
			trunc_ -= node_->longkey().suffix().size();
			node_ = node_->trunk();
		}
		if(!node_) {
			if(trunc_ > 0) {
				raise(IndexError, "NodeSlice of negative length");
			}
		} else {
			whole_ = node_->longkey().whole();
			setbounds(node_->longkey().lb(),
				node_->longkey().ub() - trunc_, node_->longkey().mb());
		}
	}
}

#endif /* !defined(_Slice_C) */


