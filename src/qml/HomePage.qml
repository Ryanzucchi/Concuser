import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Item {
    id: root

    signal openStudy(string pkgCode, string discipline)
    signal openOrgao(string pkgCode, string orgao, bool examMode)
    signal openSimulado()
    signal openRecall()
    signal openPerformance()
    signal openPackages()

    property string discFilter: ""
    property string orgaoFilter: ""

    readonly property bool isCompact: width < 860

    ScrollView {
        anchors.fill: parent
        contentWidth: availableWidth
        clip: true

        ColumnLayout {
            width: parent.width
            spacing: 0

            ColumnLayout {
                Layout.fillWidth: true
                Layout.maximumWidth: 1320
                Layout.alignment: Qt.AlignHCenter
                Layout.leftMargin: root.isCompact ? 16 : 32
                Layout.rightMargin: root.isCompact ? 16 : 32
                Layout.topMargin: root.isCompact ? 18 : 28
                Layout.bottomMargin: 32
                spacing: 22

                // Open Editorial Workspace Header (no generic hero card wrapper)
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 16

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 16

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 4
                            Label {
                                text: "Caderno de Estudos"
                                color: Theme.textPrimary
                                font.pixelSize: root.isCompact ? 22 : 26
                                font.weight: Font.Bold
                                font.letterSpacing: -0.4
                            }
                            Label {
                                text: "Escolha uma matéria, uma prova anterior ou retome de onde parou"
                                color: Theme.textSecondary
                                font.pixelSize: 13
                                wrapMode: Text.WordWrap
                                Layout.fillWidth: true
                            }
                        }

                        AppComboBox {
                            id: pkgCombo
                            visible: !root.isCompact
                            Layout.preferredWidth: 300
                            Layout.preferredHeight: 38
                            model: {
                                const arr = [{ code: "", label: "Pacote: Todos" }]
                                const pkgs = app.packages
                                for (let i = 0; i < pkgs.length; i++) {
                                    arr.push({ code: pkgs[i].code, label: pkgs[i].name + " (" + pkgs[i].questionCount + ")" })
                                }
                                return arr
                            }
                            textRole: "label"
                            valueRole: "code"
                            Component.onCompleted: {
                                const cur = app.homePackageFilter()
                                for (let i = 0; i < model.length; i++) {
                                    if (model[i].code === cur) { currentIndex = i; break }
                                }
                            }
                            onActivated: app.setHomePackageFilter(currentValue)
                        }
                    }

                    AppComboBox {
                        visible: root.isCompact
                        Layout.fillWidth: true
                        Layout.preferredHeight: 38
                        model: pkgCombo.model
                        textRole: "label"
                        valueRole: "code"
                        currentIndex: pkgCombo.currentIndex
                        onActivated: app.setHomePackageFilter(currentValue)
                    }

                    // Primary Study Actions + Compact Inline Progress
                    Flow {
                        Layout.fillWidth: true
                        spacing: 10

                        AppButton {
                            text: "Continuar Estudo Livre"
                            variant: "primary"
                            implicitHeight: 40
                            onClicked: root.openStudy(app.homePackageFilter(), "")
                        }

                        AppButton {
                            text: "Treinar Erradas (" + app.stats.wrongPending + ")"
                            variant: "danger"
                            enabled: app.stats.wrongPending > 0
                            implicitHeight: 40
                            onClicked: if (app.startWrongDrill()) root.openStudy("", "__ACTIVE__")
                        }

                        AppButton {
                            text: "Favoritas (" + app.stats.bookmarkedCount + ")"
                            variant: "secondary"
                            enabled: app.stats.bookmarkedCount > 0
                            implicitHeight: 40
                            onClicked: if (app.startBookmarksDrill()) root.openStudy("", "__ACTIVE__")
                        }
                    }
                }

                // Single Unified Metrics & Progress Strip (replaces 5 separate KPI boxes + hero box)
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: metricsGrid.implicitHeight + 28
                    radius: Theme.radiusLg
                    color: Theme.cardBg
                    border.color: Theme.cardBorder
                    border.width: 1

                    GridLayout {
                        id: metricsGrid
                        anchors { fill: parent; margins: 16 }
                        columns: root.isCompact ? 2 : 5
                        columnSpacing: 20
                        rowSpacing: 14

                        // Col 1: Questões
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2
                            Label { text: "Banco ativo"; color: Theme.textSecondary; font.pixelSize: 12 }
                            Label { text: String(app.stats.totalQuestions) + " questões"; color: Theme.textPrimary; font.pixelSize: 18; font.weight: Font.Bold }
                        }

                        // Col 2: Resolvidas
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2
                            Label { text: "Resolvidas"; color: Theme.textSecondary; font.pixelSize: 12 }
                            Label { text: app.stats.answeredDistinct + " / " + app.stats.totalQuestions; color: Theme.textPrimary; font.pixelSize: 18; font.weight: Font.Bold }
                        }

                        // Col 3: Aproveitamento
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2
                            Label { text: "Aproveitamento"; color: Theme.textSecondary; font.pixelSize: 12 }
                            Label {
                                text: app.stats.totalAttempts > 0 ? (app.stats.accuracy.toFixed(1) + "%") : "0%"
                                color: app.stats.accuracy >= 70 ? Theme.accentEmerald : Theme.textPrimary
                                font.pixelSize: 18
                                font.weight: Font.Bold
                            }
                        }

                        // Col 4: Meta Diária with thin bar
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 5
                            RowLayout {
                                Layout.fillWidth: true
                                Label { text: "Meta diária"; color: Theme.textSecondary; font.pixelSize: 12 }
                                Item { Layout.fillWidth: true }
                                Label { text: app.gamification.todayAnswered + "/" + app.gamification.dailyGoal; color: Theme.accentEmerald; font.pixelSize: 12; font.weight: Font.DemiBold }
                            }
                            Rectangle {
                                Layout.fillWidth: true; Layout.preferredHeight: 5; radius: 3; color: Theme.cardBgElevated
                                Rectangle {
                                    width: parent.width * Math.min(1.0, app.gamification.dailyProgress / 100.0)
                                    height: parent.height; radius: 3; color: Theme.accentEmerald
                                }
                            }
                        }

                        // Col 5: Nível & Sequência with thin bar
                        ColumnLayout {
                            Layout.fillWidth: true
                            Layout.columnSpan: root.isCompact ? 2 : 1
                            spacing: 5
                            RowLayout {
                                Layout.fillWidth: true
                                Label { text: "Nível " + app.gamification.level + " (" + app.gamification.streakDays + "d)"; color: Theme.textSecondary; font.pixelSize: 12 }
                                Item { Layout.fillWidth: true }
                                Label { text: app.gamification.totalXp + " XP"; color: Theme.accentIndigo; font.pixelSize: 12; font.weight: Font.DemiBold }
                            }
                            Rectangle {
                                Layout.fillWidth: true; Layout.preferredHeight: 5; radius: 3; color: Theme.cardBgElevated
                                Rectangle {
                                    width: parent.width * Math.min(1.0, app.gamification.levelProgress / 100.0)
                                    height: parent.height; radius: 3; color: Theme.accentIndigo
                                }
                            }
                        }
                    }
                }

                // Dual Editorial Sheets: Por Matéria & Por Prova / Órgão (clean hairline rows, no nested boxes)
                GridLayout {
                    Layout.fillWidth: true
                    columns: root.isCompact ? 1 : 2
                    columnSpacing: 18
                    rowSpacing: 18

                    // Left Sheet: Matérias
                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 466
                        radius: Theme.radiusLg
                        color: Theme.cardBg
                        border.color: Theme.cardBorder
                        border.width: 1

                        ColumnLayout {
                            anchors.fill: parent
                            spacing: 0

                            RowLayout {
                                Layout.fillWidth: true
                                Layout.margins: 18
                                Layout.bottomMargin: 12
                                spacing: 10
                                Label {
                                    text: "Por Matéria"
                                    color: Theme.textPrimary
                                    font.pixelSize: 15
                                    font.weight: Font.Bold
                                    Layout.fillWidth: true
                                    elide: Text.ElideRight
                                }
                                TextField {
                                    placeholderText: "Filtrar..."
                                    placeholderTextColor: Theme.textMuted
                                    color: Theme.textPrimary
                                    font.pixelSize: 13
                                    Layout.preferredWidth: 160
                                    Layout.preferredHeight: 34
                                    leftPadding: 10; rightPadding: 10
                                    background: Rectangle {
                                        radius: Theme.radiusSm
                                        color: Theme.bgPrimary
                                        border.color: parent.activeFocus ? Theme.accentIndigo : Theme.cardBorder
                                        border.width: 1
                                    }
                                    onTextChanged: root.discFilter = text.trim().toLowerCase()
                                }
                            }

                            Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.cardBorder }

                            ListView {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                clip: true
                                model: app.disciplines
                                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                                delegate: Rectangle {
                                    required property int index
                                    required property var modelData
                                    readonly property bool visibleMatch: root.discFilter === "" || modelData.name.toLowerCase().indexOf(root.discFilter) >= 0
                                    visible: visibleMatch
                                    width: ListView.view.width
                                    height: visibleMatch ? 58 : 0
                                    color: discMa.containsMouse ? Theme.bgPrimary : Theme.cardBg

                                    RowLayout {
                                        anchors { fill: parent; leftMargin: 18; rightMargin: 18 }
                                        spacing: 12

                                        ColumnLayout {
                                            Layout.fillWidth: true
                                            spacing: 2
                                            Label {
                                                text: modelData.name
                                                color: Theme.textPrimary
                                                font.pixelSize: 13
                                                font.weight: Font.DemiBold
                                                elide: Text.ElideRight
                                                Layout.fillWidth: true
                                            }
                                            Label {
                                                text: modelData.count + " questões" + (modelData.hasAccuracy ? ("  ·  " + modelData.accuracy.toFixed(0) + "% acerto") : "")
                                                color: modelData.hasAccuracy ? (modelData.accuracy >= 70 ? Theme.accentEmerald : Theme.accentAmber) : Theme.textSecondary
                                                font.pixelSize: 12
                                            }
                                        }

                                        AppButton {
                                            text: "Estudar"
                                            variant: discMa.containsMouse ? "primary" : "secondary"
                                            Layout.preferredHeight: 32
                                            onClicked: root.openStudy(app.homePackageFilter(), modelData.name)
                                        }
                                    }

                                    Rectangle {
                                        anchors { left: parent.left; right: parent.right; bottom: parent.bottom; leftMargin: 18; rightMargin: 18 }
                                        height: 1
                                        color: Theme.hairline
                                    }

                                    MouseArea { id: discMa; anchors.fill: parent; hoverEnabled: true; acceptedButtons: Qt.NoButton }
                                }
                            }
                        }
                    }

                    // Right Sheet: Provas / Órgãos
                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 466
                        radius: Theme.radiusLg
                        color: Theme.cardBg
                        border.color: Theme.cardBorder
                        border.width: 1

                        ColumnLayout {
                            anchors.fill: parent
                            spacing: 0

                            RowLayout {
                                Layout.fillWidth: true
                                Layout.margins: 18
                                Layout.bottomMargin: 12
                                spacing: 10
                                Label {
                                    text: "Por Prova / Órgão"
                                    color: Theme.textPrimary
                                    font.pixelSize: 15
                                    font.weight: Font.Bold
                                    Layout.fillWidth: true
                                    elide: Text.ElideRight
                                }
                                TextField {
                                    placeholderText: "Filtrar..."
                                    placeholderTextColor: Theme.textMuted
                                    color: Theme.textPrimary
                                    font.pixelSize: 13
                                    Layout.preferredWidth: 160
                                    Layout.preferredHeight: 34
                                    leftPadding: 10; rightPadding: 10
                                    background: Rectangle {
                                        radius: Theme.radiusSm
                                        color: Theme.bgPrimary
                                        border.color: parent.activeFocus ? Theme.accentIndigo : Theme.cardBorder
                                        border.width: 1
                                    }
                                    onTextChanged: root.orgaoFilter = text.trim().toLowerCase()
                                }
                            }

                            Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.cardBorder }

                            ListView {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                clip: true
                                model: app.orgaos
                                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                                delegate: Rectangle {
                                    required property int index
                                    required property var modelData
                                    readonly property bool visibleMatch: root.orgaoFilter === "" || modelData.name.toLowerCase().indexOf(root.orgaoFilter) >= 0
                                    visible: visibleMatch
                                    width: ListView.view.width
                                    height: visibleMatch ? 58 : 0
                                    color: orgMa.containsMouse ? Theme.bgPrimary : Theme.cardBg

                                    RowLayout {
                                        anchors { fill: parent; leftMargin: 18; rightMargin: 18 }
                                        spacing: 8

                                        ColumnLayout {
                                            Layout.fillWidth: true
                                            spacing: 2
                                            Label {
                                                text: modelData.name
                                                color: Theme.textPrimary
                                                font.pixelSize: 13
                                                font.weight: Font.DemiBold
                                                elide: Text.ElideRight
                                                Layout.fillWidth: true
                                            }
                                            Label {
                                                text: modelData.count + " questões reais"
                                                color: Theme.textSecondary
                                                font.pixelSize: 12
                                            }
                                        }

                                        AppButton {
                                            text: "Estudo"
                                            variant: "outline"
                                            Layout.preferredHeight: 32
                                            onClicked: root.openOrgao(app.homePackageFilter(), modelData.name, false)
                                        }

                                        AppButton {
                                            text: "Prova"
                                            variant: "secondary"
                                            Layout.preferredHeight: 32
                                            onClicked: root.openOrgao(app.homePackageFilter(), modelData.name, true)
                                        }
                                    }

                                    Rectangle {
                                        anchors { left: parent.left; right: parent.right; bottom: parent.bottom; leftMargin: 18; rightMargin: 18 }
                                        height: 1
                                        color: Theme.hairline
                                    }

                                    MouseArea { id: orgMa; anchors.fill: parent; hoverEnabled: true; acceptedButtons: Qt.NoButton }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
