CXX = g++
CXXFLAGS = -std=c++17 -Wall -pthread -I include
TARGET = thread-pool
SRC = src/main.cpp src/thread_pool.cpp
OBJ = $(SRC:.cpp=.o)

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CXX) $(OBJ) -o $(TARGET) $(CXXFLAGS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) $(TARGET)