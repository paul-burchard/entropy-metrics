/*
Suffix tree for fuzzy sequence matching with both copy/paste and
insertion errors.

Copyright (c) 1995 by Paul Burchard.
Distributed under terms of the GNU Lesser General Public License, version 2.1 (LGPL 2.1).

$Header: /u/burchard/src/fuzzymatch/c++/RCS/SuffixTree.C,v 1.6 1995/09/18 02:12:02 burchard Exp burchard $
*/

#ifndef _SuffixTree_C
#define _SuffixTree_C

#include "SuffixTree.H"
#include "Slice.H"
#include <math.h>


char const* InconsistencyError = "InconsistencyError";
char const* ValueError = "ValueError";

template <class V, class P> static inline void undefine_key(h_array<V,P>* seq, V const& key) {
	(*seq)[key] = (P)0;
}
template <class V, class P> static inline void undefine_key(d_array<V,P>* seq, V const& key) {
	seq->undefine(key);
}


template <class S, class V>
int SuffixNode<S,V>::for_matches_in(S s, MatchCallback<S,V>* state) {
	/*
	Iterate over longest exact matches starting within index range.
	
	The algorithm walks through the text string s, keeping
	s[i:j] a branching substring of the search string
	(corresponding to the full node v), and s[i:k] a
	substring of the search string (corresponding to a
	partial extension to v's branch w).
	
	The iteration callback function may alter the suffix tree as
	long as it does not change the described invariant relationship
	between i, j, k, v (although since w is regenerated after
	each call to f, its relationships need not be preserved).
	If the callback returns anything besides 0, the loop terminates
	and that value if returned.
	
	Note one difference from the reference below is that we do not
	use a special terminator character, with the result that some
	leaves may have an empty branch string.  This has no material
	effect on the algorithm, except that the node v must not be
	allowed to descend or shift to an empty leaf (but use that
	leaf's trunk instead).
	
	Algorithm from Chang and Lawler, "Approximate String Matching
	and Biological Applications", Algorithmica 12(4-5), pp. 327-344.
	*/
	SuffixNode<S,V>* v = this;
	SuffixNode<S,V>* w = 0;
	int value = 0;
	int lw = 0;
	int i, j, k;
	i = j = k = 0;
	while(s[i]) {
		w = (*v)[s[j]]; lw = (w ? w->suffix().size() : 0);
		while(j < k && w && lw <= k-j) {
			v = w; j += lw;
			w = (*v)[s[j]]; lw = (w ? w->suffix().size() : 0);
		}
		if(j == k && s[k]) {
			while(w && lw>0 && w->suffix()[k-j]==s[k]) {
				k++;
				if(lw == k-j) {
					v = w; j = k;
					w = (*w)[s[k]]; lw = (w ? w->suffix().size() : 0);
				}
			}
		}
		if(!(j == k || w)) {
			raise(InconsistencyError, "Corrupted suffix tree");
		} else {
			NodeSlice<S,V> src((j==k ? v : w), (j==k ? 0 : lw-(k-j)));
			value = state->callback(Match<S,V>(
				src, Slice<S,V>(s, i, i + src.size())));
			if(value) return value;
		}
		if(v->trunk()) {
			v = v->shift();
			if(!v) raise(InconsistencyError, "Corrupted suffix tree");
			if(v->trunk() && v->suffix().size() == 0) v = v->trunk();
		} else {
			j++;
			if(j > k) k++;
		}
		i++;
	}
	return 0;
}
template <class S, class V>
Match<S,V> SuffixNode<S,V>::bestmatch(S s) {
	/*
	Find longest exactly matching substring.
	
	Simple application of for_matches_in() method.
	Note starting out at non-root node is equivalent
	to "pre-matching" that full node.
	*/
	BestExactMatchCallback<S,V> state;
	for_matches_in(s, &state);
	return state.best;
}
template <class S, class V>
int SuffixNode<S,V>::size() const {
	int nbr = 0;
	V a_key;
	forall_defined(a_key, branch_) {
		SuffixNode<S,V>* br = branch_[a_key];
		if(br) nbr++;
	}
	return nbr;
}
template <class S, class V>
int SuffixNode<S,V>::depth() const {
	// Depth is zero if leaf; else one more than max depth of branches.
	int dep = 0;
	int nbr = 0;
	V a_key;
	forall_defined(a_key, branch_) {
		SuffixNode<S,V>* br = branch_[a_key];
		if(br) {
			dep = max(dep, br->depth());
			nbr++;
		}
	}
	if(nbr == 0) return 0;
	else return ++dep;
}
template <class S, class V>
int SuffixNode<S,V>::breadth() const {
	int leaf_ct = 0;
	int nbr = 0;
	V a_key;
	forall_defined(a_key, branch_) {
		SuffixNode<S,V>* br = branch_[a_key];
		if(br) {
			leaf_ct += br->breadth();
			nbr++;
		}
	}
	if(nbr == 0) leaf_ct = 1;
	return leaf_ct;
}
template <class S, class V>
void SuffixNode<S,V>::depthfirst(DepthFirstCallback<S,V>* state) {
	V a_key;
	forall_defined(a_key, branch_) {
		SuffixNode<S,V>* br = branch_[a_key];
		if(state) state = state->push();
		if(br) br->depthfirst(state);
		if(state) state = state->pop();
	}
	if(state) state->callback(this);
}
template <class S, class V>
void SuffixNode<S,V>::prune() {
	if(trunk_ && trunk_->branch_.defined(key_) && trunk_->branch_[key_]==this) {
		undefine_key(&trunk_->branch_, key_);
	}
	trunk_ = 0; key_ = 0; longkey_ = SuffixSlice<S,V>();
}
template <class S, class V>
void SuffixNode<S,V>::graft(SuffixNode<S,V>* a_trunk, SuffixSlice<S,V> a_longkey) {
	
	prune();
	if(a_trunk) {
		V a_key = (V)0;
		if(a_longkey.suffix().size() > 0) a_key = a_longkey.suffix()[0];
		if(a_trunk->branch_.defined(a_key)) {
			SuffixNode<S,V>* n = a_trunk->branch_[a_key];
			if(n && n->trunk() != a_trunk) raise(InconsistencyError, 
				"Node not a branch of its trunk");
			if(n) delete n; // will prune itself
		}
		a_trunk->branch_[a_key] = this;
 		trunk_ = a_trunk; key_ = a_key; longkey_ = a_longkey;
	}
}
template <class S, class V>
SuffixNode<S,V>::SuffixNode(SuffixNode<S,V>* a_trunk, SuffixSlice<S,V> a_longkey)
: key_(0), branch_((SuffixNode<S,V>*)0)
, refcount_(), partialQ_() {
	trunk_ = shift_ = 0; zerorefcount_ = 0;
	if(a_trunk) graft(a_trunk, a_longkey);
}
template <class S, class V>
void SuffixNode<S,V>::print(ostream& output, int nest_level) const {
	for(int i=0; i<nest_level; i++) output << "\t";
	output << longkey_;
	if(nest_level < 0) return;
	output << " {";
	int nbr = 0;
	V a_key;
	forall_defined(a_key, branch_) {
		SuffixNode<S,V>* br = branch_[a_key];
		if(br) {
			if(nbr == 0) output << endl;
			br->print(output, nest_level+1);
			nbr++;
		}
	}
	if(nbr > 0) for(int i=0; i<nest_level; i++) output << "\t";
	output << "}" << endl;
}
template <class S, class V>
ostream& operator<< (ostream& output, SuffixNode<S,V> const& node) {
	node.print(output, -1);
	return output;
}


template <class S, class V>
SuffixTree<S,V>::SuffixTree(S s) {
	root_ = 0;
	leaf_ = 0;
	querysize_ = 0;
	parse(s);
}
template <class S, class V>
SuffixTree<S,V>::~SuffixTree() {
	delete leaf_;
	delete root_;
}
template <class S, class V>
ostream& operator<< (ostream& output, SuffixTree<S,V> const& tree) {
	tree.root()->print(output);
	return output;
}
template <class S, class V>
void SuffixTree<S,V>::parse(S s) {
	/*
	Build suffix tree from search string/sequence.
	
	This iteration loop alters the suffix tree as it goes,
	but since it maintains the required invariants,
	it can use the SuffixNode::for_matches_in() loop.
	
	Algorithm from Chang and Lawler, "Approximate String Matching
	and Biological Applications", Algorithmica 12(4-5), pp. 327-344.
	*/
	if(root_) delete root_;
	root_ = new SuffixNode<S,V>();
	query_ = s;
	querysize_ = size(query_);
	if(leaf_) delete leaf_;
	leaf_ = new array<SuffixNode<S,V>*>(querysize_ + 1);

	BuildTreeCallback<S,V> state(this);
	root_->for_matches_in(s, &state);
	SuffixNode<S,V>* newleaf = new SuffixNode<S,V>(root_,
		SuffixSlice<S,V>(query_, querysize(), querysize()));
	buildprevshift(&state, newleaf);
	newleaf->setshift(root_);
}
template <class S, class V>
int SuffixTree<S,V>::buildtree(BuildTreeCallback<S,V>* state, Match<S,V> match) {
	SuffixNode<S,V>* old = match.source().node();
	int t = match.source().truncation();
	SuffixSlice<S,V> split = old->longkey();
	SuffixNode<S,V>* ins = old;
	if(t > 0) {
		// Must create new insertion point with truncated suffix.
		// This node is temporarily unshiftable.
		SuffixNode<S,V>* trunk = old->trunk();
		old->prune();
		int splitlen = split.size();
		ins = new SuffixNode<S,V>(trunk, split(0, splitlen-t));
		split.setmb(split.ub() - t);
		old->graft(ins, split);
	}
	// Create new leaf and place it under the insertion point.
	// It will shift to the next iteration's leaf.
	int inslen = ins->longkey().size();
	SuffixNode<S,V>* newleaf = new SuffixNode<S,V>(ins,
		SuffixSlice<S,V>(query_, match.target().lb(), querysize(),
		match.target().lb() + inslen));
	
	// Fill in shift links for nodes created during prev iteration.
	if(ins == old) buildprevshift(state, newleaf);
	else buildprevshift(state, newleaf, ins);
	return 0;
}
template <class S, class V>
void SuffixTree<S,V>::buildprevshift(BuildTreeCallback<S,V>* state,
	SuffixNode<S,V>* newleaf, SuffixNode<S,V>* frag) {
	
	// Previous leaf shifts to the current leaf.
	(*leaf_)[state->thisleaf++] = newleaf;
	if(state->prevleaf) state->prevleaf->setshift(newleaf);
	state->prevleaf = newleaf;
	
	// The shift of the previously created fragment (if any) is
	// the truncation of the current leaf node by the suffix length
	// of the previous leaf node (since the previous fragment was
	// exactly that truncation of the _previous_ leaf node).  A node
	// equal to this truncation must, by now, have been created.
	if(state->prevfrag) {
		SuffixNode<S,V>* shifted = newleaf;
		while(shifted->trunk()
			&& state->prevtrunc >= shifted->suffix().size()) {
			state->prevtrunc = state->prevtrunc - shifted->suffix().size();
			shifted = shifted->trunk();
		}
		if(state->prevtrunc > 0) {
			raise(InconsistencyError, "Suffix tree corrupted during build");
		}
		state->prevfrag->setshift(shifted);
	}
	if(frag) {
		state->prevfrag = frag;
		state->prevtrunc = newleaf->suffix().size();
	} else {
		state->prevfrag = 0;
		state->prevtrunc = 0;
	}
}
template <class S, class V>
Match<S,V> SuffixTree<S,V>::bestmatch(S s, int max_err_count) {
	/*
	Find matching substring with fewest copy/paste and insert errors.
	
	The error is the maximum directional one-pass error count
	when only paste and insert operations are allowed.
	
	There are two key points in the algorithm.  First, substring
	matching statistics obtained as in Chang and Lawler allow us
	to easily identify the best way of pasting together the
	text string ("horizontal") out of pieces of the search string
	("vertical").  Second, careful caching of the horizontal
	matching statistics inside the suffix tree allows us to
	efficiently calculate the inverse matching statistics, i.e.,
	the longest substring at any point of the vertical string
	which exactly matches some subtring of the (changing) portion
	of the horizontal string that lies in the search window.
	Given the inverse matching statistics, we find the best way
	to paste the vertical string out of pieces of the horizontal
	in the same way as before.
	
	The algorithm is implemented using queues which hold the
	matching statistics for the current search window.  Pushing
	and popping the queues automatically handles the corresponding
	caching in the suffix tree.  The search window is divided
	between two queues, the full match queue, which holds text
	locations for which the best exact match is contained within
	the window, and the partial match queue, which holds text
	locations for which the best exact match extends at least to
	the end of the search window (the division point is not always
	uniquely determined).
	
	For each text location, we try to skip forward horizontally in
	a greedy way using best matches.  Once our error allowance has
	been exhausted, we probe vertically (using cached statistics)
	to see how far we can skip vertically given the error allowance.
	If we fail to cross the vertical string, we move the entire
	search process forward horizontally by one letter.  Otherwise,
	we have found the best match so far; we record it, decrease our
	error allowance, narrow the search window without moving forward,
	and redo the vertical probe.
	
	Algorithm from Paul Burchard, "Cut-Paste Metrics: A More Natural
	Approach to String Matching", preprint.
	*/
	if(max_err_count < 1) {
		Match<S,V> best = root_->bestmatch(s);
		if(best.target().size() >= querysize()) return best;
		else raise(ValueError, "No perfect substring match found");
	}
	BestFuzzyMatchCallback<S,V> state(this, max_err_count);
	root_->for_matches_in(s, &state);
	state.eof = 1;
	checkbestfuzzy(&state, Match<S,V>()); // use up buffered input
	Match<S,V> best = state.best;
	int errgoal = state.errgoal;
	if(best.target().size() <= 0 || errgoal > max_err_count) {
		; //!!! raise(ValueError, "No substring match with few enough copy/paste/insert errors");
	}
	return best;
}
template <class S, class V>
int SuffixTree<S,V>::checkbestfuzzy(BestFuzzyMatchCallback<S,V>* state, Match<S,V> match) const {
	// Restore loop variables.
	BiQueue< Match<S,V> >& horiz = state->horiz;
	BiQueue<int>& hskip = state->hskip;
	FullMatchQueue<S,V>& fullQ = state->fullQ;
	PartialMatchQueue<S,V>& partialQ = state->partialQ;
	BiQueue< Match<S,V> >& pendingQ = state->pendingQ;
	
	// Allow this iterator to be used after EOF for cleanup.
	// At the same time, make iterator a no-op if we've already found
	// a complete exact match.
	//
	// Make sure that if the search window is narrowed (after getting
	// a new best match), we reprocess the input letters that have
	// been dumped back in the pending queue before going back to
	// the outside loop for more input.
	//
	if(state->errgoal <= 0) return 0;
	if(!state->eof) pendingQ.push(match);
	while(!pendingQ.empty() ||
		state->eof && (!fullQ.empty() || !partialQ.empty())) {

		// This is the greedy algorithm for finding the best sequence
		// of disjoint exact substring matches.  Note that zero-length
		// matches effectively take care of insertion errors -- but
		// this is based on the assumption that insertion and paste
		// errors have the same cost.
		//
		// Fill partial match queue from pending input queue until
		// full and partial match queues cover exactly errgoal
		// horizontal skips.  If we hit the end of pending input
		// before that happens, call back for more input.  (But at
		// EOF, we have to settle for as many skips as we can get.)
		//
		// In most cases, the horizontal skips can be reused from
		// iteration to iteration, because the list of skips will
		// typically eventually merge with either the previous one,
		// or the previous one with its first element deleted.
		// Since the algorithm spends most of its time generating
		// horizontal skips in a typical search, this is a huge
		// practical speedup (although it has no effect on the
		// worst-case asymptotics).  The invariants we require are
		// that the entire list advance by skips, and be no longer
		// than errgoal.
		//
		int hlen = horiz.size();
		int hidx = 0;
		int hpos = 0;
		for(int q=0; q<3; q++) {
			BiQueue< Match<S,V> >* queue =
				(q==0 ? &fullQ : (q==1 ? &partialQ : &pendingQ));
			int qlen = queue->size();
			while(hpos < qlen && hidx < state->errgoal) {
				Match<S,V> m = (*queue)[hpos];
				int skip = max(1, m.target().size());
				if(hidx >= hlen) {
					horiz.push(m);
					hskip.push(skip);
					hlen++;
				} else if(horiz[hidx].target().lb() == m.target().lb()) {
					m = horiz[hidx = hlen - 1];
					hpos = m.target().lb() - queue->first().target().lb();
					skip = max(1, m.target().size());
				} else if(hidx < hlen-1
					&& horiz[hidx+1].target().lb() == m.target().lb()){
					horiz.delete_entry(hidx);
					hskip.delete_entry(hidx);
					hlen--;
					m = horiz[hidx = hlen - 1];
					hpos = m.target().lb() - queue->first().target().lb();
					skip = max(1, m.target().size());
				} else {
					horiz.replace_entry(hidx, m);
					hskip.replace_entry(hidx, skip);
				}
				hidx++; hpos += skip;
			}
			hpos -= qlen;
			if(hpos < 0) break;
		}
		if(hlen == 0) return 0;
		int bdy = horiz.last().target().lb() +
			max(1, horiz.last().target().size()) - 1;
		while(!pendingQ.empty() && pendingQ.first().target().lb()<=bdy) {
			partialQ.push(pendingQ.pop());
		}
		if(!state->eof) {
			// Check if we need to go back for more input.
			if(hlen < state->errgoal) return 0;
			else if(!partialQ.empty()) {
				if(partialQ.last().target().lb() < bdy) return 0;
			}
			else if(!fullQ.empty()) {
				if(fullQ.last().target().lb() < bdy) return 0;
			}
			else return 0;
		}
		
		// Fill full match queue from partial match queue until
		// exactly one item less than one horizontal skip is left
		// in the partial queue.
		//
		// All the items in the partial match queue extend at least
		// to the end of the current search window, possibly further.
		// Since we only want to use text from the search window,
		// the effective length of such a partial match is therefore
		// determined purely by its starting location, rather than
		// the node truncation which defines the full match there.
		//
		bdy = horiz.last().target().lb();
		while(!partialQ.empty() && partialQ.first().target().lb()<=bdy) {
			fullQ.push(partialQ.pop());
		}
		
		// Perform vertical probe to see if we can cover the search
		// string in no more than errgoal vertical skips.  Vertical
		// best matches are found by travelling up the suffix tree
		// from the leaf for that position and checking for reference
		// counts of more and more truncated versions of that leaf.
		//
		// If the length of the search string is greater than
		// errgoal*(2*maxhskip-1) we can dispense with the probe
		// a priori, where maxhskip is the maximum length of
		// horizontal skips (so that no horizontal match can
		// exceed 2*maxhskip-1 in length).
		//
		// The probe will be repeated with a narrower search window
		// if (and only if) we find a new best match.
		//
		int vlen = 0;
		int vpos = state->errgoal*(2*hskip.max() - 1);
		while(vlen <= state->errgoal && vpos >= querysize()) {
			vlen = 0; vpos = 0;
			while(vlen < state->errgoal && vpos < querysize()) {
				SuffixNode<S,V>* node = (*leaf_)[vpos];
				int vmatchlen = max(fullQ.bestmatchlen(node),
					partialQ.bestmatchlen(node));
				vlen++; vpos += max(1, vmatchlen);
			}
			// If new best match, tighten criteria and repeat probe.
			// Unless of course we have an exact match; in that case
			// bail out of the loop.
			//
			// We have to reverse the queue directions to do this,
			// but the total amount of reverse queueing is bounded by
			// O(max_err_count*querysize) over the entire run due
			// to the racheting effect.
			//
			// Note that the horizontal skip list can never become
			// empty this way, except at the end of the text, or
			// if we find an exact match (in either case, we are done).
			//
			if(vlen <= state->errgoal && vpos >= querysize()) {
				int errfound = max(hlen, vlen);
				state->best = Match<S,V>(
					NodeSlice<S,V>((*leaf_)[0], 0),
					Slice<S,V>(horiz.first().target().whole(),
						horiz.first().target().lb(),
						horiz.last().target().ub()),
						log(errfound)/log(2));
				if(hlen > 1) {
					int bdy = horiz.last(2).target().lb();
					while(!fullQ.empty() && fullQ.last().target().lb()>bdy) {
						partialQ.unpop(fullQ.unpush());
					}
				}
				int bdy = horiz.last().target().lb();
				while(!partialQ.empty() && partialQ.last().target().lb()>=bdy) {
					pendingQ.unpop(partialQ.unpush());
				}
				horiz.pop();
				hskip.pop();
				hlen--;
				state->errgoal = errfound - 1;
				if(state->errgoal <= 0 || hlen == 0) {
					return 1;
				}
			}
		}
		// Discard first letter, moving algorithm forward to
		// next text location.
		//
		if(!fullQ.empty()) fullQ.pop();
		else if(!partialQ.empty()) partialQ.pop();
		else if(!pendingQ.empty()) pendingQ.pop();
	}
	return 0;
}

#endif /* !defined(_SuffixTree_C) */


