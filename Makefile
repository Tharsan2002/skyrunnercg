# ============================================================
#  Sky Runner — Makefile
#  Builds the project on Linux/macOS/Windows (MinGW)
# ============================================================

CXX      = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Iinclude

# ── Platform detection ────────────────────────────────────────
UNAME := $(shell uname 2>/dev/null || echo Windows)

ifeq ($(UNAME), Darwin)
    # macOS: OpenGL and GLUT are frameworks
    LIBS = -framework OpenGL -framework GLUT
else ifeq ($(UNAME), Linux)
    # Linux: link against libGL, libGLU, libglut
    LIBS = -lGL -lGLU -lglut -lm
else
    # Windows (MinGW / MSYS2)
    LIBS = -lopengl32 -lglu32 -lfreeglut -lm
    CXX  = g++
endif

TARGET  = SkyRunner
SRCS    = main.cpp
HEADERS = include/renderer.h include/filler.h \
          include/transform.h include/camera.h include/gameloop.h

.PHONY: all clean run

all: $(TARGET)

$(TARGET): $(SRCS) $(HEADERS)
	$(CXX) $(CXXFLAGS) $(SRCS) -o $(TARGET) $(LIBS)
	@echo ""
	@echo "  Build successful!  Run with:  ./$(TARGET)"
	@echo ""

run: all
	./$(TARGET)

clean:
	rm -f $(TARGET) $(TARGET).exe
