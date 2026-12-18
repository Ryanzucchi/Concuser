import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root
    signal backRequested()

    property var questions: []
    property int currentIndex: 0
    property int level: 1 // 1..5
    property bool peekMode: false
    property var evalResult: null

    readonly property var q: (questions.length > 0 && currentIndex >= 0 && currentIndex < questions.length) ? questions[currentIndex] : ({})

    function loadQuestions(list) {
        questions = list || []
        currentIndex = 0
        level = 1
        peekMode = false
        evalResult = null
        typingEdit.text = ""
    }

    function currentTargetText() {
        if (!q || !q.id) return ""
        var alts = q.alternatives || []
        var corr = null
        for (var i = 0; i < alts.length; i++) {
            if (alts[i].isCorrect) { corr = alts[i]; break }
        }
        var ansTxt = corr ? ("Resposta correta (" + corr.label + "): " + corr.contentHtml) : ""
        var expTxt = corr ? (corr.correctJustification + " " + (q.generalCommentHtml || "")) : ""

        if (sourceCombo.currentIndex === 0) {
            return (q.statementHtml || "") + " " + ansTxt
        } else if (sourceCombo.currentIndex === 1) {
            return expTxt.trim() !== "" ? expTxt : ansTxt
        } else {
            return (q.statementHtml || "") + " " + ansTxt + " " + expTxt
        }
    }

    function levelTitle(lvl) {
        if (lvl === 1) return "Nível 1/5 · Texto Completo (100%)"
        if (lvl === 2) return "Nível 2/5 · Lacunas Leves (70%)"
        if (lvl === 3) return "Nível 3/5 · Lacunas Médias (40%)"
        if (lvl === 4) return "Nível 4/5 · Apenas Iniciais (15%)"
        return "Nível 5/5 · Memória Pura (0%)"
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // Header
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: root.width < 820 ? 96 : 62
            color: Theme.bgSecondary
            Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: Theme.cardBorder }

            Flow {
                anchors.fill: parent; anchors.margins: 10; spacing: 10

                Button {
                    text: "← Voltar"
                    implicitHeight: 36
                    onClicked: root.backRequested()
                    background: Rectangle { radius: 8; color: Theme.cardBgElevated; border.color: Theme.cardBorder }
                    contentItem: Label { text: parent.text; color: Theme.textPrimary; font.bold: true; leftPadding: 8; rightPadding: 8; verticalAlignment: Text.AlignVCenter }
                }

                Label {
                    text: "🧠 Recordação Ativa"
                    color: Theme.accentCyan; font.pixelSize: 16; font.bold: true
                    height: 36; verticalAlignment: Text.AlignVCenter
                }

                ComboBox {
                    id: sourceCombo
                    implicitWidth: 265
                    model: [
                        "Pergunta + Resposta Correta",
                        "Explicação Detalhada",
                        "Questão + Explicação Detalhada"
                    ]
                    currentIndex: 1
                    onActivated: {
                        root.level = 1; root.evalResult = null; typingEdit.text = ""
                    }
                }

                Rectangle {
                    radius: Theme.radiusPill; implicitWidth: lvLbl.implicitWidth + 18; implicitHeight: 32
                    color: Theme.infoBg; border.color: Theme.infoBorder
                    Label { id: lvLbl; anchors.centerIn: parent; text: root.levelTitle(root.level); color: Theme.textPrimary; font.pixelSize: 12; font.bold: true }
                }

                Button {
                    text: "←"
                    enabled: root.currentIndex > 0
                    implicitWidth: 36; implicitHeight: 36
                    onClicked: { root.currentIndex--; root.level = 1; root.evalResult = null; typingEdit.text = "" }
                    background: Rectangle { radius: 8; color: Theme.cardBgElevated; border.color: Theme.cardBorder }
                    contentItem: Label { text: parent.text; color: parent.enabled ? Theme.textPrimary : Theme.textMuted; font.bold: true; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                }
                Label {
                    text: (root.currentIndex + 1) + "/" + root.questions.length
                    color: Theme.textPrimary; font.bold: true; height: 36; verticalAlignment: Text.AlignVCenter
                }
                Button {
                    text: "→"
                    enabled: root.currentIndex + 1 < root.questions.length
                    implicitWidth: 36; implicitHeight: 36
                    onClicked: { root.currentIndex++; root.level = 1; root.evalResult = null; typingEdit.text = "" }
                    background: Rectangle { radius: 8; color: Theme.cardBgElevated; border.color: Theme.cardBorder }
                    contentItem: Label { text: parent.text; color: parent.enabled ? Theme.textPrimary : Theme.textMuted; font.bold: true; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                }
            }
        }

        // Level Progress Bar
        Rectangle {
            Layout.fillWidth: true; height: 5; color: Theme.cardBg
            Rectangle {
                height: parent.height; width: parent.width * (root.level / 5.0)
                gradient: Gradient {
                    orientation: Gradient.Horizontal
                    GradientStop { position: 0.0; color: Theme.accentViolet }
                    GradientStop { position: 1.0; color: Theme.accentCyan }
                }
            }
        }

        ScrollView {
            Layout.fillWidth: true; Layout.fillHeight: true; contentWidth: availableWidth; clip: true
            ColumnLayout {
                width: parent.width
                spacing: 14

                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.margins: root.width < 820 ? 12 : 24
                    spacing: 14

                    // Anchor Question
                    Rectangle {
                        Layout.fillWidth: true; implicitHeight: qAnchorCol.implicitHeight + 24
                        radius: Theme.radiusMd; color: Theme.cardBgElevated; border.color: Theme.cardBorder
                        Rectangle { width: 4; height: parent.height; radius: 2; color: Theme.accentCyan }
                        ColumnLayout {
                            id: qAnchorCol; anchors.fill: parent; anchors.margins: 12; anchors.leftMargin: 16; spacing: 4
                            Label { text: (q.sourceReference || "") + " (Questão " + (root.currentIndex + 1) + "/" + root.questions.length + ")"; color: Theme.textSecondary; font.pixelSize: 12; font.bold: true; wrapMode: Text.WordWrap; Layout.fillWidth: true }
                            Label { text: q.statementHtml || ""; textFormat: Text.RichText; wrapMode: Text.WordWrap; color: Theme.textPrimary; font.pixelSize: 14; Layout.fillWidth: true }
                        }
                    }

                    // Fading Guide Card
                    Rectangle {
                        Layout.fillWidth: true; implicitHeight: guideCol.implicitHeight + 26
                        radius: Theme.radiusLg; color: Theme.cardBg; border.color: Theme.accentIndigo
                        ColumnLayout {
                            id: guideCol; anchors.fill: parent; anchors.margins: 14; spacing: 8
                            RowLayout {
                                Layout.fillWidth: true
                                Label { text: "Texto-Guia (simplifica a cada nível)"; color: Theme.textSecondary; font.pixelSize: 13; font.bold: true }
                                Item { Layout.fillWidth: true }
                                Button {
                                    text: root.peekMode ? "Ocultar Completo" : "👁 Espiar Completo"
                                    implicitHeight: 30
                                    onClicked: root.peekMode = !root.peekMode
                                    background: Rectangle { radius: 8; color: Theme.cardBgElevated; border.color: Theme.cardBorder }
                                    contentItem: Label { text: parent.text; color: Theme.accentCyan; font.pixelSize: 12; font.bold: true; leftPadding: 8; rightPadding: 8; verticalAlignment: Text.AlignVCenter }
                                }
                            }
                            Rectangle {
                                Layout.fillWidth: true; implicitHeight: guideTxt.implicitHeight + 20
                                radius: Theme.radiusSm; color: Theme.bgPrimary; border.color: Theme.cardBorder
                                Label {
                                    id: guideTxt
                                    anchors.fill: parent; anchors.margins: 10
                                    wrapMode: Text.WordWrap; color: Theme.textPrimary; font.pixelSize: 15
                                    text: app.buildFadedRecallText(root.currentTargetText(), root.peekMode ? 1 : root.level)
                                }
                            }
                        }
                    }

                    // Typing Area Card
                    Rectangle {
                        Layout.fillWidth: true; implicitHeight: typeCol.implicitHeight + 26
                        radius: Theme.radiusLg; color: Theme.cardBg; border.color: Theme.cardBorder
                        ColumnLayout {
                            id: typeCol; anchors.fill: parent; anchors.margins: 14; spacing: 10

                            Label { text: "Digite sua explicação / resposta de memória:"; color: Theme.textSecondary; font.pixelSize: 13; font.bold: true }

                            ScrollView {
                                Layout.fillWidth: true; Layout.preferredHeight: 140
                                TextArea {
                                    id: typingEdit
                                    wrapMode: TextArea.Wrap
                                    color: Theme.textPrimary
                                    font.pixelSize: 14
                                    placeholderText: "Digite aqui e clique em 'Conferir Digitação'. Depois avance para o próximo nível com menos dicas!"
                                    placeholderTextColor: Theme.textMuted
                                    background: Rectangle { radius: Theme.radiusSm; color: Theme.bgPrimary; border.color: Theme.cardBorder }
                                }
                            }

                            Flow {
                                Layout.fillWidth: true; spacing: 10
                                Button {
                                    text: "✓ Conferir Digitação"
                                    implicitHeight: 40
                                    onClicked: {
                                        root.evalResult = app.evaluateRecallTyping(root.currentTargetText(), typingEdit.text, root.level)
                                    }
                                    background: Rectangle {
                                        radius: 10
                                        gradient: Gradient {
                                            orientation: Gradient.Horizontal
                                            GradientStop { position: 0.0; color: Theme.accentIndigo }
                                            GradientStop { position: 1.0; color: Theme.accentViolet }
                                        }
                                    }
                                    contentItem: Label { text: parent.text; color: "#FFFFFF"; font.bold: true; leftPadding: 12; rightPadding: 12; verticalAlignment: Text.AlignVCenter }
                                }

                                Button {
                                    text: "↺ Repetir Nível"
                                    implicitHeight: 40
                                    onClicked: { typingEdit.text = ""; root.evalResult = null }
                                    background: Rectangle { radius: 10; color: Theme.cardBgElevated; border.color: Theme.cardBorder }
                                    contentItem: Label { text: parent.text; color: Theme.textPrimary; font.bold: true; leftPadding: 10; rightPadding: 10; verticalAlignment: Text.AlignVCenter }
                                }

                                Button {
                                    text: root.level < 5 ? ("Avançar Nível " + (root.level + 1) + "/5 →") : "Próxima Questão →"
                                    implicitHeight: 40
                                    onClicked: {
                                        if (root.level < 5) {
                                            root.level++
                                            root.peekMode = false
                                            typingEdit.text = ""
                                            root.evalResult = null
                                        } else if (root.currentIndex + 1 < root.questions.length) {
                                            root.currentIndex++
                                            root.level = 1
                                            root.peekMode = false
                                            typingEdit.text = ""
                                            root.evalResult = null
                                        } else {
                                            root.backRequested()
                                        }
                                    }
                                    background: Rectangle { radius: 10; color: Theme.accentEmerald }
                                    contentItem: Label { text: parent.text; color: "#FFFFFF"; font.bold: true; leftPadding: 12; rightPadding: 12; verticalAlignment: Text.AlignVCenter }
                                }
                            }

                            // Diff Feedback
                            Rectangle {
                                visible: root.evalResult !== null
                                Layout.fillWidth: true; implicitHeight: diffCol.implicitHeight + 20
                                radius: Theme.radiusMd; color: Theme.bgPrimary; border.color: Theme.cardBorder
                                ColumnLayout {
                                    id: diffCol; anchors.fill: parent; anchors.margins: 10; spacing: 6
                                    Label {
                                        text: root.evalResult
                                              ? ("Cobertura no Nível " + root.level + "/5: " + Math.round(root.evalResult.accuracy) + "% (" + root.evalResult.matched + "/" + root.evalResult.total + " palavras-chave)")
                                              : ""
                                        color: (root.evalResult && root.evalResult.accuracy >= 70) ? Theme.accentEmerald : Theme.accentAmber
                                        font.bold: true; font.pixelSize: 14
                                    }
                                    Label {
                                        Layout.fillWidth: true
                                        text: root.evalResult ? root.evalResult.diffHtml : ""
                                        textFormat: Text.RichText; wrapMode: Text.WordWrap
                                        color: Theme.textPrimary; font.pixelSize: 13
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
