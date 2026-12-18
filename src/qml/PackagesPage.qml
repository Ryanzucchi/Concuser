import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs

Item {
    id: root
    signal backRequested()

    property string statusBanner: ""
    property bool statusError: false

    FileDialog {
        id: importDialog
        title: "Importar Pacote JSON de Questões"
        nameFilters: ["Pacotes JSON (*.json)"]
        onAccepted: {
            var res = app.importPackageFromFile(selectedFile)
            if (res.ok) {
                root.statusError = false
                root.statusBanner = "Pacote '" + res.packageCode + "' importado: " + res.inserted + " novas, " + res.updated + " atualizadas."
            } else {
                root.statusError = true
                root.statusBanner = "Erro ao importar: " + (res.error || "desconhecido")
            }
        }
    }

    FileDialog {
        id: backupDialog
        title: "Salvar Backup do Banco SQLite"
        fileMode: FileDialog.SaveFile
        nameFilters: ["SQLite DB (*.db)"]
        defaultSuffix: "db"
        onAccepted: {
            var res = app.backupDatabaseToFile(selectedFile)
            if (res.ok) {
                root.statusError = false
                root.statusBanner = "Backup salvo em: " + res.path
            } else {
                root.statusError = true
                root.statusBanner = "Erro no backup: " + (res.error || "desconhecido")
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: width < 700 ? 14 : 24
        spacing: 16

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
                    text: "Pacotes & Backup"
                    color: Theme.textPrimary
                    font.pixelSize: 20
                    font.weight: Font.Bold
                }
                Text {
                    text: "Gerencie pacotes locais de questões sem perder seu histórico de tentativas e rascunhos"
                    color: Theme.textSecondary
                    font.pixelSize: 12
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }
            }

            Button {
                text: "+ Importar JSON"
                onClicked: importDialog.open()
                background: Rectangle {
                    radius: Theme.radiusPill
                    gradient: Gradient {
                        orientation: Gradient.Horizontal
                        GradientStop { position: 0.0; color: Theme.accentIndigo }
                        GradientStop { position: 1.0; color: Theme.accentViolet }
                    }
                }
                contentItem: Text {
                    text: parent.text
                    color: "#FFFFFF"
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    leftPadding: 14
                    rightPadding: 14
                }
            }

            Button {
                text: "Backup SQLite"
                onClicked: backupDialog.open()
                background: Rectangle {
                    radius: Theme.radiusPill
                    color: Theme.cardBg
                    border.color: Theme.accentCyan
                    border.width: 1
                }
                contentItem: Text {
                    text: parent.text
                    color: Theme.accentCyan
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    leftPadding: 14
                    rightPadding: 14
                }
            }
        }

        Rectangle {
            visible: root.statusBanner.length > 0
            Layout.fillWidth: true
            implicitHeight: bannerText.implicitHeight + 20
            radius: Theme.radiusMd
            color: root.statusError ? Theme.errorBg : Theme.successBg
            border.color: root.statusError ? Theme.errorBorder : Theme.successBorder
            border.width: 1

            Text {
                id: bannerText
                anchors.fill: parent
                anchors.margins: 10
                text: root.statusBanner
                color: root.statusError ? Theme.errorText : Theme.successText
                font.pixelSize: 13
                wrapMode: Text.WordWrap
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: Theme.radiusLg
            color: Theme.cardBg
            border.color: Theme.cardBorder
            border.width: 1
            clip: true

            ListView {
                anchors.fill: parent
                anchors.margins: 14
                spacing: 10
                clip: true
                model: app.packages

                delegate: Rectangle {
                    width: ListView.view.width
                    implicitHeight: pkgCol.implicitHeight + 24
                    radius: Theme.radiusMd
                    color: Theme.cardBgElevated
                    border.color: Theme.cardBorder
                    border.width: 1

                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 14
                        spacing: 12

                        ColumnLayout {
                            id: pkgCol
                            Layout.fillWidth: true
                            spacing: 4

                            RowLayout {
                                spacing: 8
                                Text {
                                    text: modelData.name || modelData.code
                                    color: Theme.textPrimary
                                    font.pixelSize: 15
                                    font.weight: Font.Bold
                                }
                                Rectangle {
                                    width: verTxt.implicitWidth + 16
                                    height: 24
                                    radius: Theme.radiusPill
                                    color: Theme.infoBg
                                    border.color: Theme.infoBorder
                                    border.width: 1
                                    Text {
                                        id: verTxt
                                        anchors.centerIn: parent
                                        text: "v" + (modelData.version || "1.0")
                                        color: Theme.infoText
                                        font.pixelSize: 11
                                        font.weight: Font.DemiBold
                                    }
                                }
                            }

                            Text {
                                text: modelData.description || ""
                                color: Theme.textSecondary
                                font.pixelSize: 12
                                wrapMode: Text.WordWrap
                                Layout.fillWidth: true
                            }

                            Text {
                                text: "Código: " + modelData.code + " • " + modelData.questionCount + " questões"
                                color: Theme.textMuted
                                font.pixelSize: 12
                            }
                        }

                        Button {
                            text: "Remover"
                            enabled: modelData.code !== "seed_inicial"
                            onClicked: {
                                var res = app.removePackage(modelData.code)
                                if (res.ok) {
                                    root.statusError = false
                                    root.statusBanner = "Pacote '" + modelData.code + "' removido. Seu histórico foi preservado."
                                } else {
                                    root.statusError = true
                                    root.statusBanner = "Erro: " + (res.error || "não foi possível remover")
                                }
                            }
                            background: Rectangle {
                                radius: Theme.radiusPill
                                color: parent.enabled ? Theme.errorBg : Theme.cardBg
                                border.color: parent.enabled ? Theme.errorBorder : Theme.cardBorder
                                border.width: 1
                            }
                            contentItem: Text {
                                text: parent.text
                                color: parent.enabled ? Theme.errorText : Theme.textMuted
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
            }
        }
    }
}
