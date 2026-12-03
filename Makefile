CC       = gcc
CFLAGS   = -Wall -Wextra -g -Iinclude
LDFLAGS  =

# Optional: folder of a raylib release that is not in the compiler's default
# paths (must contain include/ and lib/), e.g. make RAYLIB_DIR=C:/raylib-6.2_win64_mingw-w64
RAYLIB_DIR ?=
ifneq ($(RAYLIB_DIR),)
    CFLAGS  += -I$(RAYLIB_DIR)/include
    LDFLAGS += -L$(RAYLIB_DIR)/lib
endif

# ---------------------------------------------------------------------------
# Operating system
# ---------------------------------------------------------------------------
ifeq ($(OS),Windows_NT)
    EXE    = .exe
    LDLIBS = -lraylib -lopengl32 -lgdi32 -lwinmm

    # A native Windows make (w64devkit, mingw32-make) runs recipes with sh.exe
    # when it is in PATH and with cmd.exe otherwise. MSYS2/Cygwin make always
    # uses sh.
    ifneq ($(filter %mingw32 Windows32,$(MAKE_HOST)),)
        UNIX_SHELL := $(firstword $(wildcard $(addsuffix /sh.exe,$(subst ;, ,$(subst \,/,$(PATH))))))
    else
        UNIX_SHELL := sh
    endif
else
    EXE    =
    LDLIBS = -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
    UNIX_SHELL := sh
endif

# Shell commands for sh (Linux, MSYS2, w64devkit) or cmd.exe
ifneq ($(UNIX_SHELL),)
    MKDIR = mkdir -p $(1)
    RMDIR = rm -rf $(1)
    RUN   = ./$(1)
else
    MKDIR = if not exist $(subst /,\,$(1)) mkdir $(subst /,\,$(1))
    RMDIR = if exist $(subst /,\,$(1)) rmdir /s /q $(subst /,\,$(1))
    RUN   = $(subst /,\,$(1))
endif

# ---------------------------------------------------------------------------
# Build
# ---------------------------------------------------------------------------
SRC_DIR   = src
BUILD_DIR = build
TARGET    = $(BUILD_DIR)/zombie_survivors$(EXE)

SOURCES  = $(wildcard $(SRC_DIR)/*.c)
OBJECTS  = $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(SOURCES))
DEPS     = $(OBJECTS:.o=.d)

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) $(OBJECTS) -o $@ $(LDFLAGS) $(LDLIBS)

# -MMD -MP generate .d files so a change in any header rebuilds what uses it
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

$(BUILD_DIR):
	$(call MKDIR,$(BUILD_DIR))

# The game loads "resources/" and "data/" relative to the project root
run: $(TARGET)
	$(call MKDIR,data)
	$(call RUN,$(TARGET))

clean:
	$(call RMDIR,$(BUILD_DIR))

-include $(DEPS)

.PHONY: all run clean
