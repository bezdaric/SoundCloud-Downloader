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

## Installation

1. Download the latest Windows ZIP from the [Releases](https://github.com/bezdaric/SoundCloud-Downloader/releases) section.
2. Extract the archive.
3. Run `sc-downloader.exe`.
4. Select `[3] Check components` and agree to install missing components.
5. Select `[1] Download music`.

## Third-party components

- [yt-dlp](https://github.com/yt-dlp/yt-dlp)
- [FFmpeg](https://ffmpeg.org/)

These tools are downloaded separately by the application and retain their own licenses.

See [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md).

## Building from source

Requirements:
- CMake 3.20+
- C++17 compiler
- MinGW-w64 or compatible Windows compiler

```powershell
cmake -S . -B build
cmake --build build --config Release
```

## License

No license has been assigned to this project's source code yet.