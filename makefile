CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -pedantic
TARGET = main_test
SRC = main.cpp LIB/experimento_utils.cpp
SEED ?= 2026

.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) -DANALYSIS_SEED=$(SEED) $(SRC) -o $(TARGET)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET)
