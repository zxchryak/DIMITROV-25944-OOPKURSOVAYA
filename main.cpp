#include "Menu.h"
#include "Storage.h"
#include <iostream>

#ifdef _WIN32
#include <windows.h>
#endif

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    TaskManager manager;
    if (!loadData(manager)) {
        std::cerr << "Не удалось загрузить tasks.txt. Проверьте файл и права доступа.\n";
        return 1;
    }
    runMenu(manager);
    if (!saveData(manager)) {
        std::cerr << "Не удалось сохранить данные в tasks.txt. Проверьте права записи в папку.\n";
        return 1;
    }
    std::cout << "Данные сохранены.\n";
}
