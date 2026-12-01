'''Fuzzy sequence matching allowing copy/paste and insertion errors.

Copyright (c) 1995 by Paul Burchard.
Distributed under terms of the GNU Lesser General Public License, version 2.1 (LGPL 2.1).

$Header: /u/burchard/src/fuzzymatch/python/RCS/FuzzyMatch.py,v 1.10 1995/09/18 02:04:33 burchard Exp burchard $

For more info see triple-quoted docstrings below.
'''

from Slice import *
from Tree import *
from BiQueue import *
from math import log

DEBUG = 1
UnimplementedError = 'UnimplementedError'


class Match:
	# public:
	# Slice self.source
	# Slice self.target
	# Number self.distance
	
	def __init__(self, source, target, distance = 0):
		self.source, self.target, self.distance = source, target, distance
	
	if DEBUG:
		def __repr__(self):
			return repr(self.source)+' => '+repr(self.target)


class SuffixSlice(Slice):
	Super = Slice
	# public (read only):
	# Integer self.mb
	# Slice self.suffix
	
	def setmb(self, midBound):
		return self.setbounds(self.lb, self.ub, midBound)
	
	def setlb(self, lowerBound):
		return setbounds(lowerBound, self.ub, self.mb)
	
	def setub(self, upperBound):
		return setbounds(self.lb, upperBound, self.mb)
	
	def setbounds(self, lowerBound, upperBound, midBound = None):
		self.mb = midBound
		SuffixSlice.Super.setbounds(self, lowerBound, upperBound)
		if self.suffix is None:  pass
		elif midBound is not None:
			self.suffix.setbounds(midBound, upperBound)
		elif upperBound is not None:
			self.suffix.setbounds(upperBound, upperBound)
		else:
			lseq = len(self.whole)
			self.suffix.setbounds(lseq, lseq)
		if self.suffix is None:  self.mb = None
		else:  self.mb = self.suffix.lb
	
	def __init__(self, sequence, lowerBound, upperBound, midBound = None):
		self.suffix = None
		self.mb = midBound
		SuffixSlice.Super.__init__(self, sequence, lowerBound, upperBound)
		if midBound is not None:
			self.suffix = SuffixSlice.Super(sequence, midBound, upperBound)
		elif upperBound is not None:
			self.suffix = SuffixSlice.Super(sequence, upperBound, upperBound)
		else:
			lseq = len(sequence)
			self.suffix = SuffixSlice.Super(sequence, lseq, lseq)
		if self.suffix is None:  self.mb = None
		else:  self.mb = self.suffix.lb
	
	def __getslice__(self, i, j):
		if i < 0:  i = 0
		if j < 0:  j = 0
		#!!! not fully safe
		return self.__class__(self.whole,
			self.wholify(i), self.wholify(j), self.mb)
	
	def __str__(self):
		indent, sep = '', ''
		if hasattr(self, 'indent'):  indent = self.indent
		if hasattr(self, 'sep'):  sep = self.sep
		prefix = Slice(self.whole, self.lb, self.mb)
		return indent+str(prefix)+sep+str(suffix)

	if DEBUG:
		def __repr__(self):
			if self.whole is None or self.suffix is None:  return \
				'"'+str(self)+'"+"'+\
				'"@['+repr(self.lb)+':'+repr(self.mb)+':'+repr(self.ub)+']'
			else:
				lb = self.lb
				if lb is None:  lb = 0
				return \
				'"'+str(self.whole[lb:lb+len(self)-len(self.suffix)])+\
				'"+"'+str(self.suffix)+\
				'"@['+repr(self.lb)+':'+repr(self.mb)+':'+repr(self.ub)+']'


class NodeSlice(SuffixSlice):
	Super = SuffixSlice
	# public (read only):
	# SuffixNode self.node
	# Integer self.truncation
	
	def __init__(self, node = None, trunc = 0):
		# Unwind overtruncation back toward the root of the suffix tree.
		if trunc < 0:
			raise IndexError, 'NodeSlice with negative truncation'
		if node is None:
			if trunc > 0:  raise IndexError, 'NodeSlice of negative length'
			else:  NodeSlice.Super.__init__(self, None, 0, 0, 0)
		else:
			while node is not None and (node.suffix is None or \
			len(node.suffix)<=trunc>0) and node.trunk is not None:
				if node.suffix is not None:
					trunc = trunc - len(node.suffix)
				node = node.trunk
			if node.longkey is None:
				if trunc > 0:
					raise IndexError, 'NodeSlice of negative length'
				NodeSlice.Super.__init__(self, None, 0, 0, 0)
			else:
				slice = node.longkey
				if trunc > 0:  ub = slice.wholify(-trunc)
				else:  ub = slice.ub
				NodeSlice.Super.__init__(self,
					slice.whole, slice.lb, ub, slice.mb)
		self.node = node
		self.truncation = trunc
	
	def __getslice__(self, i, j):
		if i < 0:  i = 0
		if j < 0:  j = 0
		# This subclass does not extend same constructors, so be careful.
		if i:  return NodeSlice.Super(self.whole,
			self.wholify(i), self.wholify(j), self.mb)
		else:  return NodeSlice(self.node, self.truncation + len(self) - j)


class FullMatchQueue(BiQueue):
	'''Queue which maintains reference counts for full exact matches.
	
	These are specialized queues designed to dynamically invert
	substring matching statistics.  We want to be able to travel
	up the suffix tree and determine the longest substring at a
	given point of the search string which occurs in the text.
	Therefore, the reference counts for each text match must be
	propagated from its suffix node to all the ancestors and shifts
	in the search tree.  (Shifts come automatically through the
	queueing process.)
	
	Furthermore, at the exact node corresponding to a full text
	match (and its shifts), we must be able to quickly determine
	the smallest truncation of that node achieved by text matches
	occurring within the current search window.  Thus, more
	detailed refcounts by truncation are required.  We also assume
	the minimum nonzero truncation can be determined in constant time.
	Thus, these truncation refcounts should be stored in a sparse
	array, to keep insertion time (with minimum memoization) from
	becoming linear, and storage from becoming quadratic, in the
	length of the search string.
	'''
	Super = BiQueue

	def bestmatchlen(self, node):
		while node.trunk is not None:
			if node._zerorefcount > 0:
				return len(node.longkey)
			elif len(node._refcount) > 0:
				return len(node.longkey) - \
					min(node._refcount.keys()) #!!! should use SparseList
			node = node.trunk
		return 0

	def refincr(self, m):
		node = m.source.node
		t = m.source.truncation
		while node.trunk is not None:
			if t <= 0:
				node._zerorefcount = node._zerorefcount + 1
			else:
				c = node._refcount
				try:  c[t] = c[t] + 1
				except KeyError:  c[t] = 1 #!!! shouldn't need KeyError
			node = node.trunk
			t = 0
	
	def refdecr(self, m):
		node = m.source.node
		t = m.source.truncation
		while node.trunk is not None:
			if t <= 0:
				n = node._zerorefcount - 1
				if n < 0:  raise InconsistencyError, \
					'Bad refcount for FullMatchQueue entry'
				node._zerorefcount = n
			else:
				c = node._refcount
				try:
					n = c[t] - 1
				except KeyError: #!!! shouldn't need KeyError
					raise InconsistencyError, \
						'Bad refcount for FullMatchQueue entry'
				if n < 0:  raise InconsistencyError, \
					'Bad refcount for FullMatchQueue entry'
				if n > 0:  c[t] = n
				else:  del c[t] #!!! should be sparse list
			node = node.trunk
			t = 0
	
	def pop(self):
		m = FullMatchQueue.Super.pop(self)
		self.refdecr(m)
		return m
	
	def push(self, m):
		FullMatchQueue.Super.push(self, m)
		self.refincr(m)
	
	def unpush(self):
		m = FullMatchQueue.Super.unpush(self)
		self.refdecr(m)
		return m
	
	def unpop(self, m):
		FullMatchQueue.Super.unpop(self, m)
		self.refincr(m)
	
	def __setitem__(self, key, item):
		self.refdecr(self[key])
		FullMatchQueue.Super.__setitem__(self, key, item)
		self.refincr(item)
	
	def __delitem__(self, key):
		self.refdecr(self[key])
		FullMatchQueue.Super.__delitem__(self, key)


class PartialMatchQueue(BiQueue):
	'''Queue which maintains reference counts for partial exact matches.
	
	These are specialized queues designed to dynamically invert
	substring matching statistics.  We want to be able to travel
	up the suffix tree and determine the longest substring at a
	given point of the search string which occurs in the text.
	Therefore, the reference counts for each text match must be
	propagated from its suffix node to all the ancestors and shifts
	in the search tree.  (Shifts come automatically through the
	queueing process.)
	
	Partial text matches by definition extend at least to the end
	of the search window, and so their truncation at a node is not fixed,
	but	instead controlled solely by the current location of the end of
	the search window.  Thus, the smallest truncation will come from
	the leftmost partial match queue entry, and we simply need to keep
	a subqueue of relevant partial matches at each node.  (Since refcounts
	are propagated to ancestors, we may even get negative truncations,
	which should be clamped to zero.)
	
	Note that travel up the suffix tree can yield longer and longer best
	matches, until zero truncation is achieved.  Therefore, when checking,
	we must travel until zero truncation is found (either due to the
	full or partial match queues).
	'''
	Super = BiQueue
	
	def bestmatchlen(self, node):
		if self.isempty():  return 0
		maxlen = 0
		ub = self.last().target.lb + 1
		while node.trunk is not None:
			if node._zerorefcount > 0:
				return max(maxlen, len(node.longkey))
			elif not node._partialQ.isempty():
				nodelen = len(node.longkey)
				lb = node._partialQ.first().target.lb
				if ub - lb >= nodelen:  return max(maxlen, nodelen)
				else:  maxlen = max(maxlen, ub - lb)
			node = node.trunk
		return maxlen
	
	def pop(self):
		m = PartialMatchQueue.Super.pop(self)
		node = m.source.node
		while node.trunk is not None:
			node._partialQ.pop()
			node = node.trunk
		return m
	
	def push(self, m):
		PartialMatchQueue.Super.push(self, m)
		node = m.source.node
		while node.trunk is not None:
			node._partialQ.push(m)
			node = node.trunk
	
	def unpush(self):
		m = PartialMatchQueue.Super.unpush(self)
		node = m.source.node
		while node.trunk is not None:
			node._partialQ.unpush()
			node = node.trunk
		return m
	
	def unpop(self, m):
		PartialMatchQueue.Super.unpop(self, m)
		node = m.source.node
		while node.trunk is not None:
			node._partialQ.unpop(m)
			node = node.trunk
	
	def __setitem__(self, key, item):
		raise UnimplementedError, \
			'Random access to PartialMatchQueue not implemented'
	
	def __delitem__(self, key):
		raise UnimplementedError, \
			'Random access to PartialMatchQueue not implemented'


class SuffixNode(Node):
	'''Suffix tree decomposition of sequence for searching and compression.
	
	Suffix tree nodes use "long keys" for assignment and creation
	operations and "short keys" for lookup and deletion.  The
	long key of a node is a SuffixSlice, while the short key
	is the first element of that slice's suffix (or the empty
	tuple () if the suffix is empty).
	
	The prefix part of the long key of a node should be an equal
	sequence to the entire long key of the trunk of that node.
	(However, the grafting methods do not explicitly enforce
	this expensive condition.)
	'''
	Super = Node
	# public:
	# SuffixNode self.shift
	# public (read only):
	# SuffixSlice self.longkey
	# Slice self.suffix
	#
	# private (for use by associated queue classes):
	# SparseList self._refcount
	# Integer self._zerorefcount
	# BiQueue self._partialQ
	#
	# temporary private (used during search):
	# Match self._best
	
	def for_matches_in(self, s, f, indices = None):
		'''Iterate over longest exact matches starting within index range.
		
		The algorithm walks through the text string s, keeping
		s[i:j] a branching substring of the search string
		(corresponding to the full node v), and s[i:k] a
		substring of the search string (corresponding to a
		partial extension to v's branch w).
		
		The iteration body function f may alter the suffix tree as
		long as it does not change the described invariant relationship
		between i, j, k, v (although since w is regenerated after
		each call to f, its relationships need not be preserved).
		If f returns anything besides None, the loop terminates and
		that value if returned.
		
		Note one difference from the reference below is that we do not
		use a special terminator character, with the result that some
		leaves may have an empty branch string.  This has no material
		effect on the algorithm, except that the node v must not be
		allowed to descend or shift to an empty leaf (but use that
		leaf's trunk instead).
		
		Algorithm from Chang and Lawler, "Approximate String Matching
		and Biological Applications", Algorithmica 12(4-5), pp. 327-344.
		'''
		def trybranch(node, seq, index):
			try:  key = seq[index]
			except IndexError:  key = ()
			try:  branch = node[key]
			except (KeyError, IndexError):  branch = None
			if branch is not None:
				suffix = branch.suffix
				if suffix is None:  return branch, None, 0
				else:  return branch, suffix, len(suffix)
			else:  return None, None, 0
		
		if indices is None:  indices = range(len(s))
		if len(indices) == 0:  return None
		v = self
		j, k, l = indices[0], indices[0], indices[-1]
		for i in indices:
			w, sw, lw = trybranch(v, s, j)
			while j < k and w is not None and lw <= k-j:
				v, j = w, j + lw
				w, sw, lw = trybranch(v, s, j)
			if j == k:
				while k<=l and w is not None and lw>0 and sw[k-j]==s[k]:
					k = k + 1
					if lw == k-j:
						v, j, (w, sw, lw) = w, k, trybranch(w, s, k)
			if j == k:  src = NodeSlice(v, 0)
			elif w is not None:  src = NodeSlice(w, lw-(k-j))
			else:  raise InconsistencyError, 'Corrupted suffix tree'
			value = f(Match(src, Slice(s, i, i + len(src))))
			if value is not None:  return value
			if v.trunk is not None:
				v = v.shift
				if v is None: raise InconsistencyError, 'Corrupted suffix tree'
				if v.trunk and len(v.suffix) == 0:  v = v.trunk
			else:
				j = j + 1
				if j > k:  k = k + 1

	def bestmatch(self, s):
		'''Find longest exactly matching substring.
		
		Simple application of for_matches_in() method.
		Note starting out at non-root node is equivalent
		to "pre-matching" that full node.
		'''
		best = Match(NodeSlice(self, 0), Slice(s, 0, 0))
		self._best = best
		try:
			self.for_matches_in(s, self._checkbestexact)
		finally:
			best = self._best
			del self._best
		return best

	def _checkbestexact(self, match):
		if len(match.source) > len(self._best.source):  self._best = match

	def _prune(self):
		SuffixNode.Super._prune(self)
		self.longkey, self.suffix = None, None

	def _graft(self, trunk = None, branch = None):
		SuffixNode.Super._graft(self, trunk, branch)
		if branch.suffix is not None and len(branch.suffix) > 0:
			self._key = branch.suffix[0]
		else:
			self._key = ()
		self.longkey, self.suffix = branch, branch.suffix
	
	def __init__(self, trunk = None, branch = None):
		if trunk is not None and branch is not None:
			SuffixNode.Super.__init__(self, trunk, branch)
			self.longkey = branch
		else:
			SuffixNode.Super.__init__(self)
			self.longkey = SuffixSlice(None, 0, 0, 0)
		self.suffix = self.longkey.suffix
		self.shift = None
		
		# preset attributes for fuzzy match algorithm
		# to save the need for exception handling later
		self._refcount = {} #!!! should be sparse list
		self._zerorefcount = 0
		self._partialQ = BiQueue()

	def __setitem__(self, key, item):
		# Core assignment method; translate to short keys.
		if key.suffix is not None and len(key.suffix) > 0:
			shortkey = key.suffix[0]
		else:
			shortkey = ()
		if self._branch.has_key(shortkey):
			n = self._branch[shortkey]
			try:
				if n.trunk != self:  raise InconsistencyError, \
					'Node not a branch of its trunk'
				n._prune()
			except AttributeError:  pass
		self._branch[shortkey] = item
		try:  item._graft(self, key)
		except AttributeError:  pass

	def __str__(self):
		return str(self.longkey)

	if DEBUG:
		def __repr__(self):
			if self.shift is None:
				return repr(self.longkey)+' '+repr(self._branch)
			else:
				return repr(self.longkey)+'->'+repr(self.shift.longkey)+\
					' '+repr(self._branch)


class SuffixTree(Tree):
	Super = Tree
	# public (read only):
	# Sequence self.query
	# Integer self.querylen
	# List self.leaf
	#
	# private:
	# SuffixTree.FuzzySearch self._search
	#
	# temporary private (used only during tree build):
	# SuffixNode self._prevleaf
	# SuffixNode self._prevfrag
	# Integer self._prevtrunc
	
	def parse(self, s):
		'''Build suffix tree from search string/sequence.
		
		This iteration loop alters the suffix tree as it goes,
		but since it maintains the required invariants,
		it can use the SuffixNode.for_matches_in() loop.
		
		Algorithm from Chang and Lawler, "Approximate String Matching
		and Biological Applications", Algorithmica 12(4-5), pp. 327-344.
		'''
		self.query = s
		self.querylen = len(self.query)
		self.leaf = []
		self._prevleaf, self._prevfrag, self._prevtrunc = None, None, 0

		try:
			self.root.for_matches_in(s, self._buildtree)
			leaf = SuffixNode(self.root,
				SuffixSlice(self.query, self.querylen, None, self.querylen))
			self._buildprevshift(leaf)
			leaf.shift = self.root
		finally:
			del self._prevleaf
			del self._prevfrag
			del self._prevtrunc
	
	def _buildtree(self, match):
		old = match.source.node
		t = match.source.truncation
		split = old.longkey
		ins = old
		
		if t > 0 and split is not None:
			# Must create new insertion point with truncated suffix.
			# This node is temporarily unshiftable.
			trunk = old.trunk
			old.prune()
			ins = SuffixNode(trunk, split[:-t])
			split.setmb(split.wholify(-t))
			old.graft(ins, split)
		
		# Create new leaf and place it under the insertion point.
		# It will shift to the next iteration's leaf.
		if ins.longkey is None:  inslen = 0
		else:  inslen = len(ins.longkey)
		leaf = SuffixNode(ins, SuffixSlice(self.query,
			match.target.lb, None, match.target.lb + inslen))
		
		# Fill in shift links for nodes created during prev iteration.
		if ins is old:  self._buildprevshift(leaf)
		else:  self._buildprevshift(leaf, ins)
	
	def _buildprevshift(self, leaf, frag = None):
		# Previous leaf shifts to the current leaf.
		self.leaf.append(leaf)
		if self._prevleaf is not None:
			self._prevleaf.shift = leaf
		self._prevleaf = leaf
		
		# The shift of the previously created fragment (if any) is
		# the truncation of the current leaf node by the suffix length
		# of the previous leaf node (since the previous fragment was
		# exactly that truncation of the _previous_ leaf node).  A node
		# equal to this truncation must, by now, have been created.
		if self._prevfrag is not None:
			shifted = leaf
			while shifted.trunk is not None \
				and self._prevtrunc >= len(shifted.suffix):
				self._prevtrunc = self._prevtrunc - len(shifted.suffix)
				shifted = shifted.trunk
			if self._prevtrunc > 0:
				raise InconsistencyError, 'Suffix tree corrupted during build'
			self._prevfrag.shift = shifted
		if frag is not None:
			self._prevfrag = frag
			self._prevtrunc = len(leaf.suffix)
		else:
			self._prevfrag = None
			self._prevtrunc = 0

	class FuzzySearch:
		'''Data container for main loop of fuzzy search algorithm.
		'''
		# public:
		# Match self.best
		# Integer self.errgoal
		# List self.horiz
		# List self.hskip
		# FullMatchQueue self.fullQ
		# PartialMatchQueue self.partialQ
		# BiQueue self.pendingQ
		
		def reset(self, maxerr = 0):
			self.best = None
			self.errgoal = int(maxerr + 1)
			self.horiz = []
			self.hskip = []
			while not self.fullQ.isempty():  self.fullQ.pop()
			while not self.partialQ.isempty():  self.partialQ.pop()
			while not self.pendingQ.isempty():  self.pendingQ.pop()
		
		def __init__(self, tree, maxerr = 0):
			self.errgoal = int(maxerr + 1)
			self.fullQ = FullMatchQueue(self.errgoal*tree.querylen + 1)
			self.partialQ = PartialMatchQueue(tree.querylen + 2)
			self.pendingQ = BiQueue(self.errgoal*tree.querylen + 1)
			self.reset(maxerr)
	
		def __del__(self):
			self.reset()
	
	def bestmatch(self, s = '', maxerr = 0):
		'''Find matching substring with fewest copy/paste and insert errors.
		
		The error is the maximum directional one-pass error count
		when only paste and insert operations are allowed.
		
		There are two key points in the algorithm.  First, substring
		matching statistics obtained as in Chang and Lawler allow us
		to easily identify the best way of pasting together the
		text string ("horizontal") out of pieces of the search string
		("vertical").  Second, careful memoization of the horizontal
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
		memoization in the suffix tree.  The search window is divided
		between two queues, the full match queue, which holds text
		locations for which the best exact match is contained within
		the window, and the partial match queue, which holds text
		locations for which the best exact match extends at least to
		the end of the search window (the division point is not always
		uniquely determined).
		
		For each text location, we try to skip forward horizontally in
		a greedy way using best matches.  Once our error allowance has
		been exhausted, we probe vertically (using memoized statistics)
		to see how far we can skip vertically given the error allowance.
		If we fail to cross the vertical string, we move the entire
		search process forward horizontally by one letter.  Otherwise,
		we have found the best match so far; we record it, decrease our
		error allowance, narrow the search window without moving forward,
		and redo the vertical probe.
		
		Algorithm from Paul Burchard, "Cut-Paste Metrics: A More Natural
		Approach to String Matching", preprint.
		'''
		if maxerr < 1:
			match = self.root.bestmatch(s)
			if len(match.target) >= self.querylen:  return match
			else:  raise ValueError, 'No perfect substring match found'
		self._search.reset(maxerr)
		best = None
		
		try:
			self.root.for_matches_in(s, self._checkbestfuzzy)
			self._checkbestfuzzy(None)  # use up buffered input
		finally:
			best = self._search.best
			errgoal = self._search.errgoal
			self._search.reset()
		if best is None or errgoal > maxerr:
			raise ValueError, 'No substring match with ' + \
				str(maxerr) + ' or fewer copy/paste/insert errors'
		return best
	
	def _checkbestfuzzy(self, match):
		# Restore loop variables.
		search = self._search
		horiz, hskip = search.horiz, search.hskip
		fullQ, partialQ, pendingQ = search.fullQ, search.partialQ, search.pendingQ
		
		# Allow this iterator to be used after EOF for cleanup.
		# At the same time, make iterator a no-op if we've already found
		# a complete exact match.
		#
		# Make sure that if the search window is narrowed (after getting
		# a new best match), we reprocess the input letters that have
		# been dumped back in the pending queue before going back to
		# the outside loop for more input.
		#
		if search.errgoal <= 0:  return None
		if match is not None:  pendingQ.push(match)
		while not pendingQ.isempty() or match is None \
			and (not fullQ.isempty() or not partialQ.isempty()):
	
			# This is the greedy algorithm for finding the best sequence
			# of disjoint exact substring matches.  Note that zero-length
			# matches effectively take care of insertion errors -- but
			# this is based on the assumption that insertion and paste
			# errors have the same cost.
			#
			# Fill partial match queue from pending input queue until
			# full and partial match queues cover exactly search.errgoal
			# horizontal skips.  If we hit the end of pending input
			# before that happens, call back for more input.  (But at
			# EOF, we have to settle for as many skips as we can get.)
			#
			# In most cases, the horizontal skips can be reused from
			# iteration to iteration, because the list of skips will
			# typically eventually merge with either the previous one,
			# or the previous one with its first element deleted.
			# Since the algorithm spends most of its time generating
			# horizontal skips in a typical search, this is a huge
			# practical speedup (although it has no effect on the
			# worst-case asymptotics).  The invariants we require are
			# that the entire list advance by skips, and be no longer
			# than errgoal.
			#
			hlen, hidx, hpos = len(horiz), 0, 0
			for queue in (fullQ, partialQ, pendingQ):
				qlen = len(queue)
				while hpos < qlen and hidx < search.errgoal:
					m = queue[hpos]
					skip = max(1, len(m.target))
					if hidx >= hlen:
						horiz.append(m), hskip.append(skip)
						hlen = hlen + 1
					elif horiz[hidx] is m \
						or (hidx < hlen-1 and horiz[hidx+1] is m):
						if horiz[hidx] is not m:
							del horiz[hidx]
							del hskip[hidx]
							hlen = hlen - 1
						hidx = hlen - 1
						m = horiz[hidx]
						hpos = m.target.lb - queue.first().target.lb
						skip = max(1, len(m.target))
					else:
						horiz[hidx], hskip[hidx] = m, skip
					hidx, hpos = hidx + 1, hpos + skip
				hpos = hpos - qlen
				if hpos < 0:  break
			if hlen == 0:  return None
			bdy = horiz[-1].target.lb + max(1, len(horiz[-1].target)) - 1
			while not pendingQ.isempty() and pendingQ.first().target.lb<=bdy:
				partialQ.push(pendingQ.pop())
			if match is not None:
				# Check if we need to go back for more input.
				if hlen < search.errgoal:  return None
				elif not partialQ.isempty():
					if partialQ.last().target.lb < bdy:  return None
				elif not fullQ.isempty():
					if fullQ.last().target.lb < bdy:  return None
				else:  return None
			
			# Fill full match queue from partial match queue until
			# exactly one item less than one horizontal skip is left
			# in the partial queue.
			#
			# All the items in the partial match queue extend at least
			# to the end of the current search window, possibly further.
			# Since we only want to use text from the search window,
			# the effective length of such a partial match is therefore
			# determined purely by its starting location, rather than
			# the node truncation which defines the full match there.
			#
			bdy = horiz[-1].target.lb
			while not partialQ.isempty() and partialQ.first().target.lb<=bdy:
				fullQ.push(partialQ.pop())
			
			# Perform vertical probe to see if we can cover the search
			# string in no more than errgoal vertical skips.  Vertical
			# best matches are found by travelling up the suffix tree
			# from the leaf for that position and checking for reference
			# counts of more and more truncated versions of that leaf.
			#
			# If the length of the search string is greater than
			# errgoal*(2*maxhskip-1) we can dispense with the probe
			# a priori, where maxhskip is the maximum length of
			# horizontal skips (so that no horizontal match can
			# exceed 2*maxhskip-1 in length).
			#
			# The probe will be repeated with a narrower search window
			# if (and only if) we find a new best match.
			#
			vert, vpos = [], search.errgoal*(2*max(hskip) - 1)
			while len(vert) <= search.errgoal and vpos >= self.querylen:
				vert, vpos = [], 0
				while vpos < self.querylen and len(vert) < search.errgoal:
					vert.append(vpos)
					node = self.leaf[vpos]
					vmatchlen = max(fullQ.bestmatchlen(node),
						partialQ.bestmatchlen(node))
					vpos = vpos + max(1, vmatchlen)
				
				# If new best match, tighten criteria and repeat probe.
				# Unless of course we have an exact match; in that case
				# bail out of the loop.
				#
				# We have to reverse the queue directions to do this,
				# but the total amount of reverse queueing is bounded by
				# O(maxerr*querylen) over the entire run due to the
				# racheting effect.
				#
				# Note that the horizontal skip list can never become
				# empty this way, except at the end of the text, or
				# if we find an exact match (in either case, we're done).
				#
				if len(vert) <= search.errgoal and vpos >= self.querylen:
					errfound = max(len(horiz), len(vert))
					search.best = Match(Slice(self.query, None, None),
						Slice(horiz[0].target.whole, horiz[0].target.lb,
						horiz[-1].target.ub), log(errfound)/log(2))
					if len(horiz) > 1:
						bdy = horiz[-2].target.lb
						while not fullQ.isempty() and fullQ.last().target.lb>bdy:
							partialQ.unpop(fullQ.unpush())
					bdy = horiz[-1].target.lb
					while not partialQ.isempty() and partialQ.last().target.lb>=bdy:
						pendingQ.unpop(partialQ.unpush())
					del horiz[-1]
					del hskip[-1]
					search.errgoal = errfound - 1
					if search.errgoal <= 0 or len(horiz) == 0:
						return 'done'
			
			# Discard first letter, moving algorithm forward to
			# next text location.
			#
			if not fullQ.isempty():  fullQ.pop()
			elif not partialQ.isempty():  partialQ.pop()
			elif not pendingQ.isempty():  pendingQ.pop()
		
		# End of fuzzy match loop.

	def __init__(self, s = ''):
		SuffixTree.Super.__init__(self)
		self.root = SuffixNode()
		self.parse(s)
		self._search = SuffixTree.FuzzySearch(self)


