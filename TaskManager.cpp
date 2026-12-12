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
    if (!findProject(projectId) || !findMember(memberId)) {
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