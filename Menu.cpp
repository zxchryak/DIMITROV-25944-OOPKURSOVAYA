#include "Menu.h"
#include <iostream>
#include <optional>
#include <sstream>
#include <string>

#ifdef _WIN32
#include <windows.h>
#endif

namespace {
    bool readLine(const char* prompt, std::string& line) {
        if (std::cin.eof()) {
            return false;
        }
        std::cout << prompt << std::flush;
#ifdef _WIN32
        // для перевода в utf8
        const HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
        DWORD mode = 0;
        if (GetConsoleMode(input, &mode)) {
            std::wstring text;
            wchar_t buffer[256];
            do {
                DWORD count = 0;
                if (!ReadConsoleW(input, buffer, 256, &count, nullptr) || count == 0) {
                    std::cin.setstate(std::ios::eofbit);
                    return false;
                }
                text.append(buffer, count);
            } while (text.back() != L'\n');
            text.pop_back();
            if (!text.empty() && text.back() == L'\r') {
                text.pop_back();
            }
            if (text == L"\x1a") {
                std::cin.setstate(std::ios::eofbit);
                return false;
            }
            line.clear();
            if (!text.empty()) {
                const int length = static_cast<int>(text.size());
                const int bytes = WideCharToMultiByte(CP_UTF8, 0, text.data(), length, nullptr, 0, nullptr, nullptr);
                if (bytes == 0) {
                    std::cin.setstate(std::ios::failbit | std::ios::eofbit);
                    return false;
                }
                line.resize(bytes);
                WideCharToMultiByte(CP_UTF8, 0, text.data(), length, line.data(), bytes, nullptr, nullptr);
            }
            return true;
        }
#endif
        return static_cast<bool>(std::getline(std::cin, line));
    }
    bool readText(const char* prompt, std::string& text) {
        while (readLine(prompt, text)) {
            if (text.find_first_not_of(" \t\r") != std::string::npos) {
                return true;
            }
            std::cout << "Введите непустое значение.\n";
        }
        return false;
    }

    std::optional<int> readNumber(const char* prompt, int minimum, int maximum) {
        std::string line;
        while (readLine(prompt, line)) {
            std::istringstream input(line);
            int number;
            char extra;
            if (input >> number && !(input >> extra) && number >= minimum && number <= maximum) {
                return number;
            }
            std::cout << "Введите число от " << minimum << " до " << maximum << ".\n";
        }
        return std::nullopt;
    }

    std::optional<int> chooseProject(const TaskManager& manager) {
        if (manager.projects().empty()) {
            std::cout << "Сначала создайте проект.\n";
            return std::nullopt;
        }
        for (const Project& project : manager.projects()) {
            std::cout << project.id << ". " << project.name << '\n';
        }
        const auto id = readNumber("Номер проекта (0 — назад): ", 0, manager.projects().back().id);
        if (!id || *id == 0) {
            return std::nullopt;
        }
        return id;
    }

    void createProject(TaskManager& manager) {
        std::string name;
        if (readText("Название проекта: ", name)) {
            const int id = manager.addProject(name);
            std::cout << "Проект #" << id << " добавлен.\n";
        }
    }

    void addMember(TaskManager& manager) {
        std::string name;
        if (readText("Имя исполнителя: ", name)) {
            const int id = manager.addMember(name);
            std::cout << "Исполнитель #" << id << " добавлен.\n";
        }
    }

    struct TaskDetails {
        int projectId;
        int memberId;
        std::string title;
        std::string deadline;
        Priority priority;
    };

    std::optional<TaskDetails> readTaskDetails(const TaskManager& manager) {
        if (manager.members().empty()) {
            std::cout << "Сначала добавьте исполнителя.\n";
            return std::nullopt;
        }

        const auto projectId = chooseProject(manager);
        if (!projectId) {
            return std::nullopt;
        }

        for (const TeamMember& member : manager.members()) {
            std::cout << member.id << ". " << member.name << '\n';
        }

        const auto memberId = readNumber("Номер исполнителя (0 — назад): ", 0, manager.members().back().id);
        if (!memberId || *memberId == 0) {
            return std::nullopt;
        }

        std::string title;
        if (!readText("Название задачи: ", title)) {
            return std::nullopt;
        }

        std::string deadline;
        while (true) {
            if (!readText("Дедлайн (ГГГГ-ММ-ДД): ", deadline)) {
                return std::nullopt;
            }
            if (isValidDeadline(deadline)) {
                break;
            }
            std::cout << "Введите существующую дату в формате ГГГГ-ММ-ДД.\n";
        }

        const auto priority = readNumber("Приоритет (1 — низкий, 2 — обычный, 3 — высокий, 0 — назад): ", 0, 3);
        if (!priority || *priority == 0) {
            return std::nullopt;
        }

        return TaskDetails{*projectId, *memberId, title, deadline, static_cast<Priority>(*priority)};
    }

    void createTask(TaskManager& manager) {
        const auto details = readTaskDetails(manager);
        if (!details) {
            return;
        }

        if (manager.addTask(details->projectId, details->memberId, details->title, details->deadline, details->priority)) {
            std::cout << "Задача #" << manager.tasks().back().id() << " добавлена.\n";
        } else {
            std::cout << "Не удалось добавить задачу.\n";
        }
    }

    void printTask(const Task& task, const TaskManager& manager) {
        const TeamMember* member = manager.findMember(task.memberId());
        std::cout << task.id() << " | " << task.title() << " | " << member->name << " | " << task.deadline() << " | " << priorityName(task.priority()) << " | " << statusName(task.status()) << '\n';
    }

    void showProjectTasks(const TaskManager& manager) {
        const auto projectId = chooseProject(manager);
        if (!projectId) {
            return;
        }
        const auto filter = readNumber("Статус (0 — все, 1 — новые, 2 — в работе, 3 — готовые): ", 0, 3);
        if (!filter) {
            return;
        }
        std::cout << "\nПроект: " << manager.findProject(*projectId)->name << '\n';
        bool foundTask = false;

        for (const Task& task : manager.tasks()) {
            if (task.projectId() != *projectId || (*filter != 0 && task.status() != static_cast<Status>(*filter))) {
                continue;
            }
            if (!foundTask) {
                std::cout << "Номер | Задача | Исполнитель | Дедлайн | Приоритет | Статус\n";
                foundTask = true;
            }
            printTask(task, manager);
        }
        if (!foundTask) {
            std::cout << "Задач по выбранным условиям нет.\n";
        }
    }

    std::optional<int> chooseTask(const TaskManager& manager) {
        if (manager.tasks().empty()) {
            std::cout << "Сначала создайте задачу.\n";
            return std::nullopt;
        }
        for (const Task& task : manager.tasks()) {
            const Project* project = manager.findProject(task.projectId());
            std::cout << task.id() << ". " << task.title() << " (" << project->name << ") — " << statusName(task.status()) << '\n';
        }
        const auto taskId = readNumber("Номер задачи (0 — назад): ", 0, manager.tasks().back().id());
        if (!taskId || *taskId == 0) {
            return std::nullopt;
        }
        return taskId;
    }

    void changeStatus(TaskManager& manager) {
        const auto taskId = chooseTask(manager);
        if (!taskId) {
            return;
        }
        const auto status = readNumber("Статус (1 — новая, 2 — в работе, 3 — готово, 0 — назад): ", 0, 3);
        if (!status || *status == 0) {
            return;
        }
        if (manager.changeTaskStatus(*taskId, static_cast<Status>(*status))) {
            std::cout << "Статус изменён.\n";
        }
    }

    void editTask(TaskManager& manager) {
        const auto taskId = chooseTask(manager);
        if (!taskId) {
            return;
        }
        std::cout << "Введите новые данные задачи.\n";
        const auto details = readTaskDetails(manager);
        if (!details) {
            return;
        }
        if (manager.editTask(*taskId, details->projectId, details->memberId, details->title, details->deadline, details->priority)) {
            std::cout << "Задача обновлена.\n";
        } else {
            std::cout << "Не удалось обновить задачу.\n";
        }
    }

}

void runMenu(TaskManager& manager) {
    std::cout << "Управление задачами команды\n";
    while (true) {
        std::cout << "\n1. Создать проект\n"
                     "2. Добавить исполнителя\n"
                     "3. Создать задачу\n"
                     "4. Показать задачи проекта\n"
                     "5. Изменить статус задачи\n"
                     "6. Редактировать задачу\n"
                     "0. Сохранить и выйти\n";
        const auto choice = readNumber("Действие: ", 0, 6);
        if (!choice || *choice == 0) {
            return;
        }
        switch (*choice) {
        case 1:
            createProject(manager);
            break;
        case 2:
            addMember(manager);
            break;
        case 3:
            createTask(manager);
            break;
        case 4:
            showProjectTasks(manager);
            break;
        case 5:
            changeStatus(manager);
            break;
        case 6:
            editTask(manager);
            break;
        }
    }
}
