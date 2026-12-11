#include "Task.h"
#include <iostream>
#ifdef _WIN32
#include <windows.h>
#endif

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    Task task("Сверстать главную страницу", "2026-12-20", Priority::High);
    std::cout << "Задача: " << task.title() << '\n'
        << "Дедлайн: " << task.deadline() << '\n'
        << "Приоритет: " << priorityName(task.priority()) << '\n'
        << "Статус: " << statusName(task.status()) << '\n';
    task.setStatus(Status::InProgress);
    std::cout << "Новый статус: " << statusName(task.status()) << '\n';
}