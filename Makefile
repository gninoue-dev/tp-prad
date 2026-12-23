CXXFLAGS = -std=c++17 -O2 -Wall -Wextra -pthread

all: tp1/serveur tp2/serveur

%: %.cpp
	$(CXX) $(CXXFLAGS) -o $@ $<

test: all
	python3 tests/parties.py

clean:
	rm -f tp1/serveur tp2/serveur

.PHONY: all test clean
