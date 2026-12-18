import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Item {
    id: root

    signal backRequested()
    signal simuladoStarted()

    property int tabIndex: 0
    property var selectedDisciplines: []
    property int customCount: 0
    property var editalCoverage: ({})

    function refreshCustomCount() {
        customCount = app.countCustomSimulado(
            customPkg.currentValue || "",
            customBanca.currentValue || "",
            "",
            customDiff.currentValue || "",
            selectedDisciplines,
            onlyPendingCheck.checked,
            onlyBookmarkedCheck.checked
        )
    }

    function refreshEditalPreview() {
        if (editalCombo.currentIndex >= 0) {
            editalCoverage = app.previewEditalCoverage(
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

        // Centered Page Header
        ColumnLayout {
            Layout.fillWidth: true
            Layout.maximumWidth: 1360
            Layout.alignment: Qt.AlignHCenter
            Layout.leftMargin: root.width < 860 ? 16 : 28
            Layout.rightMargin: root.width < 860 ? 16 : 28
            Layout.topMargin: 18
            Layout.bottomMargin: 8
            spacing: 12

            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2
                    Label {
                        text: "Novo Simulado"
                        color: Theme.textPrimary
                        font.pixelSize: 20
                        font.weight: Font.Bold
                    }
                    Label {
                        text: "Monte uma prova personalizada ou orientada por edital"
                        color: Theme.textSecondary
                        font.pixelSize: 12
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }
                }

                AppButton {
                    text: "Personalizado"
                    variant: "tab"
                    active: root.tabIndex === 0
                    onClicked: root.tabIndex = 0
                }

                AppButton {
                    text: "Por Edital"
                    variant: "tab"
                    active: root.tabIndex === 1
                    onClicked: {
                        root.tabIndex = 1
                        root.refreshEditalPreview()
                    }
                }
            }
        }

        // Tab 0: Personalizado
        ScrollView {
            visible: root.tabIndex === 0
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentWidth: availableWidth
            clip: true

            ColumnLayout {
                width: parent.width

                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.maximumWidth: 1360
                    Layout.alignment: Qt.AlignHCenter
                    Layout.leftMargin: root.width < 860 ? 16 : 28
                    Layout.rightMargin: root.width < 860 ? 16 : 28
                    Layout.topMargin: 8
                    Layout.bottomMargin: 28
                    spacing: 16

                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: customCardCol.implicitHeight + 32
                        radius: Theme.radiusLg
                        color: Theme.cardBg
                        border.color: Theme.cardBorder
                        border.width: 1

                        ColumnLayout {
                            id: customCardCol
                            anchors { fill: parent; margins: 18 }
                            spacing: 14

                            GridLayout {
                                Layout.fillWidth: true
                                columns: root.width < 760 ? 1 : 2
                                columnSpacing: 12
                                rowSpacing: 10

                                AppComboBox {
                                    id: customMode
                                    Layout.fillWidth: true
                                    model: [
                                        { l: "Modo Prova (correção ao finalizar)", v: true },
                                        { l: "Modo Estudo (correção imediata)", v: false }
                                    ]
                                    textRole: "l"
                                    valueRole: "v"
                                }

                                AppComboBox {
                                    id: customPkg
                                    Layout.fillWidth: true
                                    model: {
                                        const arr = [{ code: "", label: "Pacote: Todos" }]
                                        for (let i = 0; i < app.packages.length; i++) {
                                            arr.push({ code: app.packages[i].code, label: app.packages[i].name })
                                        }
                                        return arr
                                    }
                                    textRole: "label"
                                    valueRole: "code"
                                    onActivated: root.refreshCustomCount()
                                }

                                AppComboBox {
                                    id: customBanca
                                    Layout.fillWidth: true
                                    model: {
                                        const arr = [{ v: "", l: "Banca: Todas" }]
                                        const bs = app.listBancas(customPkg.currentValue || "")
                                        for (let i = 0; i < bs.length; i++) {
                                            arr.push({ v: bs[i], l: bs[i] })
                                        }
                                        return arr
                                    }
                                    textRole: "l"
                                    valueRole: "v"
                                    onActivated: root.refreshCustomCount()
                                }

                                AppComboBox {
                                    id: customDiff
                                    Layout.fillWidth: true
                                    model: [
                                        { v: "", l: "Dificuldade: Todas" },
                                        { v: "facil", l: "Fácil" },
                                        { v: "media", l: "Média" },
                                        { v: "dificil", l: "Difícil" }
                                    ]
                                    textRole: "l"
                                    valueRole: "v"
                                    onActivated: root.refreshCustomCount()
                                }
                            }

                            Flow {
                                Layout.fillWidth: true
                                spacing: 14
                                RowLayout {
                                    spacing: 8
                                    Label { text: "Quantidade:"; color: Theme.textSecondary; font.weight: Font.Bold }
                                    SpinBox { id: customSpin; from: 1; to: 200; value: 20 }
                                }
                                CheckBox { id: shuffleCheck; text: "Embaralhar"; checked: true }
                                CheckBox { id: onlyPendingCheck; text: "Não respondidas / erradas"; onCheckedChanged: root.refreshCustomCount() }
                                CheckBox { id: onlyBookmarkedCheck; text: "Apenas favoritas"; onCheckedChanged: root.refreshCustomCount() }
                            }

                            Label { text: "Disciplinas (vazio = todas):"; color: Theme.textSecondary; font.weight: Font.Bold }

                            Flow {
                                Layout.fillWidth: true
                                spacing: 8
                                Repeater {
                                    model: app.disciplines
                                    AppButton {
                                        required property var modelData
                                        readonly property bool sel: root.selectedDisciplines.indexOf(modelData.name) >= 0
                                        text: modelData.name + " (" + modelData.count + ")"
                                        variant: "tab"
                                        active: sel
                                        implicitHeight: 34
                                        onClicked: {
                                            const copy = root.selectedDisciplines.slice()
                                            const idx = copy.indexOf(modelData.name)
                                            if (idx >= 0) copy.splice(idx, 1); else copy.push(modelData.name)
                                            root.selectedDisciplines = copy
                                            root.refreshCustomCount()
                                        }
                                    }
                                }
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 12
                                Label {
                                    text: "Disponíveis no banco: " + root.customCount + " questões"
                                    color: root.customCount > 0 ? Theme.accentCyan : Theme.accentCoral
                                    font.weight: Font.Bold
                                    font.pixelSize: 14
                                    Layout.fillWidth: true
                                }
                                AppButton {
                                    text: "Iniciar Simulado Personalizado"
                                    variant: "primary"
                                    enabled: root.customCount > 0
                                    implicitHeight: 42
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
                                }
                            }
                        }
                    }
                }
            }
        }

        // Tab 1: Automático por Edital
        ScrollView {
            visible: root.tabIndex === 1
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentWidth: availableWidth
            clip: true

            ColumnLayout {
                width: parent.width

                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.maximumWidth: 1360
                    Layout.alignment: Qt.AlignHCenter
                    Layout.leftMargin: root.width < 860 ? 16 : 28
                    Layout.rightMargin: root.width < 860 ? 16 : 28
                    Layout.topMargin: 8
                    Layout.bottomMargin: 28
                    spacing: 14

                    GridLayout {
                        Layout.fillWidth: true
                        columns: root.width < 760 ? 1 : 3
                        columnSpacing: 10
                        rowSpacing: 10

                        AppComboBox {
                            id: editalCombo
                            Layout.fillWidth: true
                            model: app.editais
                            textRole: "orgao"
                            onActivated: root.refreshEditalPreview()
                        }

                        AppComboBox {
                            id: editalPkg
                            Layout.fillWidth: true
                            model: {
                                const arr = [{ code: "", label: "Banco: Todos" }]
                                for (let i = 0; i < app.packages.length; i++) {
                                    arr.push({ code: app.packages[i].code, label: app.packages[i].name })
                                }
                                return arr
                            }
                            textRole: "label"
                            valueRole: "code"
                            onActivated: root.refreshEditalPreview()
                        }

                        RowLayout {
                            spacing: 8
                            AppComboBox {
                                id: editalMode
                                Layout.fillWidth: true
                                model: [{ l: "Modo Prova", v: true }, { l: "Modo Estudo", v: false }]
                                textRole: "l"
                                valueRole: "v"
                            }
                            SpinBox {
                                id: editalSpin
                                from: 10; to: 180; value: 60
                                onValueChanged: root.refreshEditalPreview()
                            }
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: covSummaryLbl.implicitHeight + 20
                        radius: Theme.radiusMd
                        color: Theme.infoBg
                        border.color: Theme.infoBorder
                        Label {
                            id: covSummaryLbl
                            anchors { fill: parent; margins: 10 }
                            wrapMode: Text.WordWrap
                            color: Theme.infoText
                            font.weight: Font.Bold
                            text: "Selecionadas: " + (root.editalCoverage.totalSelected || 0) + " de " + (root.editalCoverage.totalTarget || 0) +
                                  " · Lacunas no banco (sem inventar questões): " + (root.editalCoverage.totalMissing || 0)
                        }
                    }

                    Repeater {
                        model: root.editalCoverage.items || []
                        Rectangle {
                            required property var modelData
                            Layout.fillWidth: true
                            implicitHeight: 44
                            radius: Theme.radiusSm
                            color: Theme.cardBg
                            border.color: modelData.missing > 0 ? Theme.warningBorder : Theme.cardBorder
                            RowLayout {
                                anchors { fill: parent; leftMargin: 14; rightMargin: 14 }
                                spacing: 10
                                Label { text: modelData.discipline; color: Theme.textPrimary; font.weight: Font.Bold; Layout.fillWidth: true; elide: Text.ElideRight }
                                Label { text: "Peso " + modelData.weight; color: Theme.textSecondary; font.pixelSize: 12 }
                                Label { text: "Meta " + modelData.target; color: Theme.textSecondary; font.pixelSize: 12 }
                                Label {
                                    text: modelData.missing > 0 ? (modelData.selected + " (faltam " + modelData.missing + ")") : (modelData.selected + " OK")
                                    color: modelData.missing > 0 ? Theme.accentAmber : Theme.accentEmerald
                                    font.weight: Font.Bold
                                    font.pixelSize: 12
                                }
                            }
                        }
                    }

                    AppButton {
                        text: "Iniciar Simulado por Edital"
                        variant: "primary"
                        implicitHeight: 42
                        onClicked: {
                            if (app.startEditalSimulado(editalCombo.currentIndex, editalPkg.currentValue || "", editalSpin.value, editalMode.currentValue === true)) {
                                root.simuladoStarted()
                            }
                        }
                    }
                }
            }
        }
    }
}
