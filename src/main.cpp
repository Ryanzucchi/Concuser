#include "app/AppController.h"
#include "core/Database.h"
#include "core/SeedLoader.h"

#include <QCommandLineParser>
#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMetaObject>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QStandardPaths>
#include <QTimer>
#include <QUrl>
#include <iostream>

namespace {

QString resolveDataDir() {
    if (QFileInfo::exists(QStringLiteral(":/data/schema.sql"))) {
        return QStringLiteral(":/data");
    }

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

} // namespace

int main(int argc, char* argv[]) {
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("Concuser"));
    app.setOrganizationName(QStringLiteral("Concuser"));
    app.setApplicationVersion(QStringLiteral("0.3.0"));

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
        QStringLiteral("Código do pacote a selecionar inicialmente (ex.: trt23_2026_tec_ti)."),
        QStringLiteral("code"));
    QCommandLineOption smokeOption(
        QStringLiteral("smoke-test"),
        QStringLiteral("Inicializa banco, carrega a UI QML e encerra com código 0 (para testes automatizados)."));
    QCommandLineOption screenshotOption(
        QStringLiteral("screenshot-dir"),
        QStringLiteral("Captura screenshots de todas as telas QML para inspeção visual e encerra."),
        QStringLiteral("dir"));

    parser.addOption(dbOption);
    parser.addOption(seedOption);
    parser.addOption(packageOption);
    parser.addOption(smokeOption);
    parser.addOption(screenshotOption);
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
        return 1;
    }

    if (!db.initializeSchema(schemaPath, &err)) {
        std::cerr << "Erro ao inicializar schema SQLite: " << err.toStdString() << std::endl;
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

    concuser::AppController controller(db, dataRoot.filePath(QStringLiteral("editais")));
    if (!initialPackageCode.isEmpty()) {
        controller.startStudySession(initialPackageCode, QString());
    }

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("app"), &controller);
    engine.load(QUrl(QStringLiteral("qrc:/qml/Main.qml")));

    if (engine.rootObjects().isEmpty()) {
        std::cerr << "Erro: falha ao carregar interface QML (qrc:/qml/Main.qml)." << std::endl;
        return 1;
    }

    if (parser.isSet(screenshotOption)) {
        const QString shotDir = parser.value(screenshotOption);
        QDir().mkpath(shotDir);
        QQuickWindow* win = qobject_cast<QQuickWindow*>(engine.rootObjects().first());
        if (!win) {
            std::cerr << "Erro: janela QQuickWindow nao encontrada." << std::endl;
            return 1;
        }
        win->show();
        auto waitMs = [](int ms) {
            QEventLoop loop;
            QTimer::singleShot(ms, &loop, &QEventLoop::quit);
            loop.exec();
        };
        const QStringList pageNames = {
            QStringLiteral("0_home"),
            QStringLiteral("1_study"),
            QStringLiteral("2_recall"),
            QStringLiteral("3_simulado"),
            QStringLiteral("4_performance"),
            QStringLiteral("5_packages")
        };
        win->resize(1280, 820);
        waitMs(150);
        for (int i = 0; i < pageNames.size(); ++i) {
            QMetaObject::invokeMethod(win, "preparePageForScreenshot", Q_ARG(QVariant, i));
            waitMs(180);
            win->grabWindow().save(QDir(shotDir).filePath(pageNames.at(i) + QStringLiteral("_desktop.png")));
        }
        win->resize(412, 892);
        waitMs(150);
        for (int i : {0, 1}) {
            QMetaObject::invokeMethod(win, "preparePageForScreenshot", Q_ARG(QVariant, i));
            waitMs(180);
            win->grabWindow().save(QDir(shotDir).filePath(pageNames.at(i) + QStringLiteral("_mobile.png")));
        }
        std::cout << "Screenshots salvos em: " << shotDir.toStdString() << std::endl;
        return 0;
    }

    if (parser.isSet(smokeOption)) {
        const int totalQuestions = controller.stats().value(QStringLiteral("totalQuestions")).toInt();
        if (totalQuestions <= 0) {
            std::cerr << "Smoke test falhou: nenhuma questao carregada." << std::endl;
            return 1;
        }
        std::cout << "Smoke test OK: " << totalQuestions << " questoes carregadas (QML UI pronta)." << std::endl;
        return 0;
    }

    return app.exec();
}
