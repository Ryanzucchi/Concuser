#pragma once

#include "core/Models.h"

#include <QFrame>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QVector>
#include <QWidget>
#include <optional>

namespace concuser {

class AlternativeCard : public QFrame {
    Q_OBJECT

public:
    enum class VisualState {
        Normal,
        Selected,
        Correct,
        Wrong,
        CorrectHighlight
    };

    explicit AlternativeCard(const Alternative& alt, QWidget* parent = nullptr);

    int64_t alternativeId() const { return m_alt.id; }
    QString label() const { return m_alt.label; }
    const Alternative& alternative() const { return m_alt; }

    void setVisualState(VisualState state);
    void setEliminated(bool eliminated);
    bool isEliminated() const { return m_eliminated; }
    void setInteractive(bool interactive);

    // Displays inline diagnosis directly inside this card after the question is answered.
    void showInlineDiagnosis(
        bool wasSelected,
        const QString& generalCommentHtml = QString());
    void hideInlineDiagnosis();

signals:
    void clicked(int64_t alternativeId);

protected:
    void mousePressEvent(QMouseEvent* event) override;

private:
    void refreshStyle();

    Alternative m_alt;
    VisualState m_state = VisualState::Normal;
    bool m_eliminated = false;
    bool m_interactive = true;

    QLabel* m_badgeLabel = nullptr;
    QLabel* m_textLabel = nullptr;
    QLabel* m_rolePill = nullptr;
    QFrame* m_diagDrawer = nullptr;
    QLabel* m_diagBodyLabel = nullptr;
};

class QuestionView : public QWidget {
    Q_OBJECT

public:
    enum class Mode {
        Study,
        Exam
    };

    explicit QuestionView(QWidget* parent = nullptr);

    void setQuestion(
        const Question& question,
        int indexOneBased,
        int totalCount,
        const std::optional<AttemptRecord>& latestAttempt,
        int totalAttemptCount,
        Mode mode = Mode::Study,
        int64_t examSelectedAltId = 0,
        bool isBookmarked = false);

    void selectAlternativeByShortcut(const QString& labelOrDigit);
    void triggerSubmit();

signals:
    void answerSubmitted(int64_t questionId, int64_t alternativeId, const QString& label, bool isCorrect);
    void examSelectionChanged(int64_t questionId, int64_t alternativeId, const QString& label);
    void bookmarkToggled(int64_t questionId, bool bookmarked);
    void activeRecallRequested(const Question& question);

private:
    void rebuildAlternatives();
    void selectAlternative(int64_t alternativeId);
    void showDiagnosisForSelection(const Alternative& selectedAlt, const QString& answeredAt = QString());
    void resetForRetry();
    void updateActionButtons();

    Question m_question;
    Mode m_mode = Mode::Study;
    int64_t m_selectedAltId = 0;
    bool m_answered = false;
    int m_attemptCount = 0;

    QScrollArea* m_scrollArea = nullptr;
    QProgressBar* m_progressBar = nullptr;
    QLabel* m_positionLabel = nullptr;
    QLabel* m_sourceLabel = nullptr;
    QPushButton* m_bookmarkBtn = nullptr;
    QLabel* m_statusBadge = nullptr;
    QLabel* m_tagsLabel = nullptr;

    QFrame* m_supportCard = nullptr;
    QPushButton* m_supportToggleBtn = nullptr;
    QLabel* m_supportContentLabel = nullptr;

    QLabel* m_statementLabel = nullptr;
    QLabel* m_mediaLabel = nullptr;

    QWidget* m_alternativesContainer = nullptr;
    QVBoxLayout* m_alternativesLayout = nullptr;
    QVector<AlternativeCard*> m_altCards;

    QPushButton* m_submitBtn = nullptr;
    QPushButton* m_retryBtn = nullptr;
    QPushButton* m_recallBtn = nullptr;
    QLabel* m_verdictBanner = nullptr;
};

} // namespace concuser
