import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root
    signal backRequested()
    signal simuladoStarted()

    property int tabIndex: 0
    property var selectedDisciplines: []
    property int customCount: 20
    property int editalCount: 60
    property var editalCoverage: ({})

    function refreshCustomCount() {
        customPreviewLbl.text = "Disponíveis no banco: " + app.countCustomSimulado(
            customPkg.currentValue || "",
            customBanca.currentValue || "",
            "",
            customDiff.currentValue || "",
            root.selectedDisciplines,
            onlyPendingCheck.checked,
            onlyBookmarkedCheck.checked
        ) + " questões"
    }

    function refreshEditalPreview() {
        if (editalCombo.count > 0) {
            root.editalCoverage = app.previewEditalCoverage(
                editalCombo.currentIndex,
                editalPkg.currentValue || "",
                editalSpin.value
            )
        }
    }

    Component.onCompleted: {
        refreshCustomCount()
        refreshEditalPreview()
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // Header
        Rectangle {
            Layout.fillWidth: true; implicitHeight: 62; color: Theme.bgSecondary
            Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: Theme.cardBorder }
            RowLayout {
                anchors.fill: parent; anchors.margins: 12; spacing: 12
                Button {
                    text: "← Início"
                    implicitHeight: 38
                    onClicked: root.backRequested()
                    background: Rectangle { radius: 8; color: Theme.cardBg; border.color: Theme.cardBorder; border.width: 1 }
                    contentItem: Label { text: parent.text; color: Theme.textPrimary; font.bold: true; leftPadding: 12; rightPadding: 12; verticalAlignment: Text.AlignVCenter }
                }
                Label { text: "Novo Simulado"; color: Theme.textPrimary; font.pixelSize: 17; font.bold: true }
                Item { Layout.fillWidth: true }
                Button {
                    text: "Personalizado"
                    implicitHeight: 38
                    onClicked: root.tabIndex = 0
                    background: Rectangle {
                        radius: 8
                        color: root.tabIndex === 0 ? Theme.accentIndigo : Theme.cardBg
                        border.color: root.tabIndex === 0 ? Theme.accentIndigo : Theme.cardBorder
                        border.width: 1
                    }
                    contentItem: Label {
                        text: parent.text
                        color: root.tabIndex === 0 ? "#FFFFFF" : Theme.textPrimary
                        font.bold: true; leftPadding: 14; rightPadding: 14; verticalAlignment: Text.AlignVCenter
                    }
                }
                Button {
                    text: "Automático por Edital"
                    implicitHeight: 38
                    onClicked: { root.tabIndex = 1; root.refreshEditalPreview() }
                    background: Rectangle {
                        radius: 8
                        color: root.tabIndex === 1 ? Theme.accentIndigo : Theme.cardBg
                        border.color: root.tabIndex === 1 ? Theme.accentIndigo : Theme.cardBorder
                        border.width: 1
                    }
                    contentItem: Label {
                        text: parent.text
                        color: root.tabIndex === 1 ? "#FFFFFF" : Theme.textPrimary
                        font.bold: true; leftPadding: 14; rightPadding: 14; verticalAlignment: Text.AlignVCenter
                    }
                }
            }
        }

        // Tab 0: Personalizado
        ScrollView {
            visible: root.tabIndex === 0
            Layout.fillWidth: true; Layout.fillHeight: true; contentWidth: availableWidth; clip: true
            ColumnLayout {
                width: parent.width
                ColumnLayout {
                    Layout.fillWidth: true; Layout.margins: 20; spacing: 12

                    GridLayout {
                        Layout.fillWidth: true; columns: root.width < 760 ? 1 : 2; columnSpacing: 12; rowSpacing: 10

                        ComboBox {
                            id: customMode
                            Layout.fillWidth: true
                            model: [{ l: "Modo Prova (correção ao finalizar)", v: true }, { l: "Modo Estudo (correção imediata)", v: false }]
                            textRole: "l"; valueRole: "v"
                        }

                        ComboBox {
                            id: customPkg
                            Layout.fillWidth: true
                            model: {
                                var arr = [{ code: "", label: "Pacote: Todos" }]
                                for (var i = 0; i < app.packages.length; i++)
                                    arr.push({ code: app.packages[i].code, label: app.packages[i].name })
                                return arr
                            }
                            textRole: "label"; valueRole: "code"
                            onActivated: root.refreshCustomCount()
                        }

                        ComboBox {
                            id: customBanca
                            Layout.fillWidth: true
                            model: {
                                var arr = [{ v: "", l: "Banca: Todas" }]
                                var bs = app.listBancas(customPkg.currentValue || "")
                                for (var i = 0; i < bs.length; i++) arr.push({ v: bs[i], l: bs[i] })
                                return arr
                            }
                            textRole: "l"; valueRole: "v"
                            onActivated: root.refreshCustomCount()
                        }

                        ComboBox {
                            id: customDiff
                            Layout.fillWidth: true
                            model: [
                                { v: "", l: "Dificuldade: Todas" },
                                { v: "facil", l: "Fácil" },
                                { v: "media", l: "Média" },
                                { v: "dificil", l: "Difícil" }
                            ]
                            textRole: "l"; valueRole: "v"
                            onActivated: root.refreshCustomCount()
                        }
                    }

                    Flow {
                        Layout.fillWidth: true; spacing: 12
                        RowLayout {
                            Label { text: "Quantidade:"; color: Theme.textSecondary; font.bold: true }
                            SpinBox { id: customSpin; from: 1; to: 200; value: 20 }
                        }
                        CheckBox { id: shuffleCheck; text: "Embaralhar"; checked: true }
                        CheckBox { id: onlyPendingCheck; text: "Não respondidas / erradas"; onCheckedChanged: root.refreshCustomCount() }
                        CheckBox { id: onlyBookmarkedCheck; text: "Apenas favoritas ★"; onCheckedChanged: root.refreshCustomCount() }
                    }

                    Label { text: "Disciplinas (vazio = todas):"; color: Theme.textSecondary; font.bold: true }

                    Flow {
                        Layout.fillWidth: true; spacing: 6
                        Repeater {
                            model: app.disciplines
                            Button {
                                readonly property bool sel: root.selectedDisciplines.indexOf(modelData.name) >= 0
                                text: modelData.name + " (" + modelData.count + ")"
                                onClicked: {
                                    var copy = root.selectedDisciplines.slice()
                                    var idx = copy.indexOf(modelData.name)
                                    if (idx >= 0) copy.splice(idx, 1); else copy.push(modelData.name)
                                    root.selectedDisciplines = copy
                                    root.refreshCustomCount()
                                }
                                background: Rectangle {
                                    radius: 8
                                    color: parent.sel ? Theme.accentIndigo : Theme.cardBg
                                    border.color: parent.sel ? Theme.accentCyan : Theme.cardBorder
                                }
                                contentItem: Label { text: parent.text; color: Theme.textPrimary; font.pixelSize: 12; leftPadding: 8; rightPadding: 8; verticalAlignment: Text.AlignVCenter }
                            }
                        }
                    }

                    Label { id: customPreviewLbl; color: Theme.accentCyan; font.bold: true; font.pixelSize: 14 }

                    Button {
                        text: "▶ Iniciar Simulado Personalizado"
                        implicitHeight: 44
                        onClicked: {
                            if (app.startCustomSimulado(
                                customPkg.currentValue || "",
                                customBanca.currentValue || "",
                                "",
                                customDiff.currentValue || "",
                                root.selectedDisciplines,
                                customSpin.value,
                                shuffleCheck.checked,
                                onlyPendingCheck.checked,
                                onlyBookmarkedCheck.checked,
                                customMode.currentValue === true
                            )) {
                                root.simuladoStarted()
                            }
                        }
                        background: Rectangle {
                            radius: 10
                            gradient: Gradient {
                                orientation: Gradient.Horizontal
                                GradientStop { position: 0.0; color: Theme.accentIndigo }
                                GradientStop { position: 1.0; color: Theme.accentViolet }
                            }
                        }
                        contentItem: Label { text: parent.text; color: "#FFFFFF"; font.bold: true; leftPadding: 16; rightPadding: 16; verticalAlignment: Text.AlignVCenter }
                    }
                }
            }
        }

        // Tab 1: Automático por Edital
        ScrollView {
            visible: root.tabIndex === 1
            Layout.fillWidth: true; Layout.fillHeight: true; contentWidth: availableWidth; clip: true
            ColumnLayout {
                width: parent.width
                ColumnLayout {
                    Layout.fillWidth: true; Layout.margins: 20; spacing: 12

                    GridLayout {
                        Layout.fillWidth: true; columns: root.width < 760 ? 1 : 3; columnSpacing: 10; rowSpacing: 10
                        ComboBox {
                            id: editalCombo; Layout.fillWidth: true
                            model: app.editais
                            textRole: "orgao"
                            onActivated: root.refreshEditalPreview()
                        }
                        ComboBox {
                            id: editalPkg; Layout.fillWidth: true
                            model: {
                                var arr = [{ code: "", label: "Banco: Todos" }]
                                for (var i = 0; i < app.packages.length; i++)
                                    arr.push({ code: app.packages[i].code, label: app.packages[i].name })
                                return arr
                            }
                            textRole: "label"; valueRole: "code"
                            onActivated: root.refreshEditalPreview()
                        }
                        RowLayout {
                            ComboBox {
                                id: editalMode
                                model: [{ l: "Modo Prova", v: true }, { l: "Modo Estudo", v: false }]
                                textRole: "l"; valueRole: "v"
                            }
                            SpinBox {
                                id: editalSpin; from: 10; to: 180; value: 60
                                onValueChanged: root.refreshEditalPreview()
                            }
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true; implicitHeight: covSummaryLbl.implicitHeight + 20
                        radius: Theme.radiusMd; color: Theme.cardBgElevated; border.color: Theme.accentCyan
                        Label {
                            id: covSummaryLbl; anchors.fill: parent; anchors.margins: 10; wrapMode: Text.WordWrap
                            color: Theme.textPrimary; font.bold: true
                            text: "Selecionadas: " + (root.editalCoverage.totalSelected || 0) + " de " + (root.editalCoverage.totalTarget || 0) +
                                  " · Lacunas no banco (sem inventar questões): " + (root.editalCoverage.totalMissing || 0)
                        }
                    }

                    Repeater {
                        model: root.editalCoverage.items || []
                        Rectangle {
                            Layout.fillWidth: true; implicitHeight: 42; radius: 8
                            color: Theme.cardBg; border.color: modelData.missing > 0 ? Theme.accentAmber : Theme.cardBorder
                            RowLayout {
                                anchors.fill: parent; anchors.leftMargin: 12; anchors.rightMargin: 12; spacing: 8
                                Label { text: modelData.discipline; color: Theme.textPrimary; font.bold: true; Layout.fillWidth: true; elide: Text.ElideRight }
                                Label { text: "Peso " + modelData.weight; color: Theme.textSecondary; font.pixelSize: 12 }
                                Label { text: "Meta " + modelData.target; color: Theme.textSecondary; font.pixelSize: 12 }
                                Label {
                                    text: modelData.missing > 0 ? (modelData.selected + " (faltam " + modelData.missing + ")") : (modelData.selected + " ✓")
                                    color: modelData.missing > 0 ? Theme.accentAmber : Theme.accentEmerald
                                    font.bold: true; font.pixelSize: 12
                                }
                            }
                        }
                    }

                    Button {
                        text: "▶ Iniciar Simulado por Edital"
                        implicitHeight: 44
                        onClicked: {
                            if (app.startEditalSimulado(editalCombo.currentIndex, editalPkg.currentValue || "", editalSpin.value, editalMode.currentValue === true)) {
                                root.simuladoStarted()
                            }
                        }
                        background: Rectangle {
                            radius: 10
                            gradient: Gradient {
                                orientation: Gradient.Horizontal
                                GradientStop { position: 0.0; color: Theme.accentIndigo }
                                GradientStop { position: 1.0; color: Theme.accentCyan }
                            }
                        }
                        contentItem: Label { text: parent.text; color: "#FFFFFF"; font.bold: true; leftPadding: 16; rightPadding: 16; verticalAlignment: Text.AlignVCenter }
                    }
                }
            }
        }
    }
}
