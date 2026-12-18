import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: window
    visible: true
    width: 1280
    height: 820
    minimumWidth: 360
    minimumHeight: 600
    title: "Concuser — Plataforma de Questões & Active Recall"
    color: Theme.bgPrimary

    function preparePageForScreenshot(idx) {
        if (idx === 1) {
            app.startStudySession("", "")
        } else if (idx === 2) {
            recallPage.loadQuestions(app.getRecallQuestionsForPackage("", 12))
        } else if (idx === 4) {
            perfPage.reload()
        }
        stack.currentIndex = idx
    }

    Binding {
        target: Theme
        property: "dark"
        value: app.darkMode
    }

    // Cosmic ambient background
    Rectangle {
        anchors.fill: parent
        color: Theme.bgPrimary

        Rectangle {
            width: parent.width * 0.65
            height: width
            x: -width * 0.25
            y: -height * 0.3
            radius: width / 2
            opacity: Theme.dark ? 0.14 : 0.06
            gradient: Gradient {
                GradientStop { position: 0.0; color: Theme.accentIndigo }
                GradientStop { position: 1.0; color: "transparent" }
            }
        }

        Rectangle {
            width: parent.width * 0.55
            height: width
            x: parent.width * 0.65
            y: parent.height * 0.5
            radius: width / 2
            opacity: Theme.dark ? 0.11 : 0.05
            gradient: Gradient {
                GradientStop { position: 0.0; color: Theme.accentCyan }
                GradientStop { position: 1.0; color: "transparent" }
            }
        }
    }

    StackLayout {
        id: stack
        anchors.fill: parent
        currentIndex: 0

        HomePage {
            onOpenStudy: function(pkgCode, discipline) {
                if (app.startStudySession(pkgCode, discipline)) {
                    stack.currentIndex = 1
                }
            }
            onOpenOrgao: function(pkgCode, orgao, examMode) {
                if (app.startOrgaoSession(pkgCode, orgao, examMode)) {
                    stack.currentIndex = 1
                }
            }
            onOpenRecall: {
                recallPage.loadQuestions(app.getRecallQuestionsForPackage(app.homePackageFilter(), 12))
                stack.currentIndex = 2
            }
            onOpenSimulado: stack.currentIndex = 3
            onOpenPerformance: {
                perfPage.reload()
                stack.currentIndex = 4
            }
            onOpenPackages: stack.currentIndex = 5
        }

        StudyPage {
            onBackHome: {
                app.refreshAll()
                stack.currentIndex = 0
            }
            onOpenRecallFromSession: {
                recallPage.loadQuestions(app.getRecallQuestionsForCurrentSession(12))
                stack.currentIndex = 2
            }
        }

        ActiveRecallPage {
            id: recallPage
            onBackRequested: {
                app.refreshAll()
                stack.currentIndex = 0
            }
        }

        SimuladoPage {
            onBackRequested: stack.currentIndex = 0
            onSimuladoStarted: stack.currentIndex = 1
        }

        PerformancePage {
            id: perfPage
            onBackRequested: stack.currentIndex = 0
            onOpenStudyRequested: stack.currentIndex = 1
        }

        PackagesPage {
            onBackRequested: {
                app.refreshAll()
                stack.currentIndex = 0
            }
        }
    }
}
