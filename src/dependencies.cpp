
#include "dependencies.h"

#include <windows.h>
#include <winhttp.h>
#include <iomanip>
#include <filesystem>
#include <iostream>
#include <string>
#include <cctype>

#pragma comment(lib, "winhttp.lib")

namespace fs = std::filesystem;

// --------------------------------------------------
// Папка программы
// --------------------------------------------------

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

// --------------------------------------------------
// Проверка существования файла
// --------------------------------------------------

static bool validFile(const fs::path& path) {
    std::error_code ec;

    return fs::is_regular_file(path, ec)
        && fs::file_size(path, ec) > 0
        && !ec;
}

// --------------------------------------------------
// Загрузка файла через HTTPS
// --------------------------------------------------


static bool downloadFile(
    const std::wstring& host,
    const std::wstring& path,
    const fs::path& destination,
    const std::string& name
) {
    HINTERNET session = WinHttpOpen(
        L"SC-Downloader/1.0",
        WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
        WINHTTP_NO_PROXY_NAME,
        WINHTTP_NO_PROXY_BYPASS,
        0
    );

    if (!session) return false;

    HINTERNET connection = WinHttpConnect(
        session,
        host.c_str(),
        INTERNET_DEFAULT_HTTPS_PORT,
        0
    );

    if (!connection) {
        WinHttpCloseHandle(session);
        return false;
    }

    HINTERNET request = WinHttpOpenRequest(
        connection,
        L"GET",
        path.c_str(),
        nullptr,
        WINHTTP_NO_REFERER,
        WINHTTP_DEFAULT_ACCEPT_TYPES,
        WINHTTP_FLAG_SECURE
    );

    if (!request) {
        WinHttpCloseHandle(connection);
        WinHttpCloseHandle(session);
        return false;
    }

    bool success = false;

    if (WinHttpSendRequest(
        request,
        WINHTTP_NO_ADDITIONAL_HEADERS,
        0,
        WINHTTP_NO_REQUEST_DATA,
        0,
        0,
        0
    ) && WinHttpReceiveResponse(request, nullptr)) {

        DWORD status = 0;
        DWORD statusSize = sizeof(status);

        if (WinHttpQueryHeaders(
            request,
            WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
            WINHTTP_HEADER_NAME_BY_INDEX,
            &status,
            &statusSize,
            WINHTTP_NO_HEADER_INDEX
        ) && status == 200) {

            DWORD contentLength = 0;
            DWORD lengthSize = sizeof(contentLength);

            bool hasTotal = WinHttpQueryHeaders(
                request,
                WINHTTP_QUERY_CONTENT_LENGTH |
                    WINHTTP_QUERY_FLAG_NUMBER,
                WINHTTP_HEADER_NAME_BY_INDEX,
                &contentLength,
                &lengthSize,
                WINHTTP_NO_HEADER_INDEX
            ) != FALSE;

            HANDLE file = CreateFileW(
                destination.c_str(),
                GENERIC_WRITE,
                0,
                nullptr,
                CREATE_ALWAYS,
                FILE_ATTRIBUTE_NORMAL,
                nullptr
            );

            if (file != INVALID_HANDLE_VALUE) {
                char buffer[65536];
                DWORD bytesRead = 0;

                ULONGLONG downloaded = 0;
                ULONGLONG startTime = GetTickCount64();
                ULONGLONG lastUpdate = 0;

                success = true;

                std::cout << name << "\n";

                while (true) {
                    if (!WinHttpReadData(
                        request,
                        buffer,
                        sizeof(buffer),
                        &bytesRead
                    )) {
                        success = false;
                        break;
                    }

                    if (bytesRead == 0) {
                        break;
                    }

                    DWORD bytesWritten = 0;

                    if (!WriteFile(
                        file,
                        buffer,
                        bytesRead,
                        &bytesWritten,
                        nullptr
                    ) || bytesWritten != bytesRead) {
                        success = false;
                        break;
                    }

                    downloaded += bytesRead;

                    ULONGLONG now = GetTickCount64();

                    if (now - lastUpdate >= 200 ||
                        (hasTotal && downloaded >= contentLength)) {

                        double elapsed =
                            (now - startTime) / 1000.0;

                        double speed =
                            elapsed > 0
                            ? downloaded / elapsed
                            : 0;

                        double downloadedMB =
                            downloaded / (1024.0 * 1024.0);

                        double speedMB =
                            speed / (1024.0 * 1024.0);

                        std::cout << "\r[";

                        if (hasTotal && contentLength > 0) {
                            double progress =
                                static_cast<double>(downloaded) /
                                contentLength;

                            int percent = static_cast<int>(
                                progress * 100
                            );

                            int filled = static_cast<int>(
                                progress * 20
                            );

                            if (filled > 20) filled = 20;

                            for (int i = 0; i < 20; ++i) {
                                std::cout << (i < filled ? '#' : '-');
                            }

                            std::cout << "] "
                                      << std::setw(3) << percent << "% "
                                      << std::fixed
                                      << std::setprecision(1)
                                      << downloadedMB << " / "
                                      << contentLength /
                                         (1024.0 * 1024.0)
                                      << " MB";
                        } else {
                            std::cout << "--------------------] "
                                      << std::fixed
                                      << std::setprecision(1)
                                      << downloadedMB << " MB";
                        }

                        std::cout << " | "
                                  << std::fixed
                                  << std::setprecision(2)
                                  << speedMB << " MB/s"
                                  << std::flush;

                        lastUpdate = now;
                    }
                }

                CloseHandle(file);

                std::cout << "\n";

                if (!success || !validFile(destination)) {
                    success = false;
                    DeleteFileW(destination.c_str());
                } else {
                    std::cout << name
                              << " загружен успешно!\n";
                }
            }
        }
    }

    WinHttpCloseHandle(request);
    WinHttpCloseHandle(connection);
    WinHttpCloseHandle(session);

    return success;
}


// --------------------------------------------------
// Проверка компонентов
// --------------------------------------------------

static bool printDependencyStatus() {
    fs::path root = getProgramDirectory();

    fs::path ytDlp =
        root / "tools" / "yt-dlp.exe";

    fs::path ffmpeg =
        root / "tools" / "ffmpeg" / "bin" / "ffmpeg.exe";

    bool ytExists = validFile(ytDlp);
    bool ffmpegExists = validFile(ffmpeg);

    std::cout << "[" << (ytExists ? "+" : "-")
              << "] yt-dlp\n";

    std::cout << "[" << (ffmpegExists ? "+" : "-")
              << "] FFmpeg\n";

    return ytExists && ffmpegExists;
}

// --------------------------------------------------
// Распаковка FFmpeg через встроенный tar Windows
// --------------------------------------------------

static bool extractFFmpeg(
    const fs::path& archive,
    const fs::path& extractDirectory,
    const fs::path& destination
) {
    std::error_code ec;

    fs::create_directories(extractDirectory, ec);

    if (ec) return false;

    std::wstring command =
        L"tar.exe -xf \"" + archive.wstring() +
        L"\" -C \"" + extractDirectory.wstring() + L"\"";

    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);

    PROCESS_INFORMATION process{};

    if (!CreateProcessW(
        nullptr,
        command.data(),
        nullptr,
        nullptr,
        FALSE,
        CREATE_NO_WINDOW,
        nullptr,
        nullptr,
        &startup,
        &process
    )) {
        return false;
    }

    WaitForSingleObject(process.hProcess, INFINITE);

    DWORD exitCode = 1;
    GetExitCodeProcess(process.hProcess, &exitCode);

    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);

    if (exitCode != 0) return false;

    fs::path sourceBin;

    for (const auto& entry :
         fs::recursive_directory_iterator(extractDirectory, ec)) {

        if (ec) return false;

        if (entry.is_regular_file() &&
            entry.path().filename() == L"ffmpeg.exe") {

            sourceBin = entry.path().parent_path();
            break;
        }
    }

    if (sourceBin.empty() ||
        !validFile(sourceBin / "ffprobe.exe")) {
        return false;
    }

    fs::create_directories(destination, ec);

    if (ec) return false;

    fs::copy_file(
        sourceBin / "ffmpeg.exe",
        destination / "ffmpeg.exe",
        fs::copy_options::overwrite_existing,
        ec
    );

    if (ec) return false;

    fs::copy_file(
        sourceBin / "ffprobe.exe",
        destination / "ffprobe.exe",
        fs::copy_options::overwrite_existing,
        ec
    );

    return !ec;
}

// --------------------------------------------------
// Установка отсутствующих компонентов
// --------------------------------------------------

bool installDependencies() {
    fs::path root = getProgramDirectory();
    fs::path tools = root / "tools";

    std::error_code ec;
    fs::create_directories(tools, ec);

    if (ec) {
        std::cerr << "Не удалось создать папку tools.\n";
        return false;
    }

    // yt-dlp

    fs::path ytDlp = tools / "yt-dlp.exe";

    if (!validFile(ytDlp)) {
        std::cout << "\nСкачивание yt-dlp...\n";

        fs::path temporary = tools / "yt-dlp.exe.part";

        if (!downloadFile(
    L"github.com",
    L"/yt-dlp/yt-dlp/releases/latest/download/yt-dlp.exe",
    temporary,
    "Скачивание yt-dlp..."
)) {
            std::cerr << "Ошибка загрузки yt-dlp.\n";
            return false;
        }

        fs::rename(temporary, ytDlp, ec);

        if (ec) {
            fs::remove(temporary);
            std::cerr << "Не удалось сохранить yt-dlp.\n";
            return false;
        }

        std::cout << "yt-dlp успешно установлен!\n";
    }

    // FFmpeg

    fs::path ffmpeg =
        tools / "ffmpeg" / "bin" / "ffmpeg.exe";

    if (!validFile(ffmpeg)) {
        std::cout << "\nСкачивание FFmpeg...\n";
        std::cout << "Архив довольно большой, это может занять время.\n";

        fs::path archive =
            tools / "ffmpeg-release-essentials.zip";

        fs::path temporary =
            tools / "ffmpeg-temp";

        fs::path destination =
            tools / "ffmpeg" / "bin";

        if (!downloadFile(
     L"www.gyan.dev",
     L"/ffmpeg/builds/ffmpeg-release-essentials.zip",
     archive,
     "Скачивание FFmpeg..."
 )) {
            std::cerr << "Ошибка загрузки FFmpeg.\n";
            return false;
        }

        std::cout << "Распаковка FFmpeg...\n";

        bool extracted = extractFFmpeg(
            archive,
            temporary,
            destination
        );

        fs::remove(archive, ec);
        fs::remove_all(temporary, ec);

        if (!extracted) {
            std::cerr << "Не удалось установить FFmpeg.\n";
            return false;
        }

        std::cout << "FFmpeg успешно установлен!\n";
    }

    return true;
}

// --------------------------------------------------
// Проверка + предложение установки
// --------------------------------------------------

bool checkDependencies() {
    std::cout << "\nПроверка компонентов:\n";

    if (printDependencyStatus()) {
        std::cout << "\nВсе компоненты установлены!\n";
        return true;
    }

    std::cout
        << "\nОтсутствуют необходимые компоненты.\n"
        << "Скачать и установить сейчас? (y/n) > ";

    char answer{};

    while (std::cin >> answer) {
        answer = static_cast<char>(
            std::tolower(static_cast<unsigned char>(answer))
        );

        if (answer == 'n') {
            std::cout << "\nУстановка отменена.\n";
            return false;
        }

        if (answer == 'y') {
            break;
        }

        std::cout << "Введите y или n > ";
    }

    std::cout << "\n";

    if (!installDependencies()) {
        std::cout << "\nНе удалось установить все компоненты.\n";
        return false;
    }

    std::cout << "\nПовторная проверка:\n";

    if (printDependencyStatus()) {
        std::cout << "\nВсе компоненты успешно установлены!\n";
        return true;
    }

    std::cout << "\nНе все компоненты удалось установить.\n";
    return false;
}
