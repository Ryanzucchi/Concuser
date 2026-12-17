-- Concuser SQLite Schema (v1)
-- Designed for local-first study, per-alternative diagnosis, multi-taxonomy tagging,
-- persistent scratchpads, and safe package updates preserving user history.

PRAGMA foreign_keys = ON;
PRAGMA journal_mode = WAL;

CREATE TABLE IF NOT EXISTS schema_migrations (
    version INTEGER PRIMARY KEY,
    applied_at TEXT NOT NULL DEFAULT (datetime('now'))
);

CREATE TABLE IF NOT EXISTS packages (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    code TEXT NOT NULL UNIQUE,
    name TEXT NOT NULL,
    description TEXT NOT NULL DEFAULT '',
    version TEXT NOT NULL DEFAULT '1.0.0',
    source TEXT NOT NULL DEFAULT '',
    installed_at TEXT NOT NULL DEFAULT (datetime('now')),
    updated_at TEXT NOT NULL DEFAULT (datetime('now'))
);

CREATE TABLE IF NOT EXISTS questions (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    external_key TEXT NOT NULL UNIQUE,
    package_id INTEGER REFERENCES packages(id) ON DELETE SET NULL,
    format TEXT NOT NULL CHECK (format IN ('multiple_choice', 'true_false', 'essay')),
    statement_html TEXT NOT NULL,
    support_text_html TEXT NOT NULL DEFAULT '',
    media_path TEXT NOT NULL DEFAULT '',
    difficulty TEXT NOT NULL DEFAULT 'media' CHECK (difficulty IN ('facil', 'media', 'dificil')),
    year INTEGER,
    source_reference TEXT NOT NULL DEFAULT '',
    general_comment_html TEXT NOT NULL DEFAULT '',
    is_active INTEGER NOT NULL DEFAULT 1 CHECK (is_active IN (0, 1)),
    created_at TEXT NOT NULL DEFAULT (datetime('now')),
    updated_at TEXT NOT NULL DEFAULT (datetime('now'))
);

CREATE TABLE IF NOT EXISTS alternatives (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    question_id INTEGER NOT NULL REFERENCES questions(id) ON DELETE CASCADE,
    sort_order INTEGER NOT NULL,
    label TEXT NOT NULL,
    content_html TEXT NOT NULL,
    is_correct INTEGER NOT NULL DEFAULT 0 CHECK (is_correct IN (0, 1)),
    error_reason TEXT NOT NULL DEFAULT '',
    correct_justification TEXT NOT NULL DEFAULT '',
    review_topic TEXT NOT NULL DEFAULT '',
    UNIQUE (question_id, label)
);

CREATE TABLE IF NOT EXISTS taxonomies (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    kind TEXT NOT NULL CHECK (kind IN ('banca', 'orgao', 'cargo', 'disciplina', 'assunto')),
    name TEXT NOT NULL,
    parent_id INTEGER REFERENCES taxonomies(id) ON DELETE SET NULL,
    UNIQUE (kind, name)
);

CREATE TABLE IF NOT EXISTS question_taxonomies (
    question_id INTEGER NOT NULL REFERENCES questions(id) ON DELETE CASCADE,
    taxonomy_id INTEGER NOT NULL REFERENCES taxonomies(id) ON DELETE CASCADE,
    PRIMARY KEY (question_id, taxonomy_id)
);

CREATE TABLE IF NOT EXISTS exam_sessions (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    title TEXT NOT NULL,
    mode TEXT NOT NULL CHECK (mode IN ('study', 'exam')),
    config_json TEXT NOT NULL DEFAULT '{}',
    started_at TEXT NOT NULL DEFAULT (datetime('now')),
    finished_at TEXT
);

CREATE TABLE IF NOT EXISTS attempts (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    session_id INTEGER REFERENCES exam_sessions(id) ON DELETE SET NULL,
    question_id INTEGER NOT NULL REFERENCES questions(id) ON DELETE CASCADE,
    selected_alternative_id INTEGER REFERENCES alternatives(id) ON DELETE SET NULL,
    selected_label TEXT NOT NULL,
    is_correct INTEGER NOT NULL CHECK (is_correct IN (0, 1)),
    mode TEXT NOT NULL DEFAULT 'study' CHECK (mode IN ('study', 'exam')),
    elapsed_seconds INTEGER NOT NULL DEFAULT 0,
    answered_at TEXT NOT NULL DEFAULT (datetime('now'))
);

CREATE TABLE IF NOT EXISTS scratchpads (
    question_id INTEGER PRIMARY KEY REFERENCES questions(id) ON DELETE CASCADE,
    strokes_json TEXT NOT NULL DEFAULT '[]',
    typed_notes TEXT NOT NULL DEFAULT '',
    updated_at TEXT NOT NULL DEFAULT (datetime('now'))
);

CREATE TABLE IF NOT EXISTS question_bookmarks (
    question_id INTEGER PRIMARY KEY REFERENCES questions(id) ON DELETE CASCADE,
    created_at TEXT NOT NULL DEFAULT (datetime('now'))
);

CREATE INDEX IF NOT EXISTS idx_questions_active ON questions(is_active);
CREATE INDEX IF NOT EXISTS idx_alternatives_question ON alternatives(question_id, sort_order);
CREATE INDEX IF NOT EXISTS idx_taxonomies_kind_name ON taxonomies(kind, name);
CREATE INDEX IF NOT EXISTS idx_question_taxonomies_tax ON question_taxonomies(taxonomy_id, question_id);
CREATE INDEX IF NOT EXISTS idx_attempts_question_date ON attempts(question_id, answered_at DESC);
CREATE INDEX IF NOT EXISTS idx_attempts_session ON attempts(session_id);

INSERT OR IGNORE INTO schema_migrations (version) VALUES (1);
INSERT OR IGNORE INTO schema_migrations (version) VALUES (2);
