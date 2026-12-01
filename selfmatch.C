/*
Plot relationship between substring length and:
	1. subtree breadth
	2. subtree depth
	3. number of branches at node

Copyright (c) 1995 by Paul Burchard.
Distributed under terms of the GNU Lesser General Public License, version 2.1 (LGPL 2.1).

$Header:$
*/

#include "SuffixTree.H"
#include <fstream.h>
#include <string.h>
#include <math.h>

#define DEBUG 1

class filbuf {
public:
	int size() const { return sz_; }
	friend istream& operator>> (istream& input, filbuf& p);
	filbuf(int init_cap = 0) {
		if((cap_ = init_cap) < 1) cap_ = 1;
		buffer = new char[cap_];
		buffer[sz_ = 0] = 0;
	}
	~filbuf() { delete buffer; }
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

istream& operator>> (istream& input, filbuf& p) {
	int c;
	p.clear();
	for(c=input.get(); c!=EOF; c=input.get()) p.append(c);
	p.done();
	return input;
}		

template <class S, class V>
class SelfMatchCallback : public DepthFirstCallback<S,V> {
public:
	virtual void callback(SuffixNode<S,V>* node) {
		if(breadth == 0) breadth = 1;
		cout << node->longkey().size() << "\t" << breadth << "\t" << depth << "\t" << branches << endl;
		if(next) {
			next->breadth += breadth;
			next->depth = max(next->depth, depth + 1);
			next->branches++;
		}
	}
	virtual DepthFirstCallback<S,V>* push() {
		return new SelfMatchCallback<S,V>(this);
	}
	virtual DepthFirstCallback<S,V>* pop() {
		SelfMatchCallback<S,V>* s = this->next;
		this->next = 0;
		delete this;
		return s;
	}
	SelfMatchCallback() {
		next = 0; breadth = depth = branches = 0;
	}
	SelfMatchCallback(SelfMatchCallback<S,V>* stack) {
		next = stack; breadth = depth = branches = 0;
	}
	virtual ~SelfMatchCallback() {
		if(next) delete next;
	}
	
private:
	SelfMatchCallback* next;
	int breadth;
	int depth;
	int branches;
};

int main(int argc, char* argv[]) {
	int pre_args = 1;
	int arg_index = pre_args;
	if(argc == pre_args) arg_index--;
	filbuf search(1024);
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
		(*file) >> search;
		SuffixTree<char const*, char> t(search.buffer);
		cout << "# " << shortname << endl << "# len\tbreadth\tdepth\tbranches" << endl;
		SelfMatchCallback<char const*, char> report;
		t.root()->depthfirst(&report);
		delete file;
	}
	return 0;
}

