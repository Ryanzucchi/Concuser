#pragma once

#include "core/Database.h"
#include "core/Models.h"

#include <QDialog>
#include <QString>
#include <QVector>

namespace concuser {

class PerformanceDialog : public QDialog {
    Q_OBJECT

public:
    explicit PerformanceDialog(
        const Database& db,
        const QString& editaisDir,
        QWidget* parent = nullptr);

    bool drillWrongRequested() const { return m_drillRequested; }
    QVector<QuestionSummary> wrongQuestionsForDrill() const { return m_wrongQuestions; }

private:
    bool m_drillRequested = false;
    QVector<QuestionSummary> m_wrongQuestions;
};

} // namespace concuser
