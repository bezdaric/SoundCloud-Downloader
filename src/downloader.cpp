
#include "downloader.h"
#include "config.h"
#include <windows.h>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

// Преобразование UTF-8 в UTF-16 для Windows API.
static std::wstring toWide(const std::string& text) {
    if (text.empty()) return {};

    int size = MultiByteToWideChar(
        CP_UTF8, 0, text.c_str(), -1, nullptr, 0
    );

    if (size <= 0) return {};

    std::wstring result(size, L'\0');

    if (!MultiByteToWideChar(
        CP_UTF8, 0, text.c_str(), -1, result.data(), size
    )) {
        return {};
    }

    result.resize(size - 1);
    return result;
}

// Экранирование аргументов командной строки Windows.
static std::wstring quoteArgument(const std::wstring& argument) {
    std::wstring result = L"\"";
    unsigned int backslashes = 0;

    for (wchar_t ch : argument) {
        if (ch == L'\\') {
            ++backslashes;
        } else if (ch == L'"') {
            result.append(backslashes * 2 + 1, L'\\');
            result += L'"';
            backslashes = 0;
        } else {
            result.append(backslashes, L'\\');
            backslashes = 0;
            result += ch;
        }
    }

    result.append(backslashes * 2, L'\\');
    result += L'"';

    return result;
}

static fs::path getProgramDirectory() {
    wchar_t buffer[MAX_PATH];

    DWORD length = GetModuleFileNameW(
        nullptr, buffer, MAX_PATH
    );

    if (length == 0 || length >= MAX_PATH) {
        return fs::current_path();
    }

    return fs::path(buffer).parent_path();
}
static std::string toUtf8Path(const fs::path& path) {
    const std::wstring wide = path.wstring();

    if (wide.empty()) return {};

    int size = WideCharToMultiByte(
        CP_UTF8, 0, wide.c_str(), -1,
        nullptr, 0, nullptr, nullptr
    );

    if (size <= 0) return {};

    std::string result(size, '\0');

    WideCharToMultiByte(
        CP_UTF8, 0, wide.c_str(), -1,
        result.data(), size, nullptr, nullptr
    );

    result.resize(size - 1);
    return result;
}
void downloadMusic() {
    const fs::path appDir = getProgramDirectory();

    const fs::path ytDlp = appDir / L"tools" / L"yt-dlp.exe";
    const fs::path ffmpegDir =
        appDir / L"tools" / L"ffmpeg" / L"bin";

    const fs::path downloadsDir = getDownloadDirectory();

    if (!fs::exists(ytDlp)) {
        std::cout << "\n[!] Не найден yt-dlp.exe.\n";
        std::cout << "Сначала проверь компоненты в главном меню.\n";
        return;
    }

    if (!fs::exists(ffmpegDir / L"ffmpeg.exe")) {
        std::cout << "\n[!] Не найден FFmpeg.\n";
        std::cout << "Сначала проверь компоненты в главном меню.\n";
        return;
    }

    std::error_code error;
    fs::create_directories(downloadsDir, error);

    if (error) {
        std::cout << "\n[!] Не удалось создать папку загрузок.\n";
        return;
    }
    if (!fs::is_directory(downloadsDir, error) || error) {
        std::cout << "\n[!] Выбранный путь не является доступной папкой.\n";
        return;
    }
    std::cout << "\n========================================\n";
    std::cout << "           ЗАГРУЗКА МУЗЫКИ\n";
    std::cout << "========================================\n\n";

    std::cout << "Введи ссылку SoundCloud:\n> ";

    std::string url;
    std::getline(std::cin, url);

    if (url.empty()) {
        std::cout << "\n[!] Ссылка не введена.\n";
        return;
    }

    const std::wstring wideUrl = toWide(url);

    if (wideUrl.empty()) {
        std::cout << "\n[!] Не удалось обработать ссылку.\n";
        return;
    }

    const std::wstring outputTemplate =
        (downloadsDir / L"%(title)s.%(ext)s").wstring();

    std::vector<std::wstring> arguments = {
        ytDlp.wstring(),
        L"--ffmpeg-location",
        ffmpegDir.wstring(),
        L"--extract-audio",
        L"--audio-format", L"mp3",
        L"--audio-quality", L"0",
        L"--embed-thumbnail",
        L"--add-metadata",
        L"--windows-filenames",
        L"--output", outputTemplate,
        L"--yes-playlist",
        wideUrl
    };

    std::wstring commandLine;

    for (const auto& argument : arguments) {
        if (!commandLine.empty()) {
            commandLine += L' ';
        }

        commandLine += quoteArgument(argument);
    }

    // CreateProcessW может изменять командную строку.
    std::vector<wchar_t> mutableCommand(
        commandLine.begin(), commandLine.end()
    );
    mutableCommand.push_back(L'\0');

    STARTUPINFOW startupInfo{};
    startupInfo.cb = sizeof(startupInfo);

    PROCESS_INFORMATION processInfo{};

    std::cout << "\nЗапускаю загрузку...\n";
    std::cout << "Папка сохранения: "
              << toUtf8Path(downloadsDir) << "\n\n";

    BOOL created = CreateProcessW(
        ytDlp.c_str(),
        mutableCommand.data(),
        nullptr,
        nullptr,
        TRUE,
        0,
        nullptr,
        appDir.c_str(),
        &startupInfo,
        &processInfo
    );

    if (!created) {
        std::cout << "\n[!] Не удалось запустить yt-dlp.\n";
        std::cout << "Код ошибки Windows: " << GetLastError() << "\n";
        return;
    }

    WaitForSingleObject(processInfo.hProcess, INFINITE);

    DWORD exitCode = 1;
    GetExitCodeProcess(processInfo.hProcess, &exitCode);

    CloseHandle(processInfo.hProcess);
    CloseHandle(processInfo.hThread);

    if (exitCode == 0) {
        std::cout << "\n[+] Загрузка успешно завершена!\n";
    } else {
        std::cout << "\n[!] Загрузка завершилась с ошибкой.\n";
        std::cout << "Код завершения yt-dlp: " << exitCode << "\n";
    }
}
