#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QWidget>
#include <QStandardItemModel>
#include "database.h"

class QTableView;
class QLineEdit;
class QComboBox;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QVBoxLayout;

class MainWindow : public QWidget
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

private slots:
    void addContact();
    void removeSelected();
    void submitChanges(); // Заглушка или перерисовка
    void revertChanges(); // Заглушка или перерисовка
    void refresh();
    void applyFilter();
    void bulkInsertDemo();
    void rollbackDemo();
    void missingTableDemo();

private:
    void setupUi();
    void log(const QString& line);
    void warn(const QString& message);
    void refreshGroups();
    void refreshStatus();
    void updateTableModel();
    bool modelReady() const;

    Database m_db;
    QStandardItemModel* m_model = nullptr;

    QTableView* m_view = nullptr;
    QLineEdit* m_search = nullptr;
    QComboBox* m_groupFilter = nullptr;
    QLabel* m_status = nullptr;
    QLabel* m_pathLabel = nullptr;
    QPlainTextEdit* m_log = nullptr;

    QPushButton* m_addBtn = nullptr;
    QPushButton* m_removeBtn = nullptr;
    QPushButton* m_submitBtn = nullptr;
    QPushButton* m_revertBtn = nullptr;
    QPushButton* m_refreshBtn = nullptr;
    QPushButton* m_bulkBtn = nullptr;
    QPushButton* m_rollbackBtn = nullptr;
    QPushButton* m_errorBtn = nullptr;

    QVBoxLayout* m_rootLayout = nullptr;
};

#endif // MAINWINDOW_H