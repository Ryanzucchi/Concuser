#include "core/Database.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>

namespace concuser {

namespace {

class StmtGuard {
public:
    StmtGuard(sqlite3* db, const char* sql, QString* errorOut = nullptr) {
        if (sqlite3_prepare_v2(db, sql, -1, &m_stmt, nullptr) != SQLITE_OK) {
            if (errorOut) {
                *errorOut = QString::fromUtf8(sqlite3_errmsg(db));
            }
            m_stmt = nullptr;
        }
    }

    ~StmtGuard() {
        if (m_stmt) {
            sqlite3_finalize(m_stmt);
        }
    }

    StmtGuard(const StmtGuard&) = delete;
    StmtGuard& operator=(const StmtGuard&) = delete;

    sqlite3_stmt* get() const { return m_stmt; }
    bool valid() const { return m_stmt != nullptr; }

private:
    sqlite3_stmt* m_stmt = nullptr;
};

QString colText(sqlite3_stmt* stmt, int col) {
    const unsigned char* raw = sqlite3_column_text(stmt, col);
    if (!raw) {
        return {};
    }
    return QString::fromUtf8(reinterpret_cast<const char*>(raw));
}

void bindText(sqlite3_stmt* stmt, int index, const QString& value) {
    const QByteArray utf8 = value.toUtf8();
    sqlite3_bind_text(stmt, index, utf8.constData(), utf8.size(), SQLITE_TRANSIENT);
}

} // namespace

Database::~Database() {
    close();
}

bool Database::open(const QString& dbPath, QString* errorOut) {
    close();

    if (dbPath != QStringLiteral(":memory:")) {
        QFileInfo info(dbPath);
        QDir dir = info.dir();
        if (!dir.exists() && !dir.mkpath(QStringLiteral("."))) {
            if (errorOut) {
                *errorOut = QStringLiteral("Nao foi possivel criar o diretorio do banco: %1").arg(dir.absolutePath());
            }
            return false;
        }
    }

    const QByteArray pathUtf8 = dbPath.toUtf8();
    if (sqlite3_open(pathUtf8.constData(), &m_db) != SQLITE_OK) {
        if (errorOut) {
            *errorOut = m_db ? QString::fromUtf8(sqlite3_errmsg(m_db))
                             : QStringLiteral("Falha ao alocar handle SQLite.");
        }
        close();
        return false;
    }

    sqlite3_busy_timeout(m_db, 5000);
    if (!execSql(QStringLiteral("PRAGMA foreign_keys = ON;"), errorOut)) {
        close();
        return false;
    }

    return true;
}

void Database::close() {
    if (m_db) {
        sqlite3_close(m_db);
        m_db = nullptr;
    }
}

bool Database::execSql(const QString& sql, QString* errorOut) {
    if (!m_db) {
        if (errorOut) {
            *errorOut = QStringLiteral("Banco de dados nao esta aberto.");
        }
        return false;
    }

    char* errMsg = nullptr;
    const QByteArray sqlUtf8 = sql.toUtf8();
    const int rc = sqlite3_exec(m_db, sqlUtf8.constData(), nullptr, nullptr, &errMsg);
    if (rc != SQLITE_OK) {
        if (errorOut) {
            *errorOut = errMsg ? QString::fromUtf8(errMsg) : QString::fromUtf8(sqlite3_errmsg(m_db));
        }
        if (errMsg) {
            sqlite3_free(errMsg);
        }
        return false;
    }
    return true;
}

bool Database::initializeSchema(const QString& schemaSqlPath, QString* errorOut) {
    QFile file(schemaSqlPath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        if (errorOut) {
            *errorOut = QStringLiteral("Nao foi possivel abrir o schema SQL: %1").arg(schemaSqlPath);
        }
        return false;
    }
    const QString sql = QString::fromUtf8(file.readAll());
    return execSql(sql, errorOut);
}

QVector<PackageInfo> Database::listPackages() const {
    QVector<PackageInfo> packages;
    if (!m_db) {
        return packages;
    }

    const char* sql = R"SQL(
        SELECT
            p.id,
            p.code,
            p.name,
            p.description,
            p.version,
            p.source,
            (SELECT COUNT(*) FROM questions q WHERE q.package_id = p.id AND q.is_active = 1) AS q_count
        FROM packages p
        ORDER BY p.id DESC;
    )SQL";

    StmtGuard stmt(m_db, sql);
    if (!stmt.valid()) {
        return packages;
    }

    while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
        PackageInfo info;
        info.id = sqlite3_column_int64(stmt.get(), 0);
        info.code = colText(stmt.get(), 1);
        info.name = colText(stmt.get(), 2);
        info.description = colText(stmt.get(), 3);
        info.version = colText(stmt.get(), 4);
        info.source = colText(stmt.get(), 5);
        info.questionCount = sqlite3_column_int(stmt.get(), 6);
        packages.append(std::move(info));
    }
    return packages;
}

bool Database::removePackagePreservingHistory(const QString& code, QString* errorOut) {
    if (!m_db || code.trimmed().isEmpty()) {
        if (errorOut) {
            *errorOut = QStringLiteral("Código de pacote inválido.");
        }
        return false;
    }

    if (!execSql(QStringLiteral("BEGIN IMMEDIATE TRANSACTION;"), errorOut)) {
        return false;
    }

    auto rollback = [&]() {
        execSql(QStringLiteral("ROLLBACK;"));
        return false;
    };

    {
        const char* deactivateSql = R"SQL(
            UPDATE questions
            SET is_active = 0, package_id = NULL, updated_at = datetime('now')
            WHERE package_id IN (SELECT id FROM packages WHERE code = ?1);
        )SQL";
        StmtGuard stmt(m_db, deactivateSql, errorOut);
        if (!stmt.valid()) {
            return rollback();
        }
        bindText(stmt.get(), 1, code.trimmed());
        if (sqlite3_step(stmt.get()) != SQLITE_DONE) {
            if (errorOut) {
                *errorOut = QString::fromUtf8(sqlite3_errmsg(m_db));
            }
            return rollback();
        }
    }

    {
        StmtGuard delPkg(m_db, "DELETE FROM packages WHERE code = ?1;", errorOut);
        if (!delPkg.valid()) {
            return rollback();
        }
        bindText(delPkg.get(), 1, code.trimmed());
        if (sqlite3_step(delPkg.get()) != SQLITE_DONE) {
            if (errorOut) {
                *errorOut = QString::fromUtf8(sqlite3_errmsg(m_db));
            }
            return rollback();
        }
    }

    return execSql(QStringLiteral("COMMIT;"), errorOut);
}

bool Database::backupToFile(const QString& destPath, QString* errorOut) const {
    if (!m_db || destPath.trimmed().isEmpty()) {
        if (errorOut) {
            *errorOut = QStringLiteral("Banco não aberto ou caminho de destino inválido.");
        }
        return false;
    }

    sqlite3* destDb = nullptr;
    const QByteArray destUtf8 = destPath.toUtf8();
    if (sqlite3_open(destUtf8.constData(), &destDb) != SQLITE_OK) {
        if (errorOut) {
            *errorOut = destDb ? QString::fromUtf8(sqlite3_errmsg(destDb))
                               : QStringLiteral("Falha ao criar arquivo de backup.");
        }
        if (destDb) {
            sqlite3_close(destDb);
        }
        return false;
    }

    sqlite3_backup* backup = sqlite3_backup_init(destDb, "main", m_db, "main");
    if (!backup) {
        if (errorOut) {
            *errorOut = QString::fromUtf8(sqlite3_errmsg(destDb));
        }
        sqlite3_close(destDb);
        return false;
    }

    const int rc = sqlite3_backup_step(backup, -1);
    const int finishRc = sqlite3_backup_finish(backup);
    sqlite3_close(destDb);

    if (rc != SQLITE_DONE || finishRc != SQLITE_OK) {
        if (errorOut) {
            *errorOut = QStringLiteral("Falha durante a cópia online do banco SQLite (rc=%1).").arg(finishRc);
        }
        return false;
    }
    return true;
}

bool Database::hasPackage(const QString& code) const {
    if (!m_db || code.trimmed().isEmpty()) {
        return false;
    }
    const char* sql = "SELECT 1 FROM packages WHERE code = ?1 LIMIT 1;";
    StmtGuard stmt(m_db, sql);
    if (!stmt.valid()) {
        return false;
    }
    bindText(stmt.get(), 1, code.trimmed());
    return sqlite3_step(stmt.get()) == SQLITE_ROW;
}

bool Database::hasPackageVersion(const QString& code, const QString& version) const {
    if (!m_db || code.trimmed().isEmpty() || version.trimmed().isEmpty()) {
        return false;
    }
    const char* sql = "SELECT 1 FROM packages WHERE code = ?1 AND version = ?2 LIMIT 1;";
    StmtGuard stmt(m_db, sql);
    if (!stmt.valid()) {
        return false;
    }
    bindText(stmt.get(), 1, code.trimmed());
    bindText(stmt.get(), 2, version.trimmed());
    return sqlite3_step(stmt.get()) == SQLITE_ROW;
}

QStringList Database::listTaxonomiesByKind(const QString& kind, const QString& packageCodeFilter) const {
    QStringList names;
    if (!m_db || kind.trimmed().isEmpty()) {
        return names;
    }

    const bool hasPkg = !packageCodeFilter.trimmed().isEmpty();
    const char* sqlAll = R"SQL(
        SELECT DISTINCT t.name
        FROM taxonomies t
        INNER JOIN question_taxonomies qt ON qt.taxonomy_id = t.id
        INNER JOIN questions q ON q.id = qt.question_id
        WHERE t.kind = ?1 AND q.is_active = 1
        ORDER BY t.name COLLATE NOCASE ASC;
    )SQL";

    const char* sqlByPkg = R"SQL(
        SELECT DISTINCT t.name
        FROM taxonomies t
        INNER JOIN question_taxonomies qt ON qt.taxonomy_id = t.id
        INNER JOIN questions q ON q.id = qt.question_id
        INNER JOIN packages p ON p.id = q.package_id
        WHERE t.kind = ?1 AND q.is_active = 1 AND p.code = ?2
        ORDER BY t.name COLLATE NOCASE ASC;
    )SQL";

    StmtGuard stmt(m_db, hasPkg ? sqlByPkg : sqlAll);
    if (!stmt.valid()) {
        return names;
    }
    bindText(stmt.get(), 1, kind.trimmed());
    if (hasPkg) {
        bindText(stmt.get(), 2, packageCodeFilter.trimmed());
    }

    while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
        names.append(colText(stmt.get(), 0));
    }
    return names;
}

QStringList Database::listDisciplines(const QString& packageCodeFilter) const {
    QStringList disciplines;
    const auto withCounts = listDisciplinesWithCounts(packageCodeFilter);
    disciplines.reserve(withCounts.size());
    for (const auto& pair : withCounts) {
        disciplines.append(pair.first);
    }
    return disciplines;
}

QVector<QPair<QString, int>> Database::listDisciplinesWithCounts(const QString& packageCodeFilter) const {
    QVector<QPair<QString, int>> disciplines;
    if (!m_db) {
        return disciplines;
    }

    const bool hasPkg = !packageCodeFilter.trimmed().isEmpty();
    const char* sqlAll = R"SQL(
        SELECT t.name, COUNT(DISTINCT q.id)
        FROM taxonomies t
        INNER JOIN question_taxonomies qt ON qt.taxonomy_id = t.id
        INNER JOIN questions q ON q.id = qt.question_id
        WHERE t.kind = 'disciplina' AND q.is_active = 1
        GROUP BY t.name
        ORDER BY t.name COLLATE NOCASE ASC;
    )SQL";

    const char* sqlByPkg = R"SQL(
        SELECT t.name, COUNT(DISTINCT q.id)
        FROM taxonomies t
        INNER JOIN question_taxonomies qt ON qt.taxonomy_id = t.id
        INNER JOIN questions q ON q.id = qt.question_id
        INNER JOIN packages p ON p.id = q.package_id
        WHERE t.kind = 'disciplina' AND q.is_active = 1 AND p.code = ?1
        GROUP BY t.name
        ORDER BY t.name COLLATE NOCASE ASC;
    )SQL";

    StmtGuard stmt(m_db, hasPkg ? sqlByPkg : sqlAll);
    if (!stmt.valid()) {
        return disciplines;
    }
    if (hasPkg) {
        bindText(stmt.get(), 1, packageCodeFilter.trimmed());
    }

    while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
        disciplines.append({colText(stmt.get(), 0), sqlite3_column_int(stmt.get(), 1)});
    }
    return disciplines;
}

QVector<QuestionSummary> Database::listQuestionSummaries(
    const QString& disciplineFilter,
    const QString& packageCodeFilter) const {
    QVector<QuestionSummary> list;
    if (!m_db) {
        return list;
    }

    const QString disc = disciplineFilter.trimmed();
    const QString pkg = packageCodeFilter.trimmed();

    QString sql = QStringLiteral(R"SQL(
        SELECT
            q.id,
            q.external_key,
            q.source_reference,
            COALESCE((
                SELECT t.name
                FROM taxonomies t
                INNER JOIN question_taxonomies qt ON qt.taxonomy_id = t.id
                WHERE qt.question_id = q.id AND t.kind = 'disciplina'
                ORDER BY t.name ASC
                LIMIT 1
            ), 'Geral') AS primary_discipline,
            q.difficulty,
            q.format,
            (SELECT COUNT(*) FROM attempts a WHERE a.question_id = q.id) AS attempt_count,
            COALESCE((
                SELECT a.is_correct
                FROM attempts a
                WHERE a.question_id = q.id
                ORDER BY a.id DESC
                LIMIT 1
            ), 0) AS last_correct,
            CASE WHEN EXISTS (
                SELECT 1 FROM scratchpads s
                WHERE s.question_id = q.id
                  AND (length(trim(s.typed_notes)) > 0 OR (s.strokes_json != '' AND s.strokes_json != '[]'))
            ) THEN 1 ELSE 0 END AS has_scratchpad,
            CASE WHEN EXISTS (
                SELECT 1 FROM question_bookmarks b WHERE b.question_id = q.id
            ) THEN 1 ELSE 0 END AS is_bookmarked
        FROM questions q
        LEFT JOIN packages p ON p.id = q.package_id
        WHERE q.is_active = 1
    )SQL");

    int nextParam = 1;
    int discParam = 0;
    int pkgParam = 0;

    if (!disc.isEmpty()) {
        discParam = nextParam++;
        sql += QStringLiteral(R"SQL(
          AND EXISTS (
              SELECT 1
              FROM question_taxonomies qt
              INNER JOIN taxonomies t ON t.id = qt.taxonomy_id
              WHERE qt.question_id = q.id
                AND t.kind = 'disciplina'
                AND t.name = ?%1
          )
        )SQL")
                   .arg(discParam);
    }

    if (!pkg.isEmpty()) {
        pkgParam = nextParam++;
        sql += QStringLiteral(" AND p.code = ?%1 ").arg(pkgParam);
    }

    sql += QStringLiteral(" ORDER BY q.id ASC;");

    const QByteArray sqlUtf8 = sql.toUtf8();
    StmtGuard stmt(m_db, sqlUtf8.constData());
    if (!stmt.valid()) {
        return list;
    }

    if (discParam > 0) {
        bindText(stmt.get(), discParam, disc);
    }
    if (pkgParam > 0) {
        bindText(stmt.get(), pkgParam, pkg);
    }

    while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
        QuestionSummary summary;
        summary.id = sqlite3_column_int64(stmt.get(), 0);
        summary.externalKey = colText(stmt.get(), 1);
        summary.sourceReference = colText(stmt.get(), 2);
        summary.primaryDiscipline = colText(stmt.get(), 3);
        summary.difficulty = colText(stmt.get(), 4);
        summary.format = colText(stmt.get(), 5);
        summary.attemptCount = sqlite3_column_int(stmt.get(), 6);
        summary.hasAttempts = summary.attemptCount > 0;
        summary.lastAttemptCorrect = sqlite3_column_int(stmt.get(), 7) != 0;
        summary.hasScratchpad = sqlite3_column_int(stmt.get(), 8) != 0;
        summary.isBookmarked = sqlite3_column_int(stmt.get(), 9) != 0;
        list.append(std::move(summary));
    }

    return list;
}

QVector<QuestionSummary> Database::queryFilteredQuestions(const ExamFilter& filter) const {
    QVector<QuestionSummary> list;
    if (!m_db) {
        return list;
    }

    QString sql = QStringLiteral(R"SQL(
        SELECT
            q.id,
            q.external_key,
            q.source_reference,
            COALESCE((
                SELECT t.name
                FROM taxonomies t
                INNER JOIN question_taxonomies qt ON qt.taxonomy_id = t.id
                WHERE qt.question_id = q.id AND t.kind = 'disciplina'
                ORDER BY t.name ASC
                LIMIT 1
            ), 'Geral') AS primary_discipline,
            q.difficulty,
            q.format,
            (SELECT COUNT(*) FROM attempts a WHERE a.question_id = q.id) AS attempt_count,
            COALESCE((
                SELECT a.is_correct
                FROM attempts a
                WHERE a.question_id = q.id
                ORDER BY a.id DESC
                LIMIT 1
            ), 0) AS last_correct,
            CASE WHEN EXISTS (
                SELECT 1 FROM scratchpads s
                WHERE s.question_id = q.id
                  AND (length(trim(s.typed_notes)) > 0 OR (s.strokes_json != '' AND s.strokes_json != '[]'))
            ) THEN 1 ELSE 0 END AS has_scratchpad,
            CASE WHEN EXISTS (
                SELECT 1 FROM question_bookmarks b WHERE b.question_id = q.id
            ) THEN 1 ELSE 0 END AS is_bookmarked
        FROM questions q
        LEFT JOIN packages p ON p.id = q.package_id
        WHERE q.is_active = 1
    )SQL");

    QVector<QString> boundTexts;
    auto addParam = [&](const QString& val) {
        boundTexts.append(val);
        return boundTexts.size();
    };

    if (!filter.packageCode.trimmed().isEmpty()) {
        const int idx = addParam(filter.packageCode.trimmed());
        sql += QStringLiteral(" AND p.code = ?%1 ").arg(idx);
    }
    if (!filter.banca.trimmed().isEmpty()) {
        const int idx = addParam(filter.banca.trimmed());
        sql += QStringLiteral(
            " AND EXISTS (SELECT 1 FROM question_taxonomies qt INNER JOIN taxonomies t ON t.id = qt.taxonomy_id "
            " WHERE qt.question_id = q.id AND t.kind = 'banca' AND t.name = ?%1) ").arg(idx);
    }
    if (!filter.orgao.trimmed().isEmpty()) {
        const int idx = addParam(filter.orgao.trimmed());
        sql += QStringLiteral(
            " AND EXISTS (SELECT 1 FROM question_taxonomies qt INNER JOIN taxonomies t ON t.id = qt.taxonomy_id "
            " WHERE qt.question_id = q.id AND t.kind = 'orgao' AND t.name = ?%1) ").arg(idx);
    }
    if (!filter.difficulty.trimmed().isEmpty()) {
        const int idx = addParam(filter.difficulty.trimmed());
        sql += QStringLiteral(" AND q.difficulty = ?%1 ").arg(idx);
    }
    if (!filter.disciplines.isEmpty()) {
        QStringList placeholders;
        for (const QString& d : filter.disciplines) {
            if (!d.trimmed().isEmpty()) {
                placeholders.append(QStringLiteral("?%1").arg(addParam(d.trimmed())));
            }
        }
        if (!placeholders.isEmpty()) {
            sql += QStringLiteral(
                " AND EXISTS (SELECT 1 FROM question_taxonomies qt INNER JOIN taxonomies t ON t.id = qt.taxonomy_id "
                " WHERE qt.question_id = q.id AND t.kind = 'disciplina' AND t.name IN (%1)) ")
                       .arg(placeholders.join(QStringLiteral(", ")));
        }
    }
    if (filter.onlyUnansweredOrWrong) {
        sql += QStringLiteral(
            " AND (NOT EXISTS (SELECT 1 FROM attempts a WHERE a.question_id = q.id) "
            " OR COALESCE((SELECT a.is_correct FROM attempts a WHERE a.question_id = q.id ORDER BY a.id DESC LIMIT 1), 0) = 0) ");
    }
    if (filter.onlyBookmarked) {
        sql += QStringLiteral(
            " AND EXISTS (SELECT 1 FROM question_bookmarks b WHERE b.question_id = q.id) ");
    }

    sql += filter.shuffle ? QStringLiteral(" ORDER BY RANDOM() ") : QStringLiteral(" ORDER BY q.id ASC ");
    if (filter.limit > 0) {
        sql += QStringLiteral(" LIMIT %1 ").arg(filter.limit);
    }
    sql += QStringLiteral(";");

    const QByteArray sqlUtf8 = sql.toUtf8();
    StmtGuard stmt(m_db, sqlUtf8.constData());
    if (!stmt.valid()) {
        return list;
    }

    for (int i = 0; i < boundTexts.size(); ++i) {
        bindText(stmt.get(), i + 1, boundTexts.at(i));
    }

    while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
        QuestionSummary summary;
        summary.id = sqlite3_column_int64(stmt.get(), 0);
        summary.externalKey = colText(stmt.get(), 1);
        summary.sourceReference = colText(stmt.get(), 2);
        summary.primaryDiscipline = colText(stmt.get(), 3);
        summary.difficulty = colText(stmt.get(), 4);
        summary.format = colText(stmt.get(), 5);
        summary.attemptCount = sqlite3_column_int(stmt.get(), 6);
        summary.hasAttempts = summary.attemptCount > 0;
        summary.lastAttemptCorrect = sqlite3_column_int(stmt.get(), 7) != 0;
        summary.hasScratchpad = sqlite3_column_int(stmt.get(), 8) != 0;
        summary.isBookmarked = sqlite3_column_int(stmt.get(), 9) != 0;
        list.append(std::move(summary));
    }

    return list;
}

int Database::countFilteredQuestions(const ExamFilter& filter) const {
    ExamFilter unlimited = filter;
    unlimited.limit = 0;
    unlimited.shuffle = false;
    return queryFilteredQuestions(unlimited).size();
}

std::optional<Question> Database::getQuestionById(int64_t questionId) const {
    if (!m_db) {
        return std::nullopt;
    }

    const char* sql = R"SQL(
        SELECT
            id, external_key, format, statement_html, support_text_html,
            media_path, difficulty, COALESCE(year, 0), source_reference, general_comment_html
        FROM questions
        WHERE id = ?1;
    )SQL";

    StmtGuard stmt(m_db, sql);
    if (!stmt.valid()) {
        return std::nullopt;
    }
    sqlite3_bind_int64(stmt.get(), 1, questionId);

    if (sqlite3_step(stmt.get()) != SQLITE_ROW) {
        return std::nullopt;
    }

    Question q;
    q.id = sqlite3_column_int64(stmt.get(), 0);
    q.externalKey = colText(stmt.get(), 1);
    q.format = colText(stmt.get(), 2);
    q.statementHtml = colText(stmt.get(), 3);
    q.supportTextHtml = colText(stmt.get(), 4);
    q.mediaPath = colText(stmt.get(), 5);
    q.difficulty = colText(stmt.get(), 6);
    q.year = sqlite3_column_int(stmt.get(), 7);
    q.sourceReference = colText(stmt.get(), 8);
    q.generalCommentHtml = colText(stmt.get(), 9);
    q.alternatives = loadAlternatives(q.id);
    q.taxonomies = loadTaxonomies(q.id);
    return q;
}

std::optional<Question> Database::getQuestionByExternalKey(const QString& externalKey) const {
    if (!m_db) {
        return std::nullopt;
    }
    const char* sql = "SELECT id FROM questions WHERE external_key = ?1;";
    StmtGuard stmt(m_db, sql);
    if (!stmt.valid()) {
        return std::nullopt;
    }
    bindText(stmt.get(), 1, externalKey);
    if (sqlite3_step(stmt.get()) != SQLITE_ROW) {
        return std::nullopt;
    }
    return getQuestionById(sqlite3_column_int64(stmt.get(), 0));
}

QVector<Alternative> Database::loadAlternatives(int64_t questionId) const {
    QVector<Alternative> list;
    const char* sql = R"SQL(
        SELECT
            id, question_id, sort_order, label, content_html,
            is_correct, error_reason, correct_justification, review_topic
        FROM alternatives
        WHERE question_id = ?1
        ORDER BY sort_order ASC, id ASC;
    )SQL";

    StmtGuard stmt(m_db, sql);
    if (!stmt.valid()) {
        return list;
    }
    sqlite3_bind_int64(stmt.get(), 1, questionId);

    while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
        Alternative alt;
        alt.id = sqlite3_column_int64(stmt.get(), 0);
        alt.questionId = sqlite3_column_int64(stmt.get(), 1);
        alt.sortOrder = sqlite3_column_int(stmt.get(), 2);
        alt.label = colText(stmt.get(), 3);
        alt.contentHtml = colText(stmt.get(), 4);
        alt.isCorrect = sqlite3_column_int(stmt.get(), 5) != 0;
        alt.errorReason = colText(stmt.get(), 6);
        alt.correctJustification = colText(stmt.get(), 7);
        alt.reviewTopic = colText(stmt.get(), 8);
        list.append(std::move(alt));
    }
    return list;
}

QVector<TaxonomyTag> Database::loadTaxonomies(int64_t questionId) const {
    QVector<TaxonomyTag> list;
    const char* sql = R"SQL(
        SELECT t.id, t.kind, t.name
        FROM taxonomies t
        INNER JOIN question_taxonomies qt ON qt.taxonomy_id = t.id
        WHERE qt.question_id = ?1
        ORDER BY t.kind ASC, t.name ASC;
    )SQL";

    StmtGuard stmt(m_db, sql);
    if (!stmt.valid()) {
        return list;
    }
    sqlite3_bind_int64(stmt.get(), 1, questionId);

    while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
        TaxonomyTag tag;
        tag.id = sqlite3_column_int64(stmt.get(), 0);
        tag.kind = colText(stmt.get(), 1);
        tag.name = colText(stmt.get(), 2);
        list.append(std::move(tag));
    }
    return list;
}

int64_t Database::createExamSession(
    const QString& title,
    const QString& mode,
    const QString& configJson,
    QString* errorOut) {
    if (!m_db) {
        if (errorOut) {
            *errorOut = QStringLiteral("Banco nao aberto.");
        }
        return 0;
    }

    const char* sql = R"SQL(
        INSERT INTO exam_sessions (title, mode, config_json)
        VALUES (?1, ?2, ?3);
    )SQL";

    StmtGuard stmt(m_db, sql, errorOut);
    if (!stmt.valid()) {
        return 0;
    }
    bindText(stmt.get(), 1, title);
    bindText(stmt.get(), 2, mode.isEmpty() ? QStringLiteral("exam") : mode);
    bindText(stmt.get(), 3, configJson.isEmpty() ? QStringLiteral("{}") : configJson);

    if (sqlite3_step(stmt.get()) != SQLITE_DONE) {
        if (errorOut) {
            *errorOut = QString::fromUtf8(sqlite3_errmsg(m_db));
        }
        return 0;
    }
    return sqlite3_last_insert_rowid(m_db);
}

bool Database::finishExamSession(int64_t sessionId, QString* errorOut) {
    if (!m_db || sessionId <= 0) {
        return false;
    }
    const char* sql = "UPDATE exam_sessions SET finished_at = datetime('now') WHERE id = ?1;";
    StmtGuard stmt(m_db, sql, errorOut);
    if (!stmt.valid()) {
        return false;
    }
    sqlite3_bind_int64(stmt.get(), 1, sessionId);
    if (sqlite3_step(stmt.get()) != SQLITE_DONE) {
        if (errorOut) {
            *errorOut = QString::fromUtf8(sqlite3_errmsg(m_db));
        }
        return false;
    }
    return true;
}

bool Database::isBookmarked(int64_t questionId) const {
    if (!m_db || questionId <= 0) {
        return false;
    }
    StmtGuard stmt(m_db, "SELECT 1 FROM question_bookmarks WHERE question_id = ?1 LIMIT 1;");
    if (!stmt.valid()) {
        return false;
    }
    sqlite3_bind_int64(stmt.get(), 1, questionId);
    return sqlite3_step(stmt.get()) == SQLITE_ROW;
}

bool Database::setBookmarked(int64_t questionId, bool bookmarked, QString* errorOut) {
    if (!m_db || questionId <= 0) {
        return false;
    }
    const char* sql = bookmarked
        ? "INSERT OR IGNORE INTO question_bookmarks (question_id) VALUES (?1);"
        : "DELETE FROM question_bookmarks WHERE question_id = ?1;";
    StmtGuard stmt(m_db, sql, errorOut);
    if (!stmt.valid()) {
        return false;
    }
    sqlite3_bind_int64(stmt.get(), 1, questionId);
    if (sqlite3_step(stmt.get()) != SQLITE_DONE) {
        if (errorOut) {
            *errorOut = QString::fromUtf8(sqlite3_errmsg(m_db));
        }
        return false;
    }
    return true;
}

QVector<WrongAttemptDetail> Database::getWrongAttemptHistory(int limit) const {
    QVector<WrongAttemptDetail> list;
    if (!m_db) {
        return list;
    }

    const char* sql = R"SQL(
        SELECT
            a.id,
            a.question_id,
            COALESCE(q.source_reference, q.external_key),
            COALESCE((
                SELECT t.name
                FROM question_taxonomies qt
                INNER JOIN taxonomies t ON t.id = qt.taxonomy_id AND t.kind = 'disciplina'
                WHERE qt.question_id = q.id
                ORDER BY t.name ASC
                LIMIT 1
            ), 'Geral'),
            a.selected_label,
            COALESCE((
                SELECT altc.label
                FROM alternatives altc
                WHERE altc.question_id = q.id AND altc.is_correct = 1
                LIMIT 1
            ), '?'),
            COALESCE(alt.error_reason, ''),
            COALESCE(alt.review_topic, ''),
            a.answered_at
        FROM attempts a
        INNER JOIN questions q ON q.id = a.question_id
        LEFT JOIN alternatives alt ON alt.id = a.selected_alternative_id
        WHERE a.is_correct = 0
        ORDER BY a.id DESC
        LIMIT ?1;
    )SQL";

    StmtGuard stmt(m_db, sql);
    if (!stmt.valid()) {
        return list;
    }
    sqlite3_bind_int(stmt.get(), 1, limit > 0 ? limit : 100);

    while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
        WrongAttemptDetail d;
        d.attemptId = sqlite3_column_int64(stmt.get(), 0);
        d.questionId = sqlite3_column_int64(stmt.get(), 1);
        d.sourceReference = colText(stmt.get(), 2);
        d.discipline = colText(stmt.get(), 3);
        d.selectedLabel = colText(stmt.get(), 4);
        d.correctLabel = colText(stmt.get(), 5);
        d.errorReason = colText(stmt.get(), 6);
        d.reviewTopic = colText(stmt.get(), 7);
        d.answeredAt = colText(stmt.get(), 8);
        list.append(std::move(d));
    }
    return list;
}

QVector<QuestionSummary> Database::listWrongQuestionSummaries() const {
    QVector<QuestionSummary> list;
    if (!m_db) {
        return list;
    }

    const char* sql = R"SQL(
        SELECT
            q.id,
            q.external_key,
            q.source_reference,
            COALESCE((
                SELECT t.name
                FROM taxonomies t
                INNER JOIN question_taxonomies qt ON qt.taxonomy_id = t.id
                WHERE qt.question_id = q.id AND t.kind = 'disciplina'
                ORDER BY t.name ASC
                LIMIT 1
            ), 'Geral'),
            q.difficulty,
            q.format,
            (SELECT COUNT(*) FROM attempts a WHERE a.question_id = q.id) AS attempt_count,
            0 AS last_correct,
            CASE WHEN EXISTS (
                SELECT 1 FROM scratchpads s
                WHERE s.question_id = q.id
                  AND (length(trim(s.typed_notes)) > 0 OR (s.strokes_json != '' AND s.strokes_json != '[]'))
            ) THEN 1 ELSE 0 END AS has_scratchpad,
            CASE WHEN EXISTS (
                SELECT 1 FROM question_bookmarks b WHERE b.question_id = q.id
            ) THEN 1 ELSE 0 END AS is_bookmarked
        FROM questions q
        WHERE q.is_active = 1
          AND EXISTS (SELECT 1 FROM attempts a WHERE a.question_id = q.id)
          AND COALESCE((
              SELECT a.is_correct
              FROM attempts a
              WHERE a.question_id = q.id
              ORDER BY a.id DESC
              LIMIT 1
          ), 1) = 0
        ORDER BY (SELECT MAX(a.id) FROM attempts a WHERE a.question_id = q.id) DESC;
    )SQL";

    StmtGuard stmt(m_db, sql);
    if (!stmt.valid()) {
        return list;
    }

    while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
        QuestionSummary s;
        s.id = sqlite3_column_int64(stmt.get(), 0);
        s.externalKey = colText(stmt.get(), 1);
        s.sourceReference = colText(stmt.get(), 2);
        s.primaryDiscipline = colText(stmt.get(), 3);
        s.difficulty = colText(stmt.get(), 4);
        s.format = colText(stmt.get(), 5);
        s.attemptCount = sqlite3_column_int(stmt.get(), 6);
        s.hasAttempts = true;
        s.lastAttemptCorrect = false;
        s.hasScratchpad = sqlite3_column_int(stmt.get(), 8) != 0;
        s.isBookmarked = sqlite3_column_int(stmt.get(), 9) != 0;
        list.append(std::move(s));
    }
    return list;
}

QVector<ExamSessionSummary> Database::listExamSessions(int limit) const {
    QVector<ExamSessionSummary> list;
    if (!m_db) {
        return list;
    }

    const char* sql = R"SQL(
        SELECT
            s.id,
            s.title,
            s.mode,
            s.started_at,
            COALESCE(s.finished_at, ''),
            COUNT(a.id) AS total_answered,
            COALESCE(SUM(CASE WHEN a.is_correct = 1 THEN 1 ELSE 0 END), 0) AS correct_cnt,
            COALESCE(SUM(CASE WHEN a.is_correct = 0 THEN 1 ELSE 0 END), 0) AS wrong_cnt,
            COALESCE(SUM(a.elapsed_seconds), 0) AS elapsed_sum
        FROM exam_sessions s
        LEFT JOIN attempts a ON a.session_id = s.id
        GROUP BY s.id
        ORDER BY s.id DESC
        LIMIT ?1;
    )SQL";

    StmtGuard stmt(m_db, sql);
    if (!stmt.valid()) {
        return list;
    }
    sqlite3_bind_int(stmt.get(), 1, limit > 0 ? limit : 30);

    while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
        ExamSessionSummary s;
        s.id = sqlite3_column_int64(stmt.get(), 0);
        s.title = colText(stmt.get(), 1);
        s.mode = colText(stmt.get(), 2);
        s.startedAt = colText(stmt.get(), 3);
        s.finishedAt = colText(stmt.get(), 4);
        s.totalAnswered = sqlite3_column_int(stmt.get(), 5);
        s.correctCount = sqlite3_column_int(stmt.get(), 6);
        s.wrongCount = sqlite3_column_int(stmt.get(), 7);
        s.totalElapsedSeconds = sqlite3_column_int(stmt.get(), 8);
        list.append(std::move(s));
    }
    return list;
}

bool Database::recordAttempt(
    int64_t questionId,
    int64_t selectedAlternativeId,
    const QString& selectedLabel,
    bool isCorrect,
    const QString& mode,
    int elapsedSeconds,
    QString* errorOut,
    int64_t sessionId) {
    if (!m_db) {
        if (errorOut) {
            *errorOut = QStringLiteral("Banco nao aberto.");
        }
        return false;
    }

    const char* sql = R"SQL(
        INSERT INTO attempts (
            session_id, question_id, selected_alternative_id, selected_label,
            is_correct, mode, elapsed_seconds
        ) VALUES (?1, ?2, ?3, ?4, ?5, ?6, ?7);
    )SQL";

    StmtGuard stmt(m_db, sql, errorOut);
    if (!stmt.valid()) {
        return false;
    }

    if (sessionId > 0) {
        sqlite3_bind_int64(stmt.get(), 1, sessionId);
    } else {
        sqlite3_bind_null(stmt.get(), 1);
    }
    sqlite3_bind_int64(stmt.get(), 2, questionId);
    if (selectedAlternativeId > 0) {
        sqlite3_bind_int64(stmt.get(), 3, selectedAlternativeId);
    } else {
        sqlite3_bind_null(stmt.get(), 3);
    }
    bindText(stmt.get(), 4, selectedLabel);
    sqlite3_bind_int(stmt.get(), 5, isCorrect ? 1 : 0);
    bindText(stmt.get(), 6, mode.isEmpty() ? QStringLiteral("study") : mode);
    sqlite3_bind_int(stmt.get(), 7, elapsedSeconds < 0 ? 0 : elapsedSeconds);

    if (sqlite3_step(stmt.get()) != SQLITE_DONE) {
        if (errorOut) {
            *errorOut = QString::fromUtf8(sqlite3_errmsg(m_db));
        }
        return false;
    }
    return true;
}

bool Database::isBookmarked(int64_t questionId) const {
    if (!m_db || questionId <= 0) {
        return false;
    }
    StmtGuard stmt(m_db, "SELECT 1 FROM question_bookmarks WHERE question_id = ?1 LIMIT 1;");
    if (!stmt.valid()) {
        return false;
    }
    sqlite3_bind_int64(stmt.get(), 1, questionId);
    return sqlite3_step(stmt.get()) == SQLITE_ROW;
}

bool Database::setBookmarked(int64_t questionId, bool bookmarked, QString* errorOut) {
    if (!m_db || questionId <= 0) {
        return false;
    }
    const char* sql = bookmarked
        ? "INSERT OR IGNORE INTO question_bookmarks (question_id) VALUES (?1);"
        : "DELETE FROM question_bookmarks WHERE question_id = ?1;";
    StmtGuard stmt(m_db, sql, errorOut);
    if (!stmt.valid()) {
        return false;
    }
    sqlite3_bind_int64(stmt.get(), 1, questionId);
    if (sqlite3_step(stmt.get()) != SQLITE_DONE) {
        if (errorOut) {
            *errorOut = QString::fromUtf8(sqlite3_errmsg(m_db));
        }
        return false;
    }
    return true;
}

QVector<WrongAttemptDetail> Database::getWrongAttemptHistory(int limit) const {
    QVector<WrongAttemptDetail> list;
    if (!m_db) {
        return list;
    }

    const char* sql = R"SQL(
        SELECT
            a.id,
            a.question_id,
            COALESCE(q.source_reference, q.external_key),
            COALESCE((
                SELECT t.name
                FROM question_taxonomies qt
                INNER JOIN taxonomies t ON t.id = qt.taxonomy_id AND t.kind = 'disciplina'
                WHERE qt.question_id = q.id
                ORDER BY t.name ASC
                LIMIT 1
            ), 'Geral'),
            a.selected_label,
            COALESCE((
                SELECT altc.label
                FROM alternatives altc
                WHERE altc.question_id = q.id AND altc.is_correct = 1
                LIMIT 1
            ), '?'),
            COALESCE(alt.error_reason, ''),
            COALESCE(alt.review_topic, ''),
            a.answered_at
        FROM attempts a
        INNER JOIN questions q ON q.id = a.question_id
        LEFT JOIN alternatives alt ON alt.id = a.selected_alternative_id
        WHERE a.is_correct = 0
        ORDER BY a.id DESC
        LIMIT ?1;
    )SQL";

    StmtGuard stmt(m_db, sql);
    if (!stmt.valid()) {
        return list;
    }
    sqlite3_bind_int(stmt.get(), 1, limit > 0 ? limit : 100);

    while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
        WrongAttemptDetail d;
        d.attemptId = sqlite3_column_int64(stmt.get(), 0);
        d.questionId = sqlite3_column_int64(stmt.get(), 1);
        d.sourceReference = colText(stmt.get(), 2);
        d.discipline = colText(stmt.get(), 3);
        d.selectedLabel = colText(stmt.get(), 4);
        d.correctLabel = colText(stmt.get(), 5);
        d.errorReason = colText(stmt.get(), 6);
        d.reviewTopic = colText(stmt.get(), 7);
        d.answeredAt = colText(stmt.get(), 8);
        list.append(std::move(d));
    }
    return list;
}

QVector<QuestionSummary> Database::listWrongQuestionSummaries() const {
    QVector<QuestionSummary> list;
    if (!m_db) {
        return list;
    }

    const char* sql = R"SQL(
        SELECT
            q.id,
            q.external_key,
            q.source_reference,
            COALESCE((
                SELECT t.name
                FROM taxonomies t
                INNER JOIN question_taxonomies qt ON qt.taxonomy_id = t.id
                WHERE qt.question_id = q.id AND t.kind = 'disciplina'
                ORDER BY t.name ASC
                LIMIT 1
            ), 'Geral'),
            q.difficulty,
            q.format,
            (SELECT COUNT(*) FROM attempts a WHERE a.question_id = q.id) AS attempt_count,
            0 AS last_correct,
            CASE WHEN EXISTS (
                SELECT 1 FROM scratchpads s
                WHERE s.question_id = q.id
                  AND (length(trim(s.typed_notes)) > 0 OR (s.strokes_json != '' AND s.strokes_json != '[]'))
            ) THEN 1 ELSE 0 END AS has_scratchpad,
            CASE WHEN EXISTS (
                SELECT 1 FROM question_bookmarks b WHERE b.question_id = q.id
            ) THEN 1 ELSE 0 END AS is_bookmarked
        FROM questions q
        WHERE q.is_active = 1
          AND EXISTS (SELECT 1 FROM attempts a WHERE a.question_id = q.id)
          AND COALESCE((
              SELECT a.is_correct
              FROM attempts a
              WHERE a.question_id = q.id
              ORDER BY a.id DESC
              LIMIT 1
          ), 1) = 0
        ORDER BY (SELECT MAX(a.id) FROM attempts a WHERE a.question_id = q.id) DESC;
    )SQL";

    StmtGuard stmt(m_db, sql);
    if (!stmt.valid()) {
        return list;
    }

    while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
        QuestionSummary s;
        s.id = sqlite3_column_int64(stmt.get(), 0);
        s.externalKey = colText(stmt.get(), 1);
        s.sourceReference = colText(stmt.get(), 2);
        s.primaryDiscipline = colText(stmt.get(), 3);
        s.difficulty = colText(stmt.get(), 4);
        s.format = colText(stmt.get(), 5);
        s.attemptCount = sqlite3_column_int(stmt.get(), 6);
        s.hasAttempts = true;
        s.lastAttemptCorrect = false;
        s.hasScratchpad = sqlite3_column_int(stmt.get(), 8) != 0;
        s.isBookmarked = sqlite3_column_int(stmt.get(), 9) != 0;
        list.append(std::move(s));
    }
    return list;
}

std::optional<AttemptRecord> Database::getLatestAttempt(int64_t questionId) const {
    if (!m_db) {
        return std::nullopt;
    }

    const char* sql = R"SQL(
        SELECT
            id, question_id, COALESCE(selected_alternative_id, 0), selected_label,
            is_correct, mode, elapsed_seconds, answered_at
        FROM attempts
        WHERE question_id = ?1
        ORDER BY id DESC
        LIMIT 1;
    )SQL";

    StmtGuard stmt(m_db, sql);
    if (!stmt.valid()) {
        return std::nullopt;
    }
    sqlite3_bind_int64(stmt.get(), 1, questionId);

    if (sqlite3_step(stmt.get()) != SQLITE_ROW) {
        return std::nullopt;
    }

    AttemptRecord rec;
    rec.id = sqlite3_column_int64(stmt.get(), 0);
    rec.questionId = sqlite3_column_int64(stmt.get(), 1);
    rec.selectedAlternativeId = sqlite3_column_int64(stmt.get(), 2);
    rec.selectedLabel = colText(stmt.get(), 3);
    rec.isCorrect = sqlite3_column_int(stmt.get(), 4) != 0;
    rec.mode = colText(stmt.get(), 5);
    rec.elapsedSeconds = sqlite3_column_int(stmt.get(), 6);
    rec.answeredAt = colText(stmt.get(), 7);
    return rec;
}

QVector<AttemptRecord> Database::getAttemptHistory(int64_t questionId) const {
    QVector<AttemptRecord> history;
    if (!m_db) {
        return history;
    }

    const char* sql = R"SQL(
        SELECT
            id, question_id, COALESCE(selected_alternative_id, 0), selected_label,
            is_correct, mode, elapsed_seconds, answered_at
        FROM attempts
        WHERE question_id = ?1
        ORDER BY id DESC;
    )SQL";

    StmtGuard stmt(m_db, sql);
    if (!stmt.valid()) {
        return history;
    }
    sqlite3_bind_int64(stmt.get(), 1, questionId);

    while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
        AttemptRecord rec;
        rec.id = sqlite3_column_int64(stmt.get(), 0);
        rec.questionId = sqlite3_column_int64(stmt.get(), 1);
        rec.selectedAlternativeId = sqlite3_column_int64(stmt.get(), 2);
        rec.selectedLabel = colText(stmt.get(), 3);
        rec.isCorrect = sqlite3_column_int(stmt.get(), 4) != 0;
        rec.mode = colText(stmt.get(), 5);
        rec.elapsedSeconds = sqlite3_column_int(stmt.get(), 6);
        rec.answeredAt = colText(stmt.get(), 7);
        history.append(std::move(rec));
    }
    return history;
}

ScratchpadData Database::loadScratchpad(int64_t questionId) const {
    ScratchpadData data;
    data.questionId = questionId;
    if (!m_db) {
        return data;
    }

    const char* sql = R"SQL(
        SELECT strokes_json, typed_notes, updated_at
        FROM scratchpads
        WHERE question_id = ?1;
    )SQL";

    StmtGuard stmt(m_db, sql);
    if (!stmt.valid()) {
        return data;
    }
    sqlite3_bind_int64(stmt.get(), 1, questionId);

    if (sqlite3_step(stmt.get()) == SQLITE_ROW) {
        data.strokesJson = colText(stmt.get(), 0);
        if (data.strokesJson.isEmpty()) {
            data.strokesJson = QStringLiteral("[]");
        }
        data.typedNotes = colText(stmt.get(), 1);
        data.updatedAt = colText(stmt.get(), 2);
    }
    return data;
}

bool Database::saveScratchpad(const ScratchpadData& data, QString* errorOut) {
    if (!m_db) {
        if (errorOut) {
            *errorOut = QStringLiteral("Banco nao aberto.");
        }
        return false;
    }

    const char* sql = R"SQL(
        INSERT INTO scratchpads (question_id, strokes_json, typed_notes, updated_at)
        VALUES (?1, ?2, ?3, datetime('now'))
        ON CONFLICT(question_id) DO UPDATE SET
            strokes_json = excluded.strokes_json,
            typed_notes = excluded.typed_notes,
            updated_at = datetime('now');
    )SQL";

    StmtGuard stmt(m_db, sql, errorOut);
    if (!stmt.valid()) {
        return false;
    }

    sqlite3_bind_int64(stmt.get(), 1, data.questionId);
    bindText(stmt.get(), 2, data.strokesJson.isEmpty() ? QStringLiteral("[]") : data.strokesJson);
    bindText(stmt.get(), 3, data.typedNotes);

    if (sqlite3_step(stmt.get()) != SQLITE_DONE) {
        if (errorOut) {
            *errorOut = QString::fromUtf8(sqlite3_errmsg(m_db));
        }
        return false;
    }
    return true;
}

bool Database::isBookmarked(int64_t questionId) const {
    if (!m_db || questionId <= 0) {
        return false;
    }
    StmtGuard stmt(m_db, "SELECT 1 FROM question_bookmarks WHERE question_id = ?1 LIMIT 1;");
    if (!stmt.valid()) {
        return false;
    }
    sqlite3_bind_int64(stmt.get(), 1, questionId);
    return sqlite3_step(stmt.get()) == SQLITE_ROW;
}

bool Database::setBookmarked(int64_t questionId, bool bookmarked, QString* errorOut) {
    if (!m_db || questionId <= 0) {
        return false;
    }
    const char* sql = bookmarked
        ? "INSERT OR IGNORE INTO question_bookmarks (question_id) VALUES (?1);"
        : "DELETE FROM question_bookmarks WHERE question_id = ?1;";
    StmtGuard stmt(m_db, sql, errorOut);
    if (!stmt.valid()) {
        return false;
    }
    sqlite3_bind_int64(stmt.get(), 1, questionId);
    if (sqlite3_step(stmt.get()) != SQLITE_DONE) {
        if (errorOut) {
            *errorOut = QString::fromUtf8(sqlite3_errmsg(m_db));
        }
        return false;
    }
    return true;
}

QVector<WrongAttemptDetail> Database::getWrongAttemptHistory(int limit) const {
    QVector<WrongAttemptDetail> list;
    if (!m_db) {
        return list;
    }

    const char* sql = R"SQL(
        SELECT
            a.id,
            a.question_id,
            COALESCE(q.source_reference, q.external_key),
            COALESCE((
                SELECT t.name
                FROM question_taxonomies qt
                INNER JOIN taxonomies t ON t.id = qt.taxonomy_id AND t.kind = 'disciplina'
                WHERE qt.question_id = q.id
                ORDER BY t.name ASC
                LIMIT 1
            ), 'Geral'),
            a.selected_label,
            COALESCE((
                SELECT altc.label
                FROM alternatives altc
                WHERE altc.question_id = q.id AND altc.is_correct = 1
                LIMIT 1
            ), '?'),
            COALESCE(alt.error_reason, ''),
            COALESCE(alt.review_topic, ''),
            a.answered_at
        FROM attempts a
        INNER JOIN questions q ON q.id = a.question_id
        LEFT JOIN alternatives alt ON alt.id = a.selected_alternative_id
        WHERE a.is_correct = 0
        ORDER BY a.id DESC
        LIMIT ?1;
    )SQL";

    StmtGuard stmt(m_db, sql);
    if (!stmt.valid()) {
        return list;
    }
    sqlite3_bind_int(stmt.get(), 1, limit > 0 ? limit : 100);

    while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
        WrongAttemptDetail d;
        d.attemptId = sqlite3_column_int64(stmt.get(), 0);
        d.questionId = sqlite3_column_int64(stmt.get(), 1);
        d.sourceReference = colText(stmt.get(), 2);
        d.discipline = colText(stmt.get(), 3);
        d.selectedLabel = colText(stmt.get(), 4);
        d.correctLabel = colText(stmt.get(), 5);
        d.errorReason = colText(stmt.get(), 6);
        d.reviewTopic = colText(stmt.get(), 7);
        d.answeredAt = colText(stmt.get(), 8);
        list.append(std::move(d));
    }
    return list;
}

QVector<QuestionSummary> Database::listWrongQuestionSummaries() const {
    QVector<QuestionSummary> list;
    if (!m_db) {
        return list;
    }

    const char* sql = R"SQL(
        SELECT
            q.id,
            q.external_key,
            q.source_reference,
            COALESCE((
                SELECT t.name
                FROM taxonomies t
                INNER JOIN question_taxonomies qt ON qt.taxonomy_id = t.id
                WHERE qt.question_id = q.id AND t.kind = 'disciplina'
                ORDER BY t.name ASC
                LIMIT 1
            ), 'Geral'),
            q.difficulty,
            q.format,
            (SELECT COUNT(*) FROM attempts a WHERE a.question_id = q.id) AS attempt_count,
            0 AS last_correct,
            CASE WHEN EXISTS (
                SELECT 1 FROM scratchpads s
                WHERE s.question_id = q.id
                  AND (length(trim(s.typed_notes)) > 0 OR (s.strokes_json != '' AND s.strokes_json != '[]'))
            ) THEN 1 ELSE 0 END AS has_scratchpad,
            CASE WHEN EXISTS (
                SELECT 1 FROM question_bookmarks b WHERE b.question_id = q.id
            ) THEN 1 ELSE 0 END AS is_bookmarked
        FROM questions q
        WHERE q.is_active = 1
          AND EXISTS (SELECT 1 FROM attempts a WHERE a.question_id = q.id)
          AND COALESCE((
              SELECT a.is_correct
              FROM attempts a
              WHERE a.question_id = q.id
              ORDER BY a.id DESC
              LIMIT 1
          ), 1) = 0
        ORDER BY (SELECT MAX(a.id) FROM attempts a WHERE a.question_id = q.id) DESC;
    )SQL";

    StmtGuard stmt(m_db, sql);
    if (!stmt.valid()) {
        return list;
    }

    while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
        QuestionSummary s;
        s.id = sqlite3_column_int64(stmt.get(), 0);
        s.externalKey = colText(stmt.get(), 1);
        s.sourceReference = colText(stmt.get(), 2);
        s.primaryDiscipline = colText(stmt.get(), 3);
        s.difficulty = colText(stmt.get(), 4);
        s.format = colText(stmt.get(), 5);
        s.attemptCount = sqlite3_column_int(stmt.get(), 6);
        s.hasAttempts = true;
        s.lastAttemptCorrect = false;
        s.hasScratchpad = sqlite3_column_int(stmt.get(), 8) != 0;
        s.isBookmarked = sqlite3_column_int(stmt.get(), 9) != 0;
        list.append(std::move(s));
    }
    return list;
}

StudyStats Database::getStudyStats() const {
    StudyStats stats;
    if (!m_db) {
        return stats;
    }

    const char* sql = R"SQL(
        SELECT
            (SELECT COUNT(*) FROM questions WHERE is_active = 1),
            (SELECT COUNT(DISTINCT question_id) FROM attempts),
            (SELECT COUNT(*) FROM attempts),
            (SELECT COUNT(*) FROM attempts WHERE is_correct = 1),
            (SELECT COUNT(*) FROM attempts WHERE is_correct = 0),
            COALESCE((SELECT AVG(elapsed_seconds) FROM attempts WHERE elapsed_seconds > 0), 0.0);
    )SQL";

    StmtGuard stmt(m_db, sql);
    if (!stmt.valid()) {
        return stats;
    }

    if (sqlite3_step(stmt.get()) == SQLITE_ROW) {
        stats.totalQuestions = sqlite3_column_int(stmt.get(), 0);
        stats.answeredDistinctQuestions = sqlite3_column_int(stmt.get(), 1);
        stats.totalAttempts = sqlite3_column_int(stmt.get(), 2);
        stats.correctAttempts = sqlite3_column_int(stmt.get(), 3);
        stats.wrongAttempts = sqlite3_column_int(stmt.get(), 4);
        stats.avgElapsedSeconds = sqlite3_column_double(stmt.get(), 5);
    }
    return stats;
}

QVector<PerformanceBucket> Database::getDisciplinePerformance() const {
    QVector<PerformanceBucket> list;
    if (!m_db) {
        return list;
    }

    const char* sql = R"SQL(
        SELECT
            t.name,
            COUNT(a.id) AS total_cnt,
            SUM(CASE WHEN a.is_correct = 1 THEN 1 ELSE 0 END) AS correct_cnt,
            SUM(CASE WHEN a.is_correct = 0 THEN 1 ELSE 0 END) AS wrong_cnt,
            COALESCE(AVG(CASE WHEN a.elapsed_seconds > 0 THEN a.elapsed_seconds END), 0.0) AS avg_sec
        FROM attempts a
        INNER JOIN question_taxonomies qt ON qt.question_id = a.question_id
        INNER JOIN taxonomies t ON t.id = qt.taxonomy_id AND t.kind = 'disciplina'
        GROUP BY t.name
        ORDER BY (CAST(correct_cnt AS REAL) / COUNT(a.id)) ASC, total_cnt DESC;
    )SQL";

    StmtGuard stmt(m_db, sql);
    if (!stmt.valid()) {
        return list;
    }

    while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
        PerformanceBucket b;
        b.name = colText(stmt.get(), 0);
        b.totalAttempts = sqlite3_column_int(stmt.get(), 1);
        b.correctAttempts = sqlite3_column_int(stmt.get(), 2);
        b.wrongAttempts = sqlite3_column_int(stmt.get(), 3);
        b.avgElapsedSeconds = sqlite3_column_double(stmt.get(), 4);
        list.append(std::move(b));
    }
    return list;
}

QVector<PerformanceBucket> Database::getTopicPerformance(int limit) const {
    QVector<PerformanceBucket> list;
    if (!m_db) {
        return list;
    }

    const char* sql = R"SQL(
        SELECT
            t.name,
            COUNT(a.id) AS total_cnt,
            SUM(CASE WHEN a.is_correct = 1 THEN 1 ELSE 0 END) AS correct_cnt,
            SUM(CASE WHEN a.is_correct = 0 THEN 1 ELSE 0 END) AS wrong_cnt,
            COALESCE(AVG(CASE WHEN a.elapsed_seconds > 0 THEN a.elapsed_seconds END), 0.0) AS avg_sec
        FROM attempts a
        INNER JOIN question_taxonomies qt ON qt.question_id = a.question_id
        INNER JOIN taxonomies t ON t.id = qt.taxonomy_id AND t.kind = 'assunto'
        GROUP BY t.name
        ORDER BY wrong_cnt DESC, (CAST(correct_cnt AS REAL) / COUNT(a.id)) ASC
        LIMIT ?1;
    )SQL";

    StmtGuard stmt(m_db, sql);
    if (!stmt.valid()) {
        return list;
    }
    sqlite3_bind_int(stmt.get(), 1, limit > 0 ? limit : 40);

    while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
        PerformanceBucket b;
        b.name = colText(stmt.get(), 0);
        b.totalAttempts = sqlite3_column_int(stmt.get(), 1);
        b.correctAttempts = sqlite3_column_int(stmt.get(), 2);
        b.wrongAttempts = sqlite3_column_int(stmt.get(), 3);
        b.avgElapsedSeconds = sqlite3_column_double(stmt.get(), 4);
        list.append(std::move(b));
    }
    return list;
}

QVector<RecurringWeakness> Database::getRecurringWeaknesses(int minErrors, int limit) const {
    QVector<RecurringWeakness> list;
    if (!m_db) {
        return list;
    }

    // Identifies topics with >= minErrors wrong attempts (avoiding flagging a single isolated mistake).
    const char* sql = R"SQL(
        WITH topic_stats AS (
            SELECT
                t.id AS tax_id,
                t.name AS topic_name,
                MAX(a.question_id) AS sample_qid,
                SUM(CASE WHEN a.is_correct = 0 THEN 1 ELSE 0 END) AS wrong_cnt,
                COUNT(a.id) AS total_cnt,
                MAX(CASE WHEN a.is_correct = 0 THEN a.answered_at ELSE '' END) AS last_wrong_at
            FROM attempts a
            INNER JOIN question_taxonomies qt ON qt.question_id = a.question_id
            INNER JOIN taxonomies t ON t.id = qt.taxonomy_id AND t.kind = 'assunto'
            GROUP BY t.id, t.name
            HAVING wrong_cnt >= ?1
        )
        SELECT
            ts.topic_name,
            COALESCE((
                SELECT td.name
                FROM question_taxonomies qtd
                INNER JOIN taxonomies td ON td.id = qtd.taxonomy_id AND td.kind = 'disciplina'
                WHERE qtd.question_id = ts.sample_qid
                LIMIT 1
            ), 'Geral') AS disc_name,
            ts.wrong_cnt,
            ts.total_cnt,
            ts.last_wrong_at,
            COALESCE((
                SELECT alt.error_reason
                FROM attempts a2
                INNER JOIN alternatives alt ON alt.id = a2.selected_alternative_id
                INNER JOIN question_taxonomies qt2 ON qt2.question_id = a2.question_id
                WHERE qt2.taxonomy_id = ts.tax_id AND a2.is_correct = 0 AND length(trim(alt.error_reason)) > 0
                ORDER BY a2.id DESC
                LIMIT 1
            ), '') AS sample_err
        FROM topic_stats ts
        ORDER BY ts.wrong_cnt DESC, (CAST(ts.wrong_cnt AS REAL) / ts.total_cnt) DESC
        LIMIT ?2;
    )SQL";

    StmtGuard stmt(m_db, sql);
    if (!stmt.valid()) {
        return list;
    }
    sqlite3_bind_int(stmt.get(), 1, std::max(2, minErrors));
    sqlite3_bind_int(stmt.get(), 2, limit > 0 ? limit : 25);

    while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
        RecurringWeakness rw;
        rw.topic = colText(stmt.get(), 0);
        rw.discipline = colText(stmt.get(), 1);
        rw.wrongCount = sqlite3_column_int(stmt.get(), 2);
        rw.totalAttempts = sqlite3_column_int(stmt.get(), 3);
        rw.lastWrongAt = colText(stmt.get(), 4);
        rw.sampleErrorReason = colText(stmt.get(), 5);
        list.append(std::move(rw));
    }
    return list;
}

} // namespace concuser
