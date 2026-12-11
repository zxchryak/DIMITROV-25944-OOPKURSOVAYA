#include "Task.h"
#include <utility>
Task::Task(int id, int projectId, int memberId, std::string title, std::string deadline, Priority priority) : taskNumber(id), projectNumber(projectId), memberNumber(memberId), taskTitle(std::move(title)), dueDate(std::move(deadline)), taskPriority(priority) {}

int Task::id() const {
    return taskNumber;
}

int Task::projectId() const {
    return projectNumber;
}

int Task::memberId() const {
    return memberNumber;
}

const std::string& Task::title() const {
    return taskTitle;
}

const std::string& Task::deadline() const {
    return dueDate;
}

Priority Task::priority() const {
    return taskPriority;
}

Status Task::status() const {
    return currentStatus;
}

void Task::setStatus(Status status) {
    currentStatus = status;
}

const char* priorityName(Priority priority) {
    switch (priority) {
    case Priority::Low:
        return "Низкий";
    case Priority::Normal:
        return "Обычный";
    case Priority::High:
        return "Высокий";
    }
    return "Неизвестный";
}

const char* statusName(Status status) {
    switch (status) {
    case Status::New:
        return "Новая";
    case Status::InProgress:
        return "В работе";
    case Status::Done:
        return "Готово";
    }
    return "Неизвестный";
}