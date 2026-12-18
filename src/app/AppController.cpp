#include "app/AppController.h"

#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSet>
#include <QTextDocumentFragment>
#include <QUrl>
#include <algorithm>

namespace concuser {

AppController::AppController(Database& db, const QString& editaisDir, QObject* parent)
    : QObject(parent), m_db(db), m_editaisDir(editaisDir) {
    QSettings settings;
    // Default to cosmic dark mode (Glax aesthetic) while allowing toggle
    m_darkMode = settings.value(QStringLiteral("ui/darkTheme"), false).toBool();

    // Load available edital blueprints
    QDir dir(m_editaisDir);
    if (dir.exists()) {
        for (const QString& fn : dir.entryList({QStringLiteral("*.json")}, QDir::Files, QDir::Name)) {
            if (auto bp = EditalLoader::loadFromJson(dir.filePath(fn))) {
                m_blueprints.append(*bp);
            }
        }
    }

    // Default home package filter to TRT-23 real questions package if present
    const auto pkgs = m_db.listPackages();
    for (const auto& p : pkgs) {
        if (!p.code.startsWith(QStringLiteral("seed_"))) {
            m_homePackageFilter = p.code;
            break;
        }
    }
}

void AppController::setDarkMode(bool dark) {
    if (m_darkMode == dark) {
        return;
    }
    m_darkMode = dark;
    QSettings settings;
    settings.setValue(QStringLiteral("ui/darkTheme"), dark);
    emit darkModeChanged();
}

void AppController::refreshAll() {
    emit statsChanged();
    emit packagesChanged();
}

void AppController::setHomePackageFilter(const QString& packageCode) {
    if (m_homePackageFilter != packageCode) {
        m_homePackageFilter = packageCode;
        emit packagesChanged();
    }
}

QVariantMap AppController::stats() const {
    const StudyStats st = m_db.getStudyStats();
    const int wrongPending = m_db.listWrongQuestionSummaries().size();
    const int bookmarked = m_db.countBookmarkedQuestions();
    return {
        {QStringLiteral("totalQuestions"), st.totalQuestions},
        {QStringLiteral("answeredDistinct"), st.answeredDistinctQuestions},
        {QStringLiteral("totalAttempts"), st.totalAttempts},
        {QStringLiteral("correctAttempts"), st.correctAttempts},
        {QStringLiteral("wrongAttempts"), st.wrongAttempts},
        {QStringLiteral("accuracy"), st.accuracyPercent()},
        {QStringLiteral("avgElapsedSeconds"), st.avgElapsedSeconds},
        {QStringLiteral("wrongPending"), wrongPending},
        {QStringLiteral("bookmarkedCount"), bookmarked}
    };
}

QVariantMap AppController::gamification() const {
    const GamificationStats gs = m_db.getGamificationStats(20);
    QVariantList badgesList;
    for (const auto& b : gs.badges) {
        badgesList.append(QVariantMap{
            {QStringLiteral("id"), b.id},
            {QStringLiteral("icon"), b.icon},
            {QStringLiteral("title"), b.title},
            {QStringLiteral("description"), b.description},
            {QStringLiteral("unlocked"), b.unlocked}
        });
    }
    return {
        {QStringLiteral("totalXp"), gs.totalXp},
        {QStringLiteral("level"), gs.level},
        {QStringLiteral("levelTitle"), gs.levelTitle},
        {QStringLiteral("currentLevelXp"), gs.currentLevelXp},
        {QStringLiteral("nextLevelXp"), gs.nextLevelXp},
        {QStringLiteral("levelProgress"), gs.levelProgressPercent()},
        {QStringLiteral("streakDays"), gs.streakDays},
        {QStringLiteral("todayAnswered"), gs.todayAnswered},
        {QStringLiteral("dailyGoal"), gs.dailyGoal},
        {QStringLiteral("dailyProgress"), gs.dailyGoalPercent()},
        {QStringLiteral("finishedExams"), gs.finishedExams},
        {QStringLiteral("badges"), badgesList}
    };
}

QVariantList AppController::packages() const {
    QVariantList list;
    for (const auto& p : m_db.listPackages()) {
        list.append(QVariantMap{
            {QStringLiteral("code"), p.code},
            {QStringLiteral("name"), p.name},
            {QStringLiteral("description"), p.description},
            {QStringLiteral("version"), p.version},
            {QStringLiteral("source"), p.source},
            {QStringLiteral("questionCount"), p.questionCount}
        });
    }
    return list;
}

QVariantList AppController::disciplines() const {
    QHash<QString, double> accMap;
    for (const auto& b : m_db.getDisciplinePerformance()) {
        accMap.insert(b.name, b.accuracyPercent());
    }

    QVariantList list;
    for (const auto& [name, count] : m_db.listDisciplinesWithCounts(m_homePackageFilter)) {
        const bool hasAcc = accMap.contains(name);
        list.append(QVariantMap{
            {QStringLiteral("name"), name},
            {QStringLiteral("count"), count},
            {QStringLiteral("hasAccuracy"), hasAcc},
            {QStringLiteral("accuracy"), hasAcc ? accMap.value(name) : -1.0}
        });
    }
    return list;
}

QVariantList AppController::orgaos() const {
    QVariantList list;
    for (const auto& [name, count] : m_db.listOrgaosWithCounts(m_homePackageFilter)) {
        list.append(QVariantMap{
            {QStringLiteral("name"), name},
            {QStringLiteral("count"), count}
        });
    }
    return list;
}

QVariantList AppController::editais() const {
    QVariantList list;
    for (int i = 0; i < m_blueprints.size(); ++i) {
        const auto& bp = m_blueprints.at(i);
        list.append(QVariantMap{
            {QStringLiteral("index"), i},
            {QStringLiteral("code"), bp.code},
            {QStringLiteral("orgao"), bp.orgao},
            {QStringLiteral("banca"), bp.banca},
            {QStringLiteral("cargo"), bp.cargo},
            {QStringLiteral("totalQuestions"), bp.totalExamQuestions},
            {QStringLiteral("disciplineCount"), bp.disciplines.size()}
        });
    }
    return list;
}

bool AppController::startStudySession(const QString& packageCode, const QString& discipline) {
    m_summaries = m_db.listQuestionSummaries(discipline, packageCode);
    if (m_summaries.isEmpty()) {
        return false;
    }
    m_examMode = false;
    m_examFinished = false;
    m_examSelections.clear();
    m_examElapsed.clear();
    m_lastExamResult.clear();
    m_sessionTitle = discipline.isEmpty()
        ? QStringLiteral("Estudo Livre")
        : discipline;
    m_currentIndex = 0;
    emit sessionChanged();
    emit currentQuestionChanged();
    return true;
}

bool AppController::startOrgaoSession(const QString& packageCode, const QString& orgao, bool examMode) {
    ExamFilter f;
    f.packageCode = packageCode;
    f.orgao = orgao;
    f.limit = 0;
    f.shuffle = examMode;
    m_summaries = m_db.queryFilteredQuestions(f);
    if (m_summaries.isEmpty()) {
        return false;
    }
    m_examMode = examMode;
    m_examFinished = false;
    m_examSelections.clear();
    m_examElapsed.clear();
    m_lastExamResult.clear();
    m_sessionTitle = examMode
        ? QStringLiteral("Prova %1").arg(orgao)
        : QStringLiteral("Questões %1").arg(orgao);
    m_sessionConfigJson = QStringLiteral("{\"type\":\"orgao\"}");
    m_currentIndex = 0;
    emit sessionChanged();
    emit examProgressChanged();
    emit currentQuestionChanged();
    return true;
}

bool AppController::startWrongDrill() {
    m_summaries = m_db.listWrongQuestionSummaries();
    if (m_summaries.isEmpty()) {
        return false;
    }
    m_examMode = false;
    m_examFinished = false;
    m_examSelections.clear();
    m_examElapsed.clear();
    m_lastExamResult.clear();
    m_sessionTitle = QStringLiteral("Treino de Questões Erradas");
    m_currentIndex = 0;
    emit sessionChanged();
    emit currentQuestionChanged();
    return true;
}

bool AppController::startBookmarksDrill() {
    ExamFilter f;
    f.onlyBookmarked = true;
    f.limit = 0;
    f.shuffle = false;
    m_summaries = m_db.queryFilteredQuestions(f);
    if (m_summaries.isEmpty()) {
        return false;
    }
    m_examMode = false;
    m_examFinished = false;
    m_examSelections.clear();
    m_examElapsed.clear();
    m_lastExamResult.clear();
    m_sessionTitle = QStringLiteral("Revisão de Favoritas ★");
    m_currentIndex = 0;
    emit sessionChanged();
    emit currentQuestionChanged();
    return true;
}

int AppController::countCustomSimulado(
    const QString& packageCode,
    const QString& banca,
    const QString& orgao,
    const QString& difficulty,
    const QStringList& disciplines,
    bool onlyPending,
    bool onlyBookmarked) const {
    ExamFilter f;
    f.packageCode = packageCode;
    f.banca = banca;
    f.orgao = orgao;
    f.difficulty = difficulty;
    f.disciplines = disciplines;
    f.onlyUnansweredOrWrong = onlyPending;
    f.onlyBookmarked = onlyBookmarked;
    return m_db.countFilteredQuestions(f);
}

bool AppController::startCustomSimulado(
    const QString& packageCode,
    const QString& banca,
    const QString& orgao,
    const QString& difficulty,
    const QStringList& disciplines,
    int limit,
    bool shuffle,
    bool onlyPending,
    bool onlyBookmarked,
    bool examMode) {
    ExamFilter f;
    f.packageCode = packageCode;
    f.banca = banca;
    f.orgao = orgao;
    f.difficulty = difficulty;
    f.disciplines = disciplines;
    f.limit = limit;
    f.shuffle = shuffle;
    f.onlyUnansweredOrWrong = onlyPending;
    f.onlyBookmarked = onlyBookmarked;

    m_summaries = m_db.queryFilteredQuestions(f);
    if (m_summaries.isEmpty()) {
        return false;
    }

    m_examMode = examMode;
    m_examFinished = false;
    m_examSelections.clear();
    m_examElapsed.clear();
    m_lastExamResult.clear();
    m_sessionTitle = disciplines.size() == 1
        ? QStringLiteral("Simulado — %1").arg(disciplines.first())
        : QStringLiteral("Simulado Personalizado (%1q)").arg(m_summaries.size());
    m_sessionConfigJson = QStringLiteral("{\"type\":\"custom\"}");
    m_currentIndex = 0;
    emit sessionChanged();
    emit examProgressChanged();
    emit currentQuestionChanged();
    return true;
}

QVariantMap AppController::previewEditalCoverage(
    int editalIndex,
    const QString& packageCode,
    int desiredCount) const {
    if (editalIndex < 0 || editalIndex >= m_blueprints.size()) {
        return {};
    }
    const EditalCoverageReport rep = EditalLoader::buildCoverageAndExam(
        m_db, m_blueprints.at(editalIndex), desiredCount, packageCode, false);

    QVariantList items;
    for (const auto& it : rep.items) {
        items.append(QVariantMap{
            {QStringLiteral("block"), it.blockName},
            {QStringLiteral("discipline"), it.discipline},
            {QStringLiteral("weight"), it.weight},
            {QStringLiteral("target"), it.targetCount},
            {QStringLiteral("available"), it.availableInDb},
            {QStringLiteral("selected"), it.selectedCount},
            {QStringLiteral("missing"), it.missingCount}
        });
    }
    return {
        {QStringLiteral("totalTarget"), rep.totalTarget},
        {QStringLiteral("totalSelected"), rep.totalSelected},
        {QStringLiteral("totalMissing"), rep.totalMissing},
        {QStringLiteral("items"), items}
    };
}

bool AppController::startEditalSimulado(
    int editalIndex,
    const QString& packageCode,
    int desiredCount,
    bool examMode) {
    if (editalIndex < 0 || editalIndex >= m_blueprints.size()) {
        return false;
    }
    const auto& bp = m_blueprints.at(editalIndex);
    const EditalCoverageReport rep = EditalLoader::buildCoverageAndExam(
        m_db, bp, desiredCount, packageCode, true);
    if (rep.selectedQuestions.isEmpty()) {
        return false;
    }

    m_summaries = rep.selectedQuestions;
    m_examMode = examMode;
    m_examFinished = false;
    m_examSelections.clear();
    m_examElapsed.clear();
    m_lastExamResult.clear();
    m_sessionTitle = QStringLiteral("Edital %1 (%2q)").arg(bp.orgao).arg(m_summaries.size());
    m_sessionConfigJson = QStringLiteral("{\"type\":\"edital\",\"code\":\"%1\"}").arg(bp.code);
    m_currentIndex = 0;
    emit sessionChanged();
    emit examProgressChanged();
    emit currentQuestionChanged();
    return true;
}

void AppController::goToQuestion(int index) {
    if (index < 0 || index >= m_summaries.size()) {
        return;
    }
    m_currentIndex = index;
    emit currentQuestionChanged();
}

void AppController::nextQuestion() {
    if (m_currentIndex + 1 < m_summaries.size()) {
        goToQuestion(m_currentIndex + 1);
    }
}

void AppController::prevQuestion() {
    if (m_currentIndex > 0) {
        goToQuestion(m_currentIndex - 1);
    }
}

QVariantMap AppController::questionToVariant(const Question& q) const {
    QVariantList alts;
    for (const auto& alt : q.alternatives) {
        alts.append(QVariantMap{
            {QStringLiteral("id"), static_cast<qlonglong>(alt.id)},
            {QStringLiteral("label"), alt.label},
            {QStringLiteral("contentHtml"), alt.contentHtml},
            {QStringLiteral("isCorrect"), alt.isCorrect},
            {QStringLiteral("errorReason"), alt.errorReason},
            {QStringLiteral("correctJustification"), alt.correctJustification},
            {QStringLiteral("reviewTopic"), alt.reviewTopic}
        });
    }

    QVariantMap result{
        {QStringLiteral("id"), static_cast<qlonglong>(q.id)},
        {QStringLiteral("externalKey"), q.externalKey},
        {QStringLiteral("format"), q.format},
        {QStringLiteral("statementHtml"), q.statementHtml},
        {QStringLiteral("supportTextHtml"), q.supportTextHtml},
        {QStringLiteral("difficulty"), q.difficulty},
        {QStringLiteral("year"), q.year},
        {QStringLiteral("sourceReference"), q.sourceReference},
        {QStringLiteral("generalCommentHtml"), q.generalCommentHtml},
        {QStringLiteral("disciplines"), q.tagsByKind(QStringLiteral("disciplina"))},
        {QStringLiteral("topics"), q.tagsByKind(QStringLiteral("assunto"))},
        {QStringLiteral("bancas"), q.tagsByKind(QStringLiteral("banca"))},
        {QStringLiteral("orgaos"), q.tagsByKind(QStringLiteral("orgao"))},
        {QStringLiteral("alternatives"), alts},
        {QStringLiteral("isBookmarked"), m_db.isBookmarked(q.id)}
    };

    if (m_examMode && !m_examFinished) {
        const auto sel = m_examSelections.value(q.id);
        result.insert(QStringLiteral("hasAttempt"), sel.first > 0);
        result.insert(QStringLiteral("selectedAlternativeId"), static_cast<qlonglong>(sel.first));
        result.insert(QStringLiteral("selectedLabel"), sel.second);
    } else {
        const auto latest = m_db.getLatestAttempt(q.id);
        result.insert(QStringLiteral("hasAttempt"), latest.has_value());
        result.insert(QStringLiteral("selectedAlternativeId"), latest ? static_cast<qlonglong>(latest->selectedAlternativeId) : 0);
        result.insert(QStringLiteral("selectedLabel"), latest ? latest->selectedLabel : QString());
        result.insert(QStringLiteral("lastCorrect"), latest ? latest->isCorrect : false);
        result.insert(QStringLiteral("answeredAt"), latest ? latest->answeredAt : QString());
    }

    return result;
}

QVariantMap AppController::currentQuestion() const {
    if (m_currentIndex < 0 || m_currentIndex >= m_summaries.size()) {
        return {};
    }
    const auto qOpt = m_db.getQuestionById(m_summaries.at(m_currentIndex).id);
    if (!qOpt.has_value()) {
        return {};
    }
    return questionToVariant(*qOpt);
}

QVariantMap AppController::currentScratchpad() const {
    if (m_currentIndex < 0 || m_currentIndex >= m_summaries.size()) {
        return {};
    }
    const ScratchpadData pad = m_db.loadScratchpad(m_summaries.at(m_currentIndex).id);
    return {
        {QStringLiteral("questionId"), static_cast<qlonglong>(pad.questionId)},
        {QStringLiteral("strokesJson"), pad.strokesJson},
        {QStringLiteral("typedNotes"), pad.typedNotes}
    };
}

QVariantMap AppController::submitStudyAnswer(qint64 alternativeId, int elapsedSeconds) {
    if (m_currentIndex < 0 || m_currentIndex >= m_summaries.size()) {
        return {{QStringLiteral("ok"), false}};
    }
    const int64_t qid = m_summaries.at(m_currentIndex).id;
    const auto qOpt = m_db.getQuestionById(qid);
    if (!qOpt.has_value()) {
        return {{QStringLiteral("ok"), false}};
    }
    const Alternative* chosen = qOpt->findAlternativeById(alternativeId);
    if (!chosen) {
        return {{QStringLiteral("ok"), false}};
    }

    QString err;
    if (!m_db.recordAttempt(qid, chosen->id, chosen->label, chosen->isCorrect, QStringLiteral("study"), elapsedSeconds, &err)) {
        return {{QStringLiteral("ok"), false}, {QStringLiteral("error"), err}};
    }

    if (chosen->isCorrect) {
        m_sessionStreak++;
        m_sessionXp += 30;
    } else {
        m_sessionStreak = 0;
        m_sessionXp += 10;
    }

    emit statsChanged();
    emit currentQuestionChanged();
    return {
        {QStringLiteral("ok"), true},
        {QStringLiteral("isCorrect"), chosen->isCorrect},
        {QStringLiteral("xpEarned"), chosen->isCorrect ? 30 : 10},
        {QStringLiteral("streak"), m_sessionStreak}
    };
}

void AppController::selectExamAlternative(qint64 alternativeId, const QString& label, int elapsedSeconds) {
    if (!m_examMode || m_examFinished || m_currentIndex < 0 || m_currentIndex >= m_summaries.size()) {
        return;
    }
    const int64_t qid = m_summaries.at(m_currentIndex).id;
    m_examSelections.insert(qid, {alternativeId, label});
    m_examElapsed[qid] += std::max(0, elapsedSeconds);
    emit examProgressChanged();
    emit currentQuestionChanged();
}

QVariantMap AppController::finalizeExam() {
    if (!m_examMode || m_examFinished) {
        return {};
    }

    QString err;
    const int64_t sessionId = m_db.createExamSession(m_sessionTitle, QStringLiteral("exam"), m_sessionConfigJson, &err);

    int answered = 0;
    int correct = 0;
    int wrong = 0;
    int totalSec = 0;

    for (const auto& s : m_summaries) {
        if (!m_examSelections.contains(s.id)) {
            continue;
        }
        const auto [altId, lbl] = m_examSelections.value(s.id);
        const auto qOpt = m_db.getQuestionById(s.id);
        if (!qOpt.has_value()) {
            continue;
        }
        const Alternative* chosen = qOpt->findAlternativeById(altId);
        const bool isCorr = (chosen != nullptr && chosen->isCorrect);
        const int sec = m_examElapsed.value(s.id, 0);
        totalSec += sec;
        m_db.recordAttempt(s.id, altId, lbl, isCorr, QStringLiteral("exam"), sec, &err, sessionId);
        answered++;
        if (isCorr) {
            correct++;
        } else {
            wrong++;
        }
    }

    if (sessionId > 0) {
        m_db.finishExamSession(sessionId);
    }

    m_examFinished = true;
    m_examMode = false;
    m_sessionXp += 50 + correct * 20 + wrong * 10;

    const double pct = answered > 0 ? (correct * 100.0) / answered : 0.0;
    m_lastExamResult = {
        {QStringLiteral("total"), static_cast<int>(m_summaries.size())},
        {QStringLiteral("answered"), answered},
        {QStringLiteral("correct"), correct},
        {QStringLiteral("wrong"), wrong},
        {QStringLiteral("accuracy"), pct},
        {QStringLiteral("elapsedSeconds"), totalSec}
    };

    m_currentIndex = 0;
    emit statsChanged();
    emit sessionChanged();
    emit currentQuestionChanged();
    return m_lastExamResult;
}

void AppController::toggleBookmark(qint64 questionId) {
    const bool next = !m_db.isBookmarked(questionId);
    m_db.setBookmarked(questionId, next);
    emit statsChanged();
    emit currentQuestionChanged();
}

void AppController::saveScratchpad(qint64 questionId, const QString& strokesJson, const QString& typedNotes) {
    if (questionId <= 0) {
        return;
    }
    ScratchpadData data;
    data.questionId = questionId;
    data.strokesJson = strokesJson;
    data.typedNotes = typedNotes;
    m_db.saveScratchpad(data);
}

QVariantList AppController::getRecallQuestionsForCurrentSession(int maxItems) const {
    QVariantList list;
    const int start = std::max(0, m_currentIndex);
    for (int i = start; i < m_summaries.size() && list.size() < maxItems; ++i) {
        if (auto q = m_db.getQuestionById(m_summaries.at(i).id)) {
            list.append(questionToVariant(*q));
        }
    }
    return list;
}

QVariantList AppController::getRecallQuestionsForPackage(const QString& packageCode, int maxItems) const {
    ExamFilter f;
    f.packageCode = packageCode;
    f.limit = maxItems;
    f.shuffle = true;
    QVariantList list;
    for (const auto& s : m_db.queryFilteredQuestions(f)) {
        if (auto q = m_db.getQuestionById(s.id)) {
            list.append(questionToVariant(*q));
        }
    }
    return list;
}

QString AppController::htmlToPlain(const QString& html) {
    QString text = QTextDocumentFragment::fromHtml(html).toPlainText();
    text.replace(QRegularExpression(QStringLiteral("\\s+")), QStringLiteral(" "));
    return text.trimmed();
}

QString AppController::normalizeWord(const QString& w) {
    const QString folded = w.normalized(QString::NormalizationForm_KD).toLower();
    QString clean;
    clean.reserve(folded.size());
    for (const QChar& ch : folded) {
        if (!ch.isMark() && ch.isLetterOrNumber()) {
            clean.append(ch);
        }
    }
    return clean;
}

QString AppController::buildFadedRecallText(const QString& text, int level) const {
    const QString plain = htmlToPlain(text);
    if (level <= 1) {
        return plain;
    }
    if (level >= 5) {
        return QStringLiteral("[Memória Pura — 0% visível! Digite toda a resposta e explicação de cabeça.]");
    }

    const QStringList words = plain.split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts);
    QStringList out;
    out.reserve(words.size());

    for (int i = 0; i < words.size(); ++i) {
        const QString& w = words.at(i);
        if (w.size() <= 2 && level <= 3) {
            out.append(w);
            continue;
        }
        const uint h = static_cast<uint>((i * 2654435761u) ^ (w.size() * 31u)) % 100u;
        if (level == 2) {
            out.append(h < 35 ? QString(std::clamp(static_cast<int>(w.size()), 3, 8), QLatin1Char('_')) : w);
        } else if (level == 3) {
            out.append(h < 65 ? QString(std::clamp(static_cast<int>(w.size()), 3, 8), QLatin1Char('_')) : w);
        } else {
            out.append(w.size() <= 2
                ? QStringLiteral("__")
                : w.left(1) + QString(std::clamp(static_cast<int>(w.size()) - 1, 2, 6), QLatin1Char('_')));
        }
    }
    return out.join(QLatin1Char(' '));
}

QVariantMap AppController::evaluateRecallTyping(const QString& targetText, const QString& typedText, int level) {
    const QString plainTarget = htmlToPlain(targetText);
    const QStringList targetWords = plainTarget.split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts);
    const QStringList typedWords = typedText.split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts);

    QSet<QString> typedSet;
    for (const QString& tw : typedWords) {
        const QString nw = normalizeWord(tw);
        if (!nw.isEmpty()) {
            typedSet.insert(nw);
        }
    }

    int matched = 0;
    int total = 0;
    QString diffHtml;

    for (const QString& w : targetWords) {
        const QString nw = normalizeWord(w);
        if (nw.size() <= 2) {
            diffHtml += w.toHtmlEscaped() + QLatin1Char(' ');
            continue;
        }
        total++;
        if (typedSet.contains(nw)) {
            matched++;
            diffHtml += QStringLiteral("<span style=\"background:#064e3b; color:#6ee7b7;\">&nbsp;%1&nbsp;</span> ")
                            .arg(w.toHtmlEscaped());
        } else {
            diffHtml += QStringLiteral("<span style=\"background:#7f1d1d; color:#fca5a5;\">&nbsp;%1&nbsp;</span> ")
                            .arg(w.toHtmlEscaped());
        }
    }

    const double pct = total > 0 ? (static_cast<double>(matched) * 100.0) / static_cast<double>(total) : 100.0;
    if (pct >= 65.0) {
        m_sessionXp += 15 * std::max(1, level);
        emit statsChanged();
    }

    return {
        {QStringLiteral("accuracy"), pct},
        {QStringLiteral("matched"), matched},
        {QStringLiteral("total"), total},
        {QStringLiteral("diffHtml"), diffHtml}
    };
}

QVariantList AppController::getDisciplinePerformance() const {
    QVariantList list;
    for (const auto& b : m_db.getDisciplinePerformance()) {
        list.append(QVariantMap{
            {QStringLiteral("name"), b.name},
            {QStringLiteral("total"), b.totalAttempts},
            {QStringLiteral("correct"), b.correctAttempts},
            {QStringLiteral("wrong"), b.wrongAttempts},
            {QStringLiteral("accuracy"), b.accuracyPercent()},
            {QStringLiteral("avgSeconds"), b.avgElapsedSeconds}
        });
    }
    return list;
}

QVariantList AppController::getRecurringWeaknesses() const {
    QVariantList list;
    for (const auto& w : m_db.getRecurringWeaknesses(2, 30)) {
        list.append(QVariantMap{
            {QStringLiteral("topic"), w.topic},
            {QStringLiteral("discipline"), w.discipline},
            {QStringLiteral("wrongCount"), w.wrongCount},
            {QStringLiteral("totalAttempts"), w.totalAttempts},
            {QStringLiteral("lastWrongAt"), w.lastWrongAt},
            {QStringLiteral("sampleErrorReason"), w.sampleErrorReason}
        });
    }
    return list;
}

QVariantList AppController::getExamSessions() const {
    QVariantList list;
    for (const auto& s : m_db.listExamSessions(30)) {
        list.append(QVariantMap{
            {QStringLiteral("title"), s.title},
            {QStringLiteral("mode"), s.mode},
            {QStringLiteral("startedAt"), s.startedAt},
            {QStringLiteral("correct"), s.correctCount},
            {QStringLiteral("totalAnswered"), s.totalAnswered},
            {QStringLiteral("accuracy"), s.accuracyPercent()},
            {QStringLiteral("elapsedSeconds"), s.totalElapsedSeconds}
        });
    }
    return list;
}

QVariantList AppController::getWrongAttemptHistory() const {
    QVariantList list;
    for (const auto& w : m_db.getWrongAttemptHistory(100)) {
        list.append(QVariantMap{
            {QStringLiteral("sourceReference"), w.sourceReference},
            {QStringLiteral("discipline"), w.discipline},
            {QStringLiteral("selectedLabel"), w.selectedLabel},
            {QStringLiteral("correctLabel"), w.correctLabel},
            {QStringLiteral("reviewTopic"), w.reviewTopic},
            {QStringLiteral("errorReason"), w.errorReason},
            {QStringLiteral("answeredAt"), w.answeredAt}
        });
    }
    return list;
}

QVariantList AppController::listBancas(const QString& packageCode) const {
    QVariantList list;
    for (const QString& b : m_db.listTaxonomiesByKind(QStringLiteral("banca"), packageCode)) {
        list.append(b);
    }
    return list;
}

QString AppController::localPathFromUrl(const QString& urlOrPath) {
    if (urlOrPath.startsWith(QStringLiteral("file://"))) {
        return QUrl(urlOrPath).toLocalFile();
    }
    return urlOrPath;
}

QVariantMap AppController::importPackageFromFile(const QString& fileUrlOrPath) {
    const QString path = localPathFromUrl(fileUrlOrPath);
    const PackageImportResult res = SeedLoader::importPackageFile(m_db, path);
    if (res.ok) {
        emit packagesChanged();
        emit statsChanged();
    }
    return {
        {QStringLiteral("ok"), res.ok},
        {QStringLiteral("error"), res.error},
        {QStringLiteral("packageCode"), res.packageCode},
        {QStringLiteral("inserted"), res.insertedQuestions},
        {QStringLiteral("updated"), res.updatedQuestions}
    };
}

QVariantMap AppController::removePackage(const QString& code) {
    QString err;
    const bool ok = m_db.removePackagePreservingHistory(code, &err);
    if (ok) {
        if (m_homePackageFilter == code) {
            m_homePackageFilter.clear();
        }
        emit packagesChanged();
        emit statsChanged();
    }
    return {{QStringLiteral("ok"), ok}, {QStringLiteral("error"), err}};
}

QVariantMap AppController::backupDatabaseToFile(const QString& destUrlOrPath) const {
    const QString path = localPathFromUrl(destUrlOrPath);
    QString err;
    const bool ok = m_db.backupToFile(path, &err);
    return {{QStringLiteral("ok"), ok}, {QStringLiteral("error"), err}, {QStringLiteral("path"), path}};
}

} // namespace concuser
