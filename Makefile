CXX ?= g++
FLAGS = -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -g

test: test_gesture sim_sketch
	./test_gesture
	./sim_sketch

test_gesture: tests/test_gesture.cpp tests/signals.h lumos/gesture.cpp lumos/gesture.h
	$(CXX) $(FLAGS) -o $@ tests/test_gesture.cpp lumos/gesture.cpp

# compiles the real sketch as C++ against the stand-ins in tests/mock
sim_sketch: tests/sim_sketch.cpp lumos/lumos.ino lumos/gesture.cpp lumos/gesture.h tests/mock/*.h
	$(CXX) $(FLAGS) -Wno-unused-parameter -Itests/mock -Ilumos -x c++ -o $@ tests/sim_sketch.cpp lumos/gesture.cpp

replay: tests/replay.cpp lumos/gesture.cpp lumos/gesture.h
	$(CXX) -std=c++17 -O2 -Wall -Wextra -Werror -o $@ tests/replay.cpp lumos/gesture.cpp

clean:
	rm -f test_gesture sim_sketch replay

.PHONY: test clean
