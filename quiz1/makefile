CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2

OBJS = sort.o max_heap.o main.o

all: main

main: $(OBJS)
	$(CXX) $(CXXFLAGS) -o main $(OBJS)

%.o: %.cpp algos.hpp
	$(CXX) $(CXXFLAGS) -c $<

clean:
	rm -f *.o main
