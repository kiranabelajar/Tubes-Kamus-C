CXX      ?= g++
CXXFLAGS := -std=c++17 -Wall -Wextra -O2 -Iinclude
APP_SRC  := $(wildcard src/*.cpp)

ifeq ($(OS),Windows_NT)
    TARGET    := kamus_app.exe
    CXXFLAGS  += -IC:/raylib/include
    LDFLAGS   := -LC:/raylib/lib -lraylib -lopengl32 -lgdi32 -lwinmm
else
    TARGET    := kamus_app
    CXXFLAGS  += -I/usr/local/include
    LDFLAGS   := -L/usr/local/lib -lraylib -lm -lpthread -ldl -lrt -lX11
endif

all: $(TARGET)

$(TARGET): $(APP_SRC) $(wildcard include/*.hpp)
	$(CXX) $(CXXFLAGS) $(APP_SRC) -o $(TARGET) $(LDFLAGS)

run: $(TARGET)
	./$(TARGET)

test: tests/test_rbt.cpp src/Dictionary.cpp include/RedBlackTree.hpp include/Dictionary.hpp
	$(CXX) -std=c++17 -Wall -Wextra -Iinclude tests/test_rbt.cpp src/Dictionary.cpp -o test_rbt
	./test_rbt

clean:
	rm -f kamus_app kamus_app.exe test_rbt test_rbt.exe

.PHONY: all run test clean
