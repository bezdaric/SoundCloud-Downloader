#include <windows.h>
#include <iostream>
#include <string>

#include "dependencies.h"
#include "downloader.h"
#include "config.h"

int main() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    while (true) {
        std::cout << "\n";
        std::cout << "========================================\n";
        std::cout << "          SOUNDCLOUD DOWNLOADER\n";
        std::cout << "========================================\n\n";

        std::cout << "[1] Скачать музыку\n";
        std::cout << "[2] Настройки\n";
        std::cout << "[3] Проверить компоненты\n";
        std::cout << "[0] Выход\n\n";

        std::cout << "> ";

        std::string choice;
        std::getline(std::cin, choice);

        if (choice == "1") {
            downloadMusic();
        } else if (choice == "2") {
            configureSettings();
        } else if (choice == "3") {
            checkDependencies();
        } else if (choice == "0") {
            std::cout << "\nДо встречи!\n";
            break;
        } else {
            std::cout << "\n[!] Неизвестная команда.\n";
        }

        if (choice != "0") {
            std::cout << "\nНажми Enter, чтобы продолжить...";
            std::string pause;
            std::getline(std::cin, pause);
        }
    }

    return 0;
}