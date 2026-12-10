#include "mainwindow.h"

#include <QComboBox>
#include <QDebug>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTableView>
#include <QVBoxLayout>
#include <QStandardItemModel>

MainWindow::MainWindow(QWidget* parent)
    : QWidget(parent)
{
    setupUi();

    QString error;
    if (!m_db.open(&error)) {
        qDebug() << "!!! DB OPEN ERROR:" << error;
        return;
    }
    m_pathLabel->setText(QStringLiteral("Файл данных: %1").arg(m_db.path()));

    if (!m_db.seedIfEmpty(&error)) {
        qDebug() << "!!! SEED ERROR:" << error;
    }

    m_model = new QStandardItemModel(this);
    m_model->setHorizontalHeaderLabels({ "Имя", "Телефон", "Почта", "Группа" });

    m_view->setModel(m_model);
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_view->setSortingEnabled(true);
    m_view->horizontalHeader()->setStretchLastSection(true);

    updateTableModel();
    refreshGroups();
    refreshStatus();
    log(QStringLiteral("[INIT] телефонная книга готова (JSON-хранилище)"));
}

MainWindow::~MainWindow()
{
    qDebug() << "[DESTROY] MainWindow";
}

void MainWindow::setupUi()
{
    setWindowTitle(QStringLiteral("Телефонная книга (демо)"));
    resize(980, 640);

    m_rootLayout = new QVBoxLayout(this);
    m_rootLayout->setContentsMargins(10, 10, 10, 10);
    m_rootLayout->setSpacing(8);

    m_pathLabel = new QLabel(this);
    m_rootLayout->addWidget(m_pathLabel);

    auto* filterRow = new QHBoxLayout();
    m_search = new QLineEdit(this);
    m_search->setPlaceholderText(QStringLiteral("Поиск по имени..."));
    m_groupFilter = new QComboBox(this);
    m_groupFilter->addItem(QStringLiteral("Все группы"), QString());

    filterRow->addWidget(new QLabel(QStringLiteral("Поиск:"), this));
    filterRow->addWidget(m_search, 1);
    filterRow->addWidget(new QLabel(QStringLiteral("Группа:"), this));
    filterRow->addWidget(m_groupFilter);
    m_rootLayout->addLayout(filterRow);

    m_view = new QTableView(this);
    m_rootLayout->addWidget(m_view, 1);

    auto* btn1 = new QHBoxLayout();
    m_addBtn = new QPushButton(QStringLiteral("Добавить..."), this);
    m_removeBtn = new QPushButton(QStringLiteral("Удалить выделенные"), this);
    m_submitBtn = new QPushButton(QStringLiteral("Сохранить правки"), this);
    m_revertBtn = new QPushButton(QStringLiteral("Отменить правки"), this);
    m_refreshBtn = new QPushButton(QStringLiteral("Обновить"), this);
    btn1->addWidget(m_addBtn);
    btn1->addWidget(m_removeBtn);
    btn1->addWidget(m_submitBtn);
    btn1->addWidget(m_revertBtn);
    btn1->addWidget(m_refreshBtn);
    btn1->addStretch();
    m_rootLayout->addLayout(btn1);

    auto* btn2 = new QHBoxLayout();
    m_bulkBtn = new QPushButton(QStringLiteral("Пакетная вставка"), this);
    m_rollbackBtn = new QPushButton(QStringLiteral("Демо отката"), this);
    m_errorBtn = new QPushButton(QStringLiteral("Демо ошибки"), this);
    btn2->addWidget(m_bulkBtn);
    btn2->addWidget(m_rollbackBtn);
    btn2->addWidget(m_errorBtn);
    btn2->addStretch();
    m_rootLayout->addLayout(btn2);

    m_status = new QLabel(this);
    m_rootLayout->addWidget(m_status);

    m_log = new QPlainTextEdit(this);
    m_log->setReadOnly(true);
    m_log->setMaximumHeight(140);
    m_rootLayout->addWidget(m_log);

    connect(m_addBtn, &QPushButton::clicked, this, &MainWindow::addContact);
    connect(m_removeBtn, &QPushButton::clicked, this, &MainWindow::removeSelected);
    connect(m_submitBtn, &QPushButton::clicked, this, &MainWindow::submitChanges);
    connect(m_revertBtn, &QPushButton::clicked, this, &MainWindow::revertChanges);
    connect(m_refreshBtn, &QPushButton::clicked, this, &MainWindow::refresh);
    connect(m_bulkBtn, &QPushButton::clicked, this, &MainWindow::bulkInsertDemo);
    connect(m_rollbackBtn, &QPushButton::clicked, this, &MainWindow::rollbackDemo);
    connect(m_errorBtn, &QPushButton::clicked, this, &MainWindow::missingTableDemo);

    connect(m_search, &QLineEdit::textChanged, this, &MainWindow::applyFilter);
    connect(m_groupFilter, &QComboBox::currentIndexChanged, this, &MainWindow::applyFilter);
}

void MainWindow::log(const QString& line)
{
    m_log->appendPlainText(line);
    qDebug().noquote() << line;
}

void MainWindow::warn(const QString& message)
{
    m_status->setText(message);
    log(QStringLiteral("[WARN] %1").arg(message));
}

bool MainWindow::modelReady() const { return m_model != nullptr; }

void MainWindow::refreshGroups()
{
    const QString current = m_groupFilter->currentData().toString();
    m_groupFilter->blockSignals(true);
    m_groupFilter->clear();
    m_groupFilter->addItem(QStringLiteral("Все группы"), QString());
    for (const QString& g : m_db.groups())
        m_groupFilter->addItem(g, g);
    int idx = m_groupFilter->findData(current);
    m_groupFilter->setCurrentIndex(idx >= 0 ? idx : 0);
    m_groupFilter->blockSignals(false);
}

void MainWindow::refreshStatus()
{
    m_status->setText(QStringLiteral("Всего контактов: %1").arg(m_db.contactCount()));
}

void MainWindow::updateTableModel()
{
    m_model->removeRows(0, m_model->rowCount());
    for (const auto& c : m_db.contacts()) {
        QList<QStandardItem*> row;
        row.append(new QStandardItem(c.name));
        row.append(new QStandardItem(c.phone));
        row.append(new QStandardItem(c.email));
        row.append(new QStandardItem(c.group));
        m_model->appendRow(row);
    }
}

void MainWindow::applyFilter()
{
    if (!modelReady()) return;

    QString search = m_search->text().trimmed().toLower();
    QString group = m_groupFilter->currentData().toString();

    m_model->removeRows(0, m_model->rowCount());
    for (const auto& c : m_db.contacts()) {
        bool matchName = search.isEmpty() || c.name.toLower().contains(search);
        bool matchGroup = group.isEmpty() || c.group == group;

        if (matchName && matchGroup) {
            QList<QStandardItem*> row;
            row.append(new QStandardItem(c.name));
            row.append(new QStandardItem(c.phone));
            row.append(new QStandardItem(c.email));
            row.append(new QStandardItem(c.group));
            m_model->appendRow(row);
        }
    }
    refreshStatus();
    log(QStringLiteral("[FILTER] Поиск: '%1', Группа: '%2'").arg(search, group));
}

void MainWindow::refresh()
{
    updateTableModel();
    refreshGroups();
    refreshStatus();
    log(QStringLiteral("[REFRESH] Контактов: %1").arg(m_db.contactCount()));
}

void MainWindow::addContact()
{
    if (!modelReady()) return;

    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("Новый контакт"));
    auto* form = new QFormLayout(&dialog);

    auto* nameEdit = new QLineEdit(&dialog);
    auto* phoneEdit = new QLineEdit(&dialog);
    auto* emailEdit = new QLineEdit(&dialog);
    auto* groupEdit = new QLineEdit(&dialog);
    groupEdit->setText(QStringLiteral("Общие"));

    form->addRow(QStringLiteral("Имя:"), nameEdit);
    form->addRow(QStringLiteral("Телефон:"), phoneEdit);
    form->addRow(QStringLiteral("Почта:"), emailEdit);
    form->addRow(QStringLiteral("Группа:"), groupEdit);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    form->addRow(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() != QDialog::Accepted) return;

    Contact c{ nameEdit->text().trimmed(), phoneEdit->text().trimmed(),
              emailEdit->text().trimmed(), groupEdit->text().trimmed() };
    m_db.addContact(c);
    log(QStringLiteral("[ADD] %1").arg(c.name));
    refresh();
}

void MainWindow::removeSelected()
{
    if (!modelReady()) return;

    QModelIndexList rows = m_view->selectionModel()->selectedRows();
    if (rows.isEmpty()) return;

    if (QMessageBox::question(this, QStringLiteral("Удалить"),
        QStringLiteral("Удалить выбранные строки (%1)?").arg(rows.size()))
        != QMessageBox::Yes) return;

    // Сортируем по убыванию, чтобы удалять с конца
    std::sort(rows.begin(), rows.end(), [](const QModelIndex& a, const QModelIndex& b) {
        return a.row() > b.row();
        });

    for (const auto& idx : rows) {
        m_db.removeContact(idx.row());
    }
    log(QStringLiteral("[DELETE] Удалено строк: %1").arg(rows.size()));
    refresh();
}

void MainWindow::submitChanges()
{
    // В JSON-версии изменения сохраняются сразу, кнопка просто обновляет
    log(QStringLiteral("[SUBMIT] Данные уже сохранены в файл"));
    refresh();
}

void MainWindow::revertChanges()
{
    // Перечитываем из файла
    m_db.open(nullptr);
    log(QStringLiteral("[REVERT] Данные перечитаны из файла"));
    refresh();
}

void MainWindow::bulkInsertDemo()
{
    const QList<Contact> batch = {
        { "Пакетов Пётр", "+79990000001", "batch1@example.com", "Пакет" },
        { "Пакетова Анна", "+79990000002", "batch2@example.com", "Пакет" },
        { "Пакетов Олег", "+79990000003", "batch3@example.com", "Пакет" }
    };
    m_db.bulkInsert(batch);
    log(QStringLiteral("[BULK] Вставлено: %1").arg(batch.size()));
    refresh();
}

void MainWindow::rollbackDemo()
{
    QMessageBox::information(this, "Демо", "В этой версии используется прямое сохранение в JSON, транзакции не поддерживаются.");
}

void MainWindow::missingTableDemo()
{
    QMessageBox::information(this, "Демо", "Ошибка схемы (таблица) не актуальна для JSON-хранилища.");
}