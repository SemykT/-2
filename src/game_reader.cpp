#include "game_reader.hpp"
#include "config.hpp"

#include <TlHelp32.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
#include <utility>

GameReader::~GameReader() {
    Detach();
}

template <typename T>
bool GameReader::Read(std::uintptr_t address, T& value) const {
    return ReadBytes(address, &value, sizeof(T));
}

bool GameReader::ReadBytes(std::uintptr_t address, void* buffer,
                           std::size_t size) const {
    if (!process_ || !address || !buffer || size == 0)
        return false;

    SIZE_T bytesRead = 0;
    const BOOL ok = ReadProcessMemory(
        process_,
        reinterpret_cast<LPCVOID>(address),
        buffer,
        size,
        &bytesRead
    );
    return ok && bytesRead == size;
}

bool GameReader::ReadString(std::uintptr_t address, std::size_t maxLength,
                            std::wstring& value) const {
    if (maxLength == 0 || maxLength > 256)
        return false;

    char bytes[256]{};
    if (!ReadBytes(address, bytes, maxLength))
        return false;

    const auto end = std::find(bytes, bytes + maxLength, '\0');
    const int length = static_cast<int>(end - bytes);
    if (length <= 0) {
        value.clear();
        return true;
    }

    int wideLength = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
                                         bytes, length, nullptr, 0);
    UINT codePage = CP_UTF8;
    DWORD flags = MB_ERR_INVALID_CHARS;
    if (wideLength <= 0) {
        codePage = CP_ACP;
        flags = 0;
        wideLength = MultiByteToWideChar(codePage, flags, bytes, length,
                                         nullptr, 0);
    }
    if (wideLength <= 0) {
        value = L"(invalid name)";
        return true;
    }

    value.resize(static_cast<std::size_t>(wideLength));
    MultiByteToWideChar(codePage, flags, bytes, length,
                        value.data(), wideLength);
    return true;
}

bool GameReader::FindModuleBase(DWORD processId, std::uintptr_t& base) const {
    HANDLE snapshot = CreateToolhelp32Snapshot(
        TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, processId);
    if (snapshot == INVALID_HANDLE_VALUE)
        return false;

    MODULEENTRY32W entry{};
    entry.dwSize = sizeof(entry);
    bool found = false;

    if (Module32FirstW(snapshot, &entry)) {
        do {
            if (_wcsicmp(entry.szModule, config::kProcessName) == 0) {
                base = reinterpret_cast<std::uintptr_t>(entry.modBaseAddr);
                found = true;
                break;
            }
        } while (Module32NextW(snapshot, &entry));
    }

    CloseHandle(snapshot);
    return found;
}

bool GameReader::Attach(HWND gameWindow, std::wstring& error) {
    Detach();

    if (!IsWindow(gameWindow)) {
        error = L"Game window 'RobRun' was not found.";
        return false;
    }

    GetWindowThreadProcessId(gameWindow, &processId_);
    if (!processId_) {
        error = L"Could not determine the game's process ID.";
        return false;
    }

    process_ = OpenProcess(PROCESS_VM_READ | PROCESS_QUERY_INFORMATION,
                           FALSE, processId_);
    if (!process_) {
        error = L"OpenProcess failed. Check process permissions.";
        return false;
    }

    if (!FindModuleBase(processId_, moduleBase_)) {
        error = L"Could not find RobRun.exe module base.";
        Detach();
        return false;
    }

    error.clear();
    return true;
}

void GameReader::Detach() {
    if (process_) {
        CloseHandle(process_);
        process_ = nullptr;
    }
    processId_ = 0;
    moduleBase_ = 0;
}

bool GameReader::ReadFrame(std::vector<PlayerInfo>& players,
                           float viewMatrix[16],
                           std::wstring& error) const {
    players.clear();

    if (!process_ || !moduleBase_) {
        error = L"Not attached to RobRun.exe.";
        return false;
    }

    config::TargetPointer playerList = 0;
    std::int32_t count = 0;

    if (!Read(moduleBase_ + config::kPlayerBaseOffset, playerList) ||
        !Read(moduleBase_ + config::kPlayerCountOffset, count)) {
        error = L"Could not read player-list header.";
        return false;
    }

    if (!ReadBytes(moduleBase_ + config::kCameraMatrixOffset,
                   viewMatrix, sizeof(float) * 16)) {
        error = L"Could not read camera matrix.";
        return false;
    }

    bool matrixFinite = true;
    for (int i = 0; i < 16; ++i)
        matrixFinite = matrixFinite && std::isfinite(viewMatrix[i]);

    if (!matrixFinite) {
        error = L"Camera matrix contains non-finite values.";
        return false;
    }

    if (count < 0 || count > static_cast<std::int32_t>(config::kMaxPlayers)) {
        error = L"Player count is outside the configured range.";
        return false;
    }

    if (count == 0) {
        error.clear();
        return true;
    }

    if (!playerList) {
        error = L"Player list pointer is null.";
        return false;
    }

    for (std::int32_t i = 0; i < count; ++i) {
        const std::uintptr_t entryAddress =
            static_cast<std::uintptr_t>(playerList) +
            static_cast<std::uintptr_t>(i) * config::kPlayerEntryStride;

        config::TargetPointer playerPtr = 0;
        if (!Read(entryAddress, playerPtr) || !playerPtr)
            continue;

        PlayerInfo p;
        std::int32_t alive = 0;

        const auto address = static_cast<std::uintptr_t>(playerPtr);
        if (!ReadString(address + config::kPlayerNameOffset, 32, p.name) ||
            !Read(address + config::kPlayerPosXOffset, p.x) ||
            !Read(address + config::kPlayerPosYOffset, p.y) ||
            !Read(address + config::kPlayerPosZOffset, p.z) ||
            !Read(address + config::kPlayerHealthOffset, p.health) ||
            !Read(address + config::kPlayerTeamOffset, p.team) ||
            !Read(address + config::kPlayerAliveOffset, alive)) {
            continue; // Ignore an entry that changed or became unreadable.
        }

        if (!std::isfinite(p.x) || !std::isfinite(p.y) ||
            !std::isfinite(p.z))
            continue;

        p.distance = std::sqrt(p.x * p.x + p.y * p.y + p.z * p.z);
        p.human = (p.team != 1 && p.name.find(L"Bot") == std::wstring::npos);

        if (alive != 0 && p.health > 0 &&
            std::isfinite(p.distance) &&
            p.distance < config::kMaxDistance) {
            players.push_back(std::move(p));
        }
    }

    error.clear();
    return true;
}
