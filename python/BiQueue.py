'''An efficient bidirectional single-threaded queue.

Copyright (c) 1995 by Paul Burchard.
Distributed under terms of the GNU Lesser General Public License, version 2.1 (LGPL 2.1).

$Header: /u/burchard/src/fuzzymatch/python/RCS/BiQueue.py,v 1.3 1995/09/18 02:04:33 burchard Exp burchard $

Bidirectionality means you can push on and pop off the
"wrong ends" using the unpop(x) and unpush() methods, respectively.

[Whether or not we really get any extra efficiency depends on
whether N repetitions of "del x[0]" costs either O(N*len(x)) time
or O(N) space in the Python implementation of List.]
'''

EmptyError = 'EmptyError'

class BiQueue:
	# private:
	# List self._buf
	# Integer self._buflen
	# Integer self._lb
	# Integer self._ub
	
	def pop(self):
		self.emptyError()
		x = self._buf[self._lb]
		self._lb = self._incr(self._lb)
		return x
	
	def push(self, x):
		self.expand()
		self._buf[self._ub] = x
		self._ub = self._incr(self._ub)
	
	def unpush(self):
		self.emptyError()
		self._ub = self._decr(self._ub)
		return self._buf[self._ub]
	
	def unpop(self, x):
		self.expand()
		self._lb = self._decr(self._lb)
		self._buf[self._lb] = x
	
	def first(self):
		self.emptyError()
		return self._buf[self._lb]
	
	def last(self):
		self.emptyError()
		return self._buf[self._decr(self._ub)]
	
	def isempty(self):
		return (self._ub == self._lb)
	
	def emptyError(self):
		if self._ub == self._lb:  raise EmptyError, 'BiQueue empty'
		
	def full(self):
		# No bounds implemented yet.
		return 0
	
	def expand(self):
		if self._incr(self._ub) != self._lb:  return
		self._buf[self._lb:self._lb] = range(self._buflen)
		if self._ub >= self._lb:
			self._ub = self._ub + self._buflen
		self._lb = self._lb + self._buflen
		self._buflen = 2*self._buflen
	
	def _incr(self, i):
		return (i + 1) % self._buflen

	def _decr(self, i):
		return (i - 1 + self._buflen) % self._buflen
	
	def _index(self, i):
		if self._ub < self._lb:  offset = self._buflen
		else:  offset = 0
		if i >= 0:
			i = i + self._lb
			if i >= self._ub + offset:  raise IndexError
			else:  return i % self._buflen
		else:
			i = i + self._ub
			if i < self._lb - offset:  raise IndexError
			else:  return (i + self._buflen) % self._buflen
	
	def __init__(self, startLen = 0):
		if startLen < 0:  self._buflen = 1
		else:  self._buflen = startLen + 1
		self._buf = range(self._buflen)
		self._lb, self._ub = 0, 0
	
	def __len__(self):
		if self._ub >= self._lb:
			return self._ub - self._lb
		else:
			return self._buflen + self._ub - self._lb
		
	def __getitem__(self, key):
		return self._buf[self._index(key)]
	
	def __setitem__(self, key, item):
		self._buf[self._index(key)] = item

	def __delitem__(self, key):
		self.emptyError()
		i = self._index(key)
		if i == self._lb:
			self.unpush()
		elif i == self._decr(self._ub):
			self.pop()
		else:
			del self._buf[i]
			self._buflen = self._buflen - 1
			if self._lb > i:  self._lb = self._decr(self._lb)
			if self._ub > i:  self._ub = self._decr(self._ub)
	


