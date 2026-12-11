#include "overlay.hpp"
#include "config.hpp"

#include <algorithm>
#include <cmath>
#include <sstream>
#include <iomanip>

namespace {
    constexpr wchar_t kWindowClass[] = L"RobRunESPOverlayClass";
    constexpr int kHotkeyBoxes = 1;
    constexpr int kHotkeyNames = 2;
    constexpr int kHotkeyHealth = 3;
    constexpr int kHotkeyDistance = 4;
    constexpr int kHotkeyHumans = 5;
    constexpr int kHotkeyQuit = 6;
}

bool Overlay::Create(HINSTANCE instance, HWND gameWindow, GameReader* reader) {
    gameWindow_ = gameWindow;
    reader_ = reader;

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = instance;
    wc.lpszClassName = kWindowClass;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));

    if (!RegisterClassExW(&wc) &&
        GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
        return false;

    RECT rect{};
    if (!GetWindowRect(gameWindow_, &rect))
        return false;

    hwnd_ = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW,
        kWindowClass,
        L"RobRun ESP",
        WS_POPUP,
        rect.left, rect.top,
        rect.right - rect.left, rect.bottom - rect.top,
        nullptr, nullptr, instance, this
    );

    if (!hwnd_)
        return false;

    SetLayeredWindowAttributes(hwnd_, RGB(0, 0, 0), 0, LWA_COLORKEY);
    RegisterKeys();
    SetTimer(hwnd_, 1, config::kRefreshIntervalMs, nullptr);
    ShowWindow(hwnd_, SW_SHOWNOACTIVATE);
    UpdateWindow(hwnd_);
    return true;
}

int Overlay::Run() {
    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}

LRESULT CALLBACK Overlay::WindowProc(HWND hwnd, UINT message,
                                     WPARAM wParam, LPARAM lParam) {
    Overlay* self = reinterpret_cast<Overlay*>(
        GetWindowLongPtrW(hwnd, GWLP_USERDATA));

    if (message == WM_NCCREATE) {
        const auto* create = reinterpret_cast<CREATESTRUCTW*>(lParam);
        self = static_cast<Overlay*>(create->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA,
                          reinterpret_cast<LONG_PTR>(self));
        self->hwnd_ = hwnd;
    }

    if (self)
        return self->HandleMessage(message, wParam, lParam);

    return DefWindowProcW(hwnd, message, wParam, lParam);
}

LRESULT Overlay::HandleMessage(UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_TIMER:
        Refresh();
        return 0;

    case WM_ERASEBKGND:
        return 1;

    case WM_PAINT: {
        PAINTSTRUCT ps{};
        HDC dc = BeginPaint(hwnd_, &ps);
        RECT client{};
        GetClientRect(hwnd_, &client);
        Paint(dc, client);
        EndPaint(hwnd_, &ps);
        return 0;
    }

    case WM_HOTKEY:
        switch (static_cast<int>(wParam)) {
        case kHotkeyBoxes: showBoxes_ = !showBoxes_; break;
        case kHotkeyNames: showNames_ = !showNames_; break;
        case kHotkeyHealth: showHealth_ = !showHealth_; break;
        case kHotkeyDistance: showDistance_ = !showDistance_; break;
        case kHotkeyHumans: humansOnly_ = !humansOnly_; break;
        case kHotkeyQuit: DestroyWindow(hwnd_); return 0;
        default: break;
        }
        InvalidateRect(hwnd_, nullptr, TRUE);
        return 0;

    case WM_DESTROY:
        KillTimer(hwnd_, 1);
        UnregisterKeys();
        PostQuitMessage(0);
        return 0;

    case WM_NCHITTEST:
        return HTTRANSPARENT;

    default:
        return DefWindowProcW(hwnd_, message, wParam, lParam);
    }
}

void Overlay::RegisterKeys() {
    RegisterHotKey(hwnd_, kHotkeyBoxes, MOD_NOREPEAT, VK_F1);
    RegisterHotKey(hwnd_, kHotkeyNames, MOD_NOREPEAT, VK_F2);
    RegisterHotKey(hwnd_, kHotkeyHealth, MOD_NOREPEAT, VK_F3);
    RegisterHotKey(hwnd_, kHotkeyDistance, MOD_NOREPEAT, VK_F4);
    RegisterHotKey(hwnd_, kHotkeyHumans, MOD_NOREPEAT, VK_F5);
    RegisterHotKey(hwnd_, kHotkeyQuit, MOD_NOREPEAT, 'Q');
}

void Overlay::UnregisterKeys() {
    for (int id = kHotkeyBoxes; id <= kHotkeyQuit; ++id)
        UnregisterHotKey(hwnd_, id);
}

void Overlay::Refresh() {
    if (!IsWindow(gameWindow_)) {
        status_ = L"RobRun window was closed.";
        InvalidateRect(hwnd_, nullptr, TRUE);
        return;
    }

    if (IsIconic(gameWindow_) || !IsWindowVisible(gameWindow_)) {
        ShowWindow(hwnd_, SW_HIDE);
        return;
    }

    RECT rect{};
    if (GetWindowRect(gameWindow_, &rect)) {
        const int width = rect.right - rect.left;
        const int height = rect.bottom - rect.top;
        if (width > 0 && height > 0) {
            SetWindowPos(hwnd_, HWND_TOPMOST, rect.left, rect.top,
                         width, height, SWP_NOACTIVATE | SWP_SHOWWINDOW);
        }
    }

    std::wstring error;
    if (reader_ && reader_->ReadFrame(players_, matrix_, error)) {
        status_ = L"RobRun 1.1.0.5 | Players: " +
                  std::to_wstring(players_.size());
    } else {
        players_.clear();
        status_ = error.empty() ? L"Frame read failed" : error;
    }

    InvalidateRect(hwnd_, nullptr, TRUE);
}

void Overlay::DrawLabel(HDC dc, int x, int y, const std::wstring& text,
                        COLORREF color) const {
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, color);
    TextOutW(dc, x, y, text.c_str(), static_cast<int>(text.size()));
}

bool Overlay::WorldToScreen(const PlayerInfo& p, float& sx, float& sy) const {
    const float clipX = matrix_[0] * p.x + matrix_[4] * p.y +
                        matrix_[8] * p.z + matrix_[12];
    const float clipY = matrix_[1] * p.x + matrix_[5] * p.y +
                        matrix_[9] * p.z + matrix_[13];
    const float clipW = matrix_[3] * p.x + matrix_[7] * p.y +
                        matrix_[11] * p.z + matrix_[15];

    if (!std::isfinite(clipW) || clipW < 0.001f)
        return false;

    RECT client{};
    GetClientRect(hwnd_, &client);
    const float width = static_cast<float>(client.right);
    const float height = static_cast<float>(client.bottom);
    if (width <= 0.0f || height <= 0.0f)
        return false;

    const float ndcX = clipX / clipW;
    const float ndcY = clipY / clipW;
    sx = width * 0.5f + ndcX * width * 0.5f;
    sy = height * 0.5f - ndcY * height * 0.5f;
    return std::isfinite(sx) && std::isfinite(sy);
}

void Overlay::DrawPlayer(HDC dc, const PlayerInfo& p) const {
    float screenX = 0.0f;
    float screenY = 0.0f;
    if (!WorldToScreen(p, screenX, screenY))
        return;

    const float distance = std::max(p.distance, 0.1f);
    const int boxW = std::clamp(static_cast<int>(200.0f / distance * 10.0f),
                                20, 600);
    const int boxH = std::clamp(static_cast<int>(400.0f / distance * 10.0f),
                                40, 800);
    const int x = static_cast<int>(screenX);
    const int y = static_cast<int>(screenY);
    const int left = x - boxW / 2;
    const int top = y - boxH;

    COLORREF color = RGB(0, 255, 0);
    if (p.health <= 25)
        color = RGB(0, 0, 255);
    else if (p.health <= 50)
        color = RGB(0, 255, 255);

    if (showBoxes_) {
        HPEN pen = CreatePen(PS_SOLID, 2, color);
        HGDIOBJ oldPen = SelectObject(dc, pen);
        HGDIOBJ oldBrush = SelectObject(dc, GetStockObject(HOLLOW_BRUSH));
        Rectangle(dc, left, top, left + boxW, y);
        SelectObject(dc, oldBrush);
        SelectObject(dc, oldPen);
        DeleteObject(pen);
    }

    if (showNames_)
        DrawLabel(dc, left, top - 20, p.name, RGB(255, 255, 255));

    if (showHealth_) {
        RECT back{left, top - 5, left + boxW, top - 1};
        HBRUSH backBrush = CreateSolidBrush(RGB(0, 0, 180));
        FillRect(dc, &back, backBrush);
        DeleteObject(backBrush);

        const int hp = std::clamp(p.health, 0, 100);
        RECT fill{left, top - 5, left + boxW * hp / 100, top - 1};
        HBRUSH fillBrush = CreateSolidBrush(RGB(0, 255, 0));
        FillRect(dc, &fill, fillBrush);
        DeleteObject(fillBrush);
    }

    if (showDistance_) {
        std::wostringstream label;
        label << std::fixed << std::setprecision(1) << p.distance << L"m";
        DrawLabel(dc, left, y + 4, label.str(), RGB(255, 255, 0));
    }
}

void Overlay::Paint(HDC dc, const RECT& client) const {
    // The black color key makes the untouched background transparent.
    PatBlt(dc, client.left, client.top,
           client.right - client.left, client.bottom - client.top, BLACKNESS);

    DrawLabel(dc, 12, 12,
        L"RobRun ESP | F1 boxes  F2 names  F3 HP  F4 distance  F5 humans-only  Q exit",
        RGB(190, 215, 255));
    DrawLabel(dc, 12, 30, status_, RGB(220, 220, 220));

    for (const auto& player : players_) {
        if (humansOnly_ && !player.human)
            continue;
        DrawPlayer(dc, player);
    }
}
