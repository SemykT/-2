#pragma once
#include <windows.h>
#include <string>
#include <vector>
#include "game_reader.hpp"

class Overlay {
public:
    bool Create(HINSTANCE instance, HWND gameWindow, GameReader* reader);
    int Run();

private:
    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT message,
                                       WPARAM wParam, LPARAM lParam);
    LRESULT HandleMessage(UINT message, WPARAM wParam, LPARAM lParam);

    void Refresh();
    void Paint(HDC dc, const RECT& client) const;
    void DrawPlayer(HDC dc, const PlayerInfo& player) const;
    void DrawLabel(HDC dc, int x, int y, const std::wstring& text,
                   COLORREF color) const;
    bool WorldToScreen(const PlayerInfo& player, float& sx, float& sy) const;
    void RegisterKeys();
    void UnregisterKeys();

    HWND hwnd_ = nullptr;
    HWND gameWindow_ = nullptr;
    GameReader* reader_ = nullptr;
    std::vector<PlayerInfo> players_;
    float matrix_[16]{};
    std::wstring status_ = L"Waiting for frame data";

    bool showBoxes_ = true;
    bool showNames_ = true;
    bool showHealth_ = true;
    bool showDistance_ = true;
    bool humansOnly_ = true;
};
