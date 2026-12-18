import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

ApplicationWindow {
    id: root
    visible: true
    width: 1280
    height: 820
    minimumWidth: 360
    minimumHeight: 600
    title: "Concuser — Plataforma de Questões & Active Recall"
    color: Theme.bgPrimary

    readonly property bool isCompact: width < 860
    readonly property bool showBottomMobileBar: isCompact && stack.currentIndex !== 1

    function navigateTo(idx) {
        if (idx === 1) {
            if (app.questionCount <= 0) {
                app.startStudySession(app.homePackageFilter(), "")
            }
        } else if (idx === 2) {
            recallPage.loadQuestions(app.getRecallQuestionsForPackage(app.homePackageFilter(), 12))
        } else if (idx === 4) {
            perfPage.reload()
        } else if (idx === 0) {
            app.refreshAll()
        }
        stack.currentIndex = idx
    }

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

    // Clean paper surface (no decorative gradient blobs)
    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // Editorial Top Navigation Bar (Desktop: underline tabs; Mobile: brand + theme outside StudyPage)
        Rectangle {
            visible: !root.isCompact || stack.currentIndex !== 1
            Layout.fillWidth: true
            Layout.preferredHeight: 58
            color: Theme.bgSecondary

            Rectangle {
                anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
                height: 1
                color: Theme.cardBorder
            }

            RowLayout {
                anchors {
                    fill: parent
                    leftMargin: root.isCompact ? 16 : 32
                    rightMargin: root.isCompact ? 16 : 32
                }
                spacing: 24

                // Brand Mark (minimal cobalt ink square)
                MouseArea {
                    Layout.preferredWidth: brandRow.implicitWidth
                    Layout.preferredHeight: 40
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.navigateTo(0)

                    RowLayout {
                        id: brandRow
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: 10
                        Rectangle {
                            Layout.preferredWidth: 28
                            Layout.preferredHeight: 28
                            radius: 7
                            color: Theme.accentIndigo
                            Rectangle {
                                anchors.centerIn: parent
                                width: 10
                                height: 10
                                radius: 2
                                rotation: 45
                                color: "#FFFFFF"
                            }
                        }
                        Label {
                            text: "Concuser"
                            color: Theme.textPrimary
                            font.pixelSize: 16
                            font.weight: Font.Bold
                            font.letterSpacing: -0.3
                        }
                    }
                }

                // Editorial Underline Navigation Tabs (left-aligned after brand)
                RowLayout {
                    visible: !root.isCompact
                    Layout.fillHeight: true
                    spacing: 4

                    Repeater {
                        model: [
                            { label: "Início", page: 0 },
                            { label: "Estudar", page: 1 },
                            { label: "Simulado", page: 3 },
                            { label: "Recordação", page: 2 },
                            { label: "Desempenho", page: 4 },
                            { label: "Pacotes", page: 5 }
                        ]
                        Item {
                            id: navItem
                            required property var modelData
                            readonly property bool isActive: stack.currentIndex === modelData.page
                            Layout.preferredWidth: navLbl.implicitWidth + 22
                            Layout.fillHeight: true

                            Rectangle {
                                anchors { fill: parent; topMargin: 10; bottomMargin: 10 }
                                radius: 6
                                color: navMa.containsMouse && !navItem.isActive ? Theme.cardBgElevated : "transparent"
                            }

                            Label {
                                id: navLbl
                                anchors.centerIn: parent
                                text: navItem.modelData.label
                                color: navItem.isActive ? Theme.accentIndigo : (navMa.containsMouse ? Theme.textPrimary : Theme.textSecondary)
                                font.pixelSize: 13
                                font.weight: navItem.isActive ? Font.DemiBold : Font.Medium
                            }

                            Rectangle {
                                visible: navItem.isActive
                                anchors { left: parent.left; right: parent.right; bottom: parent.bottom; leftMargin: 8; rightMargin: 8 }
                                height: 2
                                radius: 1
                                color: Theme.accentIndigo
                            }

                            MouseArea {
                                id: navMa
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: root.navigateTo(navItem.modelData.page)
                            }
                        }
                    }
                }

                Item { Layout.fillWidth: true }

                AppButton {
                    text: Theme.dark ? "Claro" : "Escuro"
                    variant: "ghost"
                    Layout.preferredHeight: 34
                    onClicked: app.darkMode = !app.darkMode
                }
            }
        }

        // Main Screen Container
        StackLayout {
            id: stack
            Layout.fillWidth: true
            Layout.fillHeight: true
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
                onOpenRecall: root.navigateTo(2)
                onOpenSimulado: root.navigateTo(3)
                onOpenPerformance: root.navigateTo(4)
                onOpenPackages: root.navigateTo(5)
            }

            StudyPage {
                onBackHome: root.navigateTo(0)
                onOpenRecallFromSession: {
                    recallPage.loadQuestions(app.getRecallQuestionsForCurrentSession(12))
                    stack.currentIndex = 2
                }
            }

            ActiveRecallPage {
                id: recallPage
                onBackRequested: root.navigateTo(0)
            }

            SimuladoPage {
                onBackRequested: root.navigateTo(0)
                onSimuladoStarted: stack.currentIndex = 1
            }

            PerformancePage {
                id: perfPage
                onBackRequested: root.navigateTo(0)
                onOpenStudyRequested: stack.currentIndex = 1
            }

            PackagesPage {
                onBackRequested: root.navigateTo(0)
            }
        }

        // Mobile Bottom Navigation Bar (Android / Compact screens >= 48dp hit target)
        Rectangle {
            visible: root.showBottomMobileBar
            Layout.fillWidth: true
            Layout.preferredHeight: 58
            color: Theme.bgSecondary

            Rectangle {
                anchors { left: parent.left; right: parent.right; top: parent.top }
                height: 1
                color: Theme.cardBorder
            }

            RowLayout {
                anchors { fill: parent; leftMargin: 6; rightMargin: 6 }
                spacing: 4

                Repeater {
                    model: [
                        { label: "Início", page: 0 },
                        { label: "Estudar", page: 1 },
                        { label: "Simulado", page: 3 },
                        { label: "Recall", page: 2 },
                        { label: "Mais", page: 4 }
                    ]
                    AppButton {
                        required property var modelData
                        text: modelData.label
                        variant: "tab"
                        active: stack.currentIndex === modelData.page
                        Layout.fillWidth: true
                        Layout.preferredHeight: 44
                        onClicked: root.navigateTo(modelData.page)
                    }
                }
            }
        }
    }
}
