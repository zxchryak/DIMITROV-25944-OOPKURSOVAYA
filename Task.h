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
    Task(std::string title, std::string deadline, Priority priority);
    const std::string& title() const;
    const std::string& deadline() const;
    Priority priority() const;
    Status status() const;
    void setStatus(Status status);
private:
    std::string taskTitle;
    std::string dueDate;
    Priority taskPriority;
    Status currentStatus = Status::New;
};
const char* priorityName(Priority priority);
const char* statusName(Status status);