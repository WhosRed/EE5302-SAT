# /*=========================================================================*\
# | Solver Makefile                                                           |
# |---------------------------------------------------------------------------|
# | sat: Standard Binary                                                      |
# | sat-dbg: No optimizations and gdb symbols for debugging                   |
# | clean: Do I need to explain this?                                         |
# \*=========================================================================*/

CC=g++
CFLAGS=-Wall -Wextra -std=c++17
DBG_FLAGS=-g -O0
SRC=src/main.cc src/solver.cc
TGT=tgt/sat
DBG_TGT=tgt/sat-dbg

all: sat sat-dbg

sat:
	${CC} ${SRC} ${CLFAGS} -o ${TGT}

sat-dbg:
	${CC} ${SRC} ${CLFAGS} ${DBG_FLAGS} -o ${DBG_TGT}

clean:
	rm tgt/*

