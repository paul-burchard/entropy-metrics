/*
Copyright (c) 1995 by Paul Burchard.
Distributed under terms of the GNU Lesser General Public License, version 2.1 (LGPL 2.1).
*/

#ifndef _fuzzymatch_misc_H
#define _fuzzymatch_misc_H

// Place comma in macro args without confusing preprocessor.
#define _COMMA_ ,

// Fake Python-like exceptions.
template <class T> void raise(T exception, char const* detail = 0);

// Generic maximum.
template <class T> static inline T max(T x, T y) {
	if(y > x) return y;
	else return x;
}

// Generic minimum.
template <class T> static inline T min(T x, T y) {
	if(y < x) return y;
	else return x;
}

#ifdef INCLUDE_TEMPLATE_DEFS
#include "misc.C"
#endif
#endif /* !defined(_fuzzymatch_misc_H) */
