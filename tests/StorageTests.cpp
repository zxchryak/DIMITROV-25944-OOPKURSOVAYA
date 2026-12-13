#include "Storage.h"
#include <gtest/gtest.h>
#include <filesystem>
#include <fstream>
#include <random>

namespace fs = std::filesystem;

class StorageTest : public testing::Test {
protected:
    fs::path originalDirectory = fs::current_path();
    fs::path testDirectory;

    void SetUp() override {
        const auto name = "TeamTasksTest-" + std::to_string(std::random_device{}());
        const auto folder = fs::temp_directory_path() / name;
        ASSERT_TRUE(fs::create_directory(folder));
        testDirectory = folder;
        fs::current_path(testDirectory);
    }

    bool writeFile(const std::string& contents) {
        std::ofstream output("tasks.txt");
        output << contents;
        output.close();
        return output.good();
    }

    void TearDown() override {
        fs::current_path(originalDirectory);
        if (!testDirectory.empty()) {
            fs::remove(testDirectory / "tasks.txt.tmp");
            fs::remove(testDirectory / "tasks.txt");
            fs::remove(testDirectory);
        }
    }
};

TEST_F(StorageTest, FirstRun) {
    TaskManager manager;
    ASSERT_TRUE(loadData(manager));
    EXPECT_TRUE(manager.projects().empty());
    EXPECT_TRUE(manager.members().empty());
    EXPECT_TRUE(manager.tasks().empty());
}

TEST_F(StorageTest, SaveAndReloadTasks) {
    TaskManager original;
    original.addProject("Практика");
    original.addProject("Сайт кафедры");
    original.addMember("Даша");
    original.addMember("Миша");
    const std::string title = "Проверить \"Контакты\" и путь C:\\Docs";
    ASSERT_TRUE(original.addTask(2, 1, title, "2028-02-29", Priority::High));
    ASSERT_TRUE(original.addTask(1, 2, "Написать отчёт", "2026-12-24", Priority::Low));
    ASSERT_TRUE(original.changeTaskStatus(1, Status::InProgress));
    ASSERT_TRUE(saveData(original));

    TaskManager loaded;
    ASSERT_TRUE(loadData(loaded));
    ASSERT_EQ(loaded.projects().size(), 2u);
    ASSERT_EQ(loaded.members().size(), 2u);
    ASSERT_EQ(loaded.tasks().size(), 2u);
    EXPECT_EQ(loaded.projects()[1].name, "Сайт кафедры");
    EXPECT_EQ(loaded.members()[0].name, "Даша");
    const Task& first = loaded.tasks()[0];
    EXPECT_EQ(first.id(), 1);
    EXPECT_EQ(first.title(), title);
    EXPECT_EQ(first.projectId(), 2);
    EXPECT_EQ(first.memberId(), 1);
    EXPECT_EQ(first.deadline(), "2028-02-29");
    EXPECT_EQ(first.priority(), Priority::High);
    EXPECT_EQ(first.status(), Status::InProgress);
    EXPECT_EQ(loaded.tasks()[1].memberId(), 2);
    EXPECT_EQ(loaded.tasks()[1].status(), Status::New);
}

TEST_F(StorageTest, OverwritePreviousSave) {
    TaskManager manager;
    manager.addProject("Сайт");
    manager.addMember("Миша");
    ASSERT_TRUE(manager.addTask(1, 1, "Меню", "2026-12-24", Priority::Normal));
    ASSERT_TRUE(saveData(manager));
    ASSERT_TRUE(manager.changeTaskStatus(1, Status::Done));
    ASSERT_TRUE(saveData(manager));
    EXPECT_FALSE(fs::exists("tasks.txt.tmp"));

    ASSERT_TRUE(loadData(manager));
    ASSERT_EQ(manager.tasks().size(), 1u);
    EXPECT_EQ(manager.tasks()[0].status(), Status::Done);
}

TEST_F(StorageTest, CorruptFileKeepsData) {
    TaskManager manager;
    manager.addProject("Исходный проект");
    const std::string header = "TEAM_TASKS 1\nP \"Сайт\"\nM \"Даша\"\n";
    const std::vector<std::string> invalidFiles = {
        "TEAM_TASKS 2\n",
        header + "T 1 2 1 1 2026-12-20 \"Нет исполнителя\"\n",
        header + "T 1 1 1 1 2026-02-30 \"Ошибка даты\"\n",
        header + "T 1 1 4 1 2026-12-20 \"Ошибка приоритета\"\n",
        header + "T 1 1 1 7 2026-12-20 \"Ошибка статуса\"\n",
        header + "T 1 1 1 1 2026-12-20 \"Задача\" extra\n",
        header + "M \"   \"\n",
        header + "X\n"
    };
    for (const auto& data : invalidFiles) {
        SCOPED_TRACE(data);
        ASSERT_TRUE(writeFile(data));
        EXPECT_FALSE(loadData(manager));
        ASSERT_EQ(manager.projects().size(), 1u);
        EXPECT_EQ(manager.projects().front().name, "Исходный проект");
        EXPECT_TRUE(manager.members().empty());
        EXPECT_TRUE(manager.tasks().empty());
    }
}

TEST_F(StorageTest, FailedSavePreservesPreviousFile) {
    TaskManager manager;
    manager.addProject("Первый проект");
    ASSERT_TRUE(saveData(manager));
    manager.addProject("Второй проект");
    ASSERT_TRUE(fs::create_directory("tasks.txt.tmp"));
    EXPECT_FALSE(saveData(manager));

    TaskManager loaded;
    ASSERT_TRUE(loadData(loaded));
    ASSERT_EQ(loaded.projects().size(), 1u);
    EXPECT_EQ(loaded.projects().front().name, "Первый проект");
}

TEST_F(StorageTest, LoadEmptyLists) {
    TaskManager empty;
    ASSERT_TRUE(saveData(empty));
    TaskManager manager;
    manager.addProject("Сайт");
    manager.addMember("Даша");
    ASSERT_TRUE(manager.addTask(1, 1, "Меню", "2026-12-22", Priority::Normal));

    ASSERT_TRUE(loadData(manager));
    EXPECT_TRUE(manager.projects().empty());
    EXPECT_TRUE(manager.members().empty());
    EXPECT_TRUE(manager.tasks().empty());
}

TEST_F(StorageTest, NumberingContinuesAfterRestart) {
    TaskManager original;
    original.addProject("Сайт");
    original.addMember("Миша");
    ASSERT_TRUE(original.addTask(1, 1, "Новости", "2026-12-22", Priority::Normal));
    ASSERT_TRUE(saveData(original));

    TaskManager loaded;
    ASSERT_TRUE(loadData(loaded));
    EXPECT_EQ(loaded.addProject("Практика"), 2);
    EXPECT_EQ(loaded.addMember("Даша"), 2);
    ASSERT_TRUE(loaded.addTask(2, 2, "Отчёт", "2026-12-23", Priority::High));
    ASSERT_EQ(loaded.tasks().size(), 2u);
    EXPECT_EQ(loaded.tasks()[0].title(), "Новости");
    EXPECT_EQ(loaded.tasks()[1].id(), 2);
}

TEST_F(StorageTest, MissingFinalNewline) {
    ASSERT_TRUE(writeFile("TEAM_TASKS 1\nP \"Сайт\"\nM \"Миша\"\nT 1 1 3 2 2026-12-21 \"Сдать макет\""));
    TaskManager manager;
    ASSERT_TRUE(loadData(manager));
    ASSERT_EQ(manager.tasks().size(), 1u);
    const Task& task = manager.tasks().front();
    EXPECT_EQ(task.title(), "Сдать макет");
    EXPECT_EQ(task.priority(), Priority::High);
    EXPECT_EQ(task.status(), Status::InProgress);
}

TEST_F(StorageTest, RejectEmptyFile) {
    ASSERT_TRUE(writeFile(""));
    TaskManager manager;
    EXPECT_FALSE(loadData(manager));
}

TEST_F(StorageTest, RejectsUnfinishedTaskTitle) {
    ASSERT_TRUE(writeFile("TEAM_TASKS 1\nP \"Сайт\"\nM \"Даша\"\nT 1 1 2 1 2026-12-21 \"Проверить"));
    TaskManager manager;
    EXPECT_FALSE(loadData(manager));
    EXPECT_TRUE(manager.projects().empty());
    EXPECT_TRUE(manager.members().empty());
    EXPECT_TRUE(manager.tasks().empty());
}

TEST_F(StorageTest, RejectsBlankTaskTitle) {
    ASSERT_TRUE(writeFile("TEAM_TASKS 1\nP \"Сайт\"\nM \"Даша\"\nT 1 1 2 1 2026-12-21 \"  \t \"\n"));
    TaskManager manager;
    EXPECT_FALSE(loadData(manager));
}

TEST_F(StorageTest, RejectsTaskWithMissingProject) {
    ASSERT_TRUE(writeFile("TEAM_TASKS 1\nP \"Сайт\"\nM \"Даша\"\nT 2 1 2 1 2026-12-21 \"Меню\"\n"));
    TaskManager manager;
    EXPECT_FALSE(loadData(manager));
}

TEST_F(StorageTest, CleanupAfterRenameFailure) {
    ASSERT_TRUE(fs::create_directory("tasks.txt"));
    TaskManager manager;
    manager.addProject("Сайт");
    EXPECT_FALSE(saveData(manager));
    EXPECT_TRUE(fs::is_directory("tasks.txt"));
    EXPECT_FALSE(fs::exists("tasks.txt.tmp"));
}

TEST_F(StorageTest, UpgradeOldSave) {
    ASSERT_TRUE(writeFile("TEAM_TASKS 1\nP \"Сайт\"\nP \"Практика\"\nM \"Даша\"\nT 2 1 3 2 2026-12-21 \"Отчёт\"\n"));
    TaskManager manager;
    ASSERT_TRUE(loadData(manager));
    ASSERT_TRUE(manager.deleteProject(1));
    ASSERT_TRUE(manager.renameMember(1, "Дарья"));
    ASSERT_TRUE(manager.renameProject(2, "Практикум"));
    ASSERT_TRUE(saveData(manager));

    TaskManager loaded;
    ASSERT_TRUE(loadData(loaded));
    ASSERT_NE(loaded.findTask(1), nullptr);
    EXPECT_EQ(loaded.findTask(1)->projectId(), 2);
    EXPECT_EQ(loaded.findTask(1)->memberId(), 1);
    EXPECT_EQ(loaded.findTask(1)->status(), Status::InProgress);
    EXPECT_EQ(loaded.projects().front().name, "Практикум");
    EXPECT_EQ(loaded.members().front().name, "Дарья");
}

TEST_F(StorageTest, RestoreIdGaps) {
    TaskManager manager;
    for (int i = 1; i <= 3; ++i) {
        manager.addProject("Проект " + std::to_string(i));
        manager.addMember("Участник " + std::to_string(i));
        ASSERT_TRUE(manager.addTask(i, i, "Отчёт", "2026-12-25", Priority::Normal));
    }
    ASSERT_TRUE(manager.deleteProject(2));
    ASSERT_TRUE(manager.deleteMember(2));
    ASSERT_TRUE(saveData(manager));

    TaskManager loaded;
    ASSERT_TRUE(loadData(loaded));
    EXPECT_EQ(loaded.findProject(2), nullptr);
    EXPECT_EQ(loaded.findMember(2), nullptr);
    EXPECT_EQ(loaded.findTask(2), nullptr);
    ASSERT_NE(loaded.findTask(3), nullptr);
    EXPECT_EQ(loaded.findTask(3)->projectId(), 3);
    EXPECT_EQ(loaded.findTask(3)->memberId(), 3);
    EXPECT_TRUE(loaded.changeTaskStatus(3, Status::Done));
}

TEST_F(StorageTest, RestoreIdsAfterDeletingAll) {
    TaskManager manager;
    manager.addProject("Сайт");
    manager.addMember("Миша");
    ASSERT_TRUE(manager.addTask(1, 1, "Меню", "2026-12-20", Priority::Low));
    ASSERT_TRUE(manager.deleteProject(1));
    ASSERT_TRUE(manager.deleteMember(1));
    ASSERT_TRUE(saveData(manager));

    TaskManager loaded;
    ASSERT_TRUE(loadData(loaded));
    EXPECT_EQ(loaded.addProject("Практика"), 2);
    EXPECT_EQ(loaded.addMember("Даша"), 2);
    ASSERT_TRUE(loaded.addTask(2, 2, "Отчёт", "2026-12-21", Priority::Normal));
    EXPECT_EQ(loaded.tasks().front().id(), 2);
}

TEST_F(StorageTest, RejectsDuplicateOrInvalidIds) {
    TaskManager manager;
    manager.addProject("Текущий проект");
    const std::string header = "TEAM_TASKS 2\nP 1 \"Сайт\"\nM 1 \"Даша\"\n";
    const std::string task = "T 1 1 1 2 1 2026-12-20 \"Отчёт\"\n";
    const std::vector<std::string> invalidRecords = {
        "P 1 \"Другой\"\n",
        "M 0 \"Миша\"\n",
        task + task,
        "T 1 2 1 2 1 2026-12-20 \"Ошибка\"\n"
    };
    for (const std::string& record : invalidRecords) {
        SCOPED_TRACE(record);
        ASSERT_TRUE(writeFile(header + record + "NEXT 3 3 3\n"));
        EXPECT_FALSE(loadData(manager));
        ASSERT_EQ(manager.projects().size(), 1u);
        EXPECT_EQ(manager.projects().front().name, "Текущий проект");
    }
}

TEST_F(StorageTest, RejectInvalidCounters) {
    TaskManager manager;
    for (const char* end : {"", "NEXT 3 1 1\n", "NEXT 4 0 1\n", "NEXT 4 1 1\nP 4 \"Ещё\"\n"}) {
        SCOPED_TRACE(end);
        ASSERT_TRUE(writeFile(std::string("TEAM_TASKS 2\nP 3 \"Проект\"\n") + end));
        EXPECT_FALSE(loadData(manager));
        EXPECT_TRUE(manager.projects().empty());
    }
}
