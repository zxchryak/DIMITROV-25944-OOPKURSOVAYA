#include "TaskManager.h"
#include <cstddef>
#include <utility>

int TaskManager::addProject(std::string name) {
    const int id = static_cast<int>(projectList.size()) + 1;
    projectList.push_back({ id, std::move(name) });
    return id;
}

int TaskManager::addMember(std::string name) {
    const int id = static_cast<int>(memberList.size()) + 1;
    memberList.push_back({ id, std::move(name) });
    return id;
}

bool TaskManager::addTask(int projectId, int memberId, std::string title, std::string deadline, Priority priority) {
    if (!findProject(projectId) || !findMember(memberId) || !isValidDeadline(deadline)) {
        return false;
    }
    const int id = static_cast<int>(taskList.size()) + 1;
    taskList.emplace_back(id, projectId, memberId, std::move(title), std::move(deadline), priority);
    return true;
}

bool TaskManager::changeTaskStatus(int taskId, Status status) {
    if (taskId < 1 || static_cast<std::size_t>(taskId) > taskList.size()) {
        return false;
    }
    taskList[taskId - 1].setStatus(status);
    return true;
}

const Project* TaskManager::findProject(int projectId) const {
    if (projectId < 1 || static_cast<std::size_t>(projectId) > projectList.size()) {
        return nullptr;
    }
    return &projectList[projectId - 1];
}

const TeamMember* TaskManager::findMember(int memberId) const {
    if (memberId < 1 || static_cast<std::size_t>(memberId) > memberList.size()) {
        return nullptr;
    }
    return &memberList[memberId - 1];
}

const std::vector<Task>& TaskManager::tasks() const {
    return taskList;
}

const std::vector<Project>& TaskManager::projects() const {
    return projectList;
}

const std::vector<TeamMember>& TaskManager::members() const {
    return memberList;
}

bool isValidDeadline(const std::string& deadline) {
    if (deadline.size() != 10 || deadline[4] != '-' || deadline[7] != '-') {
        return false;
    }

    for (std::size_t i = 0; i < deadline.size(); ++i) {
        if (i != 4 && i != 7 && (deadline[i] < '0' || deadline[i] > '9')) {
            return false;
        }
    }

    const int year = std::stoi(deadline.substr(0, 4));
    const int month = std::stoi(deadline.substr(5, 2));
    const int day = std::stoi(deadline.substr(8, 2));
    if (year == 0 || month < 1 || month > 12 || day < 1) {
        return false;
    }

    const int daysInMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    const bool leapYear = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
    if (month == 2 && leapYear) {
        return day <= 29;
    }

    return day <= daysInMonth[month - 1];
}

bool TaskManager::editTask(int taskId, int projectId, int memberId, std::string title, std::string deadline, Priority priority) {
    if (taskId < 1 || static_cast<std::size_t>(taskId) > taskList.size()) {
        return false;
    }

    if (!findProject(projectId) || !findMember(memberId) || !isValidDeadline(deadline)) {
        return false;
    }

    Task& task = taskList[taskId - 1];
    Task updatedTask(taskId, projectId, memberId, std::move(title), std::move(deadline), priority);
    updatedTask.setStatus(task.status());
    task = std::move(updatedTask);
    return true;
}
