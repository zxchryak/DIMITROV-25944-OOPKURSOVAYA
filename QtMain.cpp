#include "Storage.h"
#include <QApplication>
#include <QComboBox>
#include <QDateEdit>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMainWindow>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSplitter>
#include <QStatusBar>
#include <QStringList>
#include <QTableWidget>
#include <QVBoxLayout>
#include <algorithm>
#include <utility>

class MainWindow : public QMainWindow {
public:
    explicit MainWindow(TaskManager taskManager) : manager(std::move(taskManager)) {
        setWindowTitle("Управление задачами команды");
        resize(1000, 600);
        auto* splitter = new QSplitter(Qt::Horizontal, this);
        setCentralWidget(splitter);
        auto* sidebar = new QWidget(splitter);
        auto* sidebarLayout = new QVBoxLayout(sidebar);
        auto* addProjectButton = new QPushButton("Новый проект", sidebar);
        auto* addMemberButton = new QPushButton("Добавить исполнителя", sidebar);

        projectList->setAccessibleName("Проекты");
        sidebarLayout->addWidget(new QLabel("Проекты", sidebar));
        sidebarLayout->addWidget(projectList, 1);
        sidebarLayout->addWidget(addProjectButton);
        sidebarLayout->addWidget(addMemberButton);

        auto* content = new QWidget(splitter);
        auto* contentLayout = new QVBoxLayout(content);
        auto* toolbar = new QHBoxLayout;

        QFont headingFont = projectHeading->font();
        headingFont.setBold(true);
        headingFont.setPointSize(16);
        projectHeading->setFont(headingFont);

        statusFilter->setAccessibleName("Фильтр по статусу");
        statusFilter->addItem("Все статусы", 0);
        addStatuses(*statusFilter);

        toolbar->addWidget(addTaskButton);
        toolbar->addWidget(editTaskButton);
        toolbar->addStretch();
        toolbar->addWidget(statusFilter);

        taskTable->setAccessibleName("Задачи проекта");
        taskTable->setColumnCount(5);
        taskTable->setHorizontalHeaderLabels({ "Задача", "Исполнитель", "Дедлайн", "Приоритет", "Статус" });
        taskTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
        taskTable->setSelectionBehavior(QAbstractItemView::SelectRows);
        taskTable->setSelectionMode(QAbstractItemView::SingleSelection);
        taskTable->setAlternatingRowColors(true);
        taskTable->verticalHeader()->hide();
        taskTable->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
        taskTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);

        emptyMessage->setWordWrap(true);
        contentLayout->addWidget(projectHeading);
        contentLayout->addLayout(toolbar);
        contentLayout->addWidget(emptyMessage);
        contentLayout->addWidget(taskTable, 1);

        splitter->setCollapsible(0, false);
        splitter->setCollapsible(1, false);
        splitter->setSizes({ 225, 775 });
        splitter->setStretchFactor(1, 1);

        connect(addProjectButton, &QPushButton::clicked, this, &MainWindow::addProject);
        connect(addMemberButton, &QPushButton::clicked, this, &MainWindow::addMember);
        connect(projectList, &QListWidget::currentRowChanged, this, &MainWindow::refreshTasks);
        connect(statusFilter, &QComboBox::currentIndexChanged, this, &MainWindow::refreshTasks);
        connect(addTaskButton, &QPushButton::clicked, this, [this] { openTaskForm(0); });
        connect(editTaskButton, &QPushButton::clicked, this, &MainWindow::openSelectedTask);
        connect(taskTable, &QTableWidget::cellDoubleClicked, this, &MainWindow::openSelectedTask);
        connect(taskTable, &QTableWidget::itemSelectionChanged, this, [this] {
            editTaskButton->setEnabled(selectedTaskId() != 0);
            });

        refreshProjects();
    }

private:
    TaskManager manager;

    QListWidget* projectList = new QListWidget(this);
    QLabel* projectHeading = new QLabel(this);
    QLabel* emptyMessage = new QLabel(this);
    QComboBox* statusFilter = new QComboBox(this);
    QTableWidget* taskTable = new QTableWidget(this);
    QPushButton* addTaskButton = new QPushButton("Добавить задачу", this);
    QPushButton* editTaskButton = new QPushButton("Редактировать", this);

    static void addStatuses(QComboBox& box) {
        box.addItem("Новая", static_cast<int>(Status::New));
        box.addItem("В работе", static_cast<int>(Status::InProgress));
        box.addItem("Готово", static_cast<int>(Status::Done));
    }

    int selectedProjectId() const {
        const auto* item = projectList->currentItem();
        return item ? item->data(Qt::UserRole).toInt() : 0;
    }

    int selectedTaskId() const {
        const auto* item = taskTable->item(taskTable->currentRow(), 0);
        return item && item->isSelected() ? item->data(Qt::UserRole).toInt() : 0;
    }

    void refreshProjects(int projectId = 0) {
        {
            const QSignalBlocker blocker(projectList);
            projectList->clear();

            int selectedRow = 0;
            for (const Project& project : manager.projects()) {
                auto* item = new QListWidgetItem(QString::fromStdString(project.name), projectList);
                item->setData(Qt::UserRole, project.id);

                if (project.id == projectId) {
                    selectedRow = projectList->row(item);
                }
            }

            if (projectList->count() > 0) {
                projectList->setCurrentRow(selectedRow);
            }
        }

        refreshTasks();
    }

    void refreshTasks() {
        const int projectId = selectedProjectId();
        const int filter = statusFilter->currentData().toInt();
        const Project* project = manager.findProject(projectId);

        projectHeading->setText(project ? QString::fromStdString(project->name) : QString("Задачи"));
        addTaskButton->setEnabled(project && !manager.members().empty());
        editTaskButton->setEnabled(false);

        taskTable->setRowCount(0);
        for (const Task& task : manager.tasks()) {
            if (task.projectId() != projectId || (filter != 0 && static_cast<int>(task.status()) != filter)) {
                continue;
            }

            const TeamMember* member = manager.findMember(task.memberId());
            const int row = taskTable->rowCount();
            taskTable->insertRow(row);

            auto* title = new QTableWidgetItem(QString::fromStdString(task.title()));
            title->setData(Qt::UserRole, task.id());
            taskTable->setItem(row, 0, title);
            taskTable->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(member->name)));
            taskTable->setItem(row, 2, new QTableWidgetItem(QString::fromStdString(task.deadline())));
            taskTable->setItem(row, 3, new QTableWidgetItem(QString::fromUtf8(priorityName(task.priority()))));
            taskTable->setItem(row, 4, new QTableWidgetItem(QString::fromUtf8(statusName(task.status()))));
        }

        QString message;
        if (!project) {
            message = "Создайте проект, чтобы добавить задачи.";
        }
        else if (manager.members().empty()) {
            message = "Добавьте исполнителя, чтобы создать задачу.";
        }
        else if (taskTable->rowCount() == 0) {
            message = filter == 0 ? "В проекте пока нет задач." : "Нет задач с выбранным статусом.";
        }

        emptyMessage->setText(message);
        emptyMessage->setVisible(!message.isEmpty());
    }

    bool saveChanges(TaskManager updatedManager) {
        if (!saveData(updatedManager)) {
            QMessageBox::critical(this, "Ошибка сохранения", "Не удалось записать данные в tasks.txt.");
            return false;
        }

        manager = std::move(updatedManager);
        statusBar()->showMessage("Изменения сохранены", 3000);
        return true;
    }

    void addProject() {
        const QString name = QInputDialog::getText(this, "Новый проект", "Название проекта").trimmed();
        if (name.isEmpty()) {
            return;
        }

        TaskManager updatedManager = manager;
        const int projectId = updatedManager.addProject(name.toStdString());

        if (saveChanges(std::move(updatedManager))) {
            refreshProjects(projectId);
        }
    }

    void addMember() {
        const QString name = QInputDialog::getText(this, "Новый исполнитель", "Имя исполнителя").trimmed();
        if (name.isEmpty()) {
            return;
        }

        TaskManager updatedManager = manager;
        updatedManager.addMember(name.toStdString());

        if (saveChanges(std::move(updatedManager))) {
            refreshTasks();
        }
    }

    void openSelectedTask() {
        const int taskId = selectedTaskId();
        if (taskId != 0) {
            openTaskForm(taskId);
        }
    }

    void openTaskForm(int taskId) {
        const Task* task = nullptr;
        if (taskId != 0) {
            const auto& tasks = manager.tasks();
            const auto found = std::find_if(tasks.begin(), tasks.end(), [taskId](const Task& item) {
                return item.id() == taskId;
                });

            if (found == tasks.end()) {
                return;
            }
            task = &*found;
        }

        QDialog dialog(this);
        dialog.setWindowTitle(task ? "Редактирование задачи" : "Новая задача");
        dialog.setMinimumWidth(420);

        QFormLayout form(&dialog);
        auto* title = new QLineEdit(&dialog);
        auto* projectBox = new QComboBox(&dialog);
        auto* memberBox = new QComboBox(&dialog);
        auto* deadline = new QDateEdit(QDate::currentDate(), &dialog);
        auto* priority = new QComboBox(&dialog);
        auto* status = new QComboBox(&dialog);

        for (const Project& project : manager.projects()) {
            projectBox->addItem(QString::fromStdString(project.name), project.id);
        }
        for (const TeamMember& member : manager.members()) {
            memberBox->addItem(QString::fromStdString(member.name), member.id);
        }

        deadline->setDisplayFormat("yyyy-MM-dd");
        deadline->setCalendarPopup(true);
        deadline->setDateRange(QDate(1, 1, 1), QDate(9999, 12, 31));

        priority->addItem("Низкий", static_cast<int>(Priority::Low));
        priority->addItem("Обычный", static_cast<int>(Priority::Normal));
        priority->addItem("Высокий", static_cast<int>(Priority::High));
        addStatuses(*status);

        projectBox->setCurrentIndex(projectBox->findData(task ? task->projectId() : selectedProjectId()));
        priority->setCurrentIndex(priority->findData(static_cast<int>(task ? task->priority() : Priority::Normal)));

        if (task) {
            title->setText(QString::fromStdString(task->title()));
            memberBox->setCurrentIndex(memberBox->findData(task->memberId()));
            deadline->setDate(QDate::fromString(QString::fromStdString(task->deadline()), Qt::ISODate));
            status->setCurrentIndex(status->findData(static_cast<int>(task->status())));
        }

        form.addRow("Название", title);
        form.addRow("Проект", projectBox);
        form.addRow("Исполнитель", memberBox);
        form.addRow("Дедлайн", deadline);
        form.addRow("Приоритет", priority);
        form.addRow("Статус", status);

        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &dialog);
        auto* saveButton = buttons->button(QDialogButtonBox::Save);
        saveButton->setText("Сохранить");
        buttons->button(QDialogButtonBox::Cancel)->setText("Отмена");
        saveButton->setEnabled(!title->text().trimmed().isEmpty());

        connect(title, &QLineEdit::textChanged, saveButton, [saveButton](const QString& text) {
            saveButton->setEnabled(!text.trimmed().isEmpty());
            });
        connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
        connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
        form.addRow(buttons);
        title->setFocus();

        if (dialog.exec() != QDialog::Accepted) {
            return;
        }

        const int projectId = projectBox->currentData().toInt();
        const int memberId = memberBox->currentData().toInt();
        const std::string taskTitle = title->text().trimmed().toStdString();
        const std::string taskDeadline = deadline->date().toString(Qt::ISODate).toStdString();
        const auto taskPriority = static_cast<Priority>(priority->currentData().toInt());
        const auto taskStatus = static_cast<Status>(status->currentData().toInt());

        TaskManager updatedManager = manager;
        const bool changed = task
            ? updatedManager.editTask(taskId, projectId, memberId, taskTitle, taskDeadline, taskPriority)
            : updatedManager.addTask(projectId, memberId, taskTitle, taskDeadline, taskPriority);

        if (!changed) {
            QMessageBox::warning(this, "Задача", "Проверьте проект, исполнителя и дату.");
            return;
        }

        const int savedTaskId = task ? taskId : updatedManager.tasks().back().id();
        updatedManager.changeTaskStatus(savedTaskId, taskStatus);

        if (saveChanges(std::move(updatedManager))) {
            refreshProjects(projectId);
        }
    }
};

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    TaskManager manager;
    if (!loadData(manager)) {
        QMessageBox::critical(nullptr, "Ошибка загрузки", "Не удалось прочитать tasks.txt.");
        return 1;
    }
    MainWindow window(std::move(manager));
    window.show();
    return app.exec();
}