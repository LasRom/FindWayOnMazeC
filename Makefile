TOOLCHAIN ?= mingw
BIN_DIR := bin

TASKS := task1 task2 task3 task4 task5 task6 task7
EXES := $(addprefix $(BIN_DIR)/,$(addsuffix .exe,$(TASKS)))

.PHONY: all clean copy-data

all: $(EXES) copy-data

$(BIN_DIR):
	if not exist "$(BIN_DIR)" mkdir "$(BIN_DIR)"

ifeq ($(TOOLCHAIN),msvc)
CC := cl
CFLAGS := /nologo /W3 /TP /Iinclude /D_CRT_SECURE_NO_WARNINGS
LDFLAGS := /link winmm.lib
COMPILE = $(CC) $(CFLAGS) $^ /Fe:$@ $(LDFLAGS)
else
CC := g++
CFLAGS := -std=gnu++11 -Wall -Wextra -Wno-unknown-pragmas -Iinclude
LDLIBS := $(EASYX_LIBS) -leasyx -lgdi32 -lwinmm
COMPILE = $(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)
endif

$(BIN_DIR)/task1.exe: src/task1/main.c | $(BIN_DIR)
	$(COMPILE)

$(BIN_DIR)/task2.exe: src/task2/main.c | $(BIN_DIR)
	$(COMPILE)

$(BIN_DIR)/task3.exe: src/task3/main.c | $(BIN_DIR)
	$(COMPILE)

$(BIN_DIR)/task4.exe: src/task4/main.c | $(BIN_DIR)
	$(COMPILE)

$(BIN_DIR)/task5.exe: src/task5/main.c | $(BIN_DIR)
	$(COMPILE)

$(BIN_DIR)/task6.exe: src/task6/main.c | $(BIN_DIR)
	$(COMPILE)

$(BIN_DIR)/task7.exe: src/task7/main.c | $(BIN_DIR)
	$(COMPILE)

copy-data: | $(BIN_DIR)
	copy /Y data\maze.txt $(BIN_DIR)\maze.txt >NUL
	if exist "data\start.mp3" copy /Y data\start.mp3 $(BIN_DIR)\start.mp3 >NUL
	if exist "data\huluwa.wav" copy /Y data\huluwa.wav $(BIN_DIR)\huluwa.wav >NUL

clean:
	if exist "$(BIN_DIR)" del /Q "$(BIN_DIR)\*.exe" "$(BIN_DIR)\maze.txt" "$(BIN_DIR)\start.mp3" "$(BIN_DIR)\huluwa.wav"
