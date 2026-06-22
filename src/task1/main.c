
#include <graphics.h>
#include "maze_theme.h"
#include <tchar.h>
#include <windows.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define N 50
#define M 50
#define ROUTE 0
#define WALL 1
#define PLAYER 2
#define MIN_MAZE_SIZE 5
#define MAX_MAZE_SIZE 40
#define WINDOW_WIDTH 1000
#define WINDOW_HEIGHT 700
#define CELL_SIZE_MIN 10
#define CELL_SIZE_MAX 30

typedef struct {
    int mazeMap[N][M];
    int high;
    int width;
    int cellSize;
    int offsetX;
    int offsetY;
} Maze;

static void InitMazeStruct(Maze *maze)
{
    int i;
    int j;

    memset(maze, 0, sizeof(*maze));
    maze->high = 12;
    maze->width = 23;
    maze->cellSize = CELL_SIZE_MIN;
    maze->offsetX = 10;
    maze->offsetY = 10;
    for (i = 0; i < N; ++i) {
        for (j = 0; j < M; ++j) {
            maze->mazeMap[i][j] = WALL;
        }
    }
}

static void OpenWindow(void)
{
    initgraph(WINDOW_WIDTH, WINDOW_HEIGHT, EX_SHOWCONSOLE);
    uiOpenWindow();
}

static void CloseMazeWindow(void)
{
    closegraph();
}

static void LoadDefaultMaze(Maze *maze)
{
    static const int data[12][23] = {
        {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
        {1,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,1},
        {1,0,1,1,1,1,1,1,1,1,1,1,0,0,1,1,1,1,1,1,1,1,1},
        {1,0,1,0,0,0,1,0,0,0,1,1,0,1,0,0,0,1,0,0,0,1,1},
        {1,0,1,0,1,0,1,0,1,0,1,1,0,0,0,1,0,0,1,1,0,1,1},
        {1,0,1,0,1,0,1,0,1,0,0,1,0,1,0,1,0,1,0,0,0,0,1},
        {1,0,1,0,1,0,1,0,1,0,0,1,0,1,0,1,0,1,0,1,0,0,1},
        {1,0,1,0,1,0,1,0,1,1,0,1,0,1,0,1,0,1,0,1,1,0,1},
        {1,0,1,0,1,0,1,0,1,1,0,1,0,1,0,1,0,1,0,1,1,0,1},
        {1,0,1,0,1,0,1,0,1,1,0,1,0,1,0,1,0,1,0,1,0,0,1},
        {1,0,0,0,1,0,0,0,1,1,0,0,0,1,0,0,0,0,0,1,1,0,0},
        {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
    };
    int i;
    int j;

    InitMazeStruct(maze);
    maze->high = 12;
    maze->width = 23;
    for (i = 0; i < maze->high; ++i) {
        for (j = 0; j < maze->width; ++j) {
            maze->mazeMap[i][j] = data[i][j];
        }
    }
}

static int ReadMazeFile(Maze *maze, const char *fileName)
{
    FILE *fp;
    int h;
    int w;
    int i;
    int j;

    fp = fopen(fileName, "r");
    if (fp == NULL) {
        return 0;
    }
    if (fscanf(fp, "%d%d", &h, &w) != 2 ||
        h < 1 || h > N || w < 1 || w > M) {
        fclose(fp);
        return 0;
    }

    InitMazeStruct(maze);
    maze->high = h;
    maze->width = w;
    for (i = 0; i < h; ++i) {
        for (j = 0; j < w; ++j) {
            if (fscanf(fp, "%d", &maze->mazeMap[i][j]) != 1) {
                fclose(fp);
                return 0;
            }
            if (maze->mazeMap[i][j] != WALL) {
                maze->mazeMap[i][j] = ROUTE;
            }
        }
    }

    fclose(fp);
    return 1;
}

static void InitLayout(Maze *maze)
{
    int winW = WINDOW_WIDTH;
    int winH = WINDOW_HEIGHT;
    int maxCellW;
    int maxCellH;

    winW = getwidth();
    winH = getheight();

    (void)winW;
    (void)winH;
    (void)maxCellW;
    (void)maxCellH;
    uiInitLayout(maze->high, maze->width, &maze->cellSize, &maze->offsetX,
                 &maze->offsetY, CELL_SIZE_MIN, CELL_SIZE_MAX);
}

static void DrawMaze(Maze *maze, const char *title, const char *status)
{
    int i;
    int j;
    int gridW = maze->width * maze->cellSize;
    int gridH = maze->high * maze->cellSize;

    BeginBatchDraw();
    setbkcolor(UI_COLOR_BG);
    cleardevice();
    uiDrawHeader(title);
    uiDrawBoardPanel(maze->offsetX, maze->offsetY, gridW, gridH);

    for (i = 0; i < maze->high; ++i) {
        for (j = 0; j < maze->width; ++j) {
            int x = maze->offsetX + j * maze->cellSize;
            int y = maze->offsetY + i * maze->cellSize;

            if (maze->mazeMap[i][j] == WALL) {
                uiDrawCell(x, y, maze->cellSize, UI_COLOR_WALL);
            } else if (maze->mazeMap[i][j] == PLAYER) {
                uiDrawCell(x, y, maze->cellSize, UI_COLOR_PATH);
            } else {
                uiDrawCell(x, y, maze->cellSize, UI_COLOR_ROUTE);
            }
        }
    }

    uiDrawStatusBar(maze->offsetX, maze->offsetY, gridW, gridH, status, UI_LEGEND_BASIC);
    EndBatchDraw();
}

static void WaitForExit(void)
{
    ExMessage msg;
    while (1) {
        msg = getmessage(EX_KEY | EX_MOUSE);
        if (msg.message == WM_KEYDOWN || msg.message == WM_LBUTTONDOWN) {
            break;
        }
    }
}

int main(void)
{
    Maze maze;

    InitMazeStruct(&maze);
    OpenWindow();
    if (!ReadMazeFile(&maze, "maze.txt")) {
        LoadDefaultMaze(&maze);
    }
    InitLayout(&maze);
    DrawMaze(&maze, "Maze file preview", "Loaded maze from file or built-in fallback.");
    WaitForExit();
    CloseMazeWindow();
    return 0;
}
