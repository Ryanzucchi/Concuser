import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Item {
    id: root

    signal backRequested()
    signal openStudyRequested()

    property var disciplineRows: []
    property var weaknessRows: []
    property var sessionRows: []
    property var errorRows: []
    property int activeTab: 0

    function reload() {
        disciplineRows = app.getDisciplinePerformance()
        weaknessRows = app.getRecurringWeaknesses()
        sessionRows = app.getExamSessions()
        errorRows = app.getWrongAttemptHistory()
    }

    onVisibleChanged: {
        if (visible) reload()
    }

    Component.onCompleted: reload()

    ColumnLayout {
        anchors {
            fill: parent
            margins: root.width < 700 ? 16 : 28
        }
        spacing: 16

        // Header Row
        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                Label {
                    text: "Painel de Desempenho"
                    color: Theme.textPrimary
                    font.pixelSize: 20
                    font.weight: Font.Bold
                }
                Label {
                    text: "Métricas de evolução, fraquezas recorrentes e histórico de erros"
                    color: Theme.textSecondary
                    font.pixelSize: 12
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }
            }

            AppButton {
                text: "Treinar Erradas (" + (app.stats.wrongPending || 0) + ")"
                variant: "primary"
                enabled: (app.stats.wrongPending || 0) > 0
                onClicked: {
                    if (app.startWrongDrill()) {
                        root.openStudyRequested()
                    }
                }
            }
        }

        // KPI Cards
        GridLayout {
            Layout.fillWidth: true
            columns: root.width < 720 ? 2 : 4
            columnSpacing: 12
            rowSpacing: 12

            Repeater {
                model: [
                    { label: "Questões Respondidas", value: (app.stats.answeredDistinct || 0) + " / " + (app.stats.totalQuestions || 0), accent: Theme.accentCyan },
                    { label: "Aproveitamento Geral", value: Math.round(app.stats.accuracy || 0) + "%", accent: Theme.accentEmerald },
                    { label: "Acertos / Erros", value: (app.stats.correctAttempts || 0) + " / " + (app.stats.wrongAttempts || 0), accent: Theme.accentIndigo },
                    { label: "Tempo Médio", value: Math.round(app.stats.avgElapsedSeconds || 0) + "s / q", accent: Theme.accentAmber }
                ]

                Rectangle {
                    required property var modelData
                    Layout.fillWidth: true
                    implicitHeight: 82
                    radius: Theme.radiusMd
                    color: Theme.cardBg
                    border.color: Theme.cardBorder
                    border.width: 1

                    ColumnLayout {
                        anchors { fill: parent; margins: 14 }
                        spacing: 4
                        Label {
                            text: modelData.label
                            color: Theme.textSecondary
                            font.pixelSize: 12
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }
                        Label {
                            text: modelData.value
                            color: modelData.accent
                            font.pixelSize: 22
                            font.weight: Font.Bold
                        }
                    }
                }
            }
        }

        // Tab Pills
        Flow {
            Layout.fillWidth: true
            spacing: 8

            Repeater {
                model: [
                    "Disciplinas (" + root.disciplineRows.length + ")",
                    "Fraquezas (" + root.weaknessRows.length + ")",
                    "Simulados (" + root.sessionRows.length + ")",
                    "Erros Recentes (" + root.errorRows.length + ")"
                ]

                AppButton {
                    required property int index
                    required property string modelData
                    text: modelData
                    variant: "tab"
                    active: root.activeTab === index
                    implicitHeight: 34
                    onClicked: root.activeTab = index
                }
            }
        }

        // Tab Content
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: Theme.radiusLg
            color: Theme.cardBg
            border.color: Theme.cardBorder
            border.width: 1
            clip: true

            // Tab 0: Disciplines
            ListView {
                anchors { fill: parent; margins: 14 }
                visible: root.activeTab === 0
                spacing: 8
                clip: true
                model: root.disciplineRows

                delegate: Rectangle {
                    required property var modelData
                    width: ListView.view.width
                    height: 64
                    radius: Theme.radiusMd
                    color: Theme.bgPrimary
                    border.color: Theme.cardBorder
                    border.width: 1

                    RowLayout {
                        anchors { fill: parent; margins: 12 }
                        spacing: 12

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 4
                            Label {
                                text: modelData.name || ""
                                color: Theme.textPrimary
                                font.pixelSize: 14
                                font.weight: Font.DemiBold
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }
                            Label {
                                text: modelData.total + " tentativas · " + modelData.correct + " acertos · " + modelData.wrong + " erros · " + Math.round(modelData.avgSeconds || 0) + "s"
                                color: Theme.textSecondary
                                font.pixelSize: 12
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }
                        }

                        Rectangle {
                            Layout.preferredWidth: 68
                            Layout.preferredHeight: 30
                            radius: Theme.radiusPill
                            color: (modelData.accuracy || 0) >= 70 ? Theme.successBg : Theme.errorBg
                            border.color: (modelData.accuracy || 0) >= 70 ? Theme.successBorder : Theme.errorBorder
                            Label {
                                anchors.centerIn: parent
                                text: Math.round(modelData.accuracy || 0) + "%"
                                color: (modelData.accuracy || 0) >= 70 ? Theme.successText : Theme.errorText
                                font.pixelSize: 13
                                font.weight: Font.Bold
                            }
                        }
                    }
                }

                Label {
                    anchors.centerIn: parent
                    visible: root.disciplineRows.length === 0
                    text: "Responda questões para visualizar estatísticas por disciplina."
                    color: Theme.textMuted
                    font.pixelSize: 14
                }
            }

            // Tab 1: Recurring Weaknesses
            ListView {
                anchors { fill: parent; margins: 14 }
                visible: root.activeTab === 1
                spacing: 8
                clip: true
                model: root.weaknessRows

                delegate: Rectangle {
                    required property var modelData
                    width: ListView.view.width
                    implicitHeight: colWeak.implicitHeight + 24
                    radius: Theme.radiusMd
                    color: Theme.bgPrimary
                    border.color: Theme.errorBorder
                    border.width: 1

                    ColumnLayout {
                        id: colWeak
                        anchors { fill: parent; margins: 12 }
                        spacing: 4

                        RowLayout {
                            Layout.fillWidth: true
                            Label {
                                text: modelData.topic || "Assunto geral"
                                color: Theme.textPrimary
                                font.pixelSize: 14
                                font.weight: Font.Bold
                                Layout.fillWidth: true
                                wrapMode: Text.WordWrap
                            }
                            Rectangle {
                                Layout.preferredWidth: 88
                                Layout.preferredHeight: 24
                                radius: Theme.radiusPill
                                color: Theme.errorBg
                                Label {
                                    anchors.centerIn: parent
                                    text: modelData.wrongCount + " erros"
                                    color: Theme.errorText
                                    font.pixelSize: 11
                                    font.weight: Font.Bold
                                }
                            }
                        }

                        Label {
                            text: (modelData.discipline || "") + " · " + modelData.totalAttempts + " tentativas"
                            color: Theme.accentCyan
                            font.pixelSize: 12
                        }

                        Label {
                            visible: (modelData.sampleErrorReason || "").length > 0
                            text: modelData.sampleErrorReason || ""
                            color: Theme.textSecondary
                            font.pixelSize: 12
                            wrapMode: Text.WordWrap
                            Layout.fillWidth: true
                        }
                    }
                }

                Label {
                    anchors.centerIn: parent
                    visible: root.weaknessRows.length === 0
                    text: "Nenhuma fraqueza recorrente (>= 2 erros no mesmo assunto) identificada ainda."
                    color: Theme.textMuted
                    font.pixelSize: 14
                    wrapMode: Text.WordWrap
                }
            }

            // Tab 2: Exam Sessions
            ListView {
                anchors { fill: parent; margins: 14 }
                visible: root.activeTab === 2
                spacing: 8
                clip: true
                model: root.sessionRows

                delegate: Rectangle {
                    required property var modelData
                    width: ListView.view.width
                    height: 64
                    radius: Theme.radiusMd
                    color: Theme.bgPrimary
                    border.color: Theme.cardBorder
                    border.width: 1

                    RowLayout {
                        anchors { fill: parent; margins: 12 }
                        spacing: 12

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 4
                            Label {
                                text: modelData.title || "Simulado"
                                color: Theme.textPrimary
                                font.pixelSize: 14
                                font.weight: Font.DemiBold
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }
                            Label {
                                text: (modelData.startedAt || "") + " · " + modelData.correct + "/" + modelData.totalAnswered + " acertos · " + modelData.elapsedSeconds + "s"
                                color: Theme.textSecondary
                                font.pixelSize: 12
                            }
                        }

                        Rectangle {
                            Layout.preferredWidth: 68
                            Layout.preferredHeight: 30
                            radius: Theme.radiusPill
                            color: (modelData.accuracy || 0) >= 70 ? Theme.successBg : Theme.errorBg
                            Label {
                                anchors.centerIn: parent
                                text: Math.round(modelData.accuracy || 0) + "%"
                                color: (modelData.accuracy || 0) >= 70 ? Theme.successText : Theme.errorText
                                font.pixelSize: 13
                                font.weight: Font.Bold
                            }
                        }
                    }
                }

                Label {
                    anchors.centerIn: parent
                    visible: root.sessionRows.length === 0
                    text: "Nenhum simulado finalizado ainda."
                    color: Theme.textMuted
                    font.pixelSize: 14
                }
            }

            // Tab 3: Wrong Attempt History
            ListView {
                anchors { fill: parent; margins: 14 }
                visible: root.activeTab === 3
                spacing: 8
                clip: true
                model: root.errorRows

                delegate: Rectangle {
                    required property var modelData
                    width: ListView.view.width
                    implicitHeight: errCol.implicitHeight + 22
                    radius: Theme.radiusMd
                    color: Theme.bgPrimary
                    border.color: Theme.cardBorder
                    border.width: 1

                    ColumnLayout {
                        id: errCol
                        anchors { fill: parent; margins: 11 }
                        spacing: 4

                        RowLayout {
                            Layout.fillWidth: true
                            Label {
                                text: (modelData.discipline || "") + " · " + (modelData.sourceReference || "")
                                color: Theme.textPrimary
                                font.pixelSize: 13
                                font.weight: Font.Bold
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }
                            Label {
                                text: "Marcou " + modelData.selectedLabel + " | Correta " + modelData.correctLabel
                                color: Theme.errorText
                                font.pixelSize: 12
                                font.weight: Font.DemiBold
                            }
                        }

                        Label {
                            visible: (modelData.reviewTopic || "").length > 0
                            text: "Estudar: " + (modelData.reviewTopic || "")
                            color: Theme.accentCyan
                            font.pixelSize: 12
                            wrapMode: Text.WordWrap
                            Layout.fillWidth: true
                        }

                        Label {
                            visible: (modelData.errorReason || "").length > 0
                            text: modelData.errorReason || ""
                            color: Theme.textSecondary
                            font.pixelSize: 12
                            wrapMode: Text.WordWrap
                            Layout.fillWidth: true
                        }
                    }
                }

                Label {
                    anchors.centerIn: parent
                    visible: root.errorRows.length === 0
                    text: "Nenhum erro registrado até o momento."
                    color: Theme.textMuted
                    font.pixelSize: 14
                }
            }
        }
    }
}
