#include "core/Database.h"
#include "core/SeedLoader.h"
#include "ui/MainWindow.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMessageBox>
#include <QStandardPaths>
#include <iostream>

namespace {

QString resolveDataDir() {
    const QStringList candidates = {
        QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("data")),
        QStringLiteral(CONCUSER_SOURCE_DATA_DIR),
        QDir::current().filePath(QStringLiteral("data"))
    };

    for (const QString& candidate : candidates) {
        if (QFileInfo::exists(QDir(candidate).filePath(QStringLiteral("schema.sql")))) {
            return candidate;
        }
    }
    return candidates.first();
}

QPair<QString, QString> readPackageMeta(const QString& jsonPath) {
    QFile file(jsonPath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return {};
    }
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    if (!doc.isObject()) {
        return {};
    }
    const QJsonObject pkg = doc.object().value(QStringLiteral("package")).toObject();
    return {
        pkg.value(QStringLiteral("code")).toString().trimmed(),
        pkg.value(QStringLiteral("version")).toString(QStringLiteral("1.0.0")).trimmed()
    };
}

void autoImportMissingPackages(concuser::Database& db, const QString& dirPath) {
    QDir dir(dirPath);
    if (!dir.exists()) {
        return;
    }
    const QStringList files = dir.entryList({QStringLiteral("*.json")}, QDir::Files, QDir::Name);
    for (const QString& fileName : files) {
        const QString fullPath = dir.filePath(fileName);
        const auto [code, version] = readPackageMeta(fullPath);
        if (!code.isEmpty() && db.hasPackageVersion(code, version)) {
            continue;
        }
        const concuser::PackageImportResult res = concuser::SeedLoader::importPackageFile(db, fullPath);
        if (!res.ok) {
            std::cerr << "Aviso: falha ao carregar pacote " << fullPath.toStdString()
                      << ": " << res.error.toStdString() << std::endl;
        }
    }
}

QString appStylesheet() {
    return QStringLiteral(R"CSS(
        QMainWindow, QWidget#QuestionContent {
            background-color: #f8fafc;
            color: #0f172a;
        }
        QFrame#TopBar {
            background-color: #ffffff;
            border-bottom: 1px solid #e2e8f0;
        }
        QLabel#BrandLabel {
            font-size: 17px;
            font-weight: 800;
            color: #1d4ed8;
        }
        QLabel#ModePill {
            background-color: #dbeafe;
            color: #1e40af;
            padding: 3px 9px;
            border-radius: 10px;
            font-size: 12px;
            font-weight: 700;
        }
        QLabel#StatsLabel {
            background-color: #f1f5f9;
            color: #334155;
            padding: 5px 10px;
            border-radius: 6px;
            font-size: 12.5px;
            font-weight: 600;
        }
        QLabel#QuestionPositionLabel {
            font-size: 16px;
            font-weight: 700;
            color: #0f172a;
        }
        QLabel#SourceReferenceLabel {
            font-size: 13px;
            color: #64748b;
        }
        QLabel#PanelTitle {
            font-size: 15px;
            font-weight: 700;
            color: #0f172a;
        }
        QLabel#SectionSubTitle {
            font-size: 12.5px;
            font-weight: 700;
            color: #475569;
        }
        QLabel#MutedLabel {
            font-size: 12px;
            color: #64748b;
        }
        QFrame#SupportCard {
            background-color: #f8fafc;
            border: 1px solid #cbd5e1;
            border-left: 4px solid #3b82f6;
            border-radius: 6px;
        }
        QFrame#StatementCard, QFrame#DiagnosisCard {
            background-color: #ffffff;
            border: 1px solid #e2e8f0;
            border-radius: 8px;
        }
        QFrame#ErrorReasonBox {
            background-color: #fef2f2;
            border: 1px solid #fecaca;
            border-radius: 6px;
        }
        QFrame#CorrectBox {
            background-color: #f0fdf4;
            border: 1px solid #bbf7d0;
            border-radius: 6px;
        }
        QFrame#ReviewBox {
            background-color: #eff6ff;
            border: 1px solid #bfdbfe;
            border-radius: 6px;
        }
        QFrame#GeneralCommentBox {
            background-color: #f8fafc;
            border: 1px solid #e2e8f0;
            border-radius: 6px;
        }
        QWidget#ScratchpadPanel {
            background-color: #f1f5f9;
            border-left: 1px solid #e2e8f0;
        }
        QFrame#CanvasFrame {
            background-color: #ffffff;
            border: 1px solid #cbd5e1;
            border-radius: 6px;
        }
        QPlainTextEdit#NotesEdit {
            background-color: #ffffff;
            border: 1px solid #cbd5e1;
            border-radius: 6px;
            padding: 8px;
            font-family: monospace;
            font-size: 13px;
            color: #0f172a;
        }
        QPushButton {
            background-color: #ffffff;
            border: 1px solid #cbd5e1;
            border-radius: 6px;
            padding: 6px 12px;
            color: #1e293b;
            font-weight: 600;
        }
        QPushButton:hover {
            background-color: #f1f5f9;
            border-color: #94a3b8;
        }
        QPushButton:checked {
            background-color: #dbeafe;
            border-color: #2563eb;
            color: #1d4ed8;
        }
        QPushButton:disabled {
            background-color: #f1f5f9;
            color: #94a3b8;
            border-color: #e2e8f0;
        }
        QPushButton#PrimaryButton {
            background-color: #2563eb;
            border-color: #1d4ed8;
            color: #ffffff;
            padding: 8px 18px;
            font-size: 14px;
        }
        QPushButton#PrimaryButton:hover {
            background-color: #1d4ed8;
        }
        QPushButton#PrimaryButton:disabled {
            background-color: #93c5fd;
            border-color: #93c5fd;
            color: #eff6ff;
        }
        QComboBox {
            background-color: #ffffff;
            border: 1px solid #cbd5e1;
            border-radius: 6px;
            padding: 5px 10px;
            color: #0f172a;
        }
    )CSS");
}

} // namespace

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("Concuser"));
    app.setOrganizationName(QStringLiteral("Concuser"));
    app.setApplicationVersion(QStringLiteral("0.1.0"));
    app.setStyleSheet(appStylesheet());

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Concuser — Plataforma local de resolução de questões para concursos"));
    parser.addHelpOption();
    parser.addVersionOption();

    QCommandLineOption dbOption(
        QStringLiteral("db"),
        QStringLiteral("Caminho para o banco SQLite local."),
        QStringLiteral("path"));
    QCommandLineOption seedOption(
        QStringLiteral("seed"),
        QStringLiteral("Caminho opcional para um pacote JSON de questões a importar na inicialização."),
        QStringLiteral("path"));
    QCommandLineOption packageOption(
        QStringLiteral("package"),
        QStringLiteral("Código do pacote a selecionar inicialmente (ex.: trt23_2026_tec_ti_fcc_v1)."),
        QStringLiteral("code"));
    QCommandLineOption smokeOption(
        QStringLiteral("smoke-test"),
        QStringLiteral("Inicializa banco, carrega a janela principal e encerra com código 0 (para testes automatizados)."));

    parser.addOption(dbOption);
    parser.addOption(seedOption);
    parser.addOption(packageOption);
    parser.addOption(smokeOption);
    parser.process(app);

    QString dbPath = parser.value(dbOption);
    if (dbPath.isEmpty()) {
        const QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        dbPath = QDir(dataDir).filePath(QStringLiteral("concuser.db"));
    }

    const QDir dataRoot(resolveDataDir());
    const QString schemaPath = dataRoot.filePath(QStringLiteral("schema.sql"));

    concuser::Database db;
    QString err;
    if (!db.open(dbPath, &err)) {
        std::cerr << "Erro ao abrir banco SQLite: " << err.toStdString() << std::endl;
        if (!parser.isSet(smokeOption)) {
            QMessageBox::critical(nullptr, QStringLiteral("Erro no Banco de Dados"), err);
        }
        return 1;
    }

    if (!db.initializeSchema(schemaPath, &err)) {
        std::cerr << "Erro ao inicializar schema SQLite: " << err.toStdString() << std::endl;
        if (!parser.isSet(smokeOption)) {
            QMessageBox::critical(nullptr, QStringLiteral("Erro no Schema"), err);
        }
        return 1;
    }

    // Auto-import built-in seeds and packages that are not yet present in the local database
    autoImportMissingPackages(db, dataRoot.filePath(QStringLiteral("seeds")));
    autoImportMissingPackages(db, dataRoot.filePath(QStringLiteral("packages")));

    // Optional extra package passed via --seed
    QString initialPackageCode = parser.value(packageOption);
    if (parser.isSet(seedOption)) {
        const concuser::PackageImportResult extraRes = concuser::SeedLoader::importPackageFile(db, parser.value(seedOption));
        if (!extraRes.ok) {
            std::cerr << "Erro ao importar pacote via --seed: " << extraRes.error.toStdString() << std::endl;
            return 1;
        }
        if (initialPackageCode.isEmpty()) {
            initialPackageCode = extraRes.packageCode;
        }
    }

    concuser::MainWindow window(db, dataRoot.filePath(QStringLiteral("editais")), initialPackageCode);
    if (parser.isSet(smokeOption)) {
        if (window.loadedQuestionCount() <= 0) {
            std::cerr << "Smoke test falhou: nenhuma questao carregada." << std::endl;
            return 1;
        }
        std::cout << "Smoke test OK: " << window.loadedQuestionCount() << " questoes carregadas." << std::endl;
        return 0;
    }

    window.show();
    return app.exec();
}
