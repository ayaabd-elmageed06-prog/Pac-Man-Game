#include <windows.h>
#include <string>
#include <cmath>
#include <queue>

#define ID_TIMER 1
#define ROWS 19
#define COLS 28

// ============================================================
// Member 1: Data Structures
// ============================================================

// Stores a movement command (direction) pushed into the input queue
struct MoveCommand { int dx, dy; };

// Linked list node representing a single ghost
struct GhostNode {
    int x, y, dx, dy;   // Position and direction
    COLORREF color;      // Ghost color
    int personality;     // 0=Chaser, 1=Ambusher, 2=Random, 3=Coward
    bool active;         // False if ghost was eaten by pacman
    GhostNode* next;     // Pointer to next ghost in list
};

#define MAX_SCORES 5
int leaderboard[MAX_SCORES] = {0}; // Array storing top 5 scores

// Inserts a new score into the leaderboard and sorts descending
void AddToLeaderboard(int newScore) {
    leaderboard[MAX_SCORES - 1] = newScore;
    for (int i = MAX_SCORES - 2; i >= 0; i--) {
        if (leaderboard[i] < leaderboard[i + 1]) {
            int tmp = leaderboard[i];
            leaderboard[i] = leaderboard[i + 1];
            leaderboard[i + 1] = tmp;
        } else break;
    }
}

// ============================================================
// Member 2: Game Board & Initialization
// ============================================================

// Original maze layout:
// 1 = wall, 0 = dot, 2 = empty, 3 = power pellet, 4 = ghost house
int original_board[ROWS][COLS] = {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,1,1,1,1,0,1,1,1,1,1,0,1,1,0,1,1,1,1,1,0,1,1,1,1,0,1},
    {1,3,1,1,1,1,0,1,1,1,1,1,0,1,1,0,1,1,1,1,1,0,1,1,1,1,3,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,1,1,1,1,0,1,1,0,1,1,1,1,1,1,1,1,0,1,1,0,1,1,1,1,0,1},
    {1,0,0,0,0,0,0,1,1,0,0,0,0,4,4,0,0,0,0,1,1,0,0,0,0,0,0,1},
    {1,1,1,1,1,1,0,1,1,1,1,1,2,4,4,2,1,1,1,1,1,0,1,1,1,1,1,1},
    {2,2,2,2,2,2,0,1,1,2,2,2,2,2,2,2,2,2,2,1,1,0,2,2,2,2,2,2},
    {1,1,1,1,1,1,0,1,1,0,1,1,1,1,1,1,1,1,0,1,1,0,1,1,1,1,1,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,1,1,1,1,0,1,1,1,1,1,0,1,1,0,1,1,1,1,1,0,1,1,1,1,0,1},
    {1,3,0,0,1,1,0,0,0,0,0,0,0,2,2,0,0,0,0,0,0,0,1,1,0,0,3,1},
    {1,1,1,0,1,1,0,1,1,0,1,1,1,1,1,1,1,1,0,1,1,0,1,1,0,1,1,1},
    {1,0,0,0,0,0,0,1,1,0,0,0,0,1,1,0,0,0,0,1,1,0,0,0,0,0,0,1},
    {1,0,1,1,1,1,1,1,1,1,1,1,0,1,1,0,1,1,1,1,1,1,1,1,1,1,0,1},
    {1,0,1,1,1,1,1,1,1,1,1,1,0,1,1,0,1,1,1,1,1,1,1,1,1,1,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
};

int board[ROWS][COLS]; // Active board that changes during gameplay

// Represents pacman's position and movement direction
struct Entity { int x, y, dx, dy; };
Entity pac;

GhostNode* ghostList = nullptr;        // Head of ghost linked list
std::queue<MoveCommand> inputQueue;    // Queue holding latest movement input

// Global game state variables
int score=0, mouthTimer=0, menu=1, dotsLeft=0, lives=3, level=1, powerTimer=0;
int ghostMoveCounter = 0; // Controls ghost speed (slower on level 1)

// Adds a new ghost node to the front of the linked list
void AddGhost(int x, int y, COLORREF color, int pers) {
    GhostNode* newNode = new GhostNode{x, y, 0, 0, color, pers, true, ghostList};
    ghostList = newNode;
}

// Frees all ghost nodes from memory
void ClearGhosts() {
    while(ghostList) { GhostNode* t = ghostList; ghostList = ghostList->next; delete t; }
}

// Resets pacman and ghosts to their starting positions
void ResetPositions() {
    pac = { 14, 12, 1, 0 };
    ClearGhosts();
    AddGhost(13, 6, RGB(255,0,0), 0);     // Blinky: Chaser
    AddGhost(15, 6, RGB(255,182,193), 1); // Pinky: Ambusher
    AddGhost(13, 7, RGB(0,255,255), 2);   // Inky: Random
    AddGhost(15, 7, RGB(255,165,0), 3);   // Clyde: Coward
    while(!inputQueue.empty()) inputQueue.pop();
    ghostMoveCounter = 0;
}

// Resets the full game state; advances level or restarts from level 1
void ResetGame(bool nextLevel) {
    if (nextLevel) level++; else { level = 1; score = 0; }
    lives = (level == 1) ? 3 : 1;
    memcpy(board, original_board, sizeof(board));
    dotsLeft = 0;
    for(int r=0; r<ROWS; r++) for(int c=0; c<COLS; c++) if(board[r][c]==0 || board[r][c]==3) dotsLeft++;
    ResetPositions();
}

// ============================================================
// Member 3: Ghost AI & Movement
// ============================================================

// [ALL MEMBERS] Draws a single ghost shape using GDI primitives
void DrawGhost(HDC hdc, int x, int y, int size, COLORREF color) {
    HBRUSH b = CreateSolidBrush(color); SelectObject(hdc, b);
    Pie(hdc, x, y, x + size, y + size, x + size, y + size / 2, x, y + size / 2);
    RECT body = { x, y + size / 2, x + size, y + size }; FillRect(hdc, &body, b);
    SelectObject(hdc, GetStockObject(WHITE_BRUSH));
    Ellipse(hdc, x + 4, y + 4, x + 10, y + 10); Ellipse(hdc, x + size - 10, y + 4, x + size - 4, y + 10);
    DeleteObject(b);
}

// Moves all active ghosts each tick using their AI personality
void MoveGhosts() {
    // Level 1: ghosts move every 2 ticks (slower difficulty)
    if (level == 1) {
        ghostMoveCounter++;
        if (ghostMoveCounter < 2) return;
        ghostMoveCounter = 0;
    }
    GhostNode* g = ghostList;
    while(g) {
        if(g->active) {
            int tx = pac.x, ty = pac.y;
            // Ambusher targets 3 tiles ahead of pacman
            if (g->personality == 1) { tx += (pac.dx * 3); ty += (pac.dy * 3); }
            // Random ghost occasionally picks a random target
            else if (g->personality == 2) { if (rand() % 4 == 0) { tx = rand() % COLS; ty = rand() % ROWS; } }
            // Choose best next step using minimum distance to target
            int dxs[] = {0,0,-1,1}, dys[] = {-1,1,0,0}, bx=0, by=0; double minD = 1000.0;
            for(int i=0; i<4; i++) {
                int sx=g->x+dxs[i], sy=g->y+dys[i];
                if(sx>=0 && sx<COLS && sy>=0 && sy<ROWS && board[sy][sx]!=1) {
                    double d = sqrt(pow(tx-sx,2)+pow(ty-sy,2));
                    if(d < minD) { minD = d; bx=dxs[i]; by=dys[i]; }
                }
            }
            g->x += bx; g->y += by;
        }
        g = g->next;
    }
}

// ============================================================
// Member 4: Game Logic
// ============================================================

// Checks if any ghost collides with pacman and handles the result
void HandleGhostCollision() {
    GhostNode* g = ghostList;
    while(g) {
        if(g->active) {
            if(g->x == pac.x && g->y == pac.y) {
                if(powerTimer > 0) {
                    // Pacman eats the ghost during power mode
                    score += 200;
                    g->active = false;
                } else {
                    // Ghost kills pacman; lose a life or game over
                    lives--;
                    if(lives <= 0) { AddToLeaderboard(score); menu = 2; ResetGame(false); }
                    else ResetPositions();
                    break;
                }
            }
        }
        g = g->next;
    }
}

// Updates score and board when pacman eats a dot or power pellet
void HandleDotPickup() {
    if(board[pac.y][pac.x] == 0)      { score += 10; board[pac.y][pac.x] = 2; dotsLeft--; }
    else if(board[pac.y][pac.x] == 3) { score += 50; board[pac.y][pac.x] = 2; dotsLeft--; powerTimer = 50; }
}

// Checks if all dots are eaten and triggers level complete or win
void CheckLevelComplete(HWND h) {
    if(dotsLeft <= 0) {
        if(level < 2) { ResetGame(true); }
        else { AddToLeaderboard(score); menu=2; ResetGame(false); }
    }
}

// ============================================================
// Member 5: Input & Game Loop
// ============================================================

// Handles keyboard input and stores latest direction in the queue
void HandleInput(WPARAM w) {
    if(w == 'S') { menu = 0; } // Start the game
    if(w == VK_UP || w == VK_DOWN || w == VK_LEFT || w == VK_RIGHT) {
        while(!inputQueue.empty()) inputQueue.pop(); // Clear old input
        if(w == VK_UP)    inputQueue.push({0, -1});
        if(w == VK_DOWN)  inputQueue.push({0,  1});
        if(w == VK_LEFT)  inputQueue.push({-1, 0});
        if(w == VK_RIGHT) inputQueue.push({ 1, 0});
    }
}

// Main game tick: processes input, moves pacman, updates game state
void GameTick(HWND h) {
    if (powerTimer > 0) powerTimer--; // Count down power mode
    // Apply latest queued movement if the direction is valid
    if(!inputQueue.empty()) {
        MoveCommand n = inputQueue.front(); inputQueue.pop();
        while (!inputQueue.empty()) { n = inputQueue.front(); inputQueue.pop(); }
        if(board[pac.y+n.dy][pac.x+n.dx] != 1) { pac.dx = n.dx; pac.dy = n.dy; }
    }
    // Move pacman if no wall ahead
    if(board[pac.y+pac.dy][pac.x+pac.dx] != 1) {
        pac.x += pac.dx; pac.y += pac.dy;
        HandleDotPickup();
    }
    MoveGhosts();
    HandleGhostCollision();
    CheckLevelComplete(h);
}

// ============================================================
// [ALL MEMBERS] Drawing Functions
// ============================================================

// Draws the leaderboard screen showing top 5 scores
void DrawLeaderboard(HDC hdc, RECT r) {
    SetTextColor(hdc, RGB(255, 215, 0)); SetBkMode(hdc, TRANSPARENT);
    HFONT hFont = CreateFont(28, 0, 0, 0, FW_BOLD, 0, 0, 0, 0, 0, 0, 0, 0, "Arial");
    HFONT hOld = (HFONT)SelectObject(hdc, hFont);
    std::string title = "== LEADERBOARD ==";
    TextOut(hdc, r.right/2 - 120, r.bottom/2 - 130, title.c_str(), (int)title.length());
    SelectObject(hdc, GetStockObject(DEFAULT_GUI_FONT));
    SetTextColor(hdc, RGB(255, 255, 255));
    for (int i = 0; i < MAX_SCORES; i++) {
        std::string line = std::to_string(i+1) + ".   " + std::to_string(leaderboard[i]);
        TextOut(hdc, r.right/2 - 60, r.bottom/2 - 80 + i * 35, line.c_str(), (int)line.length());
    }
    SetTextColor(hdc, RGB(200, 200, 200));
    std::string hint = "Press 'S' to Play Again";
    TextOut(hdc, r.right/2 - 110, r.bottom/2 + 110, hint.c_str(), (int)hint.length());
    SelectObject(hdc, hOld); DeleteObject(hFont);
}

// Draws the main menu screen with animated pacman
void DrawMenu(HDC hdc, RECT r) {
    HBRUSH hY = CreateSolidBrush(RGB(255,255,0)); SelectObject(hdc, hY);
    if (mouthTimer < 2) Ellipse(hdc, r.right/2-40, r.bottom/2-100, r.right/2+40, r.bottom/2-20);
    else Pie(hdc, r.right/2-40, r.bottom/2-100, r.right/2+40, r.bottom/2-20, r.right/2+40, r.bottom/2-80, r.right/2+40, r.bottom/2-40);
    SetTextColor(hdc, RGB(255,255,255)); SetBkMode(hdc, TRANSPARENT);
    DrawText(hdc, "PAC-MAN MASTER\n\n'S' to Start", -1, &r, DT_CENTER | DT_VCENTER);
    DeleteObject(hY);
}

// Draws the maze walls, dots, and power pellets
void DrawBoard(HDC hdc, int tile, int offX) {
    for(int y=0; y<ROWS; y++) for(int x=0; x<COLS; x++) {
        RECT tr = {x*tile+offX, y*tile+80, (x+1)*tile+offX, (y+1)*tile+80};
        if(board[y][x]==1) { HBRUSH b=CreateSolidBrush(RGB(33,33,255)); FillRect(hdc, &tr, b); DeleteObject(b); }
        else if(board[y][x]==0) { SelectObject(hdc, GetStockObject(WHITE_BRUSH)); Ellipse(hdc, tr.left+tile/3, tr.top+tile/3, tr.right-tile/3, tr.bottom-tile/3); }
        else if(board[y][x]==3) { HBRUSH b=CreateSolidBrush(RGB(255,255,255)); SelectObject(hdc, b); Ellipse(hdc, tr.left+tile/4, tr.top+tile/4, tr.right-tile/4, tr.bottom-tile/4); DeleteObject(b); }
    }
}

// Draws pacman with animated mouth opening/closing based on direction
void DrawPacman(HDC hdc, int tile, int offX) {
    HBRUSH pB = CreateSolidBrush(RGB(255,255,0)); SelectObject(hdc, pB);
    int px = pac.x*tile+offX, py = pac.y*tile+80;
    if (mouthTimer < 2) Ellipse(hdc, px, py, px+tile, py+tile);
    else {
        if (pac.dx == 1)       Pie(hdc, px, py, px+tile, py+tile, px+tile,      py+tile/4,    px+tile,      py+3*tile/4);
        else if (pac.dx == -1) Pie(hdc, px, py, px+tile, py+tile, px,           py+3*tile/4,  px,           py+tile/4);
        else if (pac.dy == -1) Pie(hdc, px, py, px+tile, py+tile, px+tile/4,    py,           px+3*tile/4,  py);
        else if (pac.dy == 1)  Pie(hdc, px, py, px+tile, py+tile, px+3*tile/4,  py+tile,      px+tile/4,    py+tile);
    }
    DeleteObject(pB);
}

// Draws all active ghosts; blue color during power mode
void DrawAllGhosts(HDC hdc, int tile, int offX) {
    GhostNode* g = ghostList;
    while(g) {
        if(g->active) DrawGhost(hdc, g->x*tile+offX, g->y*tile+80, tile, (powerTimer > 0) ? RGB(0,0,255) : g->color);
        g = g->next;
    }
}

// Draws the HUD showing current score, level, and remaining lives
void DrawHUD(HDC hdc) {
    std::string uiStr = "SCORE: " + std::to_string(score) + "   LEVEL: " + std::to_string(level) + "   LIVES: " + std::to_string(lives);
    SetTextColor(hdc, RGB(255,255,255)); SetBkMode(hdc, TRANSPARENT);
    TextOut(hdc, 20, 20, uiStr.c_str(), (int)uiStr.length());
}

// ============================================================
// Member 6: Window Setup & WinMain
// ============================================================

// Main window procedure handling all Windows messages
LRESULT CALLBACK Proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_CREATE) { ResetGame(false); SetTimer(h, ID_TIMER, 120, NULL); }
    else if (m == WM_TIMER) {
        mouthTimer = (mouthTimer + 1) % 4; // Animate mouth
        if (!menu) GameTick(h);            // Run game logic if not in menu
        InvalidateRect(h, NULL, FALSE);    // Trigger repaint
    }
    else if (m == WM_PAINT) {
        PAINTSTRUCT ps; HDC hdc = BeginPaint(h, &ps); RECT r; GetClientRect(h, &r);
        // Double buffering to prevent screen flicker
        HDC memDC = CreateCompatibleDC(hdc); HBITMAP memBM = CreateCompatibleBitmap(hdc, r.right, r.bottom);
        SelectObject(memDC, memBM); FillRect(memDC, &r, (HBRUSH)GetStockObject(BLACK_BRUSH));
        int tile = std::min(r.right/COLS, (r.bottom-100)/ROWS), offX = (r.right - (tile * COLS)) / 2;
        if      (menu == 2) { DrawLeaderboard(memDC, r); }   // Show leaderboard
        else if (menu == 1) { DrawMenu(memDC, r); }           // Show main menu
        else {
            DrawHUD(memDC);
            DrawBoard(memDC, tile, offX);
            DrawPacman(memDC, tile, offX);
            DrawAllGhosts(memDC, tile, offX);
        }
        BitBlt(hdc, 0, 0, r.right, r.bottom, memDC, 0, 0, SRCCOPY);
        DeleteObject(memBM); DeleteDC(memDC); EndPaint(h, &ps);
    }
    else if (m == WM_KEYDOWN) { HandleInput(w); }
    else if (m == WM_DESTROY) { ClearGhosts(); PostQuitMessage(0); }
    return DefWindowProc(h, m, w, l);
}

// Entry point: registers the window class and starts the message loop
int WINAPI WinMain(HINSTANCE i, HINSTANCE p, LPSTR c, int s) {
    WNDCLASS wc = {0}; wc.lpfnWndProc = Proc; wc.hInstance = i; wc.lpszClassName = "PacMaster";
    RegisterClass(&wc);
    HWND hwnd = CreateWindow("PacMaster", "PAC-MAN MASTER", WS_OVERLAPPEDWINDOW, 100, 100, 800, 700, 0, 0, i, 0);
    ShowWindow(hwnd, SW_SHOW);
    MSG msg; while (GetMessage(&msg, 0, 0, 0)) { TranslateMessage(&msg); DispatchMessage(&msg); }
    return 0;
}
