#pragma once
#include <windows.h>
#include <cstdint>
#include <string>
#include <vector>

struct PlayerInfo {
    std::wstring name;
    float x{};
    float y{};
    float z{};
    int health{};
    int team{};
    float distance{};
    bool human{};
};

class GameReader {
public:
    GameReader() = default;
    ~GameReader();

    GameReader(const GameReader&) = delete;
    GameReader& operator=(const GameReader&) = delete;

    bool Attach(HWND gameWindow, std::wstring& error);
    void Detach();

    bool ReadFrame(std::vector<PlayerInfo>& players,
                   float viewMatrix[16],
                   std::wstring& error) const;

    DWORD ProcessId() const noexcept { return processId_; }
    std::uintptr_t ModuleBase() const noexcept { return moduleBase_; }

private:
    template <typename T>
    bool Read(std::uintptr_t address, T& value) const;

    bool ReadBytes(std::uintptr_t address, void* buffer, std::size_t size) const;
    bool ReadString(std::uintptr_t address, std::size_t maxLength,
                    std::wstring& value) const;
    bool FindModuleBase(DWORD processId, std::uintptr_t& base) const;

    HANDLE process_ = nullptr;
    DWORD processId_ = 0;
    std::uintptr_t moduleBase_ = 0;
};
