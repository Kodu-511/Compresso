CXX := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -O2 -Iinclude -MMD -MP
SOURCES := main.cpp $(wildcard src/core/*.cpp) $(wildcard src/utils/*.cpp)
OBJECTS := $(SOURCES:.cpp=.o)
TARGET := compresso

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CXX) $(CXXFLAGS) -o $@ $(OBJECTS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

debug: CXXFLAGS := -std=c++17 -Wall -Wextra -g -fsanitize=address,undefined -Iinclude -MMD -MP
debug: clean $(TARGET)

clean:
	rm -f $(OBJECTS) $(OBJECTS:.o=.d) $(TARGET) tests/test_ds tests/test_utils tests/test_codec

-include $(OBJECTS:.o=.d)

TESTFLAGS := -std=c++17 -Wall -Wextra -g -fsanitize=address,undefined -Iinclude

test: $(TARGET)
	$(CXX) $(TESTFLAGS) tests/test_ds.cpp -o tests/test_ds
	$(CXX) $(TESTFLAGS) tests/test_utils.cpp src/utils/FileUtils.cpp -o tests/test_utils
	$(CXX) $(TESTFLAGS) tests/test_codec.cpp src/core/BlockCodec.cpp src/core/HuffmanTree.cpp -o tests/test_codec
	./tests/test_ds
	./tests/test_utils
	./tests/test_codec
	sh tests/run_tests.sh ./$(TARGET)

.PHONY: all debug clean test
