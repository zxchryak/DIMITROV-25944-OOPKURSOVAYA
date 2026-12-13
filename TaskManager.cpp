#include "TaskManager.h"
#include <algorithm>
#include <climits>
#include <utility>

namespace {
    bool validName(const std::string& name) {
        return name.find_first_not_of(" \t\r") != std::string::npos && name.find_first_of("\r\n") == std::string::npos;
    }
}

int TaskManager::addProject(std::string name) {
    if (!validName(name) || nextProjectId == INT_MAX) {
        return 0;
    }
    projectList.push_back({ nextProjectId, std::move(name) });
    return nextProjectId++;
}

bool TaskManager::renameProject(int projectId, std::string name) {
    for (Project& project : projectList) {
        if (project.id == projectId && validName(name)) {
            project.name = std::move(name);
            return true;
        }
    }
    return false;
}

bool TaskManager::deleteProject(int projectId) {
    for (auto project = projectList.begin(); project != projectList.end(); ++project) {
        if (project->id == projectId) {
            auto firstRemoved = std::remove_if(taskList.begin(), taskList.end(), [projectId](const Task& task) {
                return task.projectId() == projectId;
            });
            taskList.erase(firstRemoved, taskList.end());
            projectList.erase(project);
            return true;
        }
    }
    return false;
}

int TaskManager::projectTaskCount(int projectId) const {
    int count = 0;
    for (const Task& task : taskList) {
        if (task.projectId() == projectId) {
            ++count;
        }
    }
    return count;
}

int TaskManager::addMember(std::string name) {
    if (!validName(name) || nextMemberId == INT_MAX) {
        return 0;
    }
    memberList.push_back({ nextMemberId, std::move(name) });
    return nextMemberId++;
}

bool TaskManager::renameMember(int memberId, std::string name) {
    for (TeamMember& member : memberList) {
        if (member.id == memberId && validName(name)) {
            member.name = std::move(name);
            return true;
        }
    }
    return false;
}

bool TaskManager::deleteMember(int memberId) {
    for (const Task& task : taskList) {
        if (task.memberId() == memberId) {
            return false;
        }
    }
    for (auto member = memberList.begin(); member != memberList.end(); ++member) {
        if (member->id == memberId) {
            memberList.erase(member);
            return true;
        }
    }
    return false;
}

bool TaskManager::validTaskDetails(int projectId, int memberId, const std::string& title, const std::string& deadline) const {
    return findProject(projectId) && findMember(memberId) && isValidDeadline(deadline) && validName(title);
}

bool TaskManager::addTask(int projectId, int memberId, std::string title, std::string deadline, Priority priority) {
    if (nextTaskId == INT_MAX || !validTaskDetails(projectId, memberId, title, deadline)) {
        return false;
    }
    taskList.emplace_back(nextTaskId, projectId, memberId, std::move(title), std::move(deadline), priority);
    ++nextTaskId;
    return true;
}

// После удаления задачи её номер уже не совпадает с позицией в списке.
int TaskManager::taskIndex(int taskId) const {
    for (int i = 0; i < static_cast<int>(taskList.size()); ++i) {
        if (taskList[i].id() == taskId) {
            return i;
        }
    }
    return -1;
}

const Task* TaskManager::findTask(int taskId) const {
    const int index = taskIndex(taskId);
    return index == -1 ? nullptr : &taskList[index];
}

bool TaskManager::changeTaskStatus(int taskId, Status status) {
    const int index = taskIndex(taskId);
    if (index == -1) {
        return false;
    }
    taskList[index].setStatus(status);
    return true;
}

bool TaskManager::editTask(int taskId, int projectId, int memberId, std::string title, std::string deadline, Priority priority) {
    const int index = taskIndex(taskId);
    if (index == -1 || !validTaskDetails(projectId, memberId, title, deadline)) {
        return false;
    }
    Task updated(taskId, projectId, memberId, std::move(title), std::move(deadline), priority);
    updated.setStatus(taskList[index].status());
    taskList[index] = std::move(updated);
    return true;
}

bool TaskManager::deleteTask(int taskId) {
    const int index = taskIndex(taskId);
    if (index == -1) {
        return false;
    }
    taskList.erase(taskList.begin() + index);
    return true;
}

const Project* TaskManager::findProject(int projectId) const {
    for (const Project& project : projectList) {
        if (project.id == projectId) {
            return &project;
        }
    }
    return nullptr;
}

const TeamMember* TaskManager::findMember(int memberId) const {
    for (const TeamMember& member : memberList) {
        if (member.id == memberId) {
            return &member;
        }
    }
    return nullptr;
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
