
#include <graphics.h>
#include "maze_theme.h"
#include <mmsystem.h>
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
#define PLAYER 2
#define PATH 5
#define MIN_MAZE_SIZE 5
#define MAX_MAZE_SIZE 40
#define WINDOW_WIDTH 1000
#define WINDOW_HEIGHT 700
#define CELL_SIZE_MIN 10
#define CELL_SIZE_MAX 30
#define GENERATION_DELAY 8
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

typedef struct {
    int left;
    int top;
    int right;
    int bottom;
} RectI;

static RectI gHighBox = {330, 250, 450, 294};
static RectI gWidthBox = {550, 250, 670, 294};
static RectI gGenerateButton = {407, 335, 593, 384};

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
    maze->high = 21;
    maze->width = 21;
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

static void InitWalls(Maze *maze)
{
    int i;
    int j;

    for (i = 0; i < maze->high; ++i) {
        for (j = 0; j < maze->width; ++j) {
            maze->mazeMap[i][j] = WALL;
        }
    }
    maze->startX = -1;
    maze->startY = -1;
    maze->endX = -1;
    maze->endY = -1;
    maze->flag = 0;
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
                DrawMaze(maze, "DFS maze explorer", "Generating maze...");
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
}

static void DrawGenerateUi(const char *hBuf, const char *wBuf, int focus, int hoverGenerate)
{
    MazeUiRect panel = {190, 118, 810, 466};
    RectI hintBox = {284, 408, 716, 432};

    BeginBatchDraw();
    setbkcolor(UI_COLOR_BG);
    cleardevice();
    uiDrawHeader("DFS maze explorer");
    uiDrawSoftPanel(panel, 22);

    settextcolor(UI_COLOR_TEXT);
    uiTextStyle(27);
    outTextAscii(286, 154, "Create a maze");
    settextcolor(UI_COLOR_MUTED);
    uiTextStyle(17);
    outTextAscii(286, 190, "Choose odd dimensions for a clean border.");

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

    setlinecolor(hoverGenerate ? UI_COLOR_ACCENT_DARK : UI_COLOR_ACCENT);
    setfillcolor(hoverGenerate ? UI_COLOR_ACCENT_DARK : UI_COLOR_ACCENT);
    fillroundrect(gGenerateButton.left, gGenerateButton.top, gGenerateButton.right,
                  gGenerateButton.bottom, 16, 16);
    settextcolor(WHITE);
    uiTextStyle(20);
    drawTextInRect(gGenerateButton, "Generate");

    setlinecolor(UI_COLOR_BORDER);
    setfillcolor(UI_COLOR_SURFACE_2);
    fillroundrect(hintBox.left, hintBox.top, hintBox.right, hintBox.bottom, 12, 12);
    settextcolor(UI_COLOR_MUTED);
    uiTextStyle(15);
    drawTextInRect(hintBox, "Tab switches fields. Enter starts. Esc exits.");
    EndBatchDraw();
}

static void GuiGenerate(Maze *maze)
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
                int hover = isInRect(msg.x, msg.y, gGenerateButton);
                if (hover != hoverGenerate) {
                    hoverGenerate = hover;
                    DrawGenerateUi(hBuf, wBuf, focus, hoverGenerate);
                }
            } else if (msg.message == WM_LBUTTONDOWN) {
                if (isInRect(msg.x, msg.y, gHighBox)) {
                    focus = 0;
                } else if (isInRect(msg.x, msg.y, gWidthBox)) {
                    focus = 1;
                } else if (isInRect(msg.x, msg.y, gGenerateButton)) {
                    break;
                }
                hoverGenerate = isInRect(msg.x, msg.y, gGenerateButton);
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
    GenerateMaze(maze, 1);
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

static int SearchDFSRecursive(Maze *maze, int x, int y)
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
    DrawMaze(maze, "Dynamic DFS search", "Searching with depth-first traversal.");
    Sleep(SEARCH_DELAY);
    if (x == maze->endX && y == maze->endY) {
        maze->flag = 1;
        return 1;
    }
    for (i = 0; i < 4; ++i) {
        if (SearchDFSRecursive(maze, x + dirs[i][0], y + dirs[i][1])) {
            return 1;
        }
    }
    if (x != maze->startX || y != maze->startY) {
        maze->mazeMap[x][y] = PATH;
    }
    DrawMaze(maze, "Dynamic DFS search", "Backtracking from dead ends.");
    Sleep(SEARCH_DELAY);
    return 0;
}

static int SearchDFS(Maze *maze)
{
    memset(gVisited, 0, sizeof(gVisited));
    maze->flag = 0;
    SearchDFSRecursive(maze, maze->startX, maze->startY);
    DrawMaze(maze, "Dynamic DFS search",
             maze->flag ? "Success: DFS found a path." : "No path found.");
    return maze->flag;
}

static void PlayStartMusic(void)
{
    mciSendString(_T("close BGM"), NULL, 0, NULL);
    mciSendString(_T("open start.mp3 alias BGM"), NULL, 0, NULL);
    mciSendString(_T("play BGM repeat"), NULL, 0, NULL);
}

static void PlaySearchMusic(void)
{
    mciSendString(_T("close BGM"), NULL, 0, NULL);
    PlaySound(_T("huluwa.wav"), NULL, SND_FILENAME | SND_ASYNC | SND_LOOP);
}

static void StopSound(void)
{
    PlaySound(NULL, NULL, SND_FILENAME);
    mciSendString(_T("close BGM"), NULL, 0, NULL);
}

int main(void)
{
    Maze maze;

    srand((unsigned int)time(NULL));
    InitMazeStruct(&maze);
    OpenWindow();
    PlayStartMusic();
    GuiGenerate(&maze);
    DrawMaze(&maze, "Dynamic DFS search", "Select start and end.");
    GetStartEnd(&maze);
    PlaySearchMusic();
    SearchDFS(&maze);
    StopSound();
    WaitForExit();
    CloseMazeWindow();
    return 0;
}
