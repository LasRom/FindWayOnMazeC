
#include <graphics.h>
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
#define VISITED 3
#define MIN_MAZE_SIZE 5
#define MAX_MAZE_SIZE 40
#define WINDOW_WIDTH 1000
#define WINDOW_HEIGHT 700
#define CELL_SIZE_MIN 10
#define CELL_SIZE_MAX 30
#define GENERATION_DELAY 8
#define SEARCH_DELAY 10
#define PATH_DELAY 18
#define COLOR_BG RGB(235, 239, 246)
#define COLOR_SURFACE RGB(250, 252, 255)
#define COLOR_SURFACE_2 RGB(243, 247, 252)
#define COLOR_BORDER RGB(210, 219, 231)
#define COLOR_TEXT RGB(30, 38, 50)
#define COLOR_MUTED RGB(92, 106, 125)
#define COLOR_ACCENT RGB(55, 115, 230)
#define COLOR_ACCENT_DARK RGB(35, 82, 185)
#define COLOR_ACCENT_LIGHT RGB(226, 236, 255)
#define COLOR_WALL RGB(56, 66, 82)
#define COLOR_ROUTE RGB(252, 253, 255)
#define COLOR_ROUTE_BORDER RGB(225, 231, 239)
#define COLOR_START RGB(35, 176, 112)
#define COLOR_END RGB(229, 82, 82)
#define COLOR_PATH RGB(69, 135, 232)
#define COLOR_VISITED RGB(215, 230, 255)

typedef struct {
    int x;
    int y;
    int parentX;
    int parentY;
} QueueNode;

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
    QueueNode queue[N * M];
    QueueNode parentMap[N][M];
    int front;
    int rear;
} Maze;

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

static void setUiTextStyle(int size)
{
    settextstyle(size, 0, _T("Consolas"));
    setbkmode(TRANSPARENT);
}

static void drawSoftPanel(RectI r, int radius)
{
    setlinecolor(RGB(225, 231, 240));
    setfillcolor(RGB(225, 231, 240));
    solidroundrect(r.left + 5, r.top + 7, r.right + 5, r.bottom + 7, radius, radius);
    setlinecolor(COLOR_BORDER);
    setfillcolor(COLOR_SURFACE);
    fillroundrect(r.left, r.top, r.right, r.bottom, radius, radius);
}

static void drawHeader(const char *title)
{
    int winW = getwidth();
    RectI header = {0, 0, winW, 74};

    setlinecolor(COLOR_SURFACE_2);
    setfillcolor(COLOR_SURFACE_2);
    solidrectangle(header.left, header.top, header.right, header.bottom);
    setlinecolor(COLOR_BORDER);
    line(0, header.bottom, winW, header.bottom);

    settextcolor(COLOR_TEXT);
    setUiTextStyle(24);
    outTextAscii(28, 19, title);
}

static void drawLegendItem(int x, int y, COLORREF color, const char *label)
{
    setlinecolor(color);
    setfillcolor(color);
    solidroundrect(x, y + 4, x + 18, y + 22, 7, 7);
    settextcolor(COLOR_MUTED);
    setUiTextStyle(16);
    outTextAscii(x + 26, y + 4, label);
}

static void drawStatusBar(Maze *maze, const char *status)
{
    int y = maze->offsetY + maze->high * maze->cellSize + 18;
    RectI statusBox = {maze->offsetX, y, maze->offsetX + maze->width * maze->cellSize, y + 42};

    if (statusBox.right - statusBox.left < 760) {
        statusBox.left = 28;
        statusBox.right = getwidth() - 28;
    }

    setlinecolor(COLOR_BORDER);
    setfillcolor(COLOR_SURFACE);
    fillroundrect(statusBox.left, statusBox.top, statusBox.right, statusBox.bottom, 14, 14);
    settextcolor(COLOR_TEXT);
    setUiTextStyle(17);
    outTextAscii(statusBox.left + 18, statusBox.top + 12, status);

    drawLegendItem(statusBox.right - 372, statusBox.top + 8, COLOR_START, "Start");
    drawLegendItem(statusBox.right - 280, statusBox.top + 8, COLOR_END, "End");
    drawLegendItem(statusBox.right - 206, statusBox.top + 8, COLOR_VISITED, "Seen");
    drawLegendItem(statusBox.right - 118, statusBox.top + 8, COLOR_PATH, "Path");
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
    setbkcolor(COLOR_BG);
    setbkmode(TRANSPARENT);
    cleardevice();
}

static void CloseMazeWindow(void)
{
    closegraph();
}

static void InitLayout(Maze *maze)
{
    int winW = WINDOW_WIDTH;
    int winH = WINDOW_HEIGHT;
    int maxCellW;
    int maxCellH;

    winW = getwidth();
    winH = getheight();
    maxCellW = (winW - 80) / maze->width;
    maxCellH = (winH - 180) / maze->high;
    maze->cellSize = maxCellW < maxCellH ? maxCellW : maxCellH;
    maze->cellSize = clampInt(maze->cellSize, CELL_SIZE_MIN, CELL_SIZE_MAX);
    maze->offsetX = (winW - maze->width * maze->cellSize) / 2;
    maze->offsetY = 94;
    if (maze->offsetX < 24) {
        maze->offsetX = 24;
    }
}

static void DrawMaze(Maze *maze, const char *title, const char *status)
{
    int i;
    int j;
    int gridW = maze->width * maze->cellSize;
    int gridH = maze->high * maze->cellSize;
    int gap = maze->cellSize >= 16 ? 1 : 0;

    BeginBatchDraw();
    setbkcolor(COLOR_BG);
    cleardevice();
    drawHeader(title);
    setlinecolor(COLOR_ROUTE);
    setfillcolor(COLOR_ROUTE);
    solidrectangle(maze->offsetX, maze->offsetY, maze->offsetX + gridW - 1,
                   maze->offsetY + gridH - 1);
    for (i = 0; i < maze->high; ++i) {
        for (j = 0; j < maze->width; ++j) {
            int x = maze->offsetX + j * maze->cellSize;
            int y = maze->offsetY + i * maze->cellSize;
            if (maze->mazeMap[i][j] == WALL) {
                setfillcolor(COLOR_WALL);
                setlinecolor(COLOR_WALL);
            } else if (maze->mazeMap[i][j] == PLAYER) {
                setfillcolor(COLOR_PATH);
                setlinecolor(COLOR_PATH);
            } else if (maze->mazeMap[i][j] == VISITED) {
                setfillcolor(COLOR_VISITED);
                setlinecolor(COLOR_VISITED);
            } else {
                setfillcolor(COLOR_ROUTE);
                setlinecolor(COLOR_ROUTE_BORDER);
            }
            solidrectangle(x + gap, y + gap, x + maze->cellSize - 1 - gap, y + maze->cellSize - 1 - gap);
            if (i == maze->startX && j == maze->startY) {
                setfillcolor(COLOR_START);
                setlinecolor(RGB(21, 133, 81));
                solidcircle(x + maze->cellSize / 2, y + maze->cellSize / 2, maze->cellSize / 3);
            } else if (i == maze->endX && j == maze->endY) {
                setfillcolor(COLOR_END);
                setlinecolor(RGB(177, 50, 52));
                solidcircle(x + maze->cellSize / 2, y + maze->cellSize / 2, maze->cellSize / 3);
            }
        }
    }
    drawStatusBar(maze, status);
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
                DrawMaze(maze, "BFS Maze Explorer", "Generating maze...");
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
    RectI panel = {190, 118, 810, 466};
    RectI hintBox = {284, 408, 716, 432};

    BeginBatchDraw();
    setbkcolor(COLOR_BG);
    cleardevice();
    drawHeader("BFS Maze Explorer");
    drawSoftPanel(panel, 22);

    settextcolor(COLOR_TEXT);
    setUiTextStyle(27);
    outTextAscii(286, 154, "Create a maze");
    settextcolor(COLOR_MUTED);
    setUiTextStyle(17);
    outTextAscii(286, 190, "Choose odd dimensions for a clean border.");

    settextcolor(COLOR_MUTED);
    setUiTextStyle(18);
    outTextAscii(gHighBox.left, gHighBox.top - 28, "Rows");
    outTextAscii(gWidthBox.left, gWidthBox.top - 28, "Columns");

    setlinecolor(focus == 0 ? COLOR_ACCENT : COLOR_BORDER);
    setfillcolor(focus == 0 ? COLOR_ACCENT_LIGHT : COLOR_SURFACE_2);
    fillroundrect(gHighBox.left, gHighBox.top, gHighBox.right, gHighBox.bottom, 12, 12);
    setlinecolor(focus == 1 ? COLOR_ACCENT : COLOR_BORDER);
    setfillcolor(focus == 1 ? COLOR_ACCENT_LIGHT : COLOR_SURFACE_2);
    fillroundrect(gWidthBox.left, gWidthBox.top, gWidthBox.right, gWidthBox.bottom, 12, 12);

    settextcolor(COLOR_TEXT);
    setUiTextStyle(22);
    outTextAscii(gHighBox.left + 16, gHighBox.top + 10, hBuf);
    outTextAscii(gWidthBox.left + 16, gWidthBox.top + 10, wBuf);

    setlinecolor(hoverGenerate ? COLOR_ACCENT_DARK : COLOR_ACCENT);
    setfillcolor(hoverGenerate ? COLOR_ACCENT_DARK : COLOR_ACCENT);
    fillroundrect(gGenerateButton.left, gGenerateButton.top, gGenerateButton.right,
                  gGenerateButton.bottom, 16, 16);
    settextcolor(WHITE);
    setUiTextStyle(20);
    drawTextInRect(gGenerateButton, "Generate");

    setlinecolor(COLOR_BORDER);
    setfillcolor(COLOR_SURFACE_2);
    fillroundrect(hintBox.left, hintBox.top, hintBox.right, hintBox.bottom, 12, 12);
    settextcolor(COLOR_MUTED);
    setUiTextStyle(15);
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

static int SearchBFS(Maze *maze)
{
    int visited[N][M] = {0};
    int dirs[4][2] = {
        {-1, 0},
        {1, 0},
        {0, -1},
        {0, 1}
    };
    int i;
    int j;
    int searchFrame = 0;

    maze->front = 0;
    maze->rear = 0;
    maze->flag = 0;
    for (i = 0; i < maze->high; ++i) {
        for (j = 0; j < maze->width; ++j) {
            maze->parentMap[i][j].x = -1;
            maze->parentMap[i][j].y = -1;
            maze->parentMap[i][j].parentX = -1;
            maze->parentMap[i][j].parentY = -1;
            if (maze->mazeMap[i][j] == PLAYER || maze->mazeMap[i][j] == VISITED) {
                maze->mazeMap[i][j] = ROUTE;
            }
        }
    }

    {
        QueueNode startNode;
        startNode.x = maze->startX;
        startNode.y = maze->startY;
        startNode.parentX = -1;
        startNode.parentY = -1;
        maze->queue[maze->rear++] = startNode;
    }
    visited[maze->startX][maze->startY] = 1;

    while (maze->front < maze->rear) {
        QueueNode curr = maze->queue[maze->front++];
        if (curr.x == maze->endX && curr.y == maze->endY) {
            QueueNode pathNode = curr;
            while (pathNode.x != -1 && pathNode.y != -1) {
                maze->mazeMap[pathNode.x][pathNode.y] = PLAYER;
                DrawMaze(maze, "BFS shortest path", "Drawing shortest path.");
                Sleep(PATH_DELAY);
                pathNode = maze->parentMap[pathNode.x][pathNode.y];
            }
            maze->flag = 1;
            break;
        }
        for (i = 0; i < 4; ++i) {
            int nx = curr.x + dirs[i][0];
            int ny = curr.y + dirs[i][1];
            if (isWalkable(maze, nx, ny) && !visited[nx][ny]) {
                QueueNode newNode;
                visited[nx][ny] = 1;
                maze->parentMap[nx][ny] = curr;
                newNode.x = nx;
                newNode.y = ny;
                newNode.parentX = curr.x;
                newNode.parentY = curr.y;
                maze->queue[maze->rear++] = newNode;
                if ((nx != maze->endX || ny != maze->endY) &&
                    (nx != maze->startX || ny != maze->startY)) {
                    maze->mazeMap[nx][ny] = VISITED;
                }
                ++searchFrame;
                if (searchFrame % 4 == 0) {
                    DrawMaze(maze, "BFS shortest path", "Searching shortest path...");
                    Sleep(SEARCH_DELAY);
                }
            }
        }
    }

    DrawMaze(maze, "BFS shortest path",
             maze->flag ? "Success: shortest path found." : "No path found.");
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
    DrawMaze(&maze, "BFS shortest path", "Select start and end.");
    GetStartEnd(&maze);
    PlaySearchMusic();
    SearchBFS(&maze);
    StopSound();
    WaitForExit();
    CloseMazeWindow();
    return 0;
}
