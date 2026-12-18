import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Item {
    id: root
    signal backHome()
    signal openRecallFromSession()

    property double selectedAltId: 0
    property var eliminatedMap: ({})
    property int questionSeconds: 0
    property int examSeconds: 0
    property int mobileTab: 0 // 0 = Questao, 1 = Rascunho (when width < 920)
    property bool showScratchpadDesktop: true
    property var lastResult: ({})

    readonly property bool isCompact: width < 920
    readonly property var q: app.currentQuestion
    readonly property bool isAnsweredStudy: !app.examMode && q.hasAttempt === true

    focus: true
    Keys.onLeftPressed: if (app.currentIndex > 0) app.prevQuestion()
    Keys.onRightPressed: if (app.currentIndex + 1 < app.questionCount) app.nextQuestion()
    Keys.onReturnPressed: {
        if (!app.examMode && !root.isAnsweredStudy && root.selectedAltId > 0) {
            root.lastResult = app.submitStudyAnswer(root.selectedAltId, root.questionSeconds)
            root.questionSeconds = 0
        } else if (app.currentIndex + 1 < app.questionCount) {
            app.nextQuestion()
        }
    }

    function formatClock(sec) {
        var h = Math.floor(sec / 3600)
        var m = Math.floor((sec % 3600) / 60)
        var s = sec % 60
        return (h < 10 ? "0" : "") + h + ":" + (m < 10 ? "0" : "") + m + ":" + (s < 10 ? "0" : "") + s
    }

    Connections {
        target: app
        function onCurrentQuestionChanged() {
            scratchpad.flushSave()
            root.questionSeconds = 0
            root.eliminatedMap = ({})
            root.selectedAltId = app.currentQuestion.selectedAlternativeId || 0
            root.lastResult = ({})
            if (app.currentQuestion.id) {
                scratchpad.loadData(
                    app.currentQuestion.id,
                    app.currentScratchpad.strokesJson || "[]",
                    app.currentScratchpad.typedNotes || ""
                )
            }
            qScroll.ScrollBar.vertical.position = 0
        }
        function onSessionChanged() {
            root.examSeconds = 0
        }
    }

    Timer {
        interval: 1000
        running: root.visible
        repeat: true
        onTriggered: {
            root.questionSeconds++
            if (app.examMode && !app.examFinished) root.examSeconds++
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // Session Sub-Bar
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: topStudyFlow.implicitHeight + 16
            color: Theme.bgSecondary
            Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: Theme.cardBorder }

            Flow {
                id: topStudyFlow
                anchors {
                    left: parent.left
                    right: parent.right
                    verticalCenter: parent.verticalCenter
                    leftMargin: isCompact ? 12 : 20
                    rightMargin: isCompact ? 12 : 20
                }
                spacing: 8

                AppButton {
                    visible: root.isCompact
                    text: "← Início"
                    variant: "secondary"
                    implicitHeight: 34
                    onClicked: { scratchpad.flushSave(); root.backHome() }
                }

                Rectangle {
                    radius: Theme.radiusPill
                    implicitWidth: modeLbl.implicitWidth + 20
                    implicitHeight: 34
                    color: app.examMode ? Theme.warningBg : (app.examFinished ? Theme.successBg : Theme.infoBg)
                    border.color: app.examMode ? Theme.warningBorder : (app.examFinished ? Theme.successBorder : Theme.infoBorder)
                    Label {
                        id: modeLbl
                        anchors.centerIn: parent
                        text: app.examMode ? ("MODO PROVA · " + root.formatClock(root.examSeconds))
                                           : (app.examFinished ? "REVISÃO PÓS-PROVA" : app.sessionTitle)
                        color: app.examMode ? Theme.warningText : (app.examFinished ? Theme.successText : Theme.infoText)
                        font.pixelSize: 12; font.bold: true
                    }
                }

                AppButton {
                    text: "Q " + (app.currentIndex + 1) + " / " + app.questionCount + " ▾"
                    variant: "secondary"
                    implicitHeight: 34
                    onClicked: {
                        jumpSpin.to = Math.max(1, app.questionCount)
                        jumpSpin.value = app.currentIndex + 1
                        jumpPopup.open()
                    }
                }

                Rectangle {
                    radius: Theme.radiusPill
                    implicitHeight: 34
                    implicitWidth: comboLbl.implicitWidth + 18
                    color: Theme.cardBgElevated
                    border.color: Theme.cardBorder
                    Label {
                        id: comboLbl
                        anchors.centerIn: parent
                        text: "Nv." + app.gamification.level + " · " + app.gamification.totalXp + " XP" + (app.sessionStreak >= 2 ? (" · " + app.sessionStreak + "x") : "")
                        color: Theme.accentCyan; font.pixelSize: 12; font.bold: true
                    }
                }

                AppButton {
                    visible: app.examMode && !app.examFinished
                    text: "Finalizar Prova (" + app.examAnsweredCount + "/" + app.questionCount + ")"
                    variant: "primary"
                    implicitHeight: 34
                    onClicked: {
                        scratchpad.flushSave()
                        const res = app.finalizeExam()
                        examResultDialog.resultData = res
                        examResultDialog.open()
                    }
                }

                AppButton {
                    visible: !isCompact
                    text: root.showScratchpadDesktop ? "Ocultar Rascunho" : "Mostrar Rascunho"
                    variant: "secondary"
                    implicitHeight: 34
                    onClicked: root.showScratchpadDesktop = !root.showScratchpadDesktop
                }
            }
        }

        // Progress Bar across top
        Rectangle {
            Layout.fillWidth: true; height: 4; color: Theme.cardBg
            Rectangle {
                height: parent.height
                width: app.questionCount > 0 ? parent.width * ((app.currentIndex + 1) / app.questionCount) : 0
                gradient: Gradient {
                    orientation: Gradient.Horizontal
                    GradientStop { position: 0.0; color: Theme.accentIndigo }
                    GradientStop { position: 1.0; color: Theme.accentCyan }
                }
            }
        }

        // Mobile Tab Switcher (only on compact/Android phones)
        RowLayout {
            visible: isCompact
            Layout.fillWidth: true
            spacing: 0
            Button {
                Layout.fillWidth: true; implicitHeight: 42
                text: "Questão"
                onClicked: root.mobileTab = 0
                background: Rectangle {
                    color: root.mobileTab === 0 ? Theme.accentIndigo : Theme.bgSecondary
                    Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: Theme.cardBorder }
                }
                contentItem: Label {
                    text: parent.text
                    color: root.mobileTab === 0 ? "#FFFFFF" : Theme.textPrimary
                    font.bold: true; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                }
            }
            Button {
                Layout.fillWidth: true; implicitHeight: 42
                text: "Rascunho"
                onClicked: root.mobileTab = 1
                background: Rectangle {
                    color: root.mobileTab === 1 ? Theme.accentIndigo : Theme.bgSecondary
                    Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: Theme.cardBorder }
                }
                contentItem: Label {
                    text: parent.text
                    color: root.mobileTab === 1 ? "#FFFFFF" : Theme.textPrimary
                    font.bold: true; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                }
            }
        }

        // Main Split Area (Question + Scratchpad)
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 12
            Layout.margins: isCompact ? 8 : 14

            // Question Scroll Area
            ScrollView {
                id: qScroll
                visible: !isCompact || root.mobileTab === 0
                Layout.fillWidth: true
                Layout.fillHeight: true
                contentWidth: availableWidth
                clip: true

                ColumnLayout {
                    width: parent.width
                    spacing: 14

                    // Question Header Card (Source + Bookmark)
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10
                        Label {
                            Layout.fillWidth: true
                            text: q.sourceReference || q.externalKey || ""
                            color: Theme.textSecondary; font.pixelSize: 13; font.bold: true; wrapMode: Text.WordWrap
                        }
                        Button {
                            text: q.isBookmarked ? "★ Favorita" : "☆ Favoritar"
                            implicitHeight: 32
                            onClicked: app.toggleBookmark(q.id)
                            background: Rectangle {
                                radius: 8
                                color: q.isBookmarked ? (Theme.dark ? "#2E2007" : "#FEF3C7") : Theme.cardBgElevated
                                border.color: q.isBookmarked ? Theme.accentAmber : Theme.cardBorder
                            }
                            contentItem: Label { text: parent.text; color: q.isBookmarked ? Theme.accentAmber : Theme.textPrimary; font.pixelSize: 12; font.bold: true; leftPadding: 8; rightPadding: 8; verticalAlignment: Text.AlignVCenter }
                        }
                    }

                    // Taxonomy Chips
                    Flow {
                        Layout.fillWidth: true; spacing: 6
                        Repeater {
                            model: q.disciplines || []
                            Rectangle {
                                radius: 6; implicitWidth: dLbl.implicitWidth + 14; implicitHeight: 24
                                color: Theme.dark ? "#1E2554" : "#DBEAFE"; border.color: Theme.accentIndigo
                                Label { id: dLbl; anchors.centerIn: parent; text: modelData; color: Theme.dark ? "#A5B4FC" : "#1D4ED8"; font.pixelSize: 11; font.bold: true }
                            }
                        }
                        Repeater {
                            model: q.topics || []
                            Rectangle {
                                radius: 6; implicitWidth: tLbl.implicitWidth + 14; implicitHeight: 24
                                color: Theme.dark ? "#251842" : "#EDE9FE"; border.color: Theme.accentViolet
                                Label { id: tLbl; anchors.centerIn: parent; text: modelData; color: Theme.dark ? "#DDD6FE" : "#5B21B6"; font.pixelSize: 11; font.bold: true }
                            }
                        }
                    }

                    // Support text card
                    Rectangle {
                        visible: (q.supportTextHtml || "").trim() !== ""
                        Layout.fillWidth: true
                        implicitHeight: supLbl.implicitHeight + 28
                        radius: Theme.radiusMd
                        color: Theme.cardBgElevated
                        border.color: Theme.cardBorder
                        Rectangle { width: 4; height: parent.height; radius: 2; color: Theme.accentCyan }
                        Label {
                            id: supLbl
                            anchors.fill: parent; anchors.margins: 14; anchors.leftMargin: 18
                            text: q.supportTextHtml || ""
                            textFormat: Text.RichText; wrapMode: Text.WordWrap
                            color: Theme.textPrimary; font.pixelSize: 14
                        }
                    }

                    // Statement Sheet
                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: stmtLbl.implicitHeight + 36
                        radius: Theme.radiusLg
                        color: Theme.cardBg
                        border.color: Theme.cardBorder
                        Label {
                            id: stmtLbl
                            anchors { fill: parent; margins: 18 }
                            text: q.statementHtml || ""
                            textFormat: Text.RichText; wrapMode: Text.WordWrap
                            lineHeight: 1.38
                            color: Theme.textPrimary; font.pixelSize: 16
                        }
                    }

                    // Verdict + XP Toast Banner (shown after answering in Study Mode)
                    Rectangle {
                        visible: root.isAnsweredStudy
                        Layout.fillWidth: true
                        implicitHeight: vLbl.implicitHeight + 20
                        radius: Theme.radiusMd
                        color: q.lastCorrect ? Theme.successBg : Theme.errorBg
                        border.color: q.lastCorrect ? Theme.successBorder : Theme.errorBorder
                        Label {
                            id: vLbl
                            anchors.fill: parent; anchors.margins: 10
                            wrapMode: Text.WordWrap
                            color: q.lastCorrect ? Theme.successText : Theme.errorText
                            font.pixelSize: 14; font.bold: true
                            text: q.lastCorrect
                                  ? ("✓ Você acertou! Alternativa " + q.selectedLabel + (root.lastResult.xpEarned ? ("  ·  +" + root.lastResult.xpEarned + " XP") : "") + " — confira a explicação detalhada e a análise de cada alternativa:")
                                  : ("✗ Você marcou " + q.selectedLabel + " — confira abaixo o motivo do erro e a explicação detalhada do gabarito oficial:")
                        }
                    }

                    // Alternatives Cards WITH INLINE DIAGNOSIS RIGHT INSIDE EACH CARD!
                    Repeater {
                        model: q.alternatives || []
                        delegate: Rectangle {
                            id: altCard
                            Layout.fillWidth: true
                            implicitHeight: altCol.implicitHeight + 24
                            radius: Theme.radiusMd

                            readonly property bool isSelected: root.selectedAltId === modelData.id
                            readonly property bool isEliminated: root.eliminatedMap[modelData.id] === true
                            readonly property bool showDiag: root.isAnsweredStudy

                            color: {
                                if (showDiag) {
                                    if (modelData.isCorrect) return Theme.successBg
                                    if (isSelected) return Theme.errorBg
                                    return Theme.cardBg
                                }
                                if (isSelected) return Theme.dark ? "#1B224B" : "#EEF2FF"
                                return altMa.containsMouse ? Theme.cardBgElevated : Theme.cardBg
                            }
                            border.width: (isSelected || (showDiag && modelData.isCorrect)) ? 2 : 1
                            border.color: {
                                if (showDiag) {
                                    if (modelData.isCorrect) return Theme.accentEmerald
                                    if (isSelected) return Theme.accentCoral
                                    return Theme.cardBorder
                                }
                                if (isSelected) return Theme.accentIndigo
                                return altMa.containsMouse ? Theme.accentCyan : Theme.cardBorder
                            }

                            ColumnLayout {
                                id: altCol
                                anchors.fill: parent; anchors.margins: 12; spacing: 10

                                RowLayout {
                                    Layout.fillWidth: true; spacing: 12

                                    Rectangle {
                                        width: 32; height: 32; radius: 16
                                        Layout.alignment: Qt.AlignTop
                                        color: {
                                            if (showDiag && modelData.isCorrect) return Theme.accentEmerald
                                            if (showDiag && isSelected && !modelData.isCorrect) return Theme.accentCoral
                                            if (isSelected) return Theme.accentIndigo
                                            return Theme.cardBgElevated
                                        }
                                        Label {
                                            anchors.centerIn: parent
                                            text: modelData.label
                                            color: (isSelected || (showDiag && modelData.isCorrect)) ? "#FFFFFF" : Theme.textPrimary
                                            font.bold: true; font.pixelSize: 13
                                        }
                                    }

                                    Label {
                                        Layout.fillWidth: true
                                        text: modelData.contentHtml
                                        textFormat: Text.RichText; wrapMode: Text.WordWrap
                                        color: altCard.isEliminated && !showDiag ? Theme.textMuted : Theme.textPrimary
                                        font.strikeout: altCard.isEliminated && !showDiag
                                        font.pixelSize: 14
                                    }

                                    Rectangle {
                                        visible: showDiag && (modelData.isCorrect || isSelected)
                                        radius: 10; implicitWidth: roleLbl.implicitWidth + 14; implicitHeight: 24
                                        color: modelData.isCorrect ? Theme.accentEmerald : Theme.accentCoral
                                        Label {
                                            id: roleLbl; anchors.centerIn: parent
                                            text: modelData.isCorrect ? (isSelected ? "✓ Sua escolha · Gabarito" : "✓ Gabarito") : "✗ Sua escolha"
                                            color: "#FFFFFF"; font.pixelSize: 11; font.bold: true
                                        }
                                    }
                                }

                                // INLINE DIAGNOSIS INSIDE THE ALTERNATIVE CARD!
                                Rectangle {
                                    visible: showDiag
                                    Layout.fillWidth: true
                                    implicitHeight: diagTxt.implicitHeight + 20
                                    radius: Theme.radiusSm
                                    color: modelData.isCorrect
                                           ? (Theme.dark ? "#05201A" : "#DCFCE7")
                                           : (isSelected ? (Theme.dark ? "#220A15" : "#FEE2E2") : Theme.bgSecondary)
                                    border.color: modelData.isCorrect ? Theme.successBorder : (isSelected ? Theme.errorBorder : Theme.cardBorder)

                                    Label {
                                        id: diagTxt
                                        anchors.fill: parent; anchors.margins: 10
                                        textFormat: Text.RichText; wrapMode: Text.WordWrap
                                        font.pixelSize: 13
                                        color: modelData.isCorrect ? Theme.successText : (isSelected ? Theme.errorText : Theme.textSecondary)
                                        text: {
                                            if (modelData.isCorrect) {
                                                var h = "<b>Por que está correta:</b> " + modelData.correctJustification
                                                if ((q.generalCommentHtml || "").trim() !== "") {
                                                    h += "<br/><br/><b>Explicação detalhada:</b> " + q.generalCommentHtml
                                                }
                                                if ((modelData.reviewTopic || "").trim() !== "") {
                                                    h += "<br/><b>Conteúdo para consolidar:</b> " + modelData.reviewTopic
                                                }
                                                return h
                                            } else {
                                                var prefix = isSelected ? ("<b>Por que você errou ao marcar " + modelData.label + ":</b> ") : ("<b>Por que " + modelData.label + " está incorreta:</b> ")
                                                var e = prefix + modelData.errorReason
                                                if ((modelData.reviewTopic || "").trim() !== "") {
                                                    e += "<br/><b>O que estudar:</b> " + modelData.reviewTopic
                                                }
                                                return e
                                            }
                                        }
                                    }
                                }
                            }

                            MouseArea {
                                id: altMa
                                anchors.fill: parent
                                hoverEnabled: true
                                acceptedButtons: Qt.LeftButton | Qt.RightButton
                                enabled: !root.isAnsweredStudy
                                onClicked: function(mouse) {
                                    if (mouse.button === Qt.RightButton) {
                                        var copy = Object.assign({}, root.eliminatedMap)
                                        copy[modelData.id] = !copy[modelData.id]
                                        root.eliminatedMap = copy
                                    } else {
                                        root.selectedAltId = modelData.id
                                        if (app.examMode && !app.examFinished) {
                                            app.selectExamAlternative(modelData.id, modelData.label, root.questionSeconds)
                                            root.questionSeconds = 0
                                        }
                                    }
                                }
                            }
                        }
                    }

                    // Bottom padding spacer inside scroll area
                    Item { Layout.fillWidth: true; Layout.preferredHeight: 8 }
                }
            }

            // Scratchpad Panel
            ScratchpadPanel {
                id: scratchpad
                visible: isCompact ? (root.mobileTab === 1) : root.showScratchpadDesktop
                Layout.preferredWidth: isCompact ? parent.width : Math.max(360, root.width * 0.36)
                Layout.fillWidth: isCompact
                Layout.fillHeight: true
                onSaveRequested: function(qid, sJson, notes) {
                    app.saveScratchpad(qid, sJson, notes)
                }
            }
        }

        // Sticky Bottom Question Navigation & Action Bar (always visible without scrolling!)
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 62
            color: Theme.bgSecondary

            Rectangle {
                anchors { left: parent.left; right: parent.right; top: parent.top }
                height: 1
                color: Theme.cardBorder
            }

            RowLayout {
                anchors {
                    fill: parent
                    leftMargin: isCompact ? 12 : 20
                    rightMargin: isCompact ? 12 : 20
                }
                spacing: 10

                AppButton {
                    text: "← Anterior"
                    variant: "secondary"
                    enabled: app.currentIndex > 0
                    Layout.preferredHeight: 40
                    onClicked: app.prevQuestion()
                }

                Item { Layout.fillWidth: true }

                AppButton {
                    visible: !app.examMode && !isCompact
                    text: "Praticar Recall"
                    variant: "outline"
                    Layout.preferredHeight: 40
                    onClicked: root.openRecallFromSession()
                }

                // Primary CTA: Submit in Study Mode when unanswered; otherwise Next Question!
                AppButton {
                    id: studySubmitBtn
                    visible: !app.examMode && !root.isAnsweredStudy
                    enabled: root.selectedAltId > 0
                    text: "Responder Questão"
                    variant: "primary"
                    Layout.preferredHeight: 42
                    onClicked: {
                        root.lastResult = app.submitStudyAnswer(root.selectedAltId, root.questionSeconds)
                        root.questionSeconds = 0
                    }
                }

                AppButton {
                    visible: app.examMode || root.isAnsweredStudy
                    enabled: app.currentIndex + 1 < app.questionCount
                    text: (app.currentIndex + 1 < app.questionCount) ? "Próxima Questão →" : "Última Questão"
                    variant: "primary"
                    Layout.preferredHeight: 42
                    onClicked: app.nextQuestion()
                }
            }
        }
    }

    Popup {
        id: jumpPopup
        modal: true
        anchors.centerIn: Overlay.overlay
        width: Math.min(300, root.width - 32)
        padding: 16
        background: Rectangle { radius: Theme.radiusMd; color: Theme.cardBg; border.color: Theme.cardBorder; border.width: 1 }
        contentItem: ColumnLayout {
            spacing: 12
            Label { text: "Ir para questão"; color: Theme.textPrimary; font.pixelSize: 15; font.bold: true }
            SpinBox { id: jumpSpin; from: 1; to: Math.max(1, app.questionCount); editable: true; Layout.fillWidth: true }
            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                AppButton { text: "Cancelar"; variant: "secondary"; Layout.fillWidth: true; onClicked: jumpPopup.close() }
                AppButton {
                    text: "Ir"
                    variant: "primary"
                    Layout.fillWidth: true
                    onClicked: {
                        app.goToQuestion(jumpSpin.value - 1)
                        jumpPopup.close()
                    }
                }
            }
        }
    }

    Dialog {
        id: examResultDialog
        property var resultData: ({})
        title: "Resultado do Simulado"
        modal: true
        width: Math.min(440, root.width - 32)
        anchors.centerIn: Overlay.overlay
        standardButtons: Dialog.Ok
        background: Rectangle { radius: Theme.radiusLg; color: Theme.cardBg; border.color: Theme.accentIndigo }
        contentItem: ColumnLayout {
            spacing: 8
            Label {
                text: "Prova Finalizada! Agora você está na Revisão Pós-Prova."
                color: Theme.accentEmerald; font.bold: true; font.pixelSize: 14
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
            Label {
                text: "Respondidas: " + (examResultDialog.resultData.answered || 0) + " de " + (examResultDialog.resultData.total || 0) +
                      "\nAcertos: " + (examResultDialog.resultData.correct || 0) +
                      "\nErros: " + (examResultDialog.resultData.wrong || 0) +
                      "\nAproveitamento: " + ((examResultDialog.resultData.accuracy || 0).toFixed(1)) + "%"
                color: Theme.textPrimary; font.pixelSize: 14
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
        }
    }
}
