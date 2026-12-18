#pragma once

#include <QString>
#include <QStringList>
#include <QVector>
#include <cstdint>
#include <optional>

namespace concuser {

struct TaxonomyTag {
    int64_t id = 0;
    QString kind; // banca, orgao, cargo, disciplina, assunto
    QString name;
};

struct Alternative {
    int64_t id = 0;
    int64_t questionId = 0;
    int sortOrder = 0;
    QString label;
    QString contentHtml;
    bool isCorrect = false;
    QString errorReason;          // motivo_erro
    QString correctJustification; // justificativa_correta
    QString reviewTopic;          // assunto_revisao
};

struct Question {
    int64_t id = 0;
    QString externalKey;
    QString format; // multiple_choice, true_false, essay
    QString statementHtml;
    QString supportTextHtml;
    QString mediaPath;
    QString difficulty; // facil, media, dificil
    int year = 0;
    QString sourceReference;
    QString generalCommentHtml;
    QVector<Alternative> alternatives;
    QVector<TaxonomyTag> taxonomies;

    QStringList tagsByKind(const QString& kind) const {
        QStringList result;
        for (const auto& tag : taxonomies) {
            if (tag.kind == kind) {
                result.append(tag.name);
            }
        }
        return result;
    }

    const Alternative* correctAlternative() const {
        for (const auto& alt : alternatives) {
            if (alt.isCorrect) {
                return &alt;
            }
        }
        return nullptr;
    }

    const Alternative* findAlternativeById(int64_t altId) const {
        for (const auto& alt : alternatives) {
            if (alt.id == altId) {
                return &alt;
            }
        }
        return nullptr;
    }

    const Alternative* findAlternativeByLabel(const QString& label) const {
        for (const auto& alt : alternatives) {
            if (alt.label.compare(label, Qt::CaseInsensitive) == 0) {
                return &alt;
            }
        }
        return nullptr;
    }
};

struct QuestionSummary {
    int64_t id = 0;
    QString externalKey;
    QString sourceReference;
    QString primaryDiscipline;
    QString difficulty;
    QString format;
    int attemptCount = 0;
    bool hasAttempts = false;
    bool lastAttemptCorrect = false;
    bool hasScratchpad = false;
    bool isBookmarked = false;
};

struct AttemptRecord {
    int64_t id = 0;
    int64_t sessionId = 0;
    int64_t questionId = 0;
    int64_t selectedAlternativeId = 0;
    QString selectedLabel;
    bool isCorrect = false;
    QString mode; // study, exam
    int elapsedSeconds = 0;
    QString answeredAt;
};

struct ScratchpadData {
    int64_t questionId = 0;
    QString strokesJson = QStringLiteral("[]");
    QString typedNotes;
    QString updatedAt;
};

struct StudyStats {
    int totalQuestions = 0;
    int answeredDistinctQuestions = 0;
    int totalAttempts = 0;
    int correctAttempts = 0;
    int wrongAttempts = 0;
    double avgElapsedSeconds = 0.0;

    double accuracyPercent() const {
        if (totalAttempts <= 0) {
            return 0.0;
        }
        return (static_cast<double>(correctAttempts) * 100.0) / static_cast<double>(totalAttempts);
    }
};

struct PackageInfo {
    int64_t id = 0;
    QString code;
    QString name;
    QString description;
    QString version;
    QString source;
    int questionCount = 0;
};

struct PackageImportResult {
    bool ok = false;
    QString error;
    QString packageCode;
    int insertedQuestions = 0;
    int updatedQuestions = 0;
};

// ---------------- Passo 3: Simulados, Desempenho e Editais ----------------

struct ExamFilter {
    QString packageCode;
    QString banca;
    QString orgao;
    QStringList disciplines;
    QString difficulty; // "", "facil", "media", "dificil"
    int limit = 20;
    bool shuffle = true;
    bool onlyUnansweredOrWrong = false;
    bool onlyBookmarked = false;
};

struct ExamSessionSummary {
    int64_t id = 0;
    QString title;
    QString mode; // study, exam
    QString startedAt;
    QString finishedAt;
    int totalAnswered = 0;
    int correctCount = 0;
    int wrongCount = 0;
    int totalElapsedSeconds = 0;

    double accuracyPercent() const {
        if (totalAnswered <= 0) {
            return 0.0;
        }
        return (static_cast<double>(correctCount) * 100.0) / static_cast<double>(totalAnswered);
    }
};

struct PerformanceBucket {
    QString name;
    int totalAttempts = 0;
    int correctAttempts = 0;
    int wrongAttempts = 0;
    double avgElapsedSeconds = 0.0;

    double accuracyPercent() const {
        if (totalAttempts <= 0) {
            return 0.0;
        }
        return (static_cast<double>(correctAttempts) * 100.0) / static_cast<double>(totalAttempts);
    }
};

struct RecurringWeakness {
    QString topic;
    QString discipline;
    int wrongCount = 0;
    int totalAttempts = 0;
    QString lastWrongAt;
    QString sampleErrorReason;
};

struct WrongAttemptDetail {
    int64_t attemptId = 0;
    int64_t questionId = 0;
    QString sourceReference;
    QString discipline;
    QString selectedLabel;
    QString correctLabel;
    QString errorReason;
    QString reviewTopic;
    QString answeredAt;
};

struct AchievementBadge {
    QString id;
    QString icon;
    QString title;
    QString description;
    bool unlocked = false;
};

struct GamificationStats {
    int totalXp = 0;
    int level = 1;
    QString levelTitle;
    int currentLevelXp = 0;
    int nextLevelXp = 250;
    int streakDays = 0;
    int todayAnswered = 0;
    int dailyGoal = 20;
    int finishedExams = 0;
    QVector<AchievementBadge> badges;

    int levelProgressPercent() const {
        if (nextLevelXp <= 0) {
            return 100;
        }
        return std::min(100, (currentLevelXp * 100) / nextLevelXp);
    }

    int dailyGoalPercent() const {
        if (dailyGoal <= 0) {
            return 100;
        }
        return std::min(100, (todayAnswered * 100) / dailyGoal);
    }
};

struct EditalDisciplineSpec {
    QString blockName;
    QString name;
    int weight = 1;
    QStringList topics;
};

struct EditalBlueprint {
    QString code;
    QString orgao;
    QString banca;
    QString cargo;
    QString sourcePath;
    int totalExamQuestions = 60;
    QVector<EditalDisciplineSpec> disciplines;
};

struct EditalCoverageItem {
    QString blockName;
    QString discipline;
    int weight = 1;
    int targetCount = 0;
    int availableInDb = 0;
    int selectedCount = 0;
    int missingCount = 0;
};

struct EditalCoverageReport {
    EditalBlueprint blueprint;
    int totalTarget = 0;
    int totalSelected = 0;
    int totalMissing = 0;
    QVector<EditalCoverageItem> items;
    QVector<QuestionSummary> selectedQuestions;
};

} // namespace concuser
