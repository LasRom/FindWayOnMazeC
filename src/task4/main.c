
#include <graphics.h>
#include "maze_theme.h"
#include <tchar.h>
#include <windows.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define N 50
#define M 50
#define ROUTE 0
#define WALL 1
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

static MazeUiRect gHighBox = {330, 250, 450, 294};
static MazeUiRect gWidthBox = {550, 250, 670, 294};
static MazeUiRect gGenerateButton = {407, 335, 593, 384};

static void outTextAscii(int x, int y, const char *text)
{
    outtextxy(x, y, text);
}

static int clampInt(int value, int low, int high)
{
    if (value < low) {
        return low;
    }
    if (value > high) {
        return high;
    }
    return value;
}

static int clampOddMazeSize(int value)
{
    value = clampInt(value, MIN_MAZE_SIZE, MAX_MAZE_SIZE);
    if (value % 2 == 0) {
        --value;
    }
    return value;
}

static void InitMazeStruct(Maze *maze)
{
    int i;
    int j;

    memset(maze, 0, sizeof(*maze));
    maze->high = 21;
    maze->width = 21;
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
            if (maze->mazeMap[i][j] == WALL) {
                uiDrawCell(x, y, maze->cellSize, UI_COLOR_WALL);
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

static void DrawGenerateUi(const char *hBuf, const char *wBuf, int focus, int hoverGenerate)
{
    MazeUiRect panel = {190, 118, 810, 466};
    MazeUiRect hintBox = {284, 408, 716, 432};

    BeginBatchDraw();
    setbkcolor(UI_COLOR_BG);
    cleardevice();
    uiDrawHeader("Random maze generator");
    uiDrawSoftPanel(panel, 22);

    settextcolor(UI_COLOR_TEXT);
    uiTextStyle(27);
    outTextAscii(286, 154, "Create a maze");
    settextcolor(UI_COLOR_MUTED);
    uiTextStyle(17);
    outTextAscii(286, 190, "Choose odd dimensions for a clean border.");

    uiDrawNumberBox(gHighBox, "Rows", hBuf, focus == 0);
    uiDrawNumberBox(gWidthBox, "Columns", wBuf, focus == 1);
    uiDrawButton(gGenerateButton, "Generate", UI_COLOR_ACCENT, UI_COLOR_ACCENT_DARK,
                 hoverGenerate);
    uiDrawHint(hintBox, "Tab switches fields. Enter starts. Esc exits.");
    EndBatchDraw();
}

static void PromptSize(Maze *maze)
{
    char hBuf[8] = "21";
    char wBuf[8] = "21";
    int focus = 0;
    int hoverGenerate = 0;

    DrawGenerateUi(hBuf, wBuf, focus, hoverGenerate);
    while (1) {
        ExMessage msg;
        if (peekmessage(&msg, EX_MOUSE | EX_KEY)) {
            if (msg.message == WM_MOUSEMOVE) {
                int hover = uiInRect(msg.x, msg.y, gGenerateButton);
                if (hover != hoverGenerate) {
                    hoverGenerate = hover;
                    DrawGenerateUi(hBuf, wBuf, focus, hoverGenerate);
                }
            } else if (msg.message == WM_LBUTTONDOWN) {
                if (uiInRect(msg.x, msg.y, gHighBox)) {
                    focus = 0;
                } else if (uiInRect(msg.x, msg.y, gWidthBox)) {
                    focus = 1;
                } else if (uiInRect(msg.x, msg.y, gGenerateButton)) {
                    break;
                }
                hoverGenerate = uiInRect(msg.x, msg.y, gGenerateButton);
                DrawGenerateUi(hBuf, wBuf, focus, hoverGenerate);
            } else if (msg.message == WM_KEYDOWN) {
                char *buf = focus == 0 ? hBuf : wBuf;
                size_t len = strlen(buf);
                if (msg.vkcode == VK_ESCAPE) {
                    exit(0);
                } else if (msg.vkcode == VK_TAB) {
                    focus = 1 - focus;
                } else if (msg.vkcode == VK_RETURN) {
                    break;
                } else if (msg.vkcode == VK_BACK && len > 0) {
                    buf[len - 1] = '\0';
                } else if (msg.vkcode >= '0' && msg.vkcode <= '9' && len < 3) {
                    buf[len] = (char)msg.vkcode;
                    buf[len + 1] = '\0';
                } else if (msg.vkcode >= VK_NUMPAD0 && msg.vkcode <= VK_NUMPAD9 && len < 3) {
                    buf[len] = (char)('0' + msg.vkcode - VK_NUMPAD0);
                    buf[len + 1] = '\0';
                }
                DrawGenerateUi(hBuf, wBuf, focus, hoverGenerate);
            }
        }
        Sleep(10);
    }
    maze->high = clampOddMazeSize(atoi(hBuf));
    maze->width = clampOddMazeSize(atoi(wBuf));
    InitLayout(maze);
}

static void InitWalls(Maze *maze)
{
    int i;
    int j;

    for (i = 0; i < maze->high; ++i) {
        for (j = 0; j < maze->width; ++j) {
            maze->mazeMap[i][j] = WALL;
        }
    }
}

static void SwapInt(int *a, int *b)
{
    int t = *a;
    *a = *b;
    *b = t;
}

static void ShuffleDirections(int directions[4][2])
{
    int i;
    for (i = 3; i > 0; --i) {
        int j = rand() % (i + 1);
        SwapInt(&directions[i][0], &directions[j][0]);
        SwapInt(&directions[i][1], &directions[j][1]);
    }
}

static void CreateMazeWithDFS(Maze *maze, int x, int y)
{
    int i;
    int directions[4][2] = {
        {-2, 0},
        {2, 0},
        {0, -2},
        {0, 2}
    };

    maze->mazeMap[x][y] = ROUTE;
    ShuffleDirections(directions);
    for (i = 0; i < 4; ++i) {
        int nx = x + directions[i][0];
        int ny = y + directions[i][1];
        int wallX = x + directions[i][0] / 2;
        int wallY = y + directions[i][1] / 2;
        if (nx > 0 && nx < maze->high - 1 &&
            ny > 0 && ny < maze->width - 1 &&
            maze->mazeMap[nx][ny] == WALL) {
            maze->mazeMap[wallX][wallY] = ROUTE;
            maze->mazeMap[nx][ny] = ROUTE;
            CreateMazeWithDFS(maze, nx, ny);
        }
    }
}

static void GenerateMaze(Maze *maze)
{
    InitWalls(maze);
    CreateMazeWithDFS(maze, 1, 1);
}

int main(void)
{
    Maze maze;

    srand((unsigned int)time(NULL));
    InitMazeStruct(&maze);
    OpenWindow();
    PromptSize(&maze);
    GenerateMaze(&maze);
    DrawMaze(&maze, "Random maze generation", "DFS-generated maze.");
    WaitForExit();
    CloseMazeWindow();
    return 0;
}
