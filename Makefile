CXX=clang++
CXXFLAGS=-std=c++20 -O3 -march=native -mtune=native -fno-exceptions -fno-rtti -Iinclude
LDFLAGS=

BUILD_DIR=build
SRC_DIR=src
INC_DIR=include

LIB_NAME=liborderbook_core.dylib
LIB=$(BUILD_DIR)/$(LIB_NAME)
BENCH=$(BUILD_DIR)/ob_benchmark

LIB_SRCS=$(SRC_DIR)/order_book.cpp $(SRC_DIR)/engine.cpp $(SRC_DIR)/c_api.cpp
BENCH_SRCS=$(SRC_DIR)/main_benchmark.cpp

LIB_OBJS=$(LIB_SRCS:$(SRC_DIR)/%.cpp=$(BUILD_DIR)/%.o)
BENCH_OBJS=$(BENCH_SRCS:$(SRC_DIR)/%.cpp=$(BUILD_DIR)/%.o)

all: $(BUILD_DIR) $(LIB) $(BENCH)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp
	$(CXX) $(CXXFLAGS) -fPIC -c $< -o $@

$(LIB): $(LIB_OBJS)
	$(CXX) -shared -o $(LIB) $(LIB_OBJS) $(LDFLAGS)

$(BENCH): $(BENCH_OBJS) $(LIB)
	$(CXX) -o $(BENCH) $(BENCH_OBJS) $(LIB) $(LDFLAGS)

clean:
	rm -rf $(BUILD_DIR)

.PHONY: all clean


