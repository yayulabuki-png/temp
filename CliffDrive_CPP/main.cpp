// Cliff Drive - C++ / Win32 + GDI
// Original C# game converted for MSVC (cl.exe)
// Windows 10/11, no external dependencies

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <mmsystem.h>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <cstdio>
#include <vector>
#include <algorithm>
#include <string>

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "winmm.lib")
#pragma comment(lib, "msimg32.lib")

static const int W = 1024, H = 540, HOR = 170, DASH = 390;
static const double FOC = 600.0, CAMH = 1.3, GOAL = 8000.0, STEP = 1.0 / 60.0;

enum State { ST_MENU, ST_PLAY, ST_CRASH, ST_WIN, ST_OVER };

struct Car {
    double d, x, v;
    COLORREF c;
    int kind;
};

struct Game {
    HWND hwnd;
    HDC hdcMem;
    HBITMAP hbm;
    HBITMAP hbmOld;
    State state;
    int sel, gear, lives, weather;
    bool autoGear, up, down, left, right, chase;
    double dist, speed, px, vx, rpm, time, wait, wheelAng;
    double curve, targetCurve;
    Car cars[7];
    unsigned rnd;
    LARGE_INTEGER freq, lastQ;
    double acc;
    std::wstring title;
};

static Game g;

static double Clamp(double v, double a, double b) {
    return v < a ? a : (v > b ? b : v);
}

static unsigned Rnd() {
    g.rnd = g.rnd * 1103515245u + 12345u;
    return (g.rnd >> 16) & 0x7FFF;
}

static double Curve(double d) {
    if (d < 200) return 0;
    return Clamp(0.005 * sin(d / 173.0) + 0.003 * sin(d / 71.0), -0.007, 0.007);
}

static double RoadOff(double z) {
    double x = 0, slope = 0, st = z / 30.0;
    for (int i = 0; i < 30; i++) {
        slope += Curve(g.dist + i * st) * st;
        x += slope * st;
    }
    return x;
}

static int SX(double wx, double z, double off) {
    if (z < 0.5) z = 0.5;
    return (int)(W / 2.0 + FOC * (off + wx - g.px) / z);
}

static COLORREF Fog(COLORREF c, double z) {
    double k = Clamp((z - 12) / 300.0, 0, 0.88);
    k = k * k * (3 - 2 * k);
    int r = GetRValue(c), gv = GetGValue(c), b = GetBValue(c);
    return RGB(
        (int)(r + (200 - r) * k),
        (int)(gv + (205 - gv) * k),
        (int)(b + (215 - b) * k));
}

static void Spawn(Car& c, double ahead) {
    static COLORREF cols[] = { RGB(65, 105, 225), RGB(220, 220, 220), RGB(218, 165, 32), RGB(46, 139, 87) };
    bool oncoming = (Rnd() % 2) == 0;
    c.d = g.dist + ahead;
    c.x = oncoming ? -2.5 - (Rnd() % 100) / 100.0 : 2.5 + (Rnd() % 100) / 100.0;
    c.v = oncoming ? -(12 + Rnd() % 18) : (8 + Rnd() % 20);
    c.c = cols[Rnd() % 4];
    c.kind = Rnd() % 3;
}

static void ResetCars() {
    g.px = 2.5; g.vx = 0; g.speed = 0; g.gear = 1; g.rpm = 900;
    for (int i = 0; i < 7; i++) {
        g.cars[i] = Car();
        Spawn(g.cars[i], 180 + i * 130);
    }
}

static void Wreck() {
    g.lives--;
    g.speed = 0;
    g.wait = 2;
    g.state = ST_CRASH;
}

static void Physics() {
    int steer = (g.right ? 1 : 0) - (g.left ? 1 : 0);
    bool off = fabs(g.px) > 5;
    static const double RATIO[] = { 0, 3.2, 2.1, 1.5, 1.15, 0.9 };
    double wheel = g.speed / 0.32 * RATIO[g.gear] * 3.4 * 9.5493;
    double f = 0;
    g.rpm = wheel < 900 ? 900 : wheel;
    if (g.up && g.rpm < 7200) {
        double k = (g.rpm - 4500) / 5500;
        f = (std::min)(11000.0, 380 * (1 - k * k) * RATIO[g.gear] * 3.4 * 0.85 / 0.32);
    }
    f -= 0.42 * g.speed * g.speed;
    if (g.speed > 0.1)
        f -= 220 + (off ? 3500 : 0) + (g.down ? 13500 : 0) + (g.up ? 0 : g.rpm * 0.25);
    g.speed = Clamp(g.speed + f / 1500 * STEP, 0, 90);

    if (g.autoGear) {
        if (g.rpm > 6500 && g.gear < 5) g.gear++;
        else if (g.rpm < 2800 && g.gear > 1) g.gear--;
    }

    double grip = (off ? 5 : 9) * (g.weather == 1 ? 0.75 : g.weather == 2 ? 0.55 : 1);
    double need = g.speed * g.speed * Curve(g.dist);
    double push = steer * Clamp(g.speed * 0.45, 0, grip);
    push = Clamp(push + Clamp(need, -grip, grip) * 0.6, -grip, grip);
    g.vx += (push - need) * STEP * 1.6;
    g.vx -= g.vx * 3 * STEP;
    if (g.speed < 1) g.vx = 0;
    g.px += g.vx * STEP * 1.6;
    g.dist += g.speed * STEP;
    g.time += STEP;

    for (int i = 0; i < 7; i++) {
        Car& c = g.cars[i];
        double before = c.d - g.dist;
        c.d += c.v * STEP;
        double now = c.d - g.dist;
        if ((fabs(now) < 4 || (before > 0 && now <= 0)) && fabs(c.x - g.px) < 1.9) {
            Spawn(c, 300);
            Wreck();
            return;
        }
        if (now < -20 || now > 1200) Spawn(c, 500 + Rnd() % 500);
    }
    if (fabs(g.px) > 7) { Wreck(); return; }
    if (g.dist >= GOAL) g.state = ST_WIN;
}

static void FillRect(HDC hdc, int x, int y, int w, int h, COLORREF c) {
    HBRUSH br = CreateSolidBrush(c);
    RECT rc = { x, y, x + w, y + h };
    FillRect(hdc, &rc, br);
    DeleteObject(br);
}

static void Quad(HDC hdc, COLORREF c, int y1, int a1, int b1, int y2, int a2, int b2) {
    POINT pts[4] = { {a1, y1}, {b1, y1}, {b2, y2}, {a2, y2} };
    HBRUSH br = CreateSolidBrush(c);
    HBRUSH old = (HBRUSH)SelectObject(hdc, br);
    HPEN pen = CreatePen(PS_NULL, 0, c);
    HPEN oldP = (HPEN)SelectObject(hdc, pen);
    Polygon(hdc, pts, 4);
    SelectObject(hdc, oldP);
    SelectObject(hdc, old);
    DeleteObject(pen);
    DeleteObject(br);
}

static void DrawRoad(HDC hdc) {
    TRIVERTEX v[2];
    v[0] = { 0, 0, 0x2D00, 0x5F00, 0xB900, 0 };
    v[1] = { W, HOR, 0xFF00, 0xCD00, 0x9600, 0 };
    if (g.weather == 4) {
        v[0] = { 0, 0, 0x0800, 0x0A00, 0x2300, 0 };
        v[1] = { W, HOR, 0x2D00, 0x2D00, 0x5500, 0 };
    } else if (g.weather == 1) {
        v[0] = { 0, 0, 0x3700, 0x3E00, 0x4B00, 0 };
        v[1] = { W, HOR, 0x7D00, 0x8700, 0x9400, 0 };
    }
    GRADIENT_RECT gr = { 0, 1 };
    GradientFill(hdc, v, 2, &gr, 1, GRADIENT_FILL_RECT_V);

    FillRect(hdc, 0, HOR, W, DASH - HOR, RGB(75, 95, 55));

    double pz = 0, po = 0;
    for (int y = HOR + 4; y <= DASH + 3; y += 2) {
        double z = FOC * CAMH / (y - HOR);
        double o = RoadOff(z);
        if (pz > 0) {
            int t = y - 2;
            bool snow = g.weather == 2;
            Quad(hdc, Fog(snow ? RGB(145, 148, 158) : RGB(105, 75, 50), z), t, 0, SX(-8.5, pz, po), y, 0, SX(-8.5, z, o));
            Quad(hdc, Fog(snow ? RGB(230, 235, 240) : RGB(78, 110, 48), z), t, SX(-8.5, pz, po), SX(-5.15, pz, po), y, SX(-8.5, z, o), SX(-5.15, z, o));
            Quad(hdc, Fog(RGB(28, 85, 145), z), t, SX(5.6, pz, po), W, y, SX(5.6, z, o), W);
            COLORREF asphalt = g.weather == 1 ? RGB(42, 46, 55) : snow ? RGB(130, 134, 142) : RGB(68, 68, 74);
            Quad(hdc, Fog(asphalt, z), t, SX(-5.1, pz, po), SX(5.35, pz, po), y, SX(-5.1, z, o), SX(5.35, z, o));
            Quad(hdc, Fog(RGB(90, 90, 95), z), t, SX(5.35, pz, po), SX(5.55, pz, po), y, SX(5.35, z, o), SX(5.55, z, o));
            Quad(hdc, Fog(RGB(255, 210, 40), z), t, SX(-0.28, pz, po), SX(-0.10, pz, po), y, SX(-0.28, z, o), SX(-0.10, z, o));
            Quad(hdc, Fog(RGB(255, 210, 40), z), t, SX(0.08, pz, po), SX(0.26, pz, po), y, SX(0.08, z, o), SX(0.26, z, o));
            Quad(hdc, Fog(RGB(240, 240, 245), z), t, SX(-4.95, pz, po), SX(-4.81, pz, po), y, SX(-4.95, z, o), SX(-4.81, z, o));
            Quad(hdc, Fog(RGB(240, 240, 245), z), t, SX(5.15, pz, po), SX(5.29, pz, po), y, SX(5.15, z, o), SX(5.29, z, o));
        }
        pz = z; po = o;
    }

    for (int i = 0; i < 7; i++) {
        Car& c = g.cars[i];
        double z = c.d - g.dist;
        if (z < 4 || z > 300) continue;
        int x = SX(c.x, z, RoadOff(z));
        int b = HOR + (int)(FOC * CAMH / z);
        int w = (int)(FOC * 1.9 / z);
        int h = (int)(FOC * 1.0 / z);
        if (w < 4) continue;
        FillRect(hdc, x - w / 2, b - h, w, h, Fog(c.c, z));
        FillRect(hdc, x - w / 3, b - h + 2, w * 2 / 3, h / 3, Fog(RGB(100, 180, 255), z));
    }

    int carW = 70, carH = 40;
    int carX = W / 2 - carW / 2;
    int carY = H - 90;
    FillRect(hdc, carX, carY, carW, carH, RGB(200, 30, 30));
    FillRect(hdc, carX + 10, carY + 5, carW - 20, 15, RGB(100, 180, 255));
    FillRect(hdc, carX - 5, carY + 25, 12, 18, RGB(20, 20, 20));
    FillRect(hdc, carX + carW - 7, carY + 25, 12, 18, RGB(20, 20, 20));
    FillRect(hdc, carX + 5, carY - 8, carW - 10, 6, RGB(20, 20, 20));
}

static void DrawTextOut(HDC hdc, int x, int y, const wchar_t* s, int size, COLORREF c) {
    HFONT font = CreateFontW(size, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    HFONT old = (HFONT)SelectObject(hdc, font);
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, c);
    TextOutW(hdc, x, y, s, (int)wcslen(s));
    SelectObject(hdc, old);
    DeleteObject(font);
}

static void DrawHUD(HDC hdc) {
    FillRect(hdc, 0, DASH, W, H - DASH, RGB(30, 22, 18));
    FillRect(hdc, 0, DASH, W, 6, RGB(75, 65, 60));

    wchar_t buf[128];
    swprintf(buf, 128, L"%d km/h", (int)(g.speed * 3.6));
    DrawTextOut(hdc, 20, H - 42, buf, 22, RGB(255, 255, 255));
    swprintf(buf, 128, L"%d rpm  Gear %d  Lives %d", (int)g.rpm, g.gear, g.lives);
    DrawTextOut(hdc, 200, H - 38, buf, 16, RGB(200, 200, 200));

    double remain = (std::max)(0.0, GOAL - g.dist) / 1000.0;
    swprintf(buf, 128, L"Remain %.2f km", remain);
    DrawTextOut(hdc, 12, 8, buf, 18, RGB(255, 255, 255));

    FillRect(hdc, 312, 392, 400, 10, RGB(40, 40, 40));
    FillRect(hdc, 312, 392, (int)(400 * Clamp(g.dist / GOAL, 0, 1)), 10, RGB(255, 200, 0));

    if (g.state == ST_MENU) {
        FillRect(hdc, 232, 40, 560, 300, RGB(18, 22, 34));
        DrawTextOut(hdc, 370, 54, L"CLIFF DRIVE", 40, RGB(255, 215, 0));
        DrawTextOut(hdc, 360, 130, L"ENTER - Start", 24, g.sel == 0 ? RGB(255, 255, 0) : RGB(200, 200, 200));
        DrawTextOut(hdc, 360, 170, L"Arrows - Steer  Up - Gas  Down - Brake", 18, RGB(180, 200, 255));
        DrawTextOut(hdc, 360, 200, L"A/Z - Manual shift  Esc - Menu", 18, RGB(180, 200, 255));
        DrawTextOut(hdc, 360, 250, L"C++ / MSVC build", 16, RGB(150, 150, 150));
    } else if (g.state == ST_CRASH) {
        DrawTextOut(hdc, 420, 100, L"CRASH!", 48, RGB(255, 50, 50));
    } else if (g.state == ST_WIN) {
        FillRect(hdc, 282, 100, 460, 120, RGB(18, 22, 34));
        DrawTextOut(hdc, 360, 120, L"Gas Station!", 36, RGB(255, 215, 0));
        DrawTextOut(hdc, 400, 175, L"Enter: Menu", 20, RGB(255, 255, 255));
    } else if (g.state == ST_OVER) {
        FillRect(hdc, 282, 100, 460, 120, RGB(18, 22, 34));
        DrawTextOut(hdc, 390, 120, L"Game Over", 36, RGB(255, 215, 0));
        DrawTextOut(hdc, 400, 175, L"Enter: Menu", 20, RGB(255, 255, 255));
    }
}

static void Render() {
    HDC hdc = GetDC(g.hwnd);
    if (!g.hdcMem) {
        g.hdcMem = CreateCompatibleDC(hdc);
        g.hbm = CreateCompatibleBitmap(hdc, W, H);
        g.hbmOld = (HBITMAP)SelectObject(g.hdcMem, g.hbm);
    }
    DrawRoad(g.hdcMem);
    DrawHUD(g.hdcMem);
    BitBlt(hdc, 0, 0, W, H, g.hdcMem, 0, 0, SRCCOPY);
    ReleaseDC(g.hwnd, hdc);
}

static void Tick() {
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    double dt = (double)(now.QuadPart - g.lastQ.QuadPart) / g.freq.QuadPart;
    g.lastQ = now;
    if (dt > 0.1) dt = 0.1;
    g.acc += dt;
    while (g.acc >= STEP) {
        g.acc -= STEP;
        if (g.state == ST_PLAY) Physics();
        else if (g.state == ST_CRASH) {
            g.wait -= STEP;
            if (g.wait <= 0) {
                if (g.lives > 0) { ResetCars(); g.state = ST_PLAY; }
                else g.state = ST_OVER;
            }
        }
    }
    double target = ((g.right ? 1 : 0) - (g.left ? 1 : 0)) * 1.6;
    g.wheelAng += (target - g.wheelAng) * 0.15;
    Render();
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_KEYDOWN:
        switch (wParam) {
        case VK_UP: case 'W': g.up = true; break;
        case VK_DOWN: case 'S': g.down = true; break;
        case VK_LEFT: case 'A':
            if (g.state == ST_PLAY && !g.autoGear) { if (g.gear > 1) g.gear--; }
            else g.left = true;
            break;
        case VK_RIGHT: case 'D':
            g.right = true;
            break;
        case 'Z':
            if (g.state == ST_PLAY && !g.autoGear && g.gear > 1) g.gear--;
            break;
        case VK_RETURN:
            if (g.state == ST_MENU) {
                g.dist = 0; g.time = 0; g.lives = 3;
                ResetCars(); g.up = false; g.state = ST_PLAY;
            } else if (g.state == ST_WIN || g.state == ST_OVER)
                g.state = ST_MENU;
            break;
        case VK_ESCAPE:
            if (g.state == ST_MENU) PostQuitMessage(0);
            else g.state = ST_MENU;
            break;
        }
        return 0;
    case WM_KEYUP:
        switch (wParam) {
        case VK_UP: case 'W': g.up = false; break;
        case VK_DOWN: case 'S': g.down = false; break;
        case VK_LEFT: case 'A': g.left = false; break;
        case VK_RIGHT: case 'D': g.right = false; break;
        }
        return 0;
    case WM_TIMER:
        Tick();
        return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        BeginPaint(hwnd, &ps);
        Render();
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_DESTROY:
        if (g.hdcMem) {
            SelectObject(g.hdcMem, g.hbmOld);
            DeleteObject(g.hbm);
            DeleteDC(g.hdcMem);
        }
        KillTimer(hwnd, 1);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, PWSTR, int nShow) {
    g.rnd = 1;
    g.state = ST_MENU;
    g.sel = 0;
    g.gear = 1;
    g.lives = 3;
    g.autoGear = true;
    g.px = 2.5;
    g.rpm = 900;
    QueryPerformanceFrequency(&g.freq);
    QueryPerformanceCounter(&g.lastQ);

    WNDCLASSW wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.lpszClassName = L"CliffDriveCPP";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    RegisterClassW(&wc);

    RECT rc = { 0, 0, W, H };
    AdjustWindowRect(&rc, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, FALSE);
    g.hwnd = CreateWindowW(L"CliffDriveCPP", L"Cliff Drive (C++ / MSVC)",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top,
        nullptr, nullptr, hInst, nullptr);

    ShowWindow(g.hwnd, nShow);
    SetTimer(g.hwnd, 1, 15, nullptr);

    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return (int)msg.wParam;
}
