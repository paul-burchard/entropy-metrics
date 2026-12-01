/*
Copyright (c) 1995 by Paul Burchard.
Distributed under terms of the GNU Lesser General Public License, version 2.1 (LGPL 2.1).
*/

#ifndef _fuzzymatch_misc_C
#define _fuzzymatch_misc_C

#include "misc.H"
#include <iostream.h>

template <class T>
void raise(T exception, char const* detail) {
	if(detail) {
		cerr << exception << ": " << detail << endl;
	} else {
		cerr << exception << ": aborting" << endl;
	}
	exit(1);
}

#endif /* !defined(_fuzzymatch_misc_C) */
