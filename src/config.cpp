#include "config.h"

#include <windows.h>
#include <shlobj.h>
#include <iterator>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <system_error>

namespace fs = std::filesystem;

static fs::path getProgramDirectory() {
    wchar_t buffer[MAX_PATH];

    DWORD length = GetModuleFileNameW(nullptr, buffer, MAX_PATH);

    if (length == 0 || length >= MAX_PATH) {
        return fs::current_path();
    }

    return fs::path(buffer).parent_path();
}

static fs::path getConfigFile() {
    return getProgramDirectory() / L"config" / L"config.json";
}

static std::string toUtf8(const std::wstring& text) {
    if (text.empty()) return {};

    int size = WideCharToMultiByte(
        CP_UTF8, 0, text.c_str(), -1, nullptr, 0, nullptr, nullptr
    );

    if (size <= 0) return {};

    std::string result(size, '\0');

    if (!WideCharToMultiByte(
        CP_UTF8, 0, text.c_str(), -1,
        result.data(), size, nullptr, nullptr
    )) {
        return {};
    }

    result.resize(size - 1);
    return result;
}

static std::wstring fromUtf8(const std::string& text) {
    if (text.empty()) return {};

    int size = MultiByteToWideChar(
        CP_UTF8, 0, text.c_str(), -1, nullptr, 0
    );

    if (size <= 0) return {};

    std::wstring result(size, L'\0');

    MultiByteToWideChar(
        CP_UTF8, 0, text.c_str(), -1, result.data(), size
    );

    result.resize(size - 1);
    return result;
}

static std::string escapeJson(const std::string& text) {
    std::string result;

    for (char ch : text) {
        switch (ch) {
            case '\\': result += "\\\\"; break;
            case '"':  result += "\\\""; break;
            case '\n': result += "\\n"; break;
            case '\r': result += "\\r"; break;
            case '\t': result += "\\t"; break;
            default:   result += ch; break;
        }
    }

    return result;
}

static std::string unescapeJson(const std::string& text) {
    std::string result;
    bool escaped = false;

    for (char ch : text) {
        if (escaped) {
            switch (ch) {
                case '\\': result += '\\'; break;
                case '"':  result += '"'; break;
                case 'n':  result += '\n'; break;
                case 'r':  result += '\r'; break;
                case 't':  result += '\t'; break;
                default:   result += ch; break;
            }

            escaped = false;
        } else if (ch == '\\') {
            escaped = true;
        } else {
            result += ch;
        }
    }

    if (escaped) result += '\\';

    return result;
}

static void saveDownloadDirectory(const fs::path& directory) {
    const fs::path configFile = getConfigFile();

    std::error_code error;
    fs::create_directories(configFile.parent_path(), error);

    if (error) {
        std::cout << "\n[!] Не удалось создать папку config.\n";
        return;
    }

    std::ofstream file(configFile, std::ios::binary);

    if (!file) {
        std::cout << "\n[!] Не удалось сохранить настройки.\n";
        return;
    }

    const std::string pathUtf8 = toUtf8(directory.wstring());

    file << "{\n"
         << "  \"download_directory\": \""
         << escapeJson(pathUtf8)
         << "\"\n"
         << "}\n";

    if (!file) {
        std::cout << "\n[!] Ошибка записи config.json.\n";
        return;
    }

    std::cout << "\n[+] Настройки сохранены.\n";
}

std::filesystem::path getDownloadDirectory() {
    const fs::path defaultDirectory =
        getProgramDirectory() / L"downloads";

    std::ifstream file(getConfigFile(), std::ios::binary);

    if (!file) {
        return defaultDirectory;
    }

    const std::string content(
        (std::istreambuf_iterator<char>(file)),
        std::istreambuf_iterator<char>()
    );

    const std::string key = "\"download_directory\"";
    const size_t keyPosition = content.find(key);

    if (keyPosition == std::string::npos) {
        return defaultDirectory;
    }

    const size_t colonPosition = content.find(':', keyPosition);

    if (colonPosition == std::string::npos) {
        return defaultDirectory;
    }

    const size_t quoteStart = content.find('"', colonPosition + 1);

    if (quoteStart == std::string::npos) {
        return defaultDirectory;
    }

    size_t quoteEnd = quoteStart + 1;
    bool escaped = false;

    for (; quoteEnd < content.size(); ++quoteEnd) {
        const char ch = content[quoteEnd];

        if (escaped) {
            escaped = false;
        } else if (ch == '\\') {
            escaped = true;
        } else if (ch == '"') {
            break;
        }
    }

    if (quoteEnd >= content.size()) {
        return defaultDirectory;
    }

    const std::string storedPath = unescapeJson(
        content.substr(quoteStart + 1, quoteEnd - quoteStart - 1)
    );

    if (storedPath.empty()) {
        return defaultDirectory;
    }

    const fs::path result(fromUtf8(storedPath));

    return result.is_absolute() ? result : defaultDirectory;
}

static bool chooseFolder(fs::path& selectedFolder) {
    BROWSEINFOW browseInfo{};
    wchar_t path[MAX_PATH]{};

    browseInfo.hwndOwner = GetConsoleWindow();
    browseInfo.lpszTitle = L"Выбери папку для сохранения музыки";
    browseInfo.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;

    PIDLIST_ABSOLUTE item = SHBrowseForFolderW(&browseInfo);

    if (!item) {
        return false;
    }

    const bool success = SHGetPathFromIDListW(item, path);

    CoTaskMemFree(item);

    if (!success || path[0] == L'\0') {
        return false;
    }

    selectedFolder = fs::path(path);
    return true;
}

void configureSettings() {
    while (true) {
        const fs::path currentDirectory = getDownloadDirectory();

        std::cout << "\n========================================\n";
        std::cout << "                 НАСТРОЙКИ\n";
        std::cout << "========================================\n\n";

        std::cout << "Текущая папка загрузки:\n";
        std::cout << toUtf8(currentDirectory.wstring()) << "\n\n";

        std::cout << "[1] Выбрать папку загрузки\n";
        std::cout << "[2] Вернуть папку по умолчанию\n";
        std::cout << "[0] Назад\n\n";

        std::cout << "> ";

        std::string choice;
        std::getline(std::cin, choice);

        if (choice == "1") {
            fs::path selectedFolder;

            if (!chooseFolder(selectedFolder)) {
                std::cout << "\nВыбор папки отменён.\n";
                continue;
            }

            std::error_code error;
            fs::create_directories(selectedFolder, error);

            if (error) {
                std::cout << "\n[!] Не удалось использовать выбранную папку.\n";
                continue;
            }

            saveDownloadDirectory(selectedFolder);
        } else if (choice == "2") {
            const fs::path configFile = getConfigFile();

            std::error_code error;
            fs::remove(configFile, error);

            if (error) {
                std::cout << "\n[!] Не удалось сбросить настройки.\n";
            } else {
                std::cout << "\n[+] Папка загрузки сброшена.\n";
            }
        } else if (choice == "0") {
            return;
        } else {
            std::cout << "\n[!] Неизвестная команда.\n";
        }
    }
}