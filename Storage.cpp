#include "Storage.h"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>
#include <system_error>
#include <utility>

namespace {
    const char* const dataFile = "tasks.txt";
    const char* const tempFile = "tasks.txt.tmp";
    const char* const fileHeader = "TEAM_TASKS 2";

    bool readNextId(std::istringstream& record, int& nextId) {
        int id;
        if (!(record >> id) || id < nextId) {
            return false;
        }
        nextId = id;
        return true;
    }

    bool readTask(std::istringstream& record, TaskManager& manager) {
        int projectId, memberId, priority, status;
        std::string deadline, title;
        if (!(record >> projectId >> memberId >> priority >> status >> deadline >> std::quoted(title))) {
            return false;
        }
        if (priority < 1 || priority > 3 || status < 1 || status > 3) {
            return false;
        }
        if (!manager.addTask(projectId, memberId, title, deadline, static_cast<Priority>(priority))) {
            return false;
        }
        return manager.changeTaskStatus(manager.tasks().back().id(), static_cast<Status>(status));
    }
}

bool loadData(TaskManager& manager) {
    std::ifstream input(dataFile);
    if (!input) {
        std::error_code error;
        return !std::filesystem::exists(dataFile, error) && !error;
    }
    std::string line;
    if (!std::getline(input, line)) {
        return false;
    }
    const bool legacy = line == "TEAM_TASKS 1";
    if (!legacy && line != fileHeader) {
        return false;
    }

    // Текущие данные заменяются только после чтения всего файла.
    TaskManager loaded;
    bool hasCounters = false;
    while (std::getline(input, line)) {
        std::istringstream record(line);
        std::string type;
        char extra;
        if (hasCounters || !(record >> type)) {
            return false;
        }

        if (type == "NEXT" && !legacy) {
            // Следующий номер может быть больше последнего ID, если запись удалили.
            if (!readNextId(record, loaded.nextProjectId) || !readNextId(record, loaded.nextMemberId) || !readNextId(record, loaded.nextTaskId)) {
                return false;
            }
            hasCounters = true;
        } else if (type == "T") {
            if (!legacy && !readNextId(record, loaded.nextTaskId)) {
                return false;
            }
            if (!readTask(record, loaded)) {
                return false;
            }
        } else if (type == "P" || type == "M") {
            int& nextId = type == "P" ? loaded.nextProjectId : loaded.nextMemberId;
            if (!legacy && !readNextId(record, nextId)) {
                return false;
            }
            std::string name;
            if (!(record >> std::quoted(name))) {
                return false;
            }
            int id = type == "P" ? loaded.addProject(name) : loaded.addMember(name);
            if (id == 0) {
                return false;
            }
        } else {
            return false;
        }
        if (record >> extra) {
            return false;
        }
    }
    if (!input.eof() || input.bad() || (!legacy && !hasCounters)) {
        return false;
    }
    manager = std::move(loaded);
    return true;
}

bool saveData(const TaskManager& manager) {
    std::ofstream output(tempFile, std::ios::binary);
    if (!output) {
        return false;
    }
    output << fileHeader << '\n';
    for (const Project& project : manager.projects()) {
        output << "P " << project.id << ' ' << std::quoted(project.name) << '\n';
    }
    for (const TeamMember& member : manager.members()) {
        output << "M " << member.id << ' ' << std::quoted(member.name) << '\n';
    }
    for (const Task& task : manager.tasks()) {
        output << "T " << task.id() << ' ' << task.projectId() << ' ' << task.memberId() << ' ' << static_cast<int>(task.priority()) << ' ' << static_cast<int>(task.status()) << ' ' << task.deadline() << ' ' << std::quoted(task.title()) << '\n';
    }
    output << "NEXT " << manager.nextProjectId << ' ' << manager.nextMemberId << ' ' << manager.nextTaskId << '\n';
    output.close();
    std::error_code error;
    if (output) {
        std::filesystem::rename(tempFile, dataFile, error);
        if (!error) {
            return true;
        }
    }
    std::filesystem::remove(tempFile, error);
    return false;
}
