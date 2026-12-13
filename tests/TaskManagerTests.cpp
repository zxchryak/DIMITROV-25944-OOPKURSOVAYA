#include "TaskManager.h"
#include <gtest/gtest.h>

TEST(DeadlineTest, AcceptsRealDatesIncludingLeapYears) {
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

TEST(TaskManagerTest, NumbersProjectsAndMembersIndependently) {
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

TEST_F(TaskTest, NewTaskHasOwnerDeadlineAndInitialStatus) {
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

TEST_F(TaskTest, RejectsInvalidInputWithoutSkippingAnId) {
    EXPECT_FALSE(manager.addTask(2, memberId, "Задача", "2026-12-22", Priority::High));
    EXPECT_FALSE(manager.addTask(projectId, 0, "Задача", "2026-12-22", Priority::High));
    EXPECT_FALSE(manager.addTask(projectId, memberId, "Задача", "2026-02-30", Priority::High));
    ASSERT_EQ(manager.tasks().size(), 1u);
    ASSERT_TRUE(manager.addTask(projectId, memberId, "Проверить меню", "2026-12-24", Priority::High));
    EXPECT_EQ(manager.tasks().back().id(), 2);
}

TEST_F(TaskTest, StatusChangeAffectsOnlyTheSelectedTask) {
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
