CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -g

all: routewise test_phase1 test_phase2

routewise: main.cpp *.h
	$(CXX) $(CXXFLAGS) main.cpp -o routewise

run: routewise
	./routewise

test_phase1: test_phase1.cpp *.h
	$(CXX) $(CXXFLAGS) test_phase1.cpp -o test_phase1

test_phase2: test_phase2.cpp *.h
	$(CXX) $(CXXFLAGS) test_phase2.cpp -o test_phase2

test: test_phase1 test_phase2
	./test_phase1
	./test_phase2

clean:
	rm -f routewise test_phase1 test_phase2
