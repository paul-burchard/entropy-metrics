'''Probabilistically efficient sparse list.

!!! Fake. !!!

Default item in SparseList instances is integer zero, but subclasses
can override the "default" class variable to use whatever they like.

Copyright (c) 1995 by Paul Burchard.
Distributed under terms of the GNU Lesser General Public License, version 2.1 (LGPL 2.1).
'''

class SparseList:

	default = 0
	
	def __getitem__(self, i):
		if i >= len(self.data):  return self.__class__.default
		return self.data[i]
	
	def __setitem__(self, i, item):
		if i >= len(self.data):
			for j in range(len(self.data) - i + 1):
				self.data.append(self.__class__.default)
		self.data[i] = item

	def __delitem__(self, i):
		if i >= len(self.data):  return
		del self.data[i]

	def __init__(self, list = None):
		self.data = []
		if list is not None:
			if type(list) == type(self.data):
				self.data[:] = list
			else:
				self.data[:] = list.data[:]
	def __repr__(self): return repr(self.data)
	def __cmp__(self, list):
		if type(list) == type(self.data):
			return cmp(self.data, list)
		else:
			return cmp(self.data, list.data)
	def __len__(self): return len(self.data)
	def __getslice__(self, i, j):
		userlist = UserList()
		userlist.data[:] = self.data[i:j]
		return userlist
	def __setslice__(self, i, j, list):
		if type(list) == type(self.data):
			self.data[i:j] = list
		else:
			self.data[i:j] = list.data
	def __delslice__(self, i, j): del self.data[i:j]
	def append(self, item): self.data.append(item)
	def insert(self, i, item): self.data.insert(i, item)
	def remove(self, item): self.data.remove(item)
	def count(self, item): return self.data.count(item)
	def index(self, item): return self.data.index(item)
	def reverse(self): self.data.reverse()
	def sort(self, *args): apply(self.data.sort, args)
