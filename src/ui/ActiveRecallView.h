#pragma once

#include "core/Models.h"

#include <QComboBox>
#include <QLabel>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QWidget>

namespace concuser {

class ActiveRecallView : public QWidget {
    Q_OBJECT

public:
    explicit ActiveRecallView(QWidget* parent = nullptr);

    void setQuestionList(const QVector<Question>& questions, int startIndex = 0);
    void setSingleQuestion(const Question& question);

signals:
    void backRequested();
    void levelCompleted(int level, double accuracyPercent);

private:
    enum class SourceKind {
        QuestionAndCorrectAnswer = 0,
        DetailedExplanation = 1,
        QuestionAndDetailedExplanation = 2
    };

    void setupUi();
    void loadCurrentQuestion();
    void rebuildPromptDisplay();
    void checkTypedText();
    void advanceLevel();
    void repeatLevel();

    QString currentTargetPlainText() const;
    QString buildFadedText(const QString& text, int level) const;
    static QString htmlToPlain(const QString& html);
    static QString normalizeWord(const QString& w);

    QVector<Question> m_questions;
    int m_index = 0;
    int m_level = 1; // 1..5
    bool m_peekMode = false;

    QPushButton* m_backBtn = nullptr;
    QPushButton* m_prevQBtn = nullptr;
    QPushButton* m_nextQBtn = nullptr;
    QLabel* m_headerTitle = nullptr;
    QComboBox* m_sourceCombo = nullptr;
    QLabel* m_levelBadge = nullptr;
    QProgressBar* m_levelBar = nullptr;

    QLabel* m_questionAnchorLabel = nullptr;
    QLabel* m_modelDisplayLabel = nullptr;
    QPushButton* m_peekBtn = nullptr;

    QPlainTextEdit* m_typingEdit = nullptr;
    QLabel* m_liveCounterLabel = nullptr;
    QLabel* m_feedbackLabel = nullptr;

    QPushButton* m_checkBtn = nullptr;
    QPushButton* m_repeatBtn = nullptr;
    QPushButton* m_nextLevelBtn = nullptr;
};

} // namespace concuser
