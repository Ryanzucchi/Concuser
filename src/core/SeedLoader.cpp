#include "core/SeedLoader.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <sqlite3.h>

namespace concuser {

namespace {

class Stmt {
public:
    Stmt(sqlite3* db, const char* sql, QString* err = nullptr) {
        if (sqlite3_prepare_v2(db, sql, -1, &m_stmt, nullptr) != SQLITE_OK) {
            if (err) {
                *err = QString::fromUtf8(sqlite3_errmsg(db));
            }
            m_stmt = nullptr;
        }
    }

    ~Stmt() {
        if (m_stmt) {
            sqlite3_finalize(m_stmt);
        }
    }

    sqlite3_stmt* get() const { return m_stmt; }
    bool valid() const { return m_stmt != nullptr; }

private:
    sqlite3_stmt* m_stmt = nullptr;
};

void bindStr(sqlite3_stmt* stmt, int idx, const QString& val) {
    const QByteArray utf8 = val.toUtf8();
    sqlite3_bind_text(stmt, idx, utf8.constData(), utf8.size(), SQLITE_TRANSIENT);
}

int64_t upsertPackage(sqlite3* db, const QJsonObject& pkgObj, QString* err) {
    const QString code = pkgObj.value(QStringLiteral("code")).toString().trimmed();
    const QString name = pkgObj.value(QStringLiteral("name")).toString().trimmed();
    const QString desc = pkgObj.value(QStringLiteral("description")).toString();
    const QString version = pkgObj.value(QStringLiteral("version")).toString(QStringLiteral("1.0.0"));
    const QString source = pkgObj.value(QStringLiteral("source")).toString();

    if (code.isEmpty() || name.isEmpty()) {
        if (err) {
            *err = QStringLiteral("Pacote JSON invalido: 'package.code' e 'package.name' sao obrigatorios.");
        }
        return 0;
    }

    const char* upsertSql = R"SQL(
        INSERT INTO packages (code, name, description, version, source, updated_at)
        VALUES (?1, ?2, ?3, ?4, ?5, datetime('now'))
        ON CONFLICT(code) DO UPDATE SET
            name = excluded.name,
            description = excluded.description,
            version = excluded.version,
            source = excluded.source,
            updated_at = datetime('now');
    )SQL";

    {
        Stmt stmt(db, upsertSql, err);
        if (!stmt.valid()) {
            return 0;
        }
        bindStr(stmt.get(), 1, code);
        bindStr(stmt.get(), 2, name);
        bindStr(stmt.get(), 3, desc);
        bindStr(stmt.get(), 4, version);
        bindStr(stmt.get(), 5, source);
        if (sqlite3_step(stmt.get()) != SQLITE_DONE) {
            if (err) {
                *err = QString::fromUtf8(sqlite3_errmsg(db));
            }
            return 0;
        }
    }

    Stmt selectStmt(db, "SELECT id FROM packages WHERE code = ?1;", err);
    if (!selectStmt.valid()) {
        return 0;
    }
    bindStr(selectStmt.get(), 1, code);
    if (sqlite3_step(selectStmt.get()) == SQLITE_ROW) {
        return sqlite3_column_int64(selectStmt.get(), 0);
    }
    return 0;
}

int64_t ensureTaxonomy(sqlite3* db, const QString& kind, const QString& name, QString* err) {
    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty()) {
        return 0;
    }

    {
        Stmt insertStmt(db, "INSERT OR IGNORE INTO taxonomies (kind, name) VALUES (?1, ?2);", err);
        if (!insertStmt.valid()) {
            return 0;
        }
        bindStr(insertStmt.get(), 1, kind);
        bindStr(insertStmt.get(), 2, trimmed);
        if (sqlite3_step(insertStmt.get()) != SQLITE_DONE) {
            if (err) {
                *err = QString::fromUtf8(sqlite3_errmsg(db));
            }
            return 0;
        }
    }

    Stmt selectStmt(db, "SELECT id FROM taxonomies WHERE kind = ?1 AND name = ?2;", err);
    if (!selectStmt.valid()) {
        return 0;
    }
    bindStr(selectStmt.get(), 1, kind);
    bindStr(selectStmt.get(), 2, trimmed);
    if (sqlite3_step(selectStmt.get()) == SQLITE_ROW) {
        return sqlite3_column_int64(selectStmt.get(), 0);
    }
    return 0;
}

} // namespace

PackageImportResult SeedLoader::importPackageFile(Database& db, const QString& jsonPath) {
    PackageImportResult result;

    if (!db.isOpen()) {
        result.error = QStringLiteral("Banco de dados nao esta aberto.");
        return result;
    }

    QFile file(jsonPath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        result.error = QStringLiteral("Nao foi possivel abrir o arquivo de seed/pacote: %1").arg(jsonPath);
        return result;
    }

    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        result.error = QStringLiteral("Erro ao interpretar JSON (%1): %2")
                           .arg(jsonPath, parseError.errorString());
        return result;
    }

    const QJsonObject root = doc.object();
    const QJsonObject pkgObj = root.value(QStringLiteral("package")).toObject();
    const QJsonArray questionsArr = root.value(QStringLiteral("questions")).toArray();

    result.packageCode = pkgObj.value(QStringLiteral("code")).toString();

    sqlite3* handle = db.rawHandle();
    if (!db.execSql(QStringLiteral("BEGIN IMMEDIATE TRANSACTION;"), &result.error)) {
        return result;
    }

    auto rollback = [&]() {
        db.execSql(QStringLiteral("ROLLBACK;"));
        result.ok = false;
        return result;
    };

    const int64_t packageId = upsertPackage(handle, pkgObj, &result.error);
    if (packageId <= 0) {
        return rollback();
    }

    // Deactivate prior questions of this package so removed/replaced items disappear without losing attempt history
    {
        Stmt deactStmt(handle, "UPDATE questions SET is_active = 0 WHERE package_id = ?1;", &result.error);
        if (!deactStmt.valid()) {
            return rollback();
        }
        sqlite3_bind_int64(deactStmt.get(), 1, packageId);
        if (sqlite3_step(deactStmt.get()) != SQLITE_DONE) {
            result.error = QString::fromUtf8(sqlite3_errmsg(handle));
            return rollback();
        }
    }

    const QStringList validKinds = {
        QStringLiteral("banca"),
        QStringLiteral("orgao"),
        QStringLiteral("cargo"),
        QStringLiteral("disciplina"),
        QStringLiteral("assunto")
    };

    for (const QJsonValue& qVal : questionsArr) {
        if (!qVal.isObject()) {
            continue;
        }
        const QJsonObject qObj = qVal.toObject();
        const QString externalKey = qObj.value(QStringLiteral("external_key")).toString().trimmed();
        const QString format = qObj.value(QStringLiteral("format")).toString(QStringLiteral("multiple_choice"));
        const QString statementHtml = qObj.value(QStringLiteral("statement_html")).toString();
        const QString supportTextHtml = qObj.value(QStringLiteral("support_text_html")).toString();
        const QString mediaPath = qObj.value(QStringLiteral("media_path")).toString();
        const QString difficulty = qObj.value(QStringLiteral("difficulty")).toString(QStringLiteral("media"));
        const int year = qObj.value(QStringLiteral("year")).toInt(0);
        const QString sourceRef = qObj.value(QStringLiteral("source_reference")).toString();
        const QString generalComment = qObj.value(QStringLiteral("general_comment_html")).toString();

        if (externalKey.isEmpty() || statementHtml.isEmpty()) {
            result.error = QStringLiteral("Questao sem external_key ou statement_html.");
            return rollback();
        }

        // Check if question already exists (to report inserted vs updated accurately)
        int64_t existingId = 0;
        {
            Stmt checkStmt(handle, "SELECT id FROM questions WHERE external_key = ?1;", &result.error);
            if (!checkStmt.valid()) {
                return rollback();
            }
            bindStr(checkStmt.get(), 1, externalKey);
            if (sqlite3_step(checkStmt.get()) == SQLITE_ROW) {
                existingId = sqlite3_column_int64(checkStmt.get(), 0);
            }
        }

        int64_t questionId = existingId;
        if (existingId == 0) {
            const char* insertQ = R"SQL(
                INSERT INTO questions (
                    external_key, package_id, format, statement_html, support_text_html,
                    media_path, difficulty, year, source_reference, general_comment_html, is_active
                ) VALUES (?1, ?2, ?3, ?4, ?5, ?6, ?7, ?8, ?9, ?10, 1);
            )SQL";
            Stmt stmt(handle, insertQ, &result.error);
            if (!stmt.valid()) {
                return rollback();
            }
            bindStr(stmt.get(), 1, externalKey);
            sqlite3_bind_int64(stmt.get(), 2, packageId);
            bindStr(stmt.get(), 3, format);
            bindStr(stmt.get(), 4, statementHtml);
            bindStr(stmt.get(), 5, supportTextHtml);
            bindStr(stmt.get(), 6, mediaPath);
            bindStr(stmt.get(), 7, difficulty);
            if (year > 0) {
                sqlite3_bind_int(stmt.get(), 8, year);
            } else {
                sqlite3_bind_null(stmt.get(), 8);
            }
            bindStr(stmt.get(), 9, sourceRef);
            bindStr(stmt.get(), 10, generalComment);

            if (sqlite3_step(stmt.get()) != SQLITE_DONE) {
                result.error = QString::fromUtf8(sqlite3_errmsg(handle));
                return rollback();
            }
            questionId = sqlite3_last_insert_rowid(handle);
            result.insertedQuestions++;
        } else {
            const char* updateQ = R"SQL(
                UPDATE questions SET
                    package_id = ?2,
                    format = ?3,
                    statement_html = ?4,
                    support_text_html = ?5,
                    media_path = ?6,
                    difficulty = ?7,
                    year = ?8,
                    source_reference = ?9,
                    general_comment_html = ?10,
                    is_active = 1,
                    updated_at = datetime('now')
                WHERE id = ?1;
            )SQL";
            Stmt stmt(handle, updateQ, &result.error);
            if (!stmt.valid()) {
                return rollback();
            }
            sqlite3_bind_int64(stmt.get(), 1, existingId);
            sqlite3_bind_int64(stmt.get(), 2, packageId);
            bindStr(stmt.get(), 3, format);
            bindStr(stmt.get(), 4, statementHtml);
            bindStr(stmt.get(), 5, supportTextHtml);
            bindStr(stmt.get(), 6, mediaPath);
            bindStr(stmt.get(), 7, difficulty);
            if (year > 0) {
                sqlite3_bind_int(stmt.get(), 8, year);
            } else {
                sqlite3_bind_null(stmt.get(), 8);
            }
            bindStr(stmt.get(), 9, sourceRef);
            bindStr(stmt.get(), 10, generalComment);

            if (sqlite3_step(stmt.get()) != SQLITE_DONE) {
                result.error = QString::fromUtf8(sqlite3_errmsg(handle));
                return rollback();
            }
            result.updatedQuestions++;
        }

        // Upsert alternatives by (question_id, label) so existing attempts keep valid references
        const QJsonArray altsArr = qObj.value(QStringLiteral("alternatives")).toArray();
        int sortOrder = 0;
        for (const QJsonValue& aVal : altsArr) {
            if (!aVal.isObject()) {
                continue;
            }
            const QJsonObject aObj = aVal.toObject();
            const QString label = aObj.value(QStringLiteral("label")).toString().trimmed();
            const QString contentHtml = aObj.value(QStringLiteral("content_html")).toString();
            const bool isCorrect = aObj.value(QStringLiteral("is_correct")).toBool(false);
            const QString motivoErro = aObj.value(QStringLiteral("motivo_erro")).toString();
            const QString justificativaCorreta = aObj.value(QStringLiteral("justificativa_correta")).toString();
            const QString assuntoRevisao = aObj.value(QStringLiteral("assunto_revisao")).toString();

            const char* upsertAlt = R"SQL(
                INSERT INTO alternatives (
                    question_id, sort_order, label, content_html, is_correct,
                    error_reason, correct_justification, review_topic
                ) VALUES (?1, ?2, ?3, ?4, ?5, ?6, ?7, ?8)
                ON CONFLICT(question_id, label) DO UPDATE SET
                    sort_order = excluded.sort_order,
                    content_html = excluded.content_html,
                    is_correct = excluded.is_correct,
                    error_reason = excluded.error_reason,
                    correct_justification = excluded.correct_justification,
                    review_topic = excluded.review_topic;
            )SQL";

            Stmt altStmt(handle, upsertAlt, &result.error);
            if (!altStmt.valid()) {
                return rollback();
            }
            sqlite3_bind_int64(altStmt.get(), 1, questionId);
            sqlite3_bind_int(altStmt.get(), 2, sortOrder++);
            bindStr(altStmt.get(), 3, label);
            bindStr(altStmt.get(), 4, contentHtml);
            sqlite3_bind_int(altStmt.get(), 5, isCorrect ? 1 : 0);
            bindStr(altStmt.get(), 6, motivoErro);
            bindStr(altStmt.get(), 7, justificativaCorreta);
            bindStr(altStmt.get(), 8, assuntoRevisao);

            if (sqlite3_step(altStmt.get()) != SQLITE_DONE) {
                result.error = QString::fromUtf8(sqlite3_errmsg(handle));
                return rollback();
            }
        }

        // Refresh taxonomy links for this question
        {
            Stmt delTax(handle, "DELETE FROM question_taxonomies WHERE question_id = ?1;", &result.error);
            if (!delTax.valid()) {
                return rollback();
            }
            sqlite3_bind_int64(delTax.get(), 1, questionId);
            if (sqlite3_step(delTax.get()) != SQLITE_DONE) {
                result.error = QString::fromUtf8(sqlite3_errmsg(handle));
                return rollback();
            }
        }

        const QJsonObject taxObj = qObj.value(QStringLiteral("taxonomies")).toObject();
        for (const QString& kind : validKinds) {
            const QJsonArray names = taxObj.value(kind).toArray();
            for (const QJsonValue& nVal : names) {
                const int64_t taxId = ensureTaxonomy(handle, kind, nVal.toString(), &result.error);
                if (taxId <= 0) {
                    if (!result.error.isEmpty()) {
                        return rollback();
                    }
                    continue;
                }
                Stmt linkStmt(
                    handle,
                    "INSERT OR IGNORE INTO question_taxonomies (question_id, taxonomy_id) VALUES (?1, ?2);",
                    &result.error);
                if (!linkStmt.valid()) {
                    return rollback();
                }
                sqlite3_bind_int64(linkStmt.get(), 1, questionId);
                sqlite3_bind_int64(linkStmt.get(), 2, taxId);
                if (sqlite3_step(linkStmt.get()) != SQLITE_DONE) {
                    result.error = QString::fromUtf8(sqlite3_errmsg(handle));
                    return rollback();
                }
            }
        }
    }

    if (!db.execSql(QStringLiteral("COMMIT;"), &result.error)) {
        return rollback();
    }

    result.ok = true;
    return result;
}

} // namespace concuser
