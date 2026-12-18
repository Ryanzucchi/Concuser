import QtQuick
import QtQuick.Controls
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
        anchors.fill: parent
        anchors.margins: width < 700 ? 14 : 24
        spacing: 16

        // Top Bar
        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            Button {
                text: "← Início"
                onClicked: root.backRequested()
                background: Rectangle {
                    radius: Theme.radiusPill
                    color: Theme.cardBg
                    border.color: Theme.cardBorder
                    border.width: 1
                }
                contentItem: Text {
                    text: parent.text
                    color: Theme.textPrimary
                    font.pixelSize: 13
                    font.weight: Font.Medium
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    leftPadding: 12
                    rightPadding: 12
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                Text {
                    text: "Painel de Desempenho"
                    color: Theme.textPrimary
                    font.pixelSize: 20
                    font.weight: Font.Bold
                }
                Text {
                    text: "Métricas de evolução, fraquezas recorrentes e histórico de erros"
                    color: Theme.textSecondary
                    font.pixelSize: 12
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }
            }

            Button {
                text: "Treinar Erradas (" + (app.stats.wrongPending || 0) + ")"
                enabled: (app.stats.wrongPending || 0) > 0
                onClicked: {
                    if (app.startWrongDrill()) {
                        root.openStudyRequested()
                    }
                }
                background: Rectangle {
                    radius: Theme.radiusPill
                    gradient: Gradient {
                        orientation: Gradient.Horizontal
                        GradientStop { position: 0.0; color: parent.enabled ? Theme.accentIndigo : Theme.cardBg }
                        GradientStop { position: 1.0; color: parent.enabled ? Theme.accentViolet : Theme.cardBg }
                    }
                    border.color: parent.enabled ? "transparent" : Theme.cardBorder
                }
                contentItem: Text {
                    text: parent.text
                    color: parent.enabled ? "#FFFFFF" : Theme.textMuted
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    leftPadding: 14
                    rightPadding: 14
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

                delegate: Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: 82
                    radius: Theme.radiusMd
                    color: Theme.cardBg
                    border.color: Theme.cardBorder
                    border.width: 1

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 14
                        spacing: 4
                        Text {
                            text: modelData.label
                            color: Theme.textSecondary
                            font.pixelSize: 12
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }
                        Text {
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
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Repeater {
                model: [
                    "Disciplinas (" + disciplineRows.length + ")",
                    "Fraquezas (" + weaknessRows.length + ")",
                    "Simulados (" + sessionRows.length + ")",
                    "Erros Recentes (" + errorRows.length + ")"
                ]

                delegate: Button {
                    text: modelData
                    onClicked: root.activeTab = index
                    background: Rectangle {
                        radius: Theme.radiusPill
                        color: root.activeTab === index ? Theme.accentIndigo : Theme.cardBg
                        border.color: root.activeTab === index ? Theme.accentIndigo : Theme.cardBorder
                        border.width: 1
                    }
                    contentItem: Text {
                        text: parent.text
                        color: root.activeTab === index ? "#FFFFFF" : Theme.textSecondary
                        font.pixelSize: 12
                        font.weight: Font.DemiBold
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        leftPadding: 12
                        rightPadding: 12
                    }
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
                anchors.fill: parent
                anchors.margins: 12
                visible: root.activeTab === 0
                spacing: 8
                clip: true
                model: root.disciplineRows

                delegate: Rectangle {
                    width: ListView.view.width
                    height: 64
                    radius: Theme.radiusMd
                    color: Theme.cardBgElevated
                    border.color: Theme.cardBorder
                    border.width: 1

                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 12
                        spacing: 12

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 4
                            Text {
                                text: modelData.name || ""
                                color: Theme.textPrimary
                                font.pixelSize: 14
                                font.weight: Font.DemiBold
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }
                            Text {
                                text: modelData.total + " tentativas • " + modelData.correct + " acertos • " + modelData.wrong + " erros • " + Math.round(modelData.avgSeconds || 0) + "s"
                                color: Theme.textSecondary
                                font.pixelSize: 12
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }
                        }

                        Rectangle {
                            width: 68
                            height: 30
                            radius: Theme.radiusPill
                            color: (modelData.accuracy || 0) >= 70 ? Theme.successBg : Theme.errorBg
                            border.color: (modelData.accuracy || 0) >= 70 ? Theme.successBorder : Theme.errorBorder
                            Text {
                                anchors.centerIn: parent
                                text: Math.round(modelData.accuracy || 0) + "%"
                                color: (modelData.accuracy || 0) >= 70 ? Theme.successText : Theme.errorText
                                font.pixelSize: 13
                                font.weight: Font.Bold
                            }
                        }
                    }
                }

                Text {
                    anchors.centerIn: parent
                    visible: root.disciplineRows.length === 0
                    text: "Responda questões para visualizar estatísticas por disciplina."
                    color: Theme.textMuted
                    font.pixelSize: 14
                }
            }

            // Tab 1: Recurring Weaknesses
            ListView {
                anchors.fill: parent
                anchors.margins: 12
                visible: root.activeTab === 1
                spacing: 8
                clip: true
                model: root.weaknessRows

                delegate: Rectangle {
                    width: ListView.view.width
                    implicitHeight: colWeak.implicitHeight + 24
                    radius: Theme.radiusMd
                    color: Theme.cardBgElevated
                    border.color: Theme.errorBorder
                    border.width: 1

                    ColumnLayout {
                        id: colWeak
                        anchors.fill: parent
                        anchors.margins: 12
                        spacing: 4

                        RowLayout {
                            Layout.fillWidth: true
                            Text {
                                text: modelData.topic || "Assunto geral"
                                color: Theme.textPrimary
                                font.pixelSize: 14
                                font.weight: Font.Bold
                                Layout.fillWidth: true
                                wrapMode: Text.WordWrap
                            }
                            Rectangle {
                                width: 88
                                height: 24
                                radius: Theme.radiusPill
                                color: Theme.errorBg
                                Text {
                                    anchors.centerIn: parent
                                    text: modelData.wrongCount + " erros"
                                    color: Theme.errorText
                                    font.pixelSize: 11
                                    font.weight: Font.Bold
                                }
                            }
                        }

                        Text {
                            text: (modelData.discipline || "") + " • " + modelData.totalAttempts + " tentativas"
                            color: Theme.accentCyan
                            font.pixelSize: 12
                        }

                        Text {
                            visible: (modelData.sampleErrorReason || "").length > 0
                            text: modelData.sampleErrorReason || ""
                            color: Theme.textSecondary
                            font.pixelSize: 12
                            wrapMode: Text.WordWrap
                            Layout.fillWidth: true
                        }
                    }
                }

                Text {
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
                anchors.fill: parent
                anchors.margins: 12
                visible: root.activeTab === 2
                spacing: 8
                clip: true
                model: root.sessionRows

                delegate: Rectangle {
                    width: ListView.view.width
                    height: 64
                    radius: Theme.radiusMd
                    color: Theme.cardBgElevated
                    border.color: Theme.cardBorder
                    border.width: 1

                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 12
                        spacing: 12

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 4
                            Text {
                                text: modelData.title || "Simulado"
                                color: Theme.textPrimary
                                font.pixelSize: 14
                                font.weight: Font.DemiBold
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }
                            Text {
                                text: (modelData.startedAt || "") + " • " + modelData.correct + "/" + modelData.totalAnswered + " acertos • " + modelData.elapsedSeconds + "s"
                                color: Theme.textSecondary
                                font.pixelSize: 12
                            }
                        }

                        Rectangle {
                            width: 68
                            height: 30
                            radius: Theme.radiusPill
                            color: (modelData.accuracy || 0) >= 70 ? Theme.successBg : Theme.errorBg
                            Text {
                                anchors.centerIn: parent
                                text: Math.round(modelData.accuracy || 0) + "%"
                                color: (modelData.accuracy || 0) >= 70 ? Theme.successText : Theme.errorText
                                font.pixelSize: 13
                                font.weight: Font.Bold
                            }
                        }
                    }
                }

                Text {
                    anchors.centerIn: parent
                    visible: root.sessionRows.length === 0
                    text: "Nenhum simulado finalizado ainda."
                    color: Theme.textMuted
                    font.pixelSize: 14
                }
            }

            // Tab 3: Wrong Attempt History
            ListView {
                anchors.fill: parent
                anchors.margins: 12
                visible: root.activeTab === 3
                spacing: 8
                clip: true
                model: root.errorRows

                delegate: Rectangle {
                    width: ListView.view.width
                    implicitHeight: errCol.implicitHeight + 22
                    radius: Theme.radiusMd
                    color: Theme.cardBgElevated
                    border.color: Theme.cardBorder
                    border.width: 1

                    ColumnLayout {
                        id: errCol
                        anchors.fill: parent
                        anchors.margins: 11
                        spacing: 4

                        RowLayout {
                            Layout.fillWidth: true
                            Text {
                                text: (modelData.discipline || "") + " • " + (modelData.sourceReference || "")
                                color: Theme.textPrimary
                                font.pixelSize: 13
                                font.weight: Font.Bold
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }
                            Text {
                                text: "Marcou " + modelData.selectedLabel + " | Correta " + modelData.correctLabel
                                color: Theme.errorText
                                font.pixelSize: 12
                                font.weight: Font.DemiBold
                            }
                        }

                        Text {
                            visible: (modelData.reviewTopic || "").length > 0
                            text: "Estudar: " + (modelData.reviewTopic || "")
                            color: Theme.accentCyan
                            font.pixelSize: 12
                            wrapMode: Text.WordWrap
                            Layout.fillWidth: true
                        }

                        Text {
                            visible: (modelData.errorReason || "").length > 0
                            text: modelData.errorReason || ""
                            color: Theme.textSecondary
                            font.pixelSize: 12
                            wrapMode: Text.WordWrap
                            Layout.fillWidth: true
                        }
                    }
                }

                Text {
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
