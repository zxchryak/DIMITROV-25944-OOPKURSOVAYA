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

    std::optional<int> readNumber(const char* prompt, int maximum) {
        std::string line;
        while (readLine(prompt, line)) {
            std::istringstream input(line);
            int number;
            char extra;
            if (input >> number && !(input >> extra) && number >= 0 && number <= maximum) {
                return number;
            }
            std::cout << "Введите число от 0 до " << maximum << ".\n";
        }
        return std::nullopt;
    }

    int chooseProject(const TaskManager& manager) {
        if (manager.projects().empty()) {
            std::cout << "Сначала создайте проект.\n";
            return 0;
        }
        for (const Project& project : manager.projects()) {
            std::cout << project.id << ". " << project.name << '\n';
        }
        const int id = readNumber("Номер проекта (0 — назад): ", manager.projects().back().id).value_or(0);
        if (id != 0 && !manager.findProject(id)) {
            std::cout << "Нет проекта с таким номером.\n";
            return 0;
        }
        return id;
    }

    int chooseMember(const TaskManager& manager) {
        if (manager.members().empty()) {
            std::cout << "Сначала добавьте исполнителя.\n";
            return 0;
        }
        for (const TeamMember& member : manager.members()) {
            std::cout << member.id << ". " << member.name << '\n';
        }
        const int id = readNumber("Номер исполнителя (0 — назад): ", manager.members().back().id).value_or(0);
        if (id != 0 && !manager.findMember(id)) {
            std::cout << "Нет исполнителя с таким номером.\n";
            return 0;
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

    bool readTaskDetails(const TaskManager& manager, TaskDetails& details) {
        if (manager.members().empty()) {
            std::cout << "Сначала добавьте исполнителя.\n";
            return false;
        }

        details.projectId = chooseProject(manager);
        if (!details.projectId) {
            return false;
        }

        details.memberId = chooseMember(manager);
        if (!details.memberId) {
            return false;
        }

        if (!readText("Название задачи: ", details.title)) {
            return false;
        }

        while (true) {
            if (!readText("Дедлайн (ГГГГ-ММ-ДД): ", details.deadline)) {
                return false;
            }
            if (isValidDeadline(details.deadline)) {
                break;
            }
            std::cout << "Введите существующую дату в формате ГГГГ-ММ-ДД.\n";
        }

        const int priority = readNumber("Приоритет (1 — низкий, 2 — обычный, 3 — высокий, 0 — назад): ", 3).value_or(0);
        if (priority == 0) {
            return false;
        }

        details.priority = static_cast<Priority>(priority);
        return true;
    }

    void createTask(TaskManager& manager) {
        TaskDetails details;
        if (!readTaskDetails(manager, details)) {
            return;
        }

        if (manager.addTask(details.projectId, details.memberId, details.title, details.deadline, details.priority)) {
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
        const int projectId = chooseProject(manager);
        if (!projectId) {
            return;
        }
        const auto filter = readNumber("Статус (0 — все, 1 — новые, 2 — в работе, 3 — готовые): ", 3);
        if (!filter) {
            return;
        }
        std::cout << "\nПроект: " << manager.findProject(projectId)->name << '\n';
        bool foundTask = false;

        for (const Task& task : manager.tasks()) {
            if (task.projectId() != projectId || (*filter != 0 && task.status() != static_cast<Status>(*filter))) {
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

    int chooseTask(const TaskManager& manager) {
        if (manager.tasks().empty()) {
            std::cout << "Сначала создайте задачу.\n";
            return 0;
        }
        for (const Task& task : manager.tasks()) {
            const Project* project = manager.findProject(task.projectId());
            std::cout << task.id() << ". " << task.title() << " (" << project->name << ") — " << statusName(task.status()) << '\n';
        }
        const int taskId = readNumber("Номер задачи (0 — назад): ", manager.tasks().back().id()).value_or(0);
        if (taskId != 0 && !manager.findTask(taskId)) {
            std::cout << "Нет задачи с таким номером.\n";
            return 0;
        }
        return taskId;
    }

    void changeStatus(TaskManager& manager) {
        const int taskId = chooseTask(manager);
        if (!taskId) {
            return;
        }
        const int status = readNumber("Статус (1 — новая, 2 — в работе, 3 — готово, 0 — назад): ", 3).value_or(0);
        if (status == 0) {
            return;
        }
        if (manager.changeTaskStatus(taskId, static_cast<Status>(status))) {
            std::cout << "Статус изменён.\n";
        }
    }

    void editTask(TaskManager& manager) {
        const int taskId = chooseTask(manager);
        if (!taskId) {
            return;
        }
        std::cout << "Введите новые данные задачи.\n";
        TaskDetails details;
        if (!readTaskDetails(manager, details)) {
            return;
        }
        if (manager.editTask(taskId, details.projectId, details.memberId, details.title, details.deadline, details.priority)) {
            std::cout << "Задача обновлена.\n";
        } else {
            std::cout << "Не удалось обновить задачу.\n";
        }
    }

    void showMemberTasks(const TaskManager& manager) {
        const int id = chooseMember(manager);
        if (!id) {
            return;
        }
        bool found = false;
        for (const Task& task : manager.tasks()) {
            if (task.memberId() == id) {
                std::cout << manager.findProject(task.projectId())->name << " | ";
                printTask(task, manager);
                found = true;
            }
        }
        if (!found) {
            std::cout << "У исполнителя пока нет задач.\n";
        }
    }

    bool confirmDeletion() {
        return readNumber("Подтвердить удаление (1 — да, 0 — отмена): ", 1) == 1;
    }

    void deleteProject(TaskManager& manager) {
        const int id = chooseProject(manager);
        if (!id) {
            return;
        }
        std::cout << "Вместе с проектом будут удалены его задачи. Количество: " << manager.projectTaskCount(id) << '\n';
        if (confirmDeletion() && manager.deleteProject(id)) {
            std::cout << "Проект удалён.\n";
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
                     "7. Исполнители и их задачи\n"
                     "8. Переименовать проект\n"
                     "9. Изменить имя исполнителя\n"
                     "10. Удалить задачу\n"
                     "11. Удалить исполнителя\n"
                     "12. Удалить проект\n"
                     "0. Сохранить и выйти\n";
        const int choice = readNumber("Действие: ", 12).value_or(0);
        if (choice == 0) {
            return;
        }
        switch (choice) {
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
        case 7:
            showMemberTasks(manager);
            break;
        case 8: {
            const int id = chooseProject(manager);
            std::string name;
            if (id && readText("Новое название: ", name) && manager.renameProject(id, name)) {
                std::cout << "Проект переименован.\n";
            }
            break;
        }
        case 9: {
            const int id = chooseMember(manager);
            std::string name;
            if (id && readText("Новое имя: ", name) && manager.renameMember(id, name)) {
                std::cout << "Имя изменено.\n";
            }
            break;
        }
        case 10: {
            const int id = chooseTask(manager);
            if (id && confirmDeletion() && manager.deleteTask(id)) {
                std::cout << "Задача удалена.\n";
            }
            break;
        }
        case 11: {
            const int id = chooseMember(manager);
            if (id && confirmDeletion()) {
                std::cout << (manager.deleteMember(id) ? "Исполнитель удалён.\n" : "Сначала переназначьте или удалите задачи исполнителя.\n");
            }
            break;
        }
        case 12:
            deleteProject(manager);
            break;
        }
    }
}
