#pragma once

#include "core/Database.h"

#include <QDialog>
#include <QPushButton>
#include <QTableWidget>

namespace concuser {

class PackageManagerDialog : public QDialog {
    Q_OBJECT

public:
    explicit PackageManagerDialog(Database& db, QWidget* parent = nullptr);

    bool packagesChanged() const { return m_changed; }
    QString lastImportedCode() const { return m_lastImportedCode; }

private:
    void refreshTable();
    void importPackage();
    void removeSelectedPackage();
    void backupDatabase();

    Database& m_db;
    bool m_changed = false;
    QString m_lastImportedCode;

    QTableWidget* m_table = nullptr;
    QPushButton* m_removeBtn = nullptr;
};

} // namespace concuser
