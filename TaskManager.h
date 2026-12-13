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
    bool renameProject(int projectId, std::string name);
    bool deleteProject(int projectId);
    int projectTaskCount(int projectId) const;
    int addMember(std::string name);
    bool renameMember(int memberId, std::string name);
    bool deleteMember(int memberId);
    bool addTask(int projectId, int memberId, std::string title, std::string deadline, Priority priority);
    bool editTask(int taskId, int projectId, int memberId, std::string title, std::string deadline, Priority priority);
    bool changeTaskStatus(int taskId, Status status);
    bool deleteTask(int taskId);
    const Task* findTask(int taskId) const;
    const Project* findProject(int projectId) const;
    const TeamMember* findMember(int memberId) const;
    const std::vector<Task>& tasks() const;
    const std::vector<Project>& projects() const;
    const std::vector<TeamMember>& members() const;
private:
    friend bool loadData(TaskManager& manager);
    friend bool saveData(const TaskManager& manager);
    int taskIndex(int taskId) const;
    bool validTaskDetails(int projectId, int memberId, const std::string& title, const std::string& deadline) const;

    int nextProjectId = 1;
    int nextMemberId = 1;
    int nextTaskId = 1;
    std::vector<Project> projectList;
    std::vector<TeamMember> memberList;
    std::vector<Task> taskList;
};

bool isValidDeadline(const std::string& deadline);
