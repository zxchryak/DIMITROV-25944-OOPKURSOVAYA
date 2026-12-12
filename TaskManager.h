#pragma once
#include "Task.h"
#include <string>
#include <vector>

struct Project {
    int id;
    std::string name;
};

struct TeamMember {
    int id;
    std::string name;
};

class TaskManager {
public:
    int addProject(std::string name);
    int addMember(std::string name);
    bool addTask(int projectId, int memberId, std::string title, std::string deadline, Priority priority);
    bool editTask(int taskId, int projectId, int memberId, std::string title, std::string deadline, Priority priority);
    bool changeTaskStatus(int taskId, Status status);
    const Project* findProject(int projectId) const;
    const TeamMember* findMember(int memberId) const;
    const std::vector<Task>& tasks() const;
    const std::vector<Project>& projects() const;
    const std::vector<TeamMember>& members() const;
private:
    std::vector<Project> projectList;
    std::vector<TeamMember> memberList;
    std::vector<Task> taskList;
};

bool isValidDeadline(const std::string& deadline);
