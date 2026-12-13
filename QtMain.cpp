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
#include <QColor>
#include <QTableWidget>
#include <QVBoxLayout>
#include <utility>

class MainWindow : public QMainWindow {
public:
    explicit MainWindow(TaskManager taskManager) : manager(std::move(taskManager)) {
        setWindowTitle("Управление задачами команды");
        resize(1120, 640);
        auto* splitter = new QSplitter(Qt::Horizontal, this);
        setCentralWidget(splitter);
        setupSidebar(splitter);
        setupTaskArea(splitter);
        splitter->setChildrenCollapsible(false);
        splitter->setSizes({ 310, 810 });
        splitter->setStretchFactor(1, 1);
        refreshLists(0, 0);
    }

private:
    TaskManager manager;
    QListWidget* projectList = new QListWidget(this);
    QListWidget* memberList = new QListWidget(this);
    QLabel* projectHeading = new QLabel(this);
    QLabel* emptyMessage = new QLabel(this);
    QLabel* statistics = new QLabel(this);
    QComboBox* statusFilter = new QComboBox(this);
    QTableWidget* taskTable = new QTableWidget(this);
    QPushButton* renameProjectButton = new QPushButton("Изменить", this);
    QPushButton* deleteProjectButton = new QPushButton("Удалить", this);
    QPushButton* renameMemberButton = new QPushButton("Изменить", this);
    QPushButton* deleteMemberButton = new QPushButton("Удалить", this);
    QPushButton* addTaskButton = new QPushButton("Добавить задачу", this);
    QPushButton* editTaskButton = new QPushButton("Редактировать", this);
    QPushButton* deleteTaskButton = new QPushButton("Удалить задачу", this);

    void addListSection(QVBoxLayout* layout, QListWidget* list, QPushButton* add, QPushButton* rename, QPushButton* remove) {
        auto* buttons = new QHBoxLayout;
        buttons->addWidget(add);
        buttons->addWidget(rename);
        buttons->addWidget(remove);
        layout->addWidget(new QLabel("<b>" + list->accessibleName() + "</b>"));
        layout->addWidget(list, 1);
        layout->addLayout(buttons);
    }

    void setupSidebar(QSplitter* splitter) {
        auto* sidebar = new QWidget(splitter);
        auto* sidebarLayout = new QVBoxLayout(sidebar);
        sidebarLayout->setSpacing(8);

        projectList->setAccessibleName("Проекты");
        memberList->setAccessibleName("Исполнители");
        auto* addProjectButton = new QPushButton("Добавить", sidebar);
        auto* addMemberButton = new QPushButton("Добавить", sidebar);
        addProjectButton->setAccessibleName("Добавить проект");
        addMemberButton->setAccessibleName("Добавить исполнителя");

        addListSection(sidebarLayout, projectList, addProjectButton, renameProjectButton, deleteProjectButton);
        sidebarLayout->addSpacing(8);
        addListSection(sidebarLayout, memberList, addMemberButton, renameMemberButton, deleteMemberButton);

        connect(addProjectButton, &QPushButton::clicked, this, [this] { editProject(0); });
        connect(renameProjectButton, &QPushButton::clicked, this, [this] { editProject(selectedId(projectList)); });
        connect(deleteProjectButton, &QPushButton::clicked, this, &MainWindow::deleteProject);
        connect(addMemberButton, &QPushButton::clicked, this, [this] { editMember(0); });
        connect(renameMemberButton, &QPushButton::clicked, this, [this] { editMember(selectedId(memberList)); });
        connect(deleteMemberButton, &QPushButton::clicked, this, &MainWindow::deleteMember);
        connect(projectList, &QListWidget::currentRowChanged, this, &MainWindow::refreshTasks);
        connect(memberList, &QListWidget::currentRowChanged, this, &MainWindow::refreshTasks);
    }

    void setupTaskArea(QSplitter* splitter) {
        auto* content = new QWidget(splitter);
        auto* contentLayout = new QVBoxLayout(content);
        auto* toolbar = new QHBoxLayout;
        QFont headingFont = projectHeading->font();
        headingFont.setBold(true);
        headingFont.setPointSize(16);
        projectHeading->setFont(headingFont);
        projectHeading->setTextFormat(Qt::PlainText);
        projectHeading->setWordWrap(true);

        statusFilter->setAccessibleName("Фильтр по статусу");
        statusFilter->addItem("Все статусы", 0);
        addStatuses(*statusFilter);
        toolbar->addWidget(addTaskButton);
        toolbar->addWidget(editTaskButton);
        toolbar->addWidget(deleteTaskButton);
        toolbar->addStretch();
        toolbar->addWidget(statusFilter);

        taskTable->setAccessibleName("Задачи");
        taskTable->setColumnCount(6);
        taskTable->setHorizontalHeaderLabels({ "Задача", "Проект", "Исполнитель", "Дедлайн", "Приоритет", "Статус" });
        taskTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
        taskTable->setSelectionBehavior(QAbstractItemView::SelectRows);
        taskTable->setSelectionMode(QAbstractItemView::SingleSelection);
        taskTable->setAlternatingRowColors(true);
        taskTable->verticalHeader()->hide();
        taskTable->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
        taskTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
        taskTable->horizontalHeader()->setMinimumSectionSize(95);

        emptyMessage->setWordWrap(true);
        contentLayout->addWidget(projectHeading);
        contentLayout->addLayout(toolbar);
        contentLayout->addWidget(emptyMessage);
        contentLayout->addWidget(taskTable, 1);
        contentLayout->addWidget(statistics);

        connect(statusFilter, &QComboBox::currentIndexChanged, this, &MainWindow::refreshTasks);
        connect(addTaskButton, &QPushButton::clicked, this, [this] { openTaskForm(nullptr); });
        connect(editTaskButton, &QPushButton::clicked, this, &MainWindow::openSelectedTask);
        connect(deleteTaskButton, &QPushButton::clicked, this, &MainWindow::deleteTask);
        connect(taskTable, &QTableWidget::cellDoubleClicked, this, &MainWindow::openSelectedTask);
        connect(taskTable, &QTableWidget::itemSelectionChanged, this, [this] {
            const bool selected = selectedTaskId() != 0;
            editTaskButton->setEnabled(selected);
            deleteTaskButton->setEnabled(selected);
        });
    }

    static void addStatuses(QComboBox& box) {
        for (Status status : {Status::New, Status::InProgress, Status::Done}) {
            box.addItem(QString::fromUtf8(statusName(status)), static_cast<int>(status));
        }
    }

    static int selectedId(const QListWidget* list) {
        const auto* item = list->currentItem();
        return item ? item->data(Qt::UserRole).toInt() : 0;
    }

    int selectedTaskId() const {
        const auto* item = taskTable->item(taskTable->currentRow(), 0);
        return item && item->isSelected() ? item->data(Qt::UserRole).toInt() : 0;
    }

    void addListItem(QListWidget* list, const std::string& name, int id, int selected) {
        auto* item = new QListWidgetItem(QString::fromStdString(name), list);
        item->setData(Qt::UserRole, id);
        if (id == selected) {
            list->setCurrentItem(item);
        }
    }

    void refreshLists(int projectId, int memberId) {
        const QSignalBlocker blockProjects(projectList);
        const QSignalBlocker blockMembers(memberList);
        projectList->clear();
        projectList->addItem("Все проекты");
        projectList->setCurrentRow(0);
        for (const Project& project : manager.projects()) {
            addListItem(projectList, project.name, project.id, projectId);
        }

        memberList->clear();
        memberList->addItem("Все исполнители");
        memberList->setCurrentRow(0);
        for (const TeamMember& member : manager.members()) {
            addListItem(memberList, member.name, member.id, memberId);
        }
        refreshTasks();
    }

    void addTaskRow(const Task& task, bool overdue) {
        const int row = taskTable->rowCount();
        taskTable->insertRow(row);
        auto* title = new QTableWidgetItem(QString::fromStdString(task.title()));
        title->setData(Qt::UserRole, task.id());
        auto* deadline = new QTableWidgetItem(QString::fromStdString(task.deadline()));
        if (overdue) {
            deadline->setForeground(QColor("#dc3545"));
            deadline->setToolTip("Срок выполнения истёк");
        }
        const Project* project = manager.findProject(task.projectId());
        const TeamMember* member = manager.findMember(task.memberId());
        taskTable->setItem(row, 0, title);
        taskTable->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(project->name)));
        taskTable->setItem(row, 2, new QTableWidgetItem(QString::fromStdString(member->name)));
        taskTable->setItem(row, 3, deadline);
        taskTable->setItem(row, 4, new QTableWidgetItem(QString::fromUtf8(priorityName(task.priority()))));
        taskTable->setItem(row, 5, new QTableWidgetItem(QString::fromUtf8(statusName(task.status()))));
    }

    void refreshTasks() {
        const int projectId = selectedId(projectList);
        const int memberId = selectedId(memberList);
        const int filter = statusFilter->currentData().toInt();
        const Project* project = manager.findProject(projectId);
        projectHeading->setText(project ? QString::fromStdString(project->name) : "Все проекты");
        renameProjectButton->setEnabled(projectId != 0);
        deleteProjectButton->setEnabled(projectId != 0);
        renameMemberButton->setEnabled(memberId != 0);
        deleteMemberButton->setEnabled(memberId != 0);
        addTaskButton->setEnabled(!manager.projects().empty() && !manager.members().empty());
        editTaskButton->setEnabled(false);
        deleteTaskButton->setEnabled(false);

        int done = 0;
        int inProgress = 0;
        int overdue = 0;
        const std::string today = QDate::currentDate().toString(Qt::ISODate).toStdString();
        taskTable->setRowCount(0);
        taskTable->setColumnHidden(1, projectId != 0);
        for (const Task& task : manager.tasks()) {
            if (projectId && task.projectId() != projectId) {
                continue;
            }
            if (memberId && task.memberId() != memberId) {
                continue;
            }
            if (filter && static_cast<int>(task.status()) != filter) {
                continue;
            }

            // Даты в формате ГГГГ-ММ-ДД можно сравнивать как строки.
            const bool late = task.status() != Status::Done && task.deadline() < today;
            if (late) {
                ++overdue;
            }
            if (task.status() == Status::Done) {
                ++done;
            } else if (task.status() == Status::InProgress) {
                ++inProgress;
            }
            addTaskRow(task, late);
        }

        statistics->setText(QString("Показано: %1     Выполнено: %2     В работе: %3     Просрочено: %4").arg(taskTable->rowCount()).arg(done).arg(inProgress).arg(overdue));
        QString message;
        if (manager.projects().empty()) {
            message = "Создайте проект, чтобы добавить задачи.";
        } else if (manager.members().empty()) {
            message = "Добавьте исполнителя, чтобы создать задачу.";
        } else if (taskTable->rowCount() == 0) {
            message = memberId || filter ? "Нет задач с выбранными фильтрами." : "Пока нет задач.";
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

    bool confirmRemoval(const QString& message) {
        QMessageBox box(QMessageBox::Warning, "Подтверждение удаления", message, QMessageBox::NoButton, this);
        box.setTextFormat(Qt::PlainText);
        auto* remove = box.addButton("Удалить", QMessageBox::DestructiveRole);
        auto* cancel = box.addButton("Отмена", QMessageBox::RejectRole);
        box.setDefaultButton(cancel);
        box.setEscapeButton(cancel);
        box.exec();
        return box.clickedButton() == remove;
    }

    void editProject(int id) {
        const Project* project = manager.findProject(id);
        const QString currentName = project ? QString::fromStdString(project->name) : QString();
        const QString name = QInputDialog::getText(this, project ? "Переименовать проект" : "Новый проект", "Название проекта", QLineEdit::Normal, currentName).trimmed();
        if (name.isEmpty() || name == currentName) {
            return;
        }

        TaskManager updated = manager;
        if (!project) {
            id = updated.addProject(name.toStdString());
        } else if (!updated.renameProject(id, name.toStdString())) {
            return;
        }
        if (id && saveChanges(std::move(updated))) {
            refreshLists(id, selectedId(memberList));
        }
    }

    void deleteProject() {
        const int id = selectedId(projectList);
        const Project* project = manager.findProject(id);
        if (!project) {
            return;
        }
        const int count = manager.projectTaskCount(id);
        QString message = QString("Удалить проект «%1»?").arg(QString::fromStdString(project->name));
        if (count > 0) {
            message += QString("\nБудут удалены все задачи проекта, включая скрытые фильтрами. Всего задач: %1.").arg(count);
        }
        if (!confirmRemoval(message)) {
            return;
        }
        TaskManager updated = manager;
        if (updated.deleteProject(id) && saveChanges(std::move(updated))) {
            refreshLists(0, selectedId(memberList));
        }
    }

    void editMember(int id) {
        const TeamMember* member = manager.findMember(id);
        const QString currentName = member ? QString::fromStdString(member->name) : QString();
        const QString name = QInputDialog::getText(this, member ? "Изменить имя" : "Новый исполнитель", "Имя исполнителя", QLineEdit::Normal, currentName).trimmed();
        if (name.isEmpty() || name == currentName) {
            return;
        }

        TaskManager updated = manager;
        if (!member) {
            id = updated.addMember(name.toStdString());
        } else if (!updated.renameMember(id, name.toStdString())) {
            return;
        }
        if (id && saveChanges(std::move(updated))) {
            refreshLists(selectedId(projectList), selectedId(memberList));
        }
    }

    void deleteMember() {
        const int id = selectedId(memberList);
        const TeamMember* member = manager.findMember(id);
        if (!member) {
            return;
        }
        TaskManager updated = manager;
        if (!updated.deleteMember(id)) {
            QMessageBox::information(this, "Исполнитель занят", "Сначала переназначьте или удалите все задачи исполнителя, включая завершённые. Для просмотра выберите «Все проекты» и «Все статусы».");
            return;
        }
        if (!confirmRemoval(QString("Удалить исполнителя «%1»?").arg(QString::fromStdString(member->name)))) {
            return;
        }
        if (saveChanges(std::move(updated))) {
            refreshLists(selectedId(projectList), 0);
        }
    }

    void deleteTask() {
        const int id = selectedTaskId();
        const Task* task = manager.findTask(id);
        if (!task || !confirmRemoval(QString("Удалить задачу «%1»?").arg(QString::fromStdString(task->title())))) {
            return;
        }
        TaskManager updated = manager;
        if (updated.deleteTask(id) && saveChanges(std::move(updated))) {
            refreshTasks();
        }
    }

    void openSelectedTask() {
        const Task* task = manager.findTask(selectedTaskId());
        if (task) {
            openTaskForm(task);
        }
    }

    void selectValue(QComboBox* box, int value) {
        const int index = box->findData(value);
        if (index >= 0) {
            box->setCurrentIndex(index);
        }
    }

    void openTaskForm(const Task* task) {
        const int taskId = task ? task->id() : 0;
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

        for (Priority level : {Priority::Low, Priority::Normal, Priority::High}) {
            priority->addItem(QString::fromUtf8(priorityName(level)), static_cast<int>(level));
        }
        addStatuses(*status);

        const int projectFilter = selectedId(projectList);
        const int memberFilter = selectedId(memberList);
        selectValue(projectBox, task ? task->projectId() : projectFilter);
        selectValue(memberBox, task ? task->memberId() : memberFilter);
        selectValue(priority, static_cast<int>(task ? task->priority() : Priority::Normal));

        if (task) {
            title->setText(QString::fromStdString(task->title()));
            deadline->setDate(QDate::fromString(QString::fromStdString(task->deadline()), Qt::ISODate));
            selectValue(status, static_cast<int>(task->status()));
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
            if (!taskId && statusFilter->currentData() != status->currentData()) {
                statusFilter->setCurrentIndex(0);
            }
            refreshLists(projectFilter ? projectId : 0, memberFilter ? memberId : 0);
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
