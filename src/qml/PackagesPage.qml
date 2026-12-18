import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Dialogs
import QtQuick.Layouts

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
            const res = app.importPackageFromFile(selectedFile)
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
            const res = app.backupDatabaseToFile(selectedFile)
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
        anchors {
            fill: parent
            margins: root.width < 700 ? 16 : 28
        }
        spacing: 16

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                Label {
                    text: "Pacotes & Backup"
                    color: Theme.textPrimary
                    font.pixelSize: 20
                    font.weight: Font.Bold
                }
                Label {
                    text: "Gerencie pacotes locais de questões sem perder seu histórico de tentativas e rascunhos"
                    color: Theme.textSecondary
                    font.pixelSize: 12
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }
            }

            AppButton {
                text: "+ Importar JSON"
                variant: "primary"
                onClicked: importDialog.open()
            }

            AppButton {
                text: "Backup SQLite"
                variant: "outline"
                onClicked: backupDialog.open()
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

            Label {
                id: bannerText
                anchors { fill: parent; margins: 10 }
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
                anchors { fill: parent; margins: 14 }
                spacing: 10
                clip: true
                model: app.packages

                delegate: Rectangle {
                    required property var modelData
                    width: ListView.view.width
                    implicitHeight: pkgCol.implicitHeight + 26
                    radius: Theme.radiusMd
                    color: Theme.bgPrimary
                    border.color: Theme.cardBorder
                    border.width: 1

                    RowLayout {
                        anchors { fill: parent; margins: 14 }
                        spacing: 12

                        ColumnLayout {
                            id: pkgCol
                            Layout.fillWidth: true
                            spacing: 4

                            RowLayout {
                                spacing: 8
                                Label {
                                    text: modelData.name || modelData.code
                                    color: Theme.textPrimary
                                    font.pixelSize: 15
                                    font.weight: Font.Bold
                                }
                                Rectangle {
                                    Layout.preferredWidth: verTxt.implicitWidth + 16
                                    Layout.preferredHeight: 24
                                    radius: Theme.radiusPill
                                    color: Theme.infoBg
                                    border.color: Theme.infoBorder
                                    border.width: 1
                                    Label {
                                        id: verTxt
                                        anchors.centerIn: parent
                                        text: "v" + (modelData.version || "1.0")
                                        color: Theme.infoText
                                        font.pixelSize: 11
                                        font.weight: Font.DemiBold
                                    }
                                }
                            }

                            Label {
                                text: modelData.description || ""
                                color: Theme.textSecondary
                                font.pixelSize: 12
                                wrapMode: Text.WordWrap
                                Layout.fillWidth: true
                            }

                            Label {
                                text: "Código: " + modelData.code + " · " + modelData.questionCount + " questões"
                                color: Theme.textMuted
                                font.pixelSize: 12
                            }
                        }

                        AppButton {
                            text: "Remover"
                            variant: "danger"
                            enabled: modelData.code !== "seed_inicial" && modelData.code !== "seed_inicial_v1"
                            Layout.preferredHeight: 34
                            onClicked: {
                                const res = app.removePackage(modelData.code)
                                if (res.ok) {
                                    root.statusError = false
                                    root.statusBanner = "Pacote '" + modelData.code + "' removido. Seu histórico foi preservado."
                                } else {
                                    root.statusError = true
                                    root.statusBanner = "Erro: " + (res.error || "não foi possível remover")
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
