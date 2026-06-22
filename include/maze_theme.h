#ifndef MAZE_THEME_H
#define MAZE_THEME_H

#include <graphics.h>
#include <tchar.h>
#include <windows.h>

#define UI_COLOR_BG RGB(235, 239, 246)
#define UI_COLOR_SURFACE RGB(250, 252, 255)
#define UI_COLOR_SURFACE_2 RGB(243, 247, 252)
#define UI_COLOR_BORDER RGB(210, 219, 231)
#define UI_COLOR_TEXT RGB(30, 38, 50)
#define UI_COLOR_MUTED RGB(92, 106, 125)
#define UI_COLOR_ACCENT RGB(55, 115, 230)
#define UI_COLOR_ACCENT_DARK RGB(35, 82, 185)
#define UI_COLOR_ACCENT_LIGHT RGB(226, 236, 255)
#define UI_COLOR_SUCCESS RGB(35, 176, 112)
#define UI_COLOR_SUCCESS_DARK RGB(24, 137, 85)
#define UI_COLOR_DANGER RGB(229, 82, 82)
#define UI_COLOR_DANGER_DARK RGB(177, 50, 52)
#define UI_COLOR_WALL RGB(56, 66, 82)
#define UI_COLOR_ROUTE RGB(252, 253, 255)
#define UI_COLOR_ROUTE_BORDER RGB(225, 231, 239)
#define UI_COLOR_PATH RGB(69, 135, 232)
#define UI_COLOR_SEEN RGB(215, 230, 255)
#define UI_COLOR_BACKTRACK RGB(245, 199, 92)

#define UI_LEGEND_BASIC 1
#define UI_LEGEND_POINTS 2
#define UI_LEGEND_DFS 3
#define UI_LEGEND_BFS 4

typedef struct {
    int left;
    int top;
    int right;
    int bottom;
} MazeUiRect;

static inline void uiTextStyle(int size)
{
    settextstyle(size, 0, _T("Consolas"));
    setbkmode(TRANSPARENT);
}

static inline void uiDrawTextInRect(MazeUiRect r, const char *text)
{
    RECT rect;
    rect.left = r.left;
    rect.top = r.top;
    rect.right = r.right;
    rect.bottom = r.bottom;
    drawtext(text, &rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

static inline int uiInRect(int x, int y, MazeUiRect rect)
{
    return x >= rect.left && x <= rect.right && y >= rect.top && y <= rect.bottom;
}

static inline void uiOpenWindow(void)
{
    setbkcolor(UI_COLOR_BG);
    setbkmode(TRANSPARENT);
    cleardevice();
}

static inline void uiInitLayout(int mazeHigh, int mazeWidth, int *cellSize,
                                int *offsetX, int *offsetY, int minCell, int maxCell)
{
    int winW = getwidth();
    int winH = getheight();
    int maxCellW = (winW - 80) / mazeWidth;
    int maxCellH = (winH - 180) / mazeHigh;
    int nextCell = maxCellW < maxCellH ? maxCellW : maxCellH;

    if (nextCell < minCell) {
        nextCell = minCell;
    }
    if (nextCell > maxCell) {
        nextCell = maxCell;
    }

    *cellSize = nextCell;
    *offsetX = (winW - mazeWidth * nextCell) / 2;
    *offsetY = 94;
    if (*offsetX < 24) {
        *offsetX = 24;
    }
}

static inline void uiDrawSoftPanel(MazeUiRect r, int radius)
{
    setlinecolor(RGB(225, 231, 240));
    setfillcolor(RGB(225, 231, 240));
    solidroundrect(r.left + 5, r.top + 7, r.right + 5, r.bottom + 7, radius, radius);
    setlinecolor(UI_COLOR_BORDER);
    setfillcolor(UI_COLOR_SURFACE);
    fillroundrect(r.left, r.top, r.right, r.bottom, radius, radius);
}

static inline void uiDrawHeader(const char *title)
{
    int winW = getwidth();

    setlinecolor(UI_COLOR_SURFACE_2);
    setfillcolor(UI_COLOR_SURFACE_2);
    solidrectangle(0, 0, winW, 74);
    setlinecolor(UI_COLOR_BORDER);
    line(0, 74, winW, 74);

    settextcolor(UI_COLOR_TEXT);
    uiTextStyle(24);
    outtextxy(28, 19, title);
}

static inline void uiDrawBoardPanel(int offsetX, int offsetY, int gridW, int gridH)
{
    setlinecolor(UI_COLOR_ROUTE);
    setfillcolor(UI_COLOR_ROUTE);
    solidrectangle(offsetX, offsetY, offsetX + gridW - 1, offsetY + gridH - 1);
}

static inline void uiDrawLegendItem(int x, int y, COLORREF color, const char *label)
{
    setlinecolor(color);
    setfillcolor(color);
    solidroundrect(x, y + 4, x + 18, y + 22, 7, 7);
    settextcolor(UI_COLOR_MUTED);
    uiTextStyle(16);
    outtextxy(x + 26, y + 4, label);
}

static inline void uiDrawLegend(int right, int top, int type)
{
    if (type == UI_LEGEND_POINTS) {
        uiDrawLegendItem(right - 282, top + 8, UI_COLOR_SUCCESS, "Start");
        uiDrawLegendItem(right - 190, top + 8, UI_COLOR_DANGER, "End");
        uiDrawLegendItem(right - 116, top + 8, UI_COLOR_PATH, "Player");
    } else if (type == UI_LEGEND_DFS) {
        uiDrawLegendItem(right - 378, top + 8, UI_COLOR_SUCCESS, "Start");
        uiDrawLegendItem(right - 286, top + 8, UI_COLOR_DANGER, "End");
        uiDrawLegendItem(right - 212, top + 8, UI_COLOR_PATH, "Path");
        uiDrawLegendItem(right - 126, top + 8, UI_COLOR_BACKTRACK, "Back");
    } else if (type == UI_LEGEND_BFS) {
        uiDrawLegendItem(right - 372, top + 8, UI_COLOR_SUCCESS, "Start");
        uiDrawLegendItem(right - 280, top + 8, UI_COLOR_DANGER, "End");
        uiDrawLegendItem(right - 206, top + 8, UI_COLOR_SEEN, "Seen");
        uiDrawLegendItem(right - 118, top + 8, UI_COLOR_PATH, "Path");
    } else {
        uiDrawLegendItem(right - 194, top + 8, UI_COLOR_WALL, "Wall");
        uiDrawLegendItem(right - 104, top + 8, UI_COLOR_ROUTE_BORDER, "Road");
    }
}

static inline void uiDrawStatusBar(int offsetX, int offsetY, int gridW, int gridH,
                                   const char *status, int legendType)
{
    int y = offsetY + gridH + 18;
    MazeUiRect statusBox = {offsetX, y, offsetX + gridW, y + 42};

    if (statusBox.right - statusBox.left < 760) {
        statusBox.left = 28;
        statusBox.right = getwidth() - 28;
    }

    setlinecolor(UI_COLOR_BORDER);
    setfillcolor(UI_COLOR_SURFACE);
    fillroundrect(statusBox.left, statusBox.top, statusBox.right, statusBox.bottom, 14, 14);
    settextcolor(UI_COLOR_TEXT);
    uiTextStyle(17);
    outtextxy(statusBox.left + 18, statusBox.top + 12, status);
    uiDrawLegend(statusBox.right, statusBox.top, legendType);
}

static inline void uiDrawCell(int x, int y, int cellSize, COLORREF fill)
{
    int gap = cellSize >= 16 ? 1 : 0;

    setlinecolor(fill);
    setfillcolor(fill);
    solidrectangle(x + gap, y + gap, x + cellSize - 1 - gap, y + cellSize - 1 - gap);
}

static inline void uiDrawMarker(int x, int y, int cellSize, COLORREF fill, COLORREF lineColor)
{
    setfillcolor(fill);
    setlinecolor(lineColor);
    solidcircle(x + cellSize / 2, y + cellSize / 2, cellSize / 3);
}

static inline void uiDrawNumberBox(MazeUiRect box, const char *label, const char *value, int focused)
{
    settextcolor(UI_COLOR_MUTED);
    uiTextStyle(18);
    outtextxy(box.left, box.top - 28, label);

    setlinecolor(focused ? UI_COLOR_ACCENT : UI_COLOR_BORDER);
    setfillcolor(focused ? UI_COLOR_ACCENT_LIGHT : UI_COLOR_SURFACE_2);
    fillroundrect(box.left, box.top, box.right, box.bottom, 12, 12);
    settextcolor(UI_COLOR_TEXT);
    uiTextStyle(22);
    outtextxy(box.left + 16, box.top + 10, value);
}

static inline void uiDrawButton(MazeUiRect box, const char *label,
                                COLORREF color, COLORREF hoverColor, int hovered)
{
    setlinecolor(hovered ? hoverColor : color);
    setfillcolor(hovered ? hoverColor : color);
    fillroundrect(box.left, box.top, box.right, box.bottom, 16, 16);
    settextcolor(WHITE);
    uiTextStyle(20);
    uiDrawTextInRect(box, label);
}

static inline void uiDrawHint(MazeUiRect box, const char *text)
{
    setlinecolor(UI_COLOR_BORDER);
    setfillcolor(UI_COLOR_SURFACE_2);
    fillroundrect(box.left, box.top, box.right, box.bottom, 12, 12);
    settextcolor(UI_COLOR_MUTED);
    uiTextStyle(15);
    uiDrawTextInRect(box, text);
}

#endif
