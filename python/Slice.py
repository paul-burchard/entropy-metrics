'''Object encapsulating the Python slice concept.

Copyright (c) 1995 by Paul Burchard.
Distributed under terms of the GNU Lesser General Public License, version 2.1 (LGPL 2.1).

$Header: /u/burchard/src/fuzzymatch/python/RCS/Slice.py,v 1.4 1995/09/04 13:58:02 burchard Exp $

Works just like any sequence type, including infinite ones
(len is None).  Supports negative/empty index convention if
the main sequence does (use None for empty indices).

Taking a slice of a Slice creates a new Slice, not a separate
collection.  Other operations are generally as efficient as the
main sequence's, although some mixed-sign indexing computations
implicitly require knowledge of len(slice.whole).

Slice object contents are volatile but not mutable.

Extra operations:  .lb, .ub, .whole, .wholify(i)
Constructor:  Slice(seq, lb, ub)
'''

class Slice:
	# public (read only):
	# Integer self.lb
	# Integer self.ub
	# Sequence self.whole
	
	def setbounds(self, lowerBound, upperBound):
		self.lb, self.ub = lowerBound, upperBound
	
	def setlb(self, lowerBound):
		return setbounds(lowerBound, self.ub)
	
	def setub(self, upperBound):
		return setbounds(self.lb, upperBound)
	
	def wholify(self, i = 0, sign = 0):
		'''Bound-checked translation of Slice index to sequence index.
		
		Handles all combinations of lb, ub, i being None, <0, >=0.
		The case where i is None must be disambiguated with by choice
		of sign, to turn it conceptually into "+0" or "-0".  Note
		that the returned value may be negative (but not None).
		
		Computes length of containing sequence only when necessary.
		In particular, slices of infinite or indeterminate sequences
		(if len or seq is None) are handled correctly.		
		'''
		if i is None:
			if sign > 0:  return self.lb
			elif sign < 0:  return self.ub
			else:  raise IndexError, 'Invalid index for Slice object'
		elif i >= 0:
			if self.lb is not None:
				i = i + self.lb
				if self.lb < 0 and i >= 0:
					raise IndexError, 'Index out of range in Slice object'
			ub = self.ub
			if ub is None:  ub = -0
			if (self.ub is None or ub < 0) and i >= 0:
				if self.whole is None:  lseq = None
				else:  lseq = len(self.whole)
				if lseq is None:  return i
				else:  i = i - lseq
			elif (self.ub is not None and ub >= 0) and i < 0:
				if self.whole is None:  lseq = None
				else:  lseq = len(self.whole)
				if lseq is None:
					raise IndexError, 'Index out of range in Slice object'
				i = i + lseq
			if i >= ub:
				raise IndexError, 'Index out of range in Slice object'
			return i
		elif i < 0:
			if self.ub is not None:
				i = i + self.ub
				if self.ub >= 0 and i < 0:
					raise IndexError, 'Index out of range in Slice object'
			lb = self.lb
			if lb is None:  lb = 0
			if lb >= 0 and i < 0:
				if self.whole is None:  lseq = None
				else:  lseq = len(self.whole)
				if lseq is None:  return i
				i = i + lseq
			elif lb < 0 and i >= 0:
				if self.whole is None:  lseq = None
				else:  lseq = len(self.whole)
				if lseq is None:
					raise IndexError, 'Index out of range in Slice object'
				i = i - lseq
			if i < lb:
				raise IndexError, 'Index out of range in Slice object'
			return i
		else:
			raise IndexError, 'Invalid index for Slice object'
	
	def boundlen(self, lb, ub):
		'''Calculates length of Slice object with given bounds.
		
		Handles all combinations of lb, ub being None, <0, >=0,
		whether valid or invalid as individual indices.  Also,
		the case where the length of the whole is infinite is
		handled.  Uses the length of whole sequence in most cases.
		'''
		if self.whole is None:  lseq = None
		else:  lseq = len(self.whole)
		if lseq is None:
			if (lb is None or lb >= 0) and (ub is None or ub < 0):  return None
			elif lb is None:  return ub
			elif ub is None:  return (-lb)
			elif lb < 0 and ub >= 0:  return 0
		else:
			if ub is None:  ub = lseq
			elif ub < 0:  ub = ub + lseq
			if ub < 0:  ub = 0
			elif ub >= lseq:  ub = lseq
			if lb is None:  lb = 0
			elif lb < 0:  lb = lb + lseq
			if lb < 0:  lb = 0
			elif lb >= lseq:  lb = lseq
			if lb > ub:  lb = ub
		return ub - lb
	
	def __init__(self, sequence, lowerBound, upperBound):
		self.whole = sequence
		self.setbounds(lowerBound, upperBound)
	
	def __len__(self):
		return self.boundlen(self.lb, self.ub)
	
	def __getitem__(self, key):
		if self.whole is None:  raise IndexError, 'Slice of None is empty'
		else:  return self.whole[self.wholify(key)]
	
	def __setitem__(self, key, item):
		raise TypeError, 'Slice object contents are volatile but not mutable'

	def __delitem__(self, key):
		raise TypeError, 'Slice object contents are volatile but not mutable'
	
	def __getslice__(self, i, j):
		# Slightly different semantics than __getitem__; else would be just:
		# return self.__class__(self.whole, self.wholify(i, 1), self.wholify(j, -1))
		if i < 0:  i = 0
		if j < 0:  j = 0
		#!!! Should handle out-of-bounds indices quietly.
		return self.__class__(self.whole, self.wholify(i), self.wholify(j))
	
	def __setslice__(self, i, j, sequence):
		raise TypeError, 'Slice object contents are volatile but not mutable'
	
	def __delslice__(self, i, j):
		raise TypeError, 'Slice object contents are volatile but not mutable'

	def __str__(self):
		if self.whole is None:  return ''
		if self.lb is None:
			if self.ub is None:  return str(self.whole[:])
			else:  return str(self.whole[: self.ub])
		elif self.ub is None:  return str(self.whole[self.lb :])
		else:  return str(self.whole[self.lb : self.ub])
	
	if 1:  #!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
		def __repr__(self):
			return '"'+str(self)+'"@['+repr(self.lb)+':'+repr(self.ub)+']'



