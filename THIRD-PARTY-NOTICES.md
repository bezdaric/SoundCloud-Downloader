# SoundCloud Downloader

A lightweight SoundCloud audio downloader for Windows, written in C++.

## Features

- Download SoundCloud tracks and playlists.
- Save audio as MP3.
- Embed cover artwork and metadata.
- Choose a custom download directory.
- Display download progress.
- Install required components through the built-in component checker.

## Requirements

- Windows 10/11 (64-bit).
- Internet connection.
- No manual installation of FFmpeg or yt-dlp is required.

## Installation

1. Download `SoundCloud-Downloader-1.0.0-Windows.zip` from the Releases section.
2. Extract the archive.
3. Run `sc-downloader.exe`.
4. Select `[3] Check components` and agree to install missing components.
5. Select `[1] Download music`.

## Third-party components

This application downloads the following tools separately at runtime:

- [yt-dlp](https://github.com/yt-dlp/yt-dlp) — used to retrieve audio.
- [FFmpeg](https://ffmpeg.org/) — used for audio processing and metadata.

These tools are not bundled in the application ZIP. They are separate projects and retain their own licenses.

See [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md) for additional information.

## Building from source

Requirements:
- CMake 3.20+
- C++17 compiler
- MinGW-w64 or another compatible Windows C++ toolchain

Build using CMake:

```powershell
cmake -S . -B build
cmake --build build --config Release

Теперь создадим отдельный файл с информацией о сторонних компонентах:

```powershell
@'
# Third-party notices

SoundCloud Downloader uses external tools that are downloaded separately
at runtime. They are not included in the application's release archive.

## yt-dlp

Project: https://github.com/yt-dlp/yt-dlp

yt-dlp is licensed under the Unlicense. The official Windows standalone
release also contains bundled third-party components; its licensing
information is documented by the yt-dlp project:

https://github.com/yt-dlp/yt-dlp/blob/master/THIRD_PARTY_LICENSES.txt

## FFmpeg

Project: https://ffmpeg.org/

FFmpeg is generally licensed under LGPL 2.1 or later, but optional
GPL components can change the applicable license to GPL.

The application currently downloads an FFmpeg Essentials build from:

https://www.gyan.dev/ffmpeg/builds/

Check the license and source availability of the exact build being
downloaded. FFmpeg licensing information:

https://ffmpeg.org/legal.html

## Disclaimer

yt-dlp and FFmpeg are independent projects. SoundCloud Downloader is
not affiliated with or endorsed by their maintainers.
