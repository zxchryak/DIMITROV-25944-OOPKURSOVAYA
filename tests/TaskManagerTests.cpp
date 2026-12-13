#include "TaskManager.h"
#include <gtest/gtest.h>

TEST(DeadlineTest, AcceptsValidDates) {
    for (const char* date : {"0001-01-01", "2000-02-29", "2026-04-30", "2028-02-29", "9999-12-31"}) {
        EXPECT_TRUE(isValidDeadline(date)) << date;
    }
}

TEST(DeadlineTest, RejectsImpossibleDates) {
    for (const char* date : {"0000-01-01", "1900-02-29", "2026-02-29", "2026-04-31", "2026-00-01", "2026-13-01", "2026-12-00"}) {
        EXPECT_FALSE(isValidDeadline(date)) << date;
    }
}

TEST(DeadlineTest, RejectsMalformedDates) {
    for (const char* date : {"", "13.12.2026", "2026-1-01", "2026-0x-20", "2026/12/20", "2026-12-20 "}) {
        EXPECT_FALSE(isValidDeadline(date)) << date;
    }
}

TEST(DeadlineTest, MonthBoundaries) {
    const int lastDays[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    for (int month = 1; month <= 12; ++month) {
        std::string prefix = month < 10 ? "2026-0" : "2026-";
        prefix += std::to_string(month) + "-";
        int lastDay = lastDays[month - 1];
        EXPECT_TRUE(isValidDeadline(prefix + std::to_string(lastDay))) << prefix;
        EXPECT_FALSE(isValidDeadline(prefix + std::to_string(lastDay + 1))) << prefix;
    }
}

TEST(TaskManagerTest, PriorityNames) {
    EXPECT_STREQ(priorityName(Priority::Low), "Низкий");
    EXPECT_STREQ(priorityName(Priority::Normal), "Обычный");
    EXPECT_STREQ(priorityName(Priority::High), "Высокий");
}

TEST(TaskManagerTest, StatusNames) {
    EXPECT_STREQ(statusName(Status::New), "Новая");
    EXPECT_STREQ(statusName(Status::InProgress), "В работе");
    EXPECT_STREQ(statusName(Status::Done), "Готово");
}

TEST(TaskManagerTest, CannotCreateTaskBeforeProject) {
    TaskManager manager;
    int memberId = manager.addMember("Даша");
    EXPECT_FALSE(manager.addTask(1, memberId, "Макет", "2026-12-20", Priority::High));
    EXPECT_TRUE(manager.tasks().empty());
}

TEST(TaskManagerTest, SameNameDifferentMembers) {
    TaskManager manager;
    int projectId = manager.addProject("Сайт");
    int first = manager.addMember("Саша");
    int second = manager.addMember("Саша");
    ASSERT_NE(first, second);

    ASSERT_TRUE(manager.addTask(projectId, first, "Меню", "2026-12-20", Priority::Normal));
    ASSERT_TRUE(manager.addTask(projectId, second, "Новости", "2026-12-21", Priority::Normal));
    ASSERT_EQ(manager.tasks().size(), 2u);
    EXPECT_EQ(manager.tasks()[0].memberId(), first);
    EXPECT_EQ(manager.tasks()[1].memberId(), second);
}

TEST(TaskManagerTest, IndependentIdSequences) {
    TaskManager manager;
    EXPECT_EQ(manager.addProject("Сайт"), 1);
    EXPECT_EQ(manager.addProject("Практика"), 2);
    EXPECT_EQ(manager.addMember("Миша"), 1);
    ASSERT_NE(manager.findProject(2), nullptr);
    ASSERT_NE(manager.findMember(1), nullptr);
    EXPECT_EQ(manager.findProject(2)->name, "Практика");
    EXPECT_EQ(manager.findMember(1)->name, "Миша");
    EXPECT_EQ(manager.findProject(0), nullptr);
    EXPECT_EQ(manager.findProject(3), nullptr);
    EXPECT_EQ(manager.findMember(-1), nullptr);
    EXPECT_EQ(manager.findMember(2), nullptr);
}

class TaskTest : public testing::Test {
protected:
    TaskManager manager;
    int projectId = manager.addProject("Сайт кафедры");
    int memberId = manager.addMember("Даша");

    void SetUp() override {
        ASSERT_TRUE(manager.addTask(projectId, memberId, "Проверить ссылки", "2026-12-22", Priority::Normal));
    }
};

TEST_F(TaskTest, NewTaskDetails) {
    ASSERT_EQ(manager.tasks().size(), 1u);
    const Task& task = manager.tasks().front();
    EXPECT_EQ(task.id(), 1);
    EXPECT_EQ(task.projectId(), projectId);
    EXPECT_EQ(task.memberId(), memberId);
    EXPECT_EQ(task.title(), "Проверить ссылки");
    EXPECT_EQ(task.deadline(), "2026-12-22");
    EXPECT_EQ(task.priority(), Priority::Normal);
    EXPECT_EQ(task.status(), Status::New);
}

TEST_F(TaskTest, InvalidTaskKeepsNextId) {
    EXPECT_FALSE(manager.addTask(2, memberId, "Задача", "2026-12-22", Priority::High));
    EXPECT_FALSE(manager.addTask(projectId, 0, "Задача", "2026-12-22", Priority::High));
    EXPECT_FALSE(manager.addTask(projectId, memberId, "Задача", "2026-02-30", Priority::High));
    ASSERT_EQ(manager.tasks().size(), 1u);
    ASSERT_TRUE(manager.addTask(projectId, memberId, "Проверить меню", "2026-12-24", Priority::High));
    EXPECT_EQ(manager.tasks().back().id(), 2);
}

TEST_F(TaskTest, ChangesOnlySelectedTask) {
    ASSERT_TRUE(manager.addTask(projectId, memberId, "Сверстать страницу", "2026-12-24", Priority::Low));
    EXPECT_FALSE(manager.changeTaskStatus(0, Status::Done));
    EXPECT_FALSE(manager.changeTaskStatus(3, Status::Done));
    ASSERT_TRUE(manager.changeTaskStatus(2, Status::Done));
    EXPECT_EQ(manager.tasks().front().status(), Status::New);
    EXPECT_EQ(manager.tasks().back().status(), Status::Done);
    ASSERT_TRUE(manager.changeTaskStatus(2, Status::New));
    EXPECT_EQ(manager.tasks().back().status(), Status::New);
}

TEST_F(TaskTest, EditingKeepsIdAndStatusWhenReassigningTask) {
    const int nextProject = manager.addProject("Практика");
    const int nextMember = manager.addMember("Миша");
    ASSERT_TRUE(manager.changeTaskStatus(1, Status::InProgress));
    ASSERT_TRUE(manager.editTask(1, nextProject, nextMember, "Проверить отчёт", "2026-12-24", Priority::High));

    ASSERT_EQ(manager.tasks().size(), 1u);
    const Task& task = manager.tasks().front();
    EXPECT_EQ(task.id(), 1);
    EXPECT_EQ(task.status(), Status::InProgress);
    EXPECT_EQ(task.projectId(), nextProject);
    EXPECT_EQ(task.memberId(), nextMember);
    EXPECT_EQ(task.title(), "Проверить отчёт");
    EXPECT_EQ(task.deadline(), "2026-12-24");
    EXPECT_EQ(task.priority(), Priority::High);
}

TEST_F(TaskTest, SharedTaskNumbering) {
    int otherProject = manager.addProject("Практика");
    ASSERT_TRUE(manager.addTask(otherProject, memberId, "Отчёт", "2026-12-23", Priority::High));
    ASSERT_TRUE(manager.addTask(projectId, memberId, "Меню", "2026-12-24", Priority::Low));
    ASSERT_EQ(manager.tasks().size(), 3u);
    EXPECT_EQ(manager.tasks()[1].id(), 2);
    EXPECT_EQ(manager.tasks()[1].projectId(), otherProject);
    EXPECT_EQ(manager.tasks()[2].id(), 3);
    EXPECT_EQ(manager.tasks()[2].projectId(), projectId);
}

TEST_F(TaskTest, EditKeepsOtherTasks) {
    ASSERT_TRUE(manager.addTask(projectId, memberId, "Макет", "2026-12-23", Priority::Low));
    ASSERT_TRUE(manager.editTask(2, projectId, memberId, "Новый макет", "2026-12-25", Priority::High));
    ASSERT_EQ(manager.tasks().size(), 2u);
    EXPECT_EQ(manager.tasks()[0].title(), "Проверить ссылки");
    EXPECT_EQ(manager.tasks()[0].deadline(), "2026-12-22");
    EXPECT_EQ(manager.tasks()[0].priority(), Priority::Normal);
    EXPECT_EQ(manager.tasks()[1].title(), "Новый макет");
    EXPECT_EQ(manager.tasks()[1].id(), 2);
}

TEST_F(TaskTest, ReopenCompletedTask) {
    ASSERT_TRUE(manager.changeTaskStatus(1, Status::InProgress));
    ASSERT_TRUE(manager.changeTaskStatus(1, Status::Done));
    ASSERT_EQ(manager.tasks().front().status(), Status::Done);
    ASSERT_TRUE(manager.changeTaskStatus(1, Status::InProgress));
    ASSERT_EQ(manager.tasks().size(), 1u);
    EXPECT_EQ(manager.tasks().front().status(), Status::InProgress);
    EXPECT_EQ(manager.tasks().front().memberId(), memberId);
}

TEST_F(TaskTest, FailedEditLeavesTaskIntact) {
    EXPECT_FALSE(manager.editTask(-1, projectId, memberId, "Правка", "2026-12-25", Priority::Low));
    EXPECT_FALSE(manager.editTask(2, projectId, memberId, "Правка", "2026-12-25", Priority::Low));
    EXPECT_FALSE(manager.editTask(1, 0, memberId, "Правка", "2026-12-25", Priority::Low));
    EXPECT_FALSE(manager.editTask(1, projectId, 2, "Правка", "2026-12-25", Priority::Low));
    EXPECT_FALSE(manager.editTask(1, projectId, memberId, "Правка", "2026-02-30", Priority::Low));

    ASSERT_EQ(manager.tasks().size(), 1u);
    const Task& task = manager.tasks().front();
    EXPECT_EQ(task.title(), "Проверить ссылки");
    EXPECT_EQ(task.deadline(), "2026-12-22");
    EXPECT_EQ(task.priority(), Priority::Normal);
    EXPECT_EQ(task.projectId(), projectId);
    EXPECT_EQ(task.memberId(), memberId);
}

TEST_F(TaskTest, RenameProject) {
    ASSERT_TRUE(manager.renameProject(projectId, "Портал"));
    ASSERT_NE(manager.findProject(projectId), nullptr);
    EXPECT_EQ(manager.findProject(projectId)->name, "Портал");
    ASSERT_NE(manager.findTask(1), nullptr);
    EXPECT_EQ(manager.findTask(1)->projectId(), projectId);
}

TEST_F(TaskTest, RenameMember) {
    ASSERT_TRUE(manager.renameMember(memberId, "Дарья"));
    ASSERT_NE(manager.findMember(memberId), nullptr);
    EXPECT_EQ(manager.findMember(memberId)->name, "Дарья");
    ASSERT_NE(manager.findTask(1), nullptr);
    EXPECT_EQ(manager.findTask(1)->memberId(), memberId);
}

TEST_F(TaskTest, BlankNamesAreRejected) {
    EXPECT_FALSE(manager.renameProject(projectId, "  "));
    EXPECT_FALSE(manager.renameMember(memberId, ""));
    EXPECT_EQ(manager.projects().front().name, "Сайт кафедры");
    EXPECT_EQ(manager.members().front().name, "Даша");
}

TEST_F(TaskTest, RejectMissingIds) {
    EXPECT_FALSE(manager.deleteProject(2));
    EXPECT_FALSE(manager.deleteMember(0));
    EXPECT_FALSE(manager.deleteTask(-1));
    EXPECT_FALSE(manager.renameProject(0, "Сайт"));
    EXPECT_FALSE(manager.renameMember(4, "Миша"));
    EXPECT_EQ(manager.projects().size(), 1u);
    EXPECT_EQ(manager.members().size(), 1u);
    EXPECT_EQ(manager.tasks().size(), 1u);
}

TEST_F(TaskTest, DeleteProjectWithTasks) {
    int other = manager.addProject("Практика");
    ASSERT_TRUE(manager.addTask(other, memberId, "Отчёт", "2026-12-24", Priority::High));
    ASSERT_TRUE(manager.addTask(projectId, memberId, "Меню", "2026-12-25", Priority::Low));
    ASSERT_TRUE(manager.changeTaskStatus(3, Status::Done));
    EXPECT_EQ(manager.projectTaskCount(projectId), 2);
    ASSERT_TRUE(manager.deleteProject(projectId));
    EXPECT_EQ(manager.projectTaskCount(projectId), 0);
    EXPECT_EQ(manager.projectTaskCount(other), 1);
    EXPECT_EQ(manager.findProject(projectId), nullptr);
    ASSERT_EQ(manager.tasks().size(), 1u);
    EXPECT_EQ(manager.tasks().front().id(), 2);
    EXPECT_EQ(manager.tasks().front().projectId(), other);
    EXPECT_NE(manager.findMember(memberId), nullptr);
    EXPECT_FALSE(manager.addTask(projectId, memberId, "Ссылки", "2026-12-24", Priority::Low));
}

TEST_F(TaskTest, CompletedTaskBlocksDeletion) {
    EXPECT_FALSE(manager.deleteMember(memberId));
    ASSERT_TRUE(manager.changeTaskStatus(1, Status::Done));
    EXPECT_FALSE(manager.deleteMember(memberId));
    EXPECT_NE(manager.findMember(memberId), nullptr);
}

TEST_F(TaskTest, DeleteAfterReassignment) {
    int second = manager.addMember("Миша");
    ASSERT_TRUE(manager.editTask(1, projectId, second, "Ссылки", "2026-12-24", Priority::Low));
    ASSERT_TRUE(manager.deleteMember(memberId));
    EXPECT_EQ(manager.findMember(memberId), nullptr);
    EXPECT_NE(manager.findMember(second), nullptr);
    EXPECT_EQ(manager.tasks().front().memberId(), second);
    EXPECT_FALSE(manager.addTask(projectId, memberId, "Меню", "2026-12-25", Priority::Low));
}

TEST_F(TaskTest, DeleteLastTask) {
    ASSERT_TRUE(manager.deleteTask(1));
    EXPECT_EQ(manager.findTask(1), nullptr);
    EXPECT_FALSE(manager.deleteTask(1));
    EXPECT_TRUE(manager.deleteMember(memberId));
    EXPECT_NE(manager.findProject(projectId), nullptr);
}

TEST_F(TaskTest, EditByIdAfterDeletion) {
    ASSERT_TRUE(manager.addTask(projectId, memberId, "Отчёт", "2026-12-24", Priority::High));
    ASSERT_TRUE(manager.deleteTask(1));
    EXPECT_FALSE(manager.changeTaskStatus(1, Status::Done));
    EXPECT_FALSE(manager.editTask(1, projectId, memberId, "Меню", "2026-12-25", Priority::Low));
    ASSERT_TRUE(manager.changeTaskStatus(2, Status::InProgress));
    ASSERT_TRUE(manager.editTask(2, projectId, memberId, "Макет", "2026-12-25", Priority::Low));
    ASSERT_NE(manager.findTask(2), nullptr);
    EXPECT_EQ(manager.findTask(2)->title(), "Макет");
    EXPECT_EQ(manager.findTask(2)->status(), Status::InProgress);
}

TEST_F(TaskTest, DeletedIdsAreNotReused) {
    ASSERT_TRUE(manager.deleteProject(projectId));
    ASSERT_TRUE(manager.deleteMember(memberId));
    EXPECT_EQ(manager.addProject("Практика"), 2);
    EXPECT_EQ(manager.addMember("Миша"), 2);
    ASSERT_TRUE(manager.addTask(2, 2, "Отчёт", "2026-12-25", Priority::Normal));
    EXPECT_EQ(manager.tasks().front().id(), 2);
}
