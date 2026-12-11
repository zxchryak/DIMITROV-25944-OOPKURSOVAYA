#include "TaskManager.h"
#include <iostream>
#ifdef _WIN32
#include <windows.h>
#endif

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    TaskManager manager;
    const int projectId = manager.addProject("Сайт кафедры");
    const int memberId = manager.addMember("Даша");
    if (!manager.addTask(projectId, memberId, "Сверстать главную страницу", "2026-12-20", Priority::High)) {
        std::cerr << "Не удалось добавить задачу.\n";
        return 1;
    }
    manager.changeTaskStatus(1, Status::InProgress);
    for (const Task& task : manager.tasks()) {
        const Project* project = manager.findProject(task.projectId());
        const TeamMember* member = manager.findMember(task.memberId());
        std::cout << "Проект: " << project->name << '\n';
        std::cout << "Задача #" << task.id() << ": " << task.title() << '\n';
        std::cout << "Исполнитель: " << member->name << '\n';
        std::cout << "Дедлайн: " << task.deadline() << '\n';
        std::cout << "Приоритет: " << priorityName(task.priority()) << '\n';
        std::cout << "Статус: " << statusName(task.status()) << '\n';
    }
}