'''Abstract tree classes.

Copyright (c) 1995 by Paul Burchard.
Distributed under terms of the GNU Lesser General Public License, version 2.1 (LGPL 2.1).

$Header: /u/burchard/src/fuzzymatch/python/RCS/Tree.py,v 1.3 1995/09/04 13:57:26 burchard Exp $

A Tree object t contains global data for a tree data structure,
by default just a pointer to the root Node accessed by t.root.

The tree structure itself is built out of Node objects n, which are
really just Dictionaries that know their own key in an optional
outer Dictionary called n.trunk.  Continuing inward, the
Dictionary entry in a Node n for a key k is called n.branch(k);
it can also be accessed with the usual index notation as n[k].

Construction of trees is accomplished by grafting and pruning.
Any of the following will turn Node n into branch k of Node r,
or create it as such:
	r[k] = n
	n.graft(r, k)
	n = Node(r, k)
The same branch can be removed with either of the following:
	del r[k]
	n.prune()

The Node class has been designed so that a Node may be placed into
any type of collection compatible with its key type, and also so
that any type of object may be placed into a Node (as a "leaf").
However, when a Node n is placed in or removed from a non-Node
collection r, this must be done with the Node methods n.graft(r, k)
and n.prune() instead of the non-Node index operators r[k] = n and
del r[k] (since r knows nothing about Nodes).

Also defined is a depth(x) function that works with any argument
x to calculate its depth.  If x is a collection of collections, its
nesting depth is returned.  Any object encountered during the
recursive descent may override the default calculation by
defining a depth() method.
'''

InconsistencyError = 'InconsistencyError'


def depth(tree):
	'''Depth of object as nested collection, overridable by depth() method.
	'''
	try:  return tree.depth()
	except:
		try:  branches = tree.values() 
		except:  branches = tree
		try:
			if len(branches) == 0:  return 0
		except:  return 0
		try:  return 1 + max(map(lambda node: depth(node), branches))
		except:  return 0


class Tree:
	# public:
	# Node self.root
	
	def depth(self):
		return depth(self.root)
	
	def __init__(self, root = None):
		self.root = root


class Node:
	# public (read only):
	# Node self.trunk
	#
	# private:
	# Node self._key
	# Dictionary self._branch
	
	def prune(self):
		'''Prune tree node from its trunk.
		
		Doesn't raise InconsistencyError if trunk doesn\'t know
		about the node, in order to avoid problems when trunk is
		a non-Node collection.
		'''
		if self.trunk is not None:
			if self.trunk.has_key(self._key) and self.trunk[self._key]==self:
				del self.trunk[self._key]
		self._prune()
	
	def _prune(self):
		self.trunk, self._key = None, None

	def graft(self, trunk = None, branch = None):
		'''Graft tree node onto new trunk.
		
		First prunes node from previous trunk, if any, then grafts
		it onto the new trunk with bidirectional info.
		'''
		self.prune()
		if trunk is not None:
			trunk[branch] = self
			self._graft(trunk, branch)
	
	def _graft(self, trunk = None, branch = None):
		self.trunk, self._key = trunk, branch

	def key(self):  return self._key
	def branch(self, key):  return self[key]
	
	def __init__(self, trunk = None, branch = None):
		self._branch = {}
		self.trunk, self._key = None, None
		if trunk is not None:  self.graft(trunk, branch)
	
	def __del__(self):  self._prune()
	def __len__(self):  return len(self._branch)
	def __getitem__(self, key):  return self._branch[key]

	def __setitem__(self, key, item):
		if self._branch.has_key(key):
			n = self._branch[key]
			try:
				if n.trunk != self:  raise InconsistencyError, \
					'Node not a branch of its trunk'
				n._prune()
			except AttributeError:  pass
		self._branch[key] = item
		try:  item._graft(self, key)
		except AttributeError:  pass

	def __delitem__(self, key):
		n = self._branch[key]
		try:
			if n.trunk != self:  raise InconsistencyError, \
				'Node not a branch of its trunk'
			n._prune()
		except AttributeError:  pass
		del self._branch[key]

	def keys(self):  return self._branch.keys()
	def items(self):  return self._branch.items()
	def values(self):  return self._branch.values()
	def has_key(self, key):  return self._branch.has_key(key)

	
