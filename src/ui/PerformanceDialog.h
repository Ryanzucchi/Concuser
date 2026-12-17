#pragma once

#include "core/Database.h"

#include <QDialog>
#include <QString>

namespace concuser {

class PerformanceDialog : public QDialog {
    Q_OBJECT

public:
    explicit PerformanceDialog(
        const Database& db,
        const QString& editaisDir,
        QWidget* parent = nullptr);
};

} // namespace concuser
