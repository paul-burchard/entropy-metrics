# Copyright (c) 1995 by Paul Burchard.
# Distributed under terms of the GNU Lesser General Public License, version 2.1 (LGPL 2.1).

LEDADIR=/u/burchard/src/LEDA-3.2.2
CCC=CC
CCFLAGS=-D__NEW_SCOPE_RULES__ -I$(LEDADIR)/incl -woff 3262 -Olimit 3000 -O
#CCFLAGS=-D__NEW_SCOPE_RULES__ -I$(LEDADIR)/incl -g +w -woff 3262 +d +pp

#CCC=gcc
#CCFLAGS=-I$(LEDADIR)/incl -g -Wall -Winline -Woverloaded-virtual -fno-default-inline -fno-inline -fkeep-inline-functions
#CCFLAGS=-x c++ -DINCLUDE_TEMPLATE_DEFS -I$(LEDADIR)/incl -g -Wall -Winline -Woverloaded-virtual -fno-default-inline -fno-inline -fkeep-inline-functions

LDFLAGS=-L/u/burchard/lib/iris
LIBS=-lL -lm
#LIBS=-lL -liostream -lg++ -lm


.SUFFIXES: .C .o
.C.o:
	$(CCC) $(CCFLAGS) -c $*.C

#all:  Slice.H BiQueue.H MatchQueue.H SuffixTree.H misc.H fuzzgrep.C
all:  Slice.o BiQueue.o MatchQueue.o SuffixTree.o misc.o fuzzgrep.C
	$(CCC) $(CCFLAGS) -o fuzzgrep fuzzgrep.C Slice.o BiQueue.o MatchQueue.o SuffixTree.o misc.o $(LDFLAGS) $(LIBS)

#selfmatch:  Slice.H BiQueue.H MatchQueue.H SuffixTree.H misc.H selfmatch.C
selfmatch:  Slice.o BiQueue.o MatchQueue.o SuffixTree.o misc.o selfmatch.C
	$(CCC) $(CCFLAGS) -o selfmatch selfmatch.C $(LDFLAGS) $(LIBS)

#randtext:  randtext.C
randtext:  randtext.C
	$(CCC) $(CCFLAGS) -o randtext randtext.C $(LDFLAGS) $(LIBS)

clean:
	/bin/rm -f *.o *~ .nfs* #*#
	/bin/rm -rf ii_files
