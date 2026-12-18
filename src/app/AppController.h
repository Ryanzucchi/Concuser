#pragma once

#include "core/Database.h"
#include "core/EditalLoader.h"
#include "core/Models.h"
#include "core/SeedLoader.h"

#include <QObject>
#include <QSettings>
#include <QVariantList>
#include <QVariantMap>
#include <QVector>

namespace concuser {

class AppController : public QObject {
    Q_OBJECT

    Q_PROPERTY(bool darkMode READ darkMode WRITE setDarkMode NOTIFY darkModeChanged)
    Q_PROPERTY(QVariantMap stats READ stats NOTIFY statsChanged)
    Q_PROPERTY(QVariantMap gamification READ gamification NOTIFY statsChanged)
    Q_PROPERTY(QVariantList packages READ packages NOTIFY packagesChanged)
    Q_PROPERTY(QVariantList disciplines READ disciplines NOTIFY packagesChanged)
    Q_PROPERTY(QVariantList orgaos READ orgaos NOTIFY packagesChanged)
    Q_PROPERTY(QVariantList editais READ editais CONSTANT)

    // Active study/exam session properties
    Q_PROPERTY(bool examMode READ examMode NOTIFY sessionChanged)
    Q_PROPERTY(bool examFinished READ examFinished NOTIFY sessionChanged)
    Q_PROPERTY(QString sessionTitle READ sessionTitle NOTIFY sessionChanged)
    Q_PROPERTY(int questionCount READ questionCount NOTIFY sessionChanged)
    Q_PROPERTY(int currentIndex READ currentIndex NOTIFY currentQuestionChanged)
    Q_PROPERTY(QVariantMap currentQuestion READ currentQuestion NOTIFY currentQuestionChanged)
    Q_PROPERTY(QVariantMap currentScratchpad READ currentScratchpad NOTIFY currentQuestionChanged)
    Q_PROPERTY(int sessionStreak READ sessionStreak NOTIFY statsChanged)
    Q_PROPERTY(int sessionXp READ sessionXp NOTIFY statsChanged)
    Q_PROPERTY(int examAnsweredCount READ examAnsweredCount NOTIFY examProgressChanged)
    Q_PROPERTY(QVariantMap lastExamResult READ lastExamResult NOTIFY sessionChanged)

public:
    explicit AppController(Database& db, const QString& editaisDir, QObject* parent = nullptr);

    bool darkMode() const { return m_darkMode; }
    void setDarkMode(bool dark);

    QVariantMap stats() const;
    QVariantMap gamification() const;
    QVariantList packages() const;
    QVariantList disciplines() const;
    QVariantList orgaos() const;
    QVariantList editais() const;

    bool examMode() const { return m_examMode; }
    bool examFinished() const { return m_examFinished; }
    QString sessionTitle() const { return m_sessionTitle; }
    int questionCount() const { return m_summaries.size(); }
    int currentIndex() const { return m_currentIndex; }
    QVariantMap currentQuestion() const;
    QVariantMap currentScratchpad() const;
    int sessionStreak() const { return m_sessionStreak; }
    int sessionXp() const { return m_sessionXp; }
    int examAnsweredCount() const { return m_examSelections.size(); }
    QVariantMap lastExamResult() const { return m_lastExamResult; }

    Q_INVOKABLE void refreshAll();
    Q_INVOKABLE void setHomePackageFilter(const QString& packageCode);
    Q_INVOKABLE QString homePackageFilter() const { return m_homePackageFilter; }

    // Session launchers
    Q_INVOKABLE bool startStudySession(const QString& packageCode, const QString& discipline);
    Q_INVOKABLE bool startOrgaoSession(const QString& packageCode, const QString& orgao, bool examMode);
    Q_INVOKABLE bool startWrongDrill();
    Q_INVOKABLE bool startBookmarksDrill();
    Q_INVOKABLE int countCustomSimulado(
        const QString& packageCode,
        const QString& banca,
        const QString& orgao,
        const QString& difficulty,
        const QStringList& disciplines,
        bool onlyPending,
        bool onlyBookmarked) const;
    Q_INVOKABLE bool startCustomSimulado(
        const QString& packageCode,
        const QString& banca,
        const QString& orgao,
        const QString& difficulty,
        const QStringList& disciplines,
        int limit,
        bool shuffle,
        bool onlyPending,
        bool onlyBookmarked,
        bool examMode);

    Q_INVOKABLE QVariantMap previewEditalCoverage(
        int editalIndex,
        const QString& packageCode,
        int desiredCount) const;
    Q_INVOKABLE bool startEditalSimulado(
        int editalIndex,
        const QString& packageCode,
        int desiredCount,
        bool examMode);

    // Question interaction
    Q_INVOKABLE void goToQuestion(int index);
    Q_INVOKABLE void nextQuestion();
    Q_INVOKABLE void prevQuestion();
    Q_INVOKABLE QVariantMap submitStudyAnswer(qint64 alternativeId, int elapsedSeconds);
    Q_INVOKABLE void selectExamAlternative(qint64 alternativeId, const QString& label, int elapsedSeconds);
    Q_INVOKABLE QVariantMap finalizeExam();
    Q_INVOKABLE void toggleBookmark(qint64 questionId);
    Q_INVOKABLE void saveScratchpad(qint64 questionId, const QString& strokesJson, const QString& typedNotes);

    // Active Recall helpers
    Q_INVOKABLE QVariantList getRecallQuestionsForCurrentSession(int maxItems = 30) const;
    Q_INVOKABLE QVariantList getRecallQuestionsForPackage(const QString& packageCode, int maxItems = 30) const;
    Q_INVOKABLE QString buildFadedRecallText(const QString& text, int level) const;
    Q_INVOKABLE QVariantMap evaluateRecallTyping(const QString& targetText, const QString& typedText, int level);

    // Performance & Packages
    Q_INVOKABLE QVariantList getDisciplinePerformance() const;
    Q_INVOKABLE QVariantList getRecurringWeaknesses() const;
    Q_INVOKABLE QVariantList getExamSessions() const;
    Q_INVOKABLE QVariantList getWrongAttemptHistory() const;
    Q_INVOKABLE QVariantList listBancas(const QString& packageCode = QString()) const;

    Q_INVOKABLE QVariantMap importPackageFromFile(const QString& fileUrlOrPath);
    Q_INVOKABLE QVariantMap removePackage(const QString& code);
    Q_INVOKABLE QVariantMap backupDatabaseToFile(const QString& destUrlOrPath) const;

signals:
    void darkModeChanged();
    void statsChanged();
    void packagesChanged();
    void sessionChanged();
    void currentQuestionChanged();
    void examProgressChanged();

private:
    QVariantMap questionToVariant(const Question& q) const;
    QStringList htmlCleanWords(const QString& text) const;
    static QString htmlToPlain(const QString& html);
    static QString normalizeWord(const QString& w);
    static QString localPathFromUrl(const QString& urlOrPath);

    Database& m_db;
    QString m_editaisDir;
    bool m_darkMode = false;
    QString m_homePackageFilter;

    QVector<EditalBlueprint> m_blueprints;
    QVector<QuestionSummary> m_summaries;
    int m_currentIndex = -1;

    bool m_examMode = false;
    bool m_examFinished = false;
    QString m_sessionTitle;
    QString m_sessionConfigJson;
    QHash<int64_t, QPair<int64_t, QString>> m_examSelections;
    QHash<int64_t, int> m_examElapsed;
    QVariantMap m_lastExamResult;

    int m_sessionStreak = 0;
    int m_sessionXp = 0;
};

} // namespace concuser
