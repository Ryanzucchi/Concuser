#pragma once

#include "core/Models.h"

#include <QPair>
#include <QString>
#include <QStringList>
#include <QVector>
#include <optional>
#include <sqlite3.h>

namespace concuser {

class Database {
public:
    Database() = default;
    ~Database();

    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    bool open(const QString& dbPath, QString* errorOut = nullptr);
    void close();
    bool isOpen() const { return m_db != nullptr; }

    bool initializeSchema(const QString& schemaSqlPath, QString* errorOut = nullptr);
    bool execSql(const QString& sql, QString* errorOut = nullptr);

    QVector<PackageInfo> listPackages() const;
    bool hasPackage(const QString& code) const;
    bool hasPackageVersion(const QString& code, const QString& version) const;
    bool removePackagePreservingHistory(const QString& code, QString* errorOut = nullptr);
    bool backupToFile(const QString& destPath, QString* errorOut = nullptr) const;

    QStringList listTaxonomiesByKind(const QString& kind, const QString& packageCodeFilter = QString()) const;
    QStringList listDisciplines(const QString& packageCodeFilter = QString()) const;
    QVector<QPair<QString, int>> listDisciplinesWithCounts(const QString& packageCodeFilter = QString()) const;
    QVector<QPair<QString, int>> listOrgaosWithCounts(const QString& packageCodeFilter = QString()) const;
    int countBookmarkedQuestions() const;

    QVector<QuestionSummary> listQuestionSummaries(
        const QString& disciplineFilter = QString(),
        const QString& packageCodeFilter = QString()) const;

    QVector<QuestionSummary> queryFilteredQuestions(const ExamFilter& filter) const;
    int countFilteredQuestions(const ExamFilter& filter) const;

    std::optional<Question> getQuestionById(int64_t questionId) const;
    std::optional<Question> getQuestionByExternalKey(const QString& externalKey) const;

    int64_t createExamSession(
        const QString& title,
        const QString& mode,
        const QString& configJson = QStringLiteral("{}"),
        QString* errorOut = nullptr);
    bool finishExamSession(int64_t sessionId, QString* errorOut = nullptr);
    QVector<ExamSessionSummary> listExamSessions(int limit = 30) const;

    bool recordAttempt(
        int64_t questionId,
        int64_t selectedAlternativeId,
        const QString& selectedLabel,
        bool isCorrect,
        const QString& mode,
        int elapsedSeconds,
        QString* errorOut = nullptr,
        int64_t sessionId = 0);

    std::optional<AttemptRecord> getLatestAttempt(int64_t questionId) const;
    QVector<AttemptRecord> getAttemptHistory(int64_t questionId) const;

    ScratchpadData loadScratchpad(int64_t questionId) const;
    bool saveScratchpad(const ScratchpadData& data, QString* errorOut = nullptr);

    bool isBookmarked(int64_t questionId) const;
    bool setBookmarked(int64_t questionId, bool bookmarked, QString* errorOut = nullptr);

    StudyStats getStudyStats() const;
    GamificationStats getGamificationStats(int dailyGoal = 20) const;
    QVector<PerformanceBucket> getDisciplinePerformance() const;
    QVector<PerformanceBucket> getTopicPerformance(int limit = 40) const;
    QVector<RecurringWeakness> getRecurringWeaknesses(int minErrors = 2, int limit = 25) const;
    QVector<WrongAttemptDetail> getWrongAttemptHistory(int limit = 100) const;
    QVector<QuestionSummary> listWrongQuestionSummaries() const;

    sqlite3* rawHandle() const { return m_db; }

private:
    QVector<Alternative> loadAlternatives(int64_t questionId) const;
    QVector<TaxonomyTag> loadTaxonomies(int64_t questionId) const;

    sqlite3* m_db = nullptr;
};

} // namespace concuser
