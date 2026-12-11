#include "config.hpp"
#include "game_reader.hpp"
#include "overlay.hpp"

#include <windows.h>
#include <iostream>

int main() {
    std::wcout << L"========================================\n"
               << L"RobRun ESP C++ | target build: 1.1.0.5\n"
               << L"========================================\n";

    HWND gameWindow = FindWindowW(nullptr, config::kWindowTitle);
    if (!gameWindow) {
        std::wcerr << L"[-] Window '" << config::kWindowTitle
                   << L"' not found. Start the game first.\n";
        MessageBoxW(nullptr,
                    L"Окно RobRun не найдено. Сначала запустите игру.",
                    L"RobRun ESP", MB_ICONERROR | MB_OK);
        return 1;
    }

    GameReader reader;
    std::wstring error;
    if (!reader.Attach(gameWindow, error)) {
        std::wcerr << L"[-] " << error << L"\n";
        MessageBoxW(nullptr, error.c_str(), L"RobRun ESP",
                    MB_ICONERROR | MB_OK);
        return 2;
    }

    std::wcout << L"[+] Attached. PID: " << reader.ProcessId()
               << L", module base: 0x" << std::hex
               << reader.ModuleBase() << std::dec << L"\n";
    std::wcout << L"[+] Hotkeys: F1-F5 toggle features, Q exits.\n";

    Overlay overlay;
    if (!overlay.Create(GetModuleHandleW(nullptr), gameWindow, &reader)) {
        std::wcerr << L"[-] Could not create overlay window.\n";
        MessageBoxW(nullptr, L"Не удалось создать окно оверлея.",
                    L"RobRun ESP", MB_ICONERROR | MB_OK);
        return 3;
    }

    return overlay.Run();
}
