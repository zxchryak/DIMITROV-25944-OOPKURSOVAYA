#pragma once
#include <string>

enum class Priority {
    Low = 1,
    Normal,
    High
};

enum class Status {
    New = 1,
    InProgress,
    Done
};

class Task {
public:
    Task(int id, int projectId, int memberId, std::string title, std::string deadline, Priority priority);
    int id() const;
    int projectId() const;
    int memberId() const;
    const std::string& title() const;
    const std::string& deadline() const;
    Priority priority() const;
    Status status() const;
    void setStatus(Status status);
private:
    int taskNumber;
    int projectNumber;
    int memberNumber;
    std::string taskTitle;
    std::string dueDate;
    Priority taskPriority;
    Status currentStatus = Status::New;
};
const char* priorityName(Priority priority);
const char* statusName(Status status);