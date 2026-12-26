CXX := g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra
TARGET := christmas_eve
SRCS := src/main.cpp src/game.cpp

# Use system raylib if installed via pkg-config; otherwise link local bundled raylib 5.5
HAS_SYS_RAYLIB := $(shell pkg-config --exists raylib && echo 1 || echo 0)

ifeq ($(HAS_SYS_RAYLIB),1)
    RAYLIB_CFLAGS := $(shell pkg-config --cflags raylib)
    RAYLIB_LIBS   := $(shell pkg-config --libs raylib)
else
    RAYLIB_DIR    := third_party/raylib/src
    RAYLIB_CFLAGS := -isystem $(RAYLIB_DIR)
    RAYLIB_LIBS   := $(RAYLIB_DIR)/libraylib.a -lGL -lm -lpthread -ldl -lrt -lX11
endif

.PHONY: all run setup-raylib clean

all: $(TARGET)

$(TARGET): $(SRCS) src/game.hpp
ifeq ($(HAS_SYS_RAYLIB),0)
	@if [ ! -f "$(RAYLIB_DIR)/libraylib.a" ]; then \
		echo "raylib não encontrado via pkg-config. Execute 'make setup-raylib' ou instale o pacote raylib."; \
		exit 1; \
	fi
endif
	$(CXX) $(CXXFLAGS) $(RAYLIB_CFLAGS) $(SRCS) -o $(TARGET) $(RAYLIB_LIBS)

setup-raylib:
	mkdir -p third_party
	@if [ ! -d "third_party/raylib" ]; then \
		git clone --depth 1 --branch 5.5 https://github.com/raysan5/raylib.git third_party/raylib; \
	fi
	$(MAKE) -C third_party/raylib/src PLATFORM=PLATFORM_DESKTOP GLFW_LINUX_ENABLE_WAYLAND=TRUE GLFW_LINUX_ENABLE_X11=TRUE -j$$(nproc)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET)
