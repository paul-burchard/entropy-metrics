/*
Fuzzy string matching allowing both copy/paste and insertion errors.

Copyright (c) 1995 by Paul Burchard.
Distributed under terms of the GNU Lesser General Public License, version 2.1 (LGPL 2.1).

$Header: /u/burchard/src/fuzzymatch/c++/RCS/fuzzgrep.C,v 1.5 1995/09/18 02:12:02 burchard Exp burchard $
*/

#include "SuffixTree.H"
#include <fstream.h>
#include <string.h>
#include <math.h>

#define DEBUG 1

class parbuf {
public:
	int size() const { return sz_; }
	friend istream& operator>> (istream& input, parbuf& p);
	parbuf(int init_cap = 0) {
		if((cap_ = init_cap) < 1) cap_ = 1;
		buffer = new char[cap_];
		buffer[sz_ = 0] = 0;
	}
	~parbuf() { delete buffer; }
	char* buffer;

private:
	int append(int c) { if(sz_ >= cap_) expand(); return(buffer[sz_++] = c); }
	void done() { if(sz_ >= cap_) expand(); buffer[sz_] = 0; }
	void clear() { buffer[sz_ = 0] = 0; }
	void expand() {
		int newcap = 2*cap_;
		char* newbuf = new char[newcap];
		memcpy(newbuf, buffer, sz_);
		delete [] buffer; buffer = newbuf;
		cap_ = newcap;
	}
	int cap_;
	int sz_;
};

typedef enum {
	STATE_0 = 0, STATE_1 = 1,
	STATE_N, STATE_R, STATE_RN, STATE_RNR,
	STATE_LT
} par_state;

istream& operator>> (istream& input, parbuf& p) {
	int c;
	par_state state;
	p.clear();
	for(state=STATE_0, c=input.get();
		c!=EOF && state!=STATE_1;
		c=(state==STATE_1 ? EOF:input.get()))
		switch(p.append(c)) {
		
		case '\n':
			switch(state) {
				case STATE_N: case STATE_RN: case STATE_RNR:
					state = STATE_1; break;
				case STATE_R:  state = STATE_RN; break;
				default:  state = STATE_N; break;
			} break;
		case '\r':
			switch(state) {
				case STATE_R: case STATE_RNR:  state = STATE_1; break;
				case STATE_RN:  state = STATE_RNR; break;
				default:  state = STATE_R; break;
			} break;
		case '<':
			state = STATE_LT; break;
		case 'P': case 'p':
			switch(state) {
				case STATE_LT:  state = STATE_1; break;
				default:  state = STATE_0; break;
			} break;
		default:
			state = STATE_0; break;
	}
	p.done();
	return input;
}		
			

int main(int argc, char* argv[]) {
	int pre_args = 3;
	if(argc < pre_args) {
		cerr << "Usage: fuzzgrep <error-count-or-fraction> <search-string>" << endl;
		return 1;
	}
	float maxfracerr = atof(argv[1]);
	int maxerr = atoi(argv[1]);
	char* search = argv[2];
	int querylen = strlen(search);
	if(maxfracerr < 0) maxfracerr = (-maxfracerr);
	if(maxfracerr < 1) maxerr = (int)floor(maxfracerr*querylen);
	if(maxerr < 0) maxerr = (-maxerr);
	SuffixTree<char const*, char> t(search);
	if(DEBUG && querylen > 1) cerr <<
		"[search string has suffix tree of depth " <<
		t.depth()/(log((double)querylen)/log(2.)) <<
		" times lg(length)]" << endl;
	int arg_index = pre_args;
	if(argc == pre_args) arg_index--;
	parbuf text(1024);
	for(; arg_index < argc; arg_index++) {
		ifstream* file;
		char const* filename;
		if(arg_index < pre_args) {
			file = new ifstream((int)0);
			filename = "stdin";
		} else if(!(file = new ifstream(filename = argv[arg_index]))) {			
			cerr << "Could not open file " << argv[arg_index];
			continue;
		}
		char const* shortname = strrchr(filename, '/');
		if(shortname) shortname++;
		else shortname = filename;
		int byte, par;
		for(byte=0, par=1, ((*file) >> text); text.size() > 0;
			byte+=text.size(), par++, ((*file) >> text)) {
			
			Match<char const*, char> m = t.bestmatch(text.buffer, maxerr);
			if(m.target().size() > 0) cout <<
				m.target() << ", " <<
				(int)floor(exp(log(2)*m.distance())-0.5) <<
				" errors (byte " << byte + m.target().lb() + 1 <<
				".." << byte + m.target().ub() <<
				" of " << shortname << ")" << endl;
		}
		delete file;
	}
	return 0;
}

