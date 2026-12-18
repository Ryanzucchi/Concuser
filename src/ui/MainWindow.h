#pragma once

#include "core/Database.h"
#include "core/Models.h"
#include "ui/ActiveRecallView.h"
#include "ui/HomeView.h"
#include "ui/QuestionView.h"
#include "ui/ScratchpadPanel.h"

#include <QComboBox>
#include <QElapsedTimer>
#include <QFrame>
#include <QHash>
#include <QLabel>
#include <QMainWindow>
#include <QPushButton>
#include <QSplitter>
#include <QStackedWidget>
#include <QTimer>
#include <QVector>

namespace concuser {

struct ExamDraftAnswer {
    int64_t alternativeId = 0;
    QString label;
    int elapsedSeconds = 0;
};

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(
        Database& db,
        const QString& editaisDir,
        const QString& initialPackageCode = QString(),
        QWidget* parent = nullptr);

    int loadedQuestionCount() const { return m_summaries.size(); }

protected:
    void closeEvent(QCloseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private:
    void setupUi();
    void reloadPackages(const QString& selectPackageCode = QString());
    void reloadDisciplines();
    void reloadQuestionList(int64_t preserveQuestionId = 0);
    void loadQuestionAtIndex(int index);
    void refreshQuestionSelectorLabels();
    void refreshStatsBanner();
    void handleAnswerSubmitted(int64_t questionId, int64_t altId, const QString& label, bool isCorrect);
    void handleExamSelectionChanged(int64_t questionId, int64_t altId, const QString& label);
    void handleBookmarkToggled(int64_t questionId, bool bookmarked);
    void handleSaveScratchpad(const ScratchpadData& data);
    void openPackageManagerDialog();
    void openSimuladoDialog(const QString& overridePkgCode = QString());
    void openPerformanceDialog();
    void toggleDarkMode(bool enabled);
    void goHome();
    void openFreeStudy(const QString& packageCode, const QString& discipline);
    void openOrgaoSession(const QString& packageCode, const QString& orgao, bool examMode);
    void openWrongDrill();
    void openBookmarksDrill();
    void openActiveRecallForPackage(const QString& packageCode);
    void openActiveRecallForQuestion(const Question& question);
    void startExamMode(
        const QString& title,
        const QString& configJson,
        const QVector<QuestionSummary>& questions);
    void startCustomStudySession(const QString& title, const QVector<QuestionSummary>& questions);
    void finalizeExam();
    void exitSimuladoToFreeStudy();
    void updateExamBanner();

    Database& m_db;
    QString m_editaisDir;
    QVector<QuestionSummary> m_summaries;
    int m_currentIndex = -1;
    QElapsedTimer m_questionTimer;

    // Exam mode state
    bool m_examModeActive = false;
    bool m_customSessionActive = false;
    QString m_activeSessionTitle;
    QString m_activeSessionConfigJson;
    QHash<int64_t, ExamDraftAnswer> m_examAnswers;
    QElapsedTimer m_examTotalTimer;
    QTimer* m_examClockTimer = nullptr;
    int m_sessionStreak = 0;
    int m_sessionXp = 0;

    QStackedWidget* m_stack = nullptr;
    HomeView* m_homeView = nullptr;
    QWidget* m_workspacePage = nullptr;
    ActiveRecallView* m_recallView = nullptr;
    QWidget* m_recallReturnPage = nullptr;

    QPushButton* m_homeBtn = nullptr;
    QLabel* m_modePill = nullptr;
    QComboBox* m_packageCombo = nullptr;
    QComboBox* m_disciplineCombo = nullptr;
    QComboBox* m_questionCombo = nullptr;
    QPushButton* m_prevBtn = nullptr;
    QPushButton* m_nextBtn = nullptr;
    QPushButton* m_simuladoBtn = nullptr;
    QPushButton* m_perfBtn = nullptr;
    QPushButton* m_packagesBtn = nullptr;
    QPushButton* m_themeBtn = nullptr;
    QPushButton* m_toggleScratchpadBtn = nullptr;
    QLabel* m_statsLabel = nullptr;

    // Active Simulado / Exam bar
    QFrame* m_examBar = nullptr;
    QLabel* m_examInfoLabel = nullptr;
    QLabel* m_examClockLabel = nullptr;
    QPushButton* m_finishExamBtn = nullptr;
    QPushButton* m_exitExamBtn = nullptr;

    QSplitter* m_splitter = nullptr;
    QuestionView* m_questionView = nullptr;
    ScratchpadPanel* m_scratchpadPanel = nullptr;
};

} // namespace concuser
