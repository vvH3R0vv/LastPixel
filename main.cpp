#include <abovetale.h>
#include <vector>

// Window size
const int WIDTH = 600;
const int HEIGHT = 400;

// Player
int playerX = 300;
int playerY = 200;
int playerSize = 10;
int speed = 5;

// Input
bool keys[256] = { false };

// Attack struct
struct Attack {
    int x, y;
    int vx, vy;
    int size;
};

std::vector<Attack> attacks;

// Game loop timer
#define TIMER_ID 1

// Function declarations
LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
void UpdateGame();
void SpawnAttack();

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow)
{
    const char CLASS_NAME[] = "GameWindow";

    WNDCLASS wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;

    RegisterClass(&wc);

    HWND hwnd = CreateWindowEx(
        0,
        CLASS_NAME,
        "Undertale-Style Dodge Demo",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, WIDTH, HEIGHT,
        NULL,
        NULL,
        hInstance,
        NULL
    );

    ShowWindow(hwnd, nCmdShow);

    // Start game loop (~60 FPS)
    SetTimer(hwnd, TIMER_ID, 16, NULL);

    MSG msg = {};
    while (GetMessage(&msg, NULL, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return 0;
}

// Game update
void UpdateGame()
{
    // Movement
    if (keys['W']) playerY -= speed;
    if (keys['S']) playerY += speed;
    if (keys['A']) playerX -= speed;
    if (keys['D']) playerX += speed;

    // Keep inside window
    if (playerX < 0) playerX = 0;
    if (playerY < 0) playerY = 0;
    if (playerX > WIDTH - playerSize) playerX = WIDTH - playerSize;
    if (playerY > HEIGHT - playerSize) playerY = HEIGHT - playerSize;

    // Update attacks
    for (auto& a : attacks)
    {
        a.x += a.vx;
        a.y += a.vy;
    }

    // Collision check
    RECT playerRect = { playerX, playerY, playerX + playerSize, playerY + playerSize };

    for (auto& a : attacks)
    {
        RECT attackRect = { a.x, a.y, a.x + a.size, a.y + a.size };

        if (IntersectRect(NULL, &playerRect, &attackRect))
        {
            // Reset player on hit
            playerX = WIDTH / 2;
            playerY = HEIGHT / 2;
        }
    }

    // Spawn attacks occasionally
    if (rand() % 30 == 0)
    {
        SpawnAttack();
    }
}

// Spawn a simple projectile from left
void SpawnAttack()
{
    Attack a;
    a.x = 0;
    a.y = rand() % HEIGHT;
    a.vx = 4;
    a.vy = 0;
    a.size = 10;
    attacks.push_back(a);
}

// Window procedure
LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    switch (uMsg)
    {
    case WM_KEYDOWN:
        keys[wParam] = true;
        break;

    case WM_KEYUP:
        keys[wParam] = false;
        break;

    case WM_TIMER:
        if (wParam == TIMER_ID)
        {
            UpdateGame();
            InvalidateRect(hwnd, NULL, TRUE);
        }
        break;

    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);

        // Draw player
        Rectangle(hdc, playerX, playerY, playerX + playerSize, playerY + playerSize);

        // Draw attacks
        for (auto& a : attacks)
        {
            Rectangle(hdc, a.x, a.y, a.x + a.size, a.y + a.size);
        }

        EndPaint(hwnd, &ps);
    }
    break;

    case WM_DESTROY:
        PostQuitMessage(0);
        break;

    default:
        return DefWindowProc(hwnd, uMsg, wParam, lParam);
    }

    return 0;
}