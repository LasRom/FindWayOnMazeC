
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
#define GENERATION_DELAY 8

typedef struct {
    int mazeMap[N][M];
    int high;
    int width;
    int cellSize;
    int offsetX;
    int offsetY;
} Maze;

typedef struct {
    int left;
    int top;
    int right;
    int bottom;
} RectI;

static RectI gHighBox = {330, 250, 450, 294};
static RectI gWidthBox = {550, 250, 670, 294};
static RectI gStaticButton = {318, 335, 484, 384};
static RectI gDynamicButton = {516, 335, 682, 384};

static void outTextAscii(int x, int y, const char *text)
{
    outtextxy(x, y, text);
}

static void drawTextInRect(RectI r, const char *text)
{
    RECT rect;
    rect.left = r.left;
    rect.top = r.top;
    rect.right = r.right;
    rect.bottom = r.bottom;
    drawtext(text, &rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

static int isInRect(int x, int y, RectI rect)
{
    return x >= rect.left && x <= rect.right && y >= rect.top && y <= rect.bottom;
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

static void CreateMazeWithDFS(Maze *maze, int x, int y, int animate)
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
            if (animate) {
                DrawMaze(maze, "Dynamic maze generation", "Generating maze...");
                Sleep(GENERATION_DELAY);
            }
            CreateMazeWithDFS(maze, nx, ny, animate);
        }
    }
}

static void GenerateMaze(Maze *maze, int animate)
{
    InitWalls(maze);
    CreateMazeWithDFS(maze, 1, 1, animate);
    if (animate) {
        DrawMaze(maze, "Dynamic maze generation", "Generation completed.");
    }
}

static void DrawGenerateUi(const char *hBuf, const char *wBuf, int focus,
                           int hoverStatic, int hoverDynamic)
{
    MazeUiRect panel = {190, 118, 810, 466};
    RectI hintBox = {284, 408, 716, 432};

    BeginBatchDraw();
    setbkcolor(UI_COLOR_BG);
    cleardevice();
    uiDrawHeader("Maze generation");
    uiDrawSoftPanel(panel, 22);

    settextcolor(UI_COLOR_TEXT);
    uiTextStyle(27);
    outTextAscii(286, 154, "Create a maze");
    settextcolor(UI_COLOR_MUTED);
    uiTextStyle(17);
    outTextAscii(286, 190, "Choose odd dimensions and generation mode.");

    settextcolor(UI_COLOR_MUTED);
    uiTextStyle(18);
    outTextAscii(gHighBox.left, gHighBox.top - 28, "Rows");
    outTextAscii(gWidthBox.left, gWidthBox.top - 28, "Columns");

    setlinecolor(focus == 0 ? UI_COLOR_ACCENT : UI_COLOR_BORDER);
    setfillcolor(focus == 0 ? UI_COLOR_ACCENT_LIGHT : UI_COLOR_SURFACE_2);
    fillroundrect(gHighBox.left, gHighBox.top, gHighBox.right, gHighBox.bottom, 12, 12);
    setlinecolor(focus == 1 ? UI_COLOR_ACCENT : UI_COLOR_BORDER);
    setfillcolor(focus == 1 ? UI_COLOR_ACCENT_LIGHT : UI_COLOR_SURFACE_2);
    fillroundrect(gWidthBox.left, gWidthBox.top, gWidthBox.right, gWidthBox.bottom, 12, 12);
    settextcolor(UI_COLOR_TEXT);
    uiTextStyle(22);
    outTextAscii(gHighBox.left + 16, gHighBox.top + 10, hBuf);
    outTextAscii(gWidthBox.left + 16, gWidthBox.top + 10, wBuf);

    setlinecolor(hoverStatic ? UI_COLOR_ACCENT_DARK : UI_COLOR_ACCENT);
    setfillcolor(hoverStatic ? UI_COLOR_ACCENT_DARK : UI_COLOR_ACCENT);
    fillroundrect(gStaticButton.left, gStaticButton.top, gStaticButton.right,
                  gStaticButton.bottom, 16, 16);
    settextcolor(WHITE);
    uiTextStyle(20);
    drawTextInRect(gStaticButton, "Static");

    setlinecolor(hoverDynamic ? UI_COLOR_SUCCESS_DARK : UI_COLOR_SUCCESS);
    setfillcolor(hoverDynamic ? UI_COLOR_SUCCESS_DARK : UI_COLOR_SUCCESS);
    fillroundrect(gDynamicButton.left, gDynamicButton.top, gDynamicButton.right,
                  gDynamicButton.bottom, 16, 16);
    settextcolor(WHITE);
    uiTextStyle(20);
    drawTextInRect(gDynamicButton, "Dynamic");

    setlinecolor(UI_COLOR_BORDER);
    setfillcolor(UI_COLOR_SURFACE_2);
    fillroundrect(hintBox.left, hintBox.top, hintBox.right, hintBox.bottom, 12, 12);
    settextcolor(UI_COLOR_MUTED);
    uiTextStyle(15);
    drawTextInRect(hintBox, "Tab switches fields. Enter starts dynamic mode. Esc exits.");
    EndBatchDraw();
}

static int GuiGenerate(Maze *maze)
{
    char hBuf[8] = "21";
    char wBuf[8] = "21";
    int focus = 0;
    int animate = 1;
    int hoverStatic = 0;
    int hoverDynamic = 0;

    DrawGenerateUi(hBuf, wBuf, focus, hoverStatic, hoverDynamic);
    while (1) {
        ExMessage msg;
        if (peekmessage(&msg, EX_MOUSE | EX_KEY)) {
            if (msg.message == WM_MOUSEMOVE) {
                int nextStatic = isInRect(msg.x, msg.y, gStaticButton);
                int nextDynamic = isInRect(msg.x, msg.y, gDynamicButton);
                if (nextStatic != hoverStatic || nextDynamic != hoverDynamic) {
                    hoverStatic = nextStatic;
                    hoverDynamic = nextDynamic;
                    DrawGenerateUi(hBuf, wBuf, focus, hoverStatic, hoverDynamic);
                }
            } else if (msg.message == WM_LBUTTONDOWN) {
                if (isInRect(msg.x, msg.y, gHighBox)) {
                    focus = 0;
                } else if (isInRect(msg.x, msg.y, gWidthBox)) {
                    focus = 1;
                } else if (isInRect(msg.x, msg.y, gStaticButton)) {
                    animate = 0;
                    break;
                } else if (isInRect(msg.x, msg.y, gDynamicButton)) {
                    animate = 1;
                    break;
                }
                hoverStatic = isInRect(msg.x, msg.y, gStaticButton);
                hoverDynamic = isInRect(msg.x, msg.y, gDynamicButton);
                DrawGenerateUi(hBuf, wBuf, focus, hoverStatic, hoverDynamic);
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
                DrawGenerateUi(hBuf, wBuf, focus, hoverStatic, hoverDynamic);
            }
        }
        Sleep(10);
    }
    maze->high = clampOddMazeSize(atoi(hBuf));
    maze->width = clampOddMazeSize(atoi(wBuf));
    InitLayout(maze);
    GenerateMaze(maze, animate);
    return animate;
}

int main(void)
{
    Maze maze;

    srand((unsigned int)time(NULL));
    InitMazeStruct(&maze);
    OpenWindow();
    GuiGenerate(&maze);
    DrawMaze(&maze, "Dynamic maze generation", "Generation completed.");
    WaitForExit();
    CloseMazeWindow();
    return 0;
}
