#pragma once

#include "core/Database.h"
#include "core/Models.h"

#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QTableWidget>
#include <QWidget>

namespace concuser {

class HomeView : public QWidget {
    Q_OBJECT

public:
    explicit HomeView(const Database& db, QWidget* parent = nullptr);

    void refresh(const QString& preferredPackageCode = QString());
    QString selectedPackageCode() const;
    void setDarkToggleChecked(bool checked);

signals:
    void startFreeStudyRequested(const QString& packageCode, const QString& discipline);
    void startOrgaoStudyRequested(const QString& packageCode, const QString& orgao, bool examMode);
    void startNewSimuladoRequested(const QString& packageCode);
    void startActiveRecallRequested(const QString& packageCode);
    void startWrongDrillRequested();
    void startBookmarksDrillRequested();
    void openPerformanceRequested();
    void openPackagesRequested();
    void darkModeToggled(bool enabled);

private:
    void setupUi();
    void reloadData();

    const Database& m_db;

    QComboBox* m_packageCombo = nullptr;
    QPushButton* m_perfBtn = nullptr;
    QPushButton* m_packagesBtn = nullptr;
    QPushButton* m_themeBtn = nullptr;

    QLabel* m_levelBadgeLabel = nullptr;
    QLabel* m_xpTextLabel = nullptr;
    QProgressBar* m_xpBar = nullptr;
    QLabel* m_streakPillLabel = nullptr;
    QLabel* m_dailyGoalTextLabel = nullptr;
    QProgressBar* m_dailyGoalBar = nullptr;
    QLabel* m_badgesLabel = nullptr;

    QLabel* m_kpiTotalLabel = nullptr;
    QLabel* m_kpiAnsweredLabel = nullptr;
    QLabel* m_kpiAccuracyLabel = nullptr;
    QLabel* m_kpiWrongLabel = nullptr;
    QLabel* m_kpiBookmarkedLabel = nullptr;

    QPushButton* m_freeStudyBtn = nullptr;
    QPushButton* m_simuladoBtn = nullptr;
    QPushButton* m_recallBtn = nullptr;
    QPushButton* m_wrongDrillBtn = nullptr;
    QPushButton* m_bookmarksBtn = nullptr;

    QLineEdit* m_discSearchEdit = nullptr;
    QLineEdit* m_orgaoSearchEdit = nullptr;
    QTableWidget* m_disciplinesTable = nullptr;
    QTableWidget* m_orgaosTable = nullptr;
};

} // namespace concuser
