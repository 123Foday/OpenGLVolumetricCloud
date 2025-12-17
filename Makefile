# Makefile for OpenGL Volumetric Cloud with SSAO

# Compiler and Flags
CXX = g++
CXXFLAGS = -std=c++17 -Wall -O2

# Directories - Adjust these to point to your libraries if they are not system-wide
# Assuming these might be relative or standard. 
# For MinGW/Windows, you often need to point to specific include/lib dirs.
# Usage Example: make INCLUDES="-I../../External\ Libs/GLEW/include -I../../External\ Libs/GLFW/include" ...
INCLUDES = -I./include
LDFLAGS = -L./lib
LIBS = -lglfw3 -lglew32 -lopengl32 -lgdi32 -luser32 -lkernel32

# Source files
SRCS = main.cpp Shader.cpp Mesh.cpp Camera.cpp
OBJS = $(SRCS:.cpp=.o)

# Target executable
TARGET = VolumetricCloudApp

# Default Rule
all: $(TARGET)

# Link
$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) $(OBJS) -o $(TARGET) $(LDFLAGS) $(LIBS)

# Compile
%.o: %.cpp
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

# Clean
clean:
	rm -f $(OBJS) $(TARGET) $(TARGET).exe

# Run
run: $(TARGET)
	./$(TARGET)

.PHONY: all clean run
