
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
#define PATH 5
#define WINDOW_WIDTH 1000
#define WINDOW_HEIGHT 700
#define CELL_SIZE_MIN 10
#define CELL_SIZE_MAX 30
#define SEARCH_DELAY 18

typedef struct {
    int mazeMap[N][M];
    int high;
    int width;
    int cellSize;
    int offsetX;
    int offsetY;
    int startX;
    int startY;
    int endX;
    int endY;
    int flag;
} Maze;

static int gVisited[N][M];

static int isInside(Maze *maze, int x, int y)
{
    return x >= 0 && x < maze->high && y >= 0 && y < maze->width;
}

static int isWalkable(Maze *maze, int x, int y)
{
    return isInside(maze, x, y) && maze->mazeMap[x][y] != WALL;
}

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
    maze->startX = -1;
    maze->startY = -1;
    maze->endX = -1;
    maze->endY = -1;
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
    FILE *fp = fopen(fileName, "r");
    int h;
    int w;
    int i;
    int j;

    if (fp == NULL) {
        return 0;
    }
    if (fscanf(fp, "%d%d", &h, &w) != 2 || h < 1 || h > N || w < 1 || w > M) {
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
            int value = maze->mazeMap[i][j];
            if (value == WALL) {
                uiDrawCell(x, y, maze->cellSize, UI_COLOR_WALL);
            } else if (value == PLAYER) {
                uiDrawCell(x, y, maze->cellSize, UI_COLOR_PATH);
            } else if (value == PATH) {
                uiDrawCell(x, y, maze->cellSize, UI_COLOR_BACKTRACK);
            } else {
                uiDrawCell(x, y, maze->cellSize, UI_COLOR_ROUTE);
            }
            if (i == maze->startX && j == maze->startY) {
                uiDrawMarker(x, y, maze->cellSize, UI_COLOR_SUCCESS, UI_COLOR_SUCCESS_DARK);
            } else if (i == maze->endX && j == maze->endY) {
                uiDrawMarker(x, y, maze->cellSize, UI_COLOR_DANGER, UI_COLOR_DANGER_DARK);
            }
        }
    }
    uiDrawStatusBar(maze->offsetX, maze->offsetY, gridW, gridH, status, UI_LEGEND_DFS);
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

static void GetStartEnd(Maze *maze)
{
    int selected = 0;
    DrawMaze(maze, "Select start and end", "Left-click a road cell for start, then end.");
    while (selected < 2) {
        ExMessage msg;
        if (peekmessage(&msg, EX_MOUSE | EX_KEY)) {
            if (msg.message == WM_KEYDOWN && msg.vkcode == VK_ESCAPE) {
                exit(0);
            }
            if (msg.message == WM_LBUTTONDOWN) {
                int y = (msg.x - maze->offsetX) / maze->cellSize;
                int x = (msg.y - maze->offsetY) / maze->cellSize;
                if (isWalkable(maze, x, y)) {
                    if (selected == 0) {
                        maze->startX = x;
                        maze->startY = y;
                        selected = 1;
                    } else if (x != maze->startX || y != maze->startY) {
                        maze->endX = x;
                        maze->endY = y;
                        selected = 2;
                    }
                    DrawMaze(maze, "Select start and end",
                             selected == 1 ? "Now select end." : "Start and end selected.");
                }
            }
        }
        Sleep(10);
    }
}

static int SearchDFSRecursive(Maze *maze, int x, int y, int animate)
{
    int i;
    int dirs[4][2] = {
        {0, -1},
        {0, 1},
        {-1, 0},
        {1, 0}
    };

    if (!isWalkable(maze, x, y) || gVisited[x][y]) {
        return 0;
    }
    gVisited[x][y] = 1;
    maze->mazeMap[x][y] = PLAYER;
    if (animate) {
        DrawMaze(maze, "DFS maze search", "Searching with depth-first traversal.");
        Sleep(SEARCH_DELAY);
    }
    if (x == maze->endX && y == maze->endY) {
        maze->flag = 1;
        return 1;
    }
    for (i = 0; i < 4; ++i) {
        if (SearchDFSRecursive(maze, x + dirs[i][0], y + dirs[i][1], animate)) {
            return 1;
        }
    }
    if (x != maze->startX || y != maze->startY) {
        maze->mazeMap[x][y] = PATH;
    }
    if (animate) {
        DrawMaze(maze, "DFS maze search", "Backtracking from dead ends.");
        Sleep(SEARCH_DELAY);
    }
    return 0;
}

static int SearchDFS(Maze *maze, int animate)
{
    memset(gVisited, 0, sizeof(gVisited));
    maze->flag = 0;
    SearchDFSRecursive(maze, maze->startX, maze->startY, animate);
    DrawMaze(maze, "DFS maze search",
             maze->flag ? "Success: DFS found a path." : "No path found.");
    return maze->flag;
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
    GetStartEnd(&maze);
    SearchDFS(&maze, 1);
    WaitForExit();
    CloseMazeWindow();
    return 0;
}
