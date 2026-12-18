import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Rectangle {
    id: root
    color: Theme.cardBg
    radius: Theme.radiusLg
    border.color: Theme.cardBorder
    border.width: 1

    property var questionId: 0
    property string strokesJson: "[]"
    property string typedNotes: ""
    property color penColor: Theme.dark ? "#22D3EE" : "#0F172A"
    property real penWidth: 3.5
    property bool eraserMode: false
    property bool showGrid: true

    property var strokes: []
    property var currentStroke: null
    property var undoStack: []
    property bool dirty: false
    property bool loading: false

    signal saveRequested(var qid, string sJson, string notes)

    function loadData(qid, sJson, notes) {
        flushSave()
        loading = true
        dirty = false
        questionId = qid
        strokesJson = sJson || "[]"
        typedNotes = notes || ""
        undoStack = []
        try {
            strokes = JSON.parse(strokesJson)
            if (!Array.isArray(strokes)) strokes = []
        } catch (e) {
            strokes = []
        }
        notesArea.text = typedNotes
        canvas.requestPaint()
        loading = false
    }

    function flushSave() {
        if (saveTimer.running) saveTimer.stop()
        if (!dirty || questionId <= 0) return
        dirty = false
        strokesJson = JSON.stringify(strokes)
        typedNotes = notesArea.text
        saveRequested(questionId, strokesJson, typedNotes)
    }

    function scheduleSave() {
        if (loading || questionId <= 0) return
        dirty = true
        saveTimer.restart()
    }

    Timer {
        id: saveTimer
        interval: 450
        repeat: false
        onTriggered: root.flushSave()
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 8

        // Header
        RowLayout {
            Layout.fillWidth: true
            Label {
                text: "Quadro de Rascunho"
                color: Theme.textPrimary
                font.pixelSize: 14
                font.bold: true
            }
            Item { Layout.fillWidth: true }
            Label {
                text: root.dirty ? "Salvando..." : "Salvo"
                color: root.dirty ? Theme.accentAmber : Theme.accentEmerald
                font.pixelSize: 11
                font.bold: true
            }
        }

        // Tools row 1
        Flow {
            Layout.fillWidth: true
            spacing: 6

            Button {
                text: "Caneta"
                checkable: true
                checked: !root.eraserMode
                onClicked: root.eraserMode = false
                background: Rectangle {
                    radius: 8
                    color: parent.checked ? Theme.accentIndigo : Theme.cardBgElevated
                    border.color: parent.checked ? Theme.accentCyan : Theme.cardBorder
                }
                contentItem: Label { text: parent.text; color: Theme.textPrimary; font.pixelSize: 12; font.bold: true; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
            }

            Button {
                text: "Borracha"
                checkable: true
                checked: root.eraserMode
                onClicked: root.eraserMode = true
                background: Rectangle {
                    radius: 8
                    color: parent.checked ? Theme.accentIndigo : Theme.cardBgElevated
                    border.color: parent.checked ? Theme.accentCyan : Theme.cardBorder
                }
                contentItem: Label { text: parent.text; color: Theme.textPrimary; font.pixelSize: 12; font.bold: true; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
            }

            Button {
                text: "Grade"
                checkable: true
                checked: root.showGrid
                onClicked: { root.showGrid = checked; canvas.requestPaint() }
                background: Rectangle {
                    radius: 8
                    color: parent.checked ? Theme.cardBgElevated : Theme.bgSecondary
                    border.color: parent.checked ? Theme.accentIndigo : Theme.cardBorder
                }
                contentItem: Label { text: parent.text; color: Theme.textPrimary; font.pixelSize: 12; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
            }

            Button {
                text: "Desfazer"
                enabled: root.strokes.length > 0
                onClicked: {
                    if (root.strokes.length > 0) {
                        var copy = root.strokes.slice()
                        copy.pop()
                        root.strokes = copy
                        canvas.requestPaint()
                        root.scheduleSave()
                    }
                }
                background: Rectangle { radius: 8; color: Theme.cardBgElevated; border.color: Theme.cardBorder }
                contentItem: Label { text: parent.text; color: parent.enabled ? Theme.textPrimary : Theme.textMuted; font.pixelSize: 12; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
            }

            Button {
                text: "Limpar"
                enabled: root.strokes.length > 0
                onClicked: {
                    root.strokes = []
                    canvas.requestPaint()
                    root.scheduleSave()
                }
                background: Rectangle { radius: 8; color: Theme.cardBgElevated; border.color: Theme.cardBorder }
                contentItem: Label { text: parent.text; color: parent.enabled ? Theme.accentCoral : Theme.textMuted; font.pixelSize: 12; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
            }
        }

        // Color & Width row
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Repeater {
                model: Theme.dark
                       ? ["#22D3EE", "#F8FAFC", "#818CF8", "#10B981", "#F59E0B", "#F43F5E"]
                       : ["#0F172A", "#2563EB", "#4F46E5", "#059669", "#D97706", "#E11D48"]
                Rectangle {
                    width: 22; height: 22; radius: 11
                    color: modelData
                    border.width: (!root.eraserMode && root.penColor == modelData) ? 2.5 : 1
                    border.color: (!root.eraserMode && root.penColor == modelData) ? Theme.accentIndigo : Theme.cardBorder
                    MouseArea {
                        anchors.fill: parent
                        onClicked: { root.penColor = modelData; root.eraserMode = false }
                    }
                }
            }

            Item { Layout.fillWidth: true }

            Repeater {
                model: [
                    { label: "F", w: 2.0 },
                    { label: "M", w: 3.5 },
                    { label: "G", w: 6.5 }
                ]
                Button {
                    text: modelData.label
                    implicitWidth: 30; implicitHeight: 26
                    onClicked: root.penWidth = modelData.w
                    background: Rectangle {
                        radius: 6
                        color: Math.abs(root.penWidth - modelData.w) < 0.2 ? Theme.accentIndigo : Theme.cardBgElevated
                        border.color: Theme.cardBorder
                    }
                    contentItem: Label { text: parent.text; color: Theme.textPrimary; font.pixelSize: 11; font.bold: true; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                }
            }
        }

        // Drawing Canvas (touch, mouse, and stylus friendly)
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 200
            radius: Theme.radiusMd
            color: Theme.dark ? "#090D1E" : "#FFFFFF"
            border.color: Theme.cardBorder
            clip: true

            Canvas {
                id: canvas
                anchors.fill: parent
                onPaint: {
                    var ctx = getContext("2d")
                    var paperColor = Theme.dark ? "#090D1E" : "#FFFFFF"
                    ctx.clearRect(0, 0, width, height)
                    ctx.fillStyle = paperColor
                    ctx.fillRect(0, 0, width, height)

                    if (root.showGrid) {
                        ctx.strokeStyle = Theme.dark ? "#172042" : "#E2E8F0"
                        ctx.lineWidth = 1
                        var step = 24
                        ctx.beginPath()
                        for (var x = step; x < width; x += step) {
                            ctx.moveTo(x, 0); ctx.lineTo(x, height)
                        }
                        for (var y = step; y < height; y += step) {
                            ctx.moveTo(0, y); ctx.lineTo(width, y)
                        }
                        ctx.stroke()
                    }

                    function drawStroke(st) {
                        if (!st || !st.p || st.p.length === 0) return
                        ctx.lineCap = "round"
                        ctx.lineJoin = "round"
                        ctx.strokeStyle = st.e ? paperColor : (st.c || (Theme.dark ? "#22D3EE" : "#0F172A"))
                        ctx.lineWidth = st.e ? Math.max(14, (st.w || 3.5) * 3.5) : (st.w || 3.5)
                        ctx.beginPath()
                        ctx.moveTo(st.p[0][0], st.p[0][1])
                        if (st.p.length === 1) {
                            ctx.lineTo(st.p[0][0] + 0.1, st.p[0][1] + 0.1)
                        } else {
                            for (var j = 1; j < st.p.length; j++) {
                                ctx.lineTo(st.p[j][0], st.p[j][1])
                            }
                        }
                        ctx.stroke()
                    }

                    for (var i = 0; i < root.strokes.length; i++) {
                        drawStroke(root.strokes[i])
                    }
                    if (root.currentStroke) {
                        drawStroke(root.currentStroke)
                    }
                }

                MouseArea {
                    anchors.fill: parent
                    preventStealing: true
                    acceptedButtons: Qt.LeftButton | Qt.RightButton
                    onPressed: function(mouse) {
                        var isErase = root.eraserMode || (mouse.button === Qt.RightButton)
                        root.currentStroke = {
                            c: String(root.penColor),
                            w: root.penWidth,
                            e: isErase,
                            p: [[Math.round(mouse.x * 10) / 10, Math.round(mouse.y * 10) / 10, 1.0]]
                        }
                        canvas.requestPaint()
                    }
                    onPositionChanged: function(mouse) {
                        if (!root.currentStroke) return
                        var pts = root.currentStroke.p
                        var last = pts[pts.length - 1]
                        var dx = mouse.x - last[0]
                        var dy = mouse.y - last[1]
                        if ((dx * dx + dy * dy) >= 2.25) {
                            pts.push([Math.round(mouse.x * 10) / 10, Math.round(mouse.y * 10) / 10, 1.0])
                            canvas.requestPaint()
                        }
                    }
                    onReleased: {
                        if (root.currentStroke) {
                            var copy = root.strokes.slice()
                            copy.push(root.currentStroke)
                            root.strokes = copy
                            root.currentStroke = null
                            canvas.requestPaint()
                            root.scheduleSave()
                        }
                    }
                }
            }
        }

        // Typed calculation notes
        Label {
            text: "Cálculos e Anotações"
            color: Theme.textSecondary
            font.pixelSize: 12
            font.bold: true
        }

        ScrollView {
            Layout.fillWidth: true
            Layout.preferredHeight: 92
            TextArea {
                id: notesArea
                wrapMode: TextArea.Wrap
                color: Theme.textPrimary
                placeholderText: "Anotações, fórmulas e eliminações (salvo por questão)..."
                placeholderTextColor: Theme.textMuted
                font.pixelSize: 13
                background: Rectangle {
                    radius: Theme.radiusSm
                    color: Theme.bgPrimary
                    border.color: Theme.cardBorder
                }
                onTextChanged: root.scheduleSave()
            }
        }
    }
}
