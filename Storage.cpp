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
    const char* const fileHeader = "TEAM_TASKS 1";
    bool readRecord(std::istringstream& record, TaskManager& manager) {
        char type;
        if (!(record >> type)) {
            return false;
        }
        if (type == 'P' || type == 'M') {
            std::string name;
            if (!(record >> std::quoted(name)) || name.find_first_not_of(" \t\r") == std::string::npos) {
                return false;
            }
            if (type == 'P') {
                manager.addProject(name);
            }
            else {
                manager.addMember(name);
            }
            return true;
        }
        if (type != 'T') {
            return false;
        }
        int projectId;
        int memberId;
        int priority;
        int status;
        std::string deadline;
        std::string title;
        if (!(record >> projectId >> memberId >> priority >> status >> deadline >> std::quoted(title))) {
            return false;
        }
        if (priority < 1 || priority > 3 || status < 1 || status > 3 || title.find_first_not_of(" \t\r") == std::string::npos) {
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
    if (!std::getline(input, line) || line != fileHeader) {
        return false;
    }
    TaskManager loadedManager;
    while (std::getline(input, line)) {
        std::istringstream record(line);
        char extra;
        if (!readRecord(record, loadedManager) || (record >> extra)) {
            return false;
        }
    }
    if (!input.eof() || input.bad()) {
        return false;
    }
    manager = std::move(loadedManager);
    return true;
}

bool saveData(const TaskManager& manager) {
    std::ofstream output(tempFile, std::ios::binary);
    if (!output) {
        return false;
    }
    output << fileHeader << '\n';
    for (const Project& project : manager.projects()) {
        output << "P " << std::quoted(project.name) << '\n';
    }
    for (const TeamMember& member : manager.members()) {
        output << "M " << std::quoted(member.name) << '\n';
    }
    for (const Task& task : manager.tasks()) {
        output << "T " << task.projectId() << ' ' << task.memberId() << ' ' << static_cast<int>(task.priority()) << ' ' << static_cast<int>(task.status()) << ' ' << task.deadline() << ' ' << std::quoted(task.title()) << '\n';
    }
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