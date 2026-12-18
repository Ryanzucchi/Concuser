import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root
    property string discFilter: ""
    property string orgaoFilter: ""

    signal openStudy(string pkgCode, string discipline)
    signal openOrgao(string pkgCode, string orgao, bool examMode)
    signal openSimulado()
    signal openRecall()
    signal openPerformance()
    signal openPackages()

    readonly property bool isCompact: width < 860

    ScrollView {
        anchors.fill: parent
        contentWidth: availableWidth
        clip: true

        ColumnLayout {
            width: parent.width
            spacing: 22

            // Clean Editorial Top Navigation Bar
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: topFlow.implicitHeight + 24
                color: Theme.bgSecondary
                Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: Theme.cardBorder }

                Flow {
                    id: topFlow
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.leftMargin: isCompact ? 16 : 28
                    anchors.rightMargin: isCompact ? 16 : 28
                    spacing: 12

                    // Brand Mark (pure vector QML)
                    RowLayout {
                        height: 40
                        spacing: 10
                        Rectangle {
                            width: 34; height: 34; radius: 9
                            gradient: Gradient {
                                GradientStop { position: 0.0; color: Theme.accentIndigo }
                                GradientStop { position: 1.0; color: Theme.accentCyan }
                            }
                            Rectangle {
                                anchors.centerIn: parent
                                width: 12; height: 12; radius: 3
                                rotation: 45
                                color: "#FFFFFF"
                            }
                        }
                        Column {
                            spacing: 1
                            Label {
                                text: "Concuser"
                                color: Theme.textPrimary
                                font.pixelSize: 16
                                font.weight: Font.Bold
                            }
                            Label {
                                text: "Plataforma de Questões"
                                color: Theme.textMuted
                                font.pixelSize: 11
                            }
                        }
                    }

                    ComboBox {
                        id: pkgCombo
                        height: 38
                        implicitHeight: 38
                        implicitWidth: isCompact ? Math.min(280, root.width - 32) : 290
                        model: {
                            var arr = [{ code: "", label: "Pacote: Todos" }]
                            var pkgs = app.packages
                            for (var i = 0; i < pkgs.length; i++) {
                                arr.push({ code: pkgs[i].code, label: pkgs[i].name + " (" + pkgs[i].questionCount + ")" })
                            }
                            return arr
                        }
                        textRole: "label"
                        valueRole: "code"
                        background: Rectangle {
                            radius: Theme.radiusSm
                            color: Theme.cardBgElevated
                            border.color: Theme.cardBorder
                            border.width: 1
                        }
                        contentItem: Label {
                            leftPadding: 12
                            rightPadding: 28
                            text: pkgCombo.displayText
                            color: Theme.textPrimary
                            font.pixelSize: 13
                            font.weight: Font.Medium
                            verticalAlignment: Text.AlignVCenter
                            elide: Text.ElideRight
                        }
                        Component.onCompleted: {
                            var cur = app.homePackageFilter()
                            for (var i = 0; i < model.length; i++) {
                                if (model[i].code === cur) { currentIndex = i; break }
                            }
                        }
                        onActivated: app.setHomePackageFilter(currentValue)
                    }

                    Button {
                        text: "Desempenho"
                        height: 38
                        implicitHeight: 38
                        onClicked: root.openPerformance()
                        background: Rectangle {
                            radius: Theme.radiusSm
                            color: parent.hovered ? Theme.cardBgElevated : Theme.cardBg
                            border.color: Theme.cardBorder
                            border.width: 1
                        }
                        contentItem: Label {
                            text: parent.text
                            color: Theme.textPrimary
                            font.pixelSize: 13
                            font.weight: Font.DemiBold
                            leftPadding: 14; rightPadding: 14
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                    }

                    Button {
                        text: "Pacotes"
                        height: 38
                        implicitHeight: 38
                        onClicked: root.openPackages()
                        background: Rectangle {
                            radius: Theme.radiusSm
                            color: parent.hovered ? Theme.cardBgElevated : Theme.cardBg
                            border.color: Theme.cardBorder
                            border.width: 1
                        }
                        contentItem: Label {
                            text: parent.text
                            color: Theme.textPrimary
                            font.pixelSize: 13
                            font.weight: Font.DemiBold
                            leftPadding: 14; rightPadding: 14
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                    }

                    Button {
                        text: Theme.dark ? "Tema Claro" : "Tema Escuro"
                        height: 38
                        implicitHeight: 38
                        onClicked: app.darkMode = !app.darkMode
                        background: Rectangle {
                            radius: Theme.radiusSm
                            color: parent.hovered ? Theme.cardBgElevated : Theme.cardBg
                            border.color: Theme.cardBorder
                            border.width: 1
                        }
                        contentItem: Label {
                            text: parent.text
                            color: Theme.textSecondary
                            font.pixelSize: 13
                            font.weight: Font.Medium
                            leftPadding: 14; rightPadding: 14
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                    }
                }
            }

            // Main Content Container (centered max-width on wide screens)
            ColumnLayout {
                Layout.fillWidth: true
                Layout.maximumWidth: 1360
                Layout.alignment: Qt.AlignHCenter
                Layout.leftMargin: isCompact ? 16 : 28
                Layout.rightMargin: isCompact ? 16 : 28
                Layout.bottomMargin: 28
                spacing: 20

                // Glax Editorial Hero Summary Card (pure typography & vector progress, zero raster images)
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: heroCol.implicitHeight + 36
                    radius: Theme.radiusLg
                    color: Theme.cardBg
                    border.color: Theme.cardBorder
                    border.width: 1

                    // Left subtle accent stripe
                    Rectangle {
                        width: 4
                        height: parent.height - 24
                        anchors.left: parent.left
                        anchors.leftMargin: 0
                        anchors.verticalCenter: parent.verticalCenter
                        radius: 2
                        gradient: Gradient {
                            GradientStop { position: 0.0; color: Theme.accentIndigo }
                            GradientStop { position: 1.0; color: Theme.accentCyan }
                        }
                    }

                    ColumnLayout {
                        id: heroCol
                        anchors.fill: parent
                        anchors.margins: isCompact ? 16 : 22
                        spacing: 14

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 10

                            Rectangle {
                                radius: Theme.radiusPill
                                implicitWidth: lvlLbl.implicitWidth + 22
                                implicitHeight: 28
                                color: Theme.infoBg
                                border.color: Theme.infoBorder
                                Label {
                                    id: lvlLbl
                                    anchors.centerIn: parent
                                    text: "Nível " + app.gamification.level + " · " + app.gamification.levelTitle
                                    color: Theme.infoText
                                    font.pixelSize: 12
                                    font.weight: Font.Bold
                                }
                            }

                            Rectangle {
                                radius: Theme.radiusPill
                                implicitWidth: streakLbl.implicitWidth + 20
                                implicitHeight: 28
                                color: Theme.warningBg
                                border.color: Theme.warningBorder
                                Label {
                                    id: streakLbl
                                    anchors.centerIn: parent
                                    text: app.gamification.streakDays > 0
                                          ? ("Sequência: " + app.gamification.streakDays + " dias")
                                          : "Sequência: Comece hoje"
                                    color: Theme.warningText
                                    font.pixelSize: 12
                                    font.weight: Font.DemiBold
                                }
                            }

                            Item { Layout.fillWidth: true }
                        }

                        Label {
                            text: "Estude com diagnóstico por alternativa e recordação ativa"
                            color: Theme.textPrimary
                            font.pixelSize: isCompact ? 19 : 24
                            font.weight: Font.Bold
                            wrapMode: Text.WordWrap
                            Layout.fillWidth: true
                        }

                        // Progress Bars Grid (XP + Daily Goal)
                        GridLayout {
                            Layout.fillWidth: true
                            columns: isCompact ? 1 : 2
                            columnSpacing: 24
                            rowSpacing: 10

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 6
                                RowLayout {
                                    Layout.fillWidth: true
                                    Label { text: "Experiência"; color: Theme.textSecondary; font.pixelSize: 12; font.weight: Font.DemiBold }
                                    Item { Layout.fillWidth: true }
                                    Label {
                                        text: app.gamification.totalXp + " XP (" + app.gamification.currentLevelXp + "/" + app.gamification.nextLevelXp + ")"
                                        color: Theme.accentIndigo
                                        font.pixelSize: 12
                                        font.weight: Font.Bold
                                    }
                                }
                                Rectangle {
                                    Layout.fillWidth: true; height: 8; radius: 4; color: Theme.cardBgElevated
                                    Rectangle {
                                        width: parent.width * Math.min(1.0, app.gamification.levelProgress / 100.0)
                                        height: parent.height; radius: 4
                                        gradient: Gradient {
                                            orientation: Gradient.Horizontal
                                            GradientStop { position: 0.0; color: Theme.accentIndigo }
                                            GradientStop { position: 1.0; color: Theme.accentCyan }
                                        }
                                    }
                                }
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 6
                                RowLayout {
                                    Layout.fillWidth: true
                                    Label { text: "Meta Diária"; color: Theme.textSecondary; font.pixelSize: 12; font.weight: Font.DemiBold }
                                    Item { Layout.fillWidth: true }
                                    Label {
                                        text: app.gamification.todayAnswered + " / " + app.gamification.dailyGoal + " questões"
                                        color: Theme.accentEmerald
                                        font.pixelSize: 12
                                        font.weight: Font.Bold
                                    }
                                }
                                Rectangle {
                                    Layout.fillWidth: true; height: 8; radius: 4; color: Theme.cardBgElevated
                                    Rectangle {
                                        width: parent.width * Math.min(1.0, app.gamification.dailyProgress / 100.0)
                                        height: parent.height; radius: 4; color: Theme.accentEmerald
                                    }
                                }
                            }
                        }

                        // Badges Strip
                        Flow {
                            Layout.fillWidth: true
                            spacing: 8
                            Repeater {
                                model: app.gamification.badges
                                Rectangle {
                                    radius: Theme.radiusPill
                                    implicitWidth: bRow.implicitWidth + 18
                                    implicitHeight: 26
                                    color: modelData.unlocked ? Theme.infoBg : Theme.cardBgElevated
                                    border.color: modelData.unlocked ? Theme.infoBorder : Theme.cardBorder
                                    RowLayout {
                                        id: bRow
                                        anchors.centerIn: parent
                                        spacing: 6
                                        Rectangle {
                                            width: 7; height: 7; radius: 4
                                            color: modelData.unlocked ? Theme.accentIndigo : Theme.textMuted
                                        }
                                        Label {
                                            text: modelData.title
                                            color: modelData.unlocked ? Theme.infoText : Theme.textMuted
                                            font.pixelSize: 11
                                            font.weight: modelData.unlocked ? Font.DemiBold : Font.Normal
                                        }
                                    }
                                    ToolTip.visible: ma.containsMouse
                                    ToolTip.text: modelData.description
                                    MouseArea { id: ma; anchors.fill: parent; hoverEnabled: true }
                                }
                            }
                        }
                    }
                }

                // KPI Cards Strip
                GridLayout {
                    Layout.fillWidth: true
                    columns: isCompact ? 2 : 5
                    columnSpacing: 12
                    rowSpacing: 12

                    Repeater {
                        model: [
                            { title: "Banco Ativo", val: String(app.stats.totalQuestions), acc: Theme.accentIndigo },
                            { title: "Resolvidas", val: app.stats.answeredDistinct + " / " + app.stats.totalQuestions, acc: Theme.accentCyan },
                            { title: "Aproveitamento", val: app.stats.totalAttempts > 0 ? (app.stats.accuracy.toFixed(1) + "%") : "—", acc: Theme.accentEmerald },
                            { title: "Erradas Pendentes", val: String(app.stats.wrongPending), acc: Theme.accentCoral },
                            { title: "Favoritas", val: String(app.stats.bookmarkedCount), acc: Theme.accentAmber }
                        ]
                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: 78
                            radius: Theme.radiusMd
                            color: Theme.cardBg
                            border.color: Theme.cardBorder
                            border.width: 1

                            ColumnLayout {
                                anchors.fill: parent
                                anchors.margins: 14
                                spacing: 4
                                RowLayout {
                                    spacing: 6
                                    Rectangle { width: 8; height: 8; radius: 4; color: modelData.acc }
                                    Label {
                                        text: modelData.title
                                        color: Theme.textSecondary
                                        font.pixelSize: 12
                                        font.weight: Font.Medium
                                        elide: Text.ElideRight
                                        Layout.fillWidth: true
                                    }
                                }
                                Label {
                                    text: modelData.val
                                    color: Theme.textPrimary
                                    font.pixelSize: 20
                                    font.weight: Font.Bold
                                }
                            }
                        }
                    }
                }

                // Primary Actions Row
                Flow {
                    Layout.fillWidth: true
                    spacing: 10

                    Button {
                        text: "Estudo Livre"
                        height: 42
                        implicitHeight: 42
                        onClicked: root.openStudy(app.homePackageFilter(), "")
                        background: Rectangle {
                            radius: Theme.radiusSm
                            gradient: Gradient {
                                orientation: Gradient.Horizontal
                                GradientStop { position: 0.0; color: Theme.accentIndigo }
                                GradientStop { position: 1.0; color: Theme.accentViolet }
                            }
                        }
                        contentItem: Label {
                            text: parent.text
                            color: "#FFFFFF"
                            font.pixelSize: 13
                            font.weight: Font.Bold
                            leftPadding: 18; rightPadding: 18
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                    }

                    Button {
                        text: "Novo Simulado (Prova / Edital)"
                        height: 42
                        implicitHeight: 42
                        onClicked: root.openSimulado()
                        background: Rectangle {
                            radius: Theme.radiusSm
                            color: parent.hovered ? Theme.infoBg : Theme.cardBg
                            border.color: Theme.accentIndigo
                            border.width: 1.5
                        }
                        contentItem: Label {
                            text: parent.text
                            color: Theme.accentIndigo
                            font.pixelSize: 13
                            font.weight: Font.DemiBold
                            leftPadding: 16; rightPadding: 16
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                    }

                    Button {
                        text: "Recordação Ativa (Digitação)"
                        height: 42
                        implicitHeight: 42
                        onClicked: root.openRecall()
                        background: Rectangle {
                            radius: Theme.radiusSm
                            color: parent.hovered ? Theme.cardBgElevated : Theme.cardBg
                            border.color: Theme.accentViolet
                            border.width: 1.5
                        }
                        contentItem: Label {
                            text: parent.text
                            color: Theme.accentViolet
                            font.pixelSize: 13
                            font.weight: Font.DemiBold
                            leftPadding: 16; rightPadding: 16
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                    }

                    Button {
                        text: "Treinar Erradas (" + app.stats.wrongPending + ")"
                        enabled: app.stats.wrongPending > 0
                        height: 42
                        implicitHeight: 42
                        onClicked: if (app.startWrongDrill()) root.openStudy("", "__ACTIVE__")
                        background: Rectangle {
                            radius: Theme.radiusSm
                            color: parent.enabled ? Theme.errorBg : Theme.cardBg
                            border.color: parent.enabled ? Theme.errorBorder : Theme.cardBorder
                            border.width: 1
                        }
                        contentItem: Label {
                            text: parent.text
                            color: parent.enabled ? Theme.errorText : Theme.textMuted
                            font.pixelSize: 13
                            font.weight: Font.DemiBold
                            leftPadding: 16; rightPadding: 16
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                    }

                    Button {
                        text: "Favoritas (" + app.stats.bookmarkedCount + ")"
                        enabled: app.stats.bookmarkedCount > 0
                        height: 42
                        implicitHeight: 42
                        onClicked: if (app.startBookmarksDrill()) root.openStudy("", "__ACTIVE__")
                        background: Rectangle {
                            radius: Theme.radiusSm
                            color: parent.enabled ? Theme.warningBg : Theme.cardBg
                            border.color: parent.enabled ? Theme.warningBorder : Theme.cardBorder
                            border.width: 1
                        }
                        contentItem: Label {
                            text: parent.text
                            color: parent.enabled ? Theme.warningText : Theme.textMuted
                            font.pixelSize: 13
                            font.weight: Font.DemiBold
                            leftPadding: 16; rightPadding: 16
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                    }
                }

                // Dual Browser: Matérias & Provas/Órgãos
                GridLayout {
                    Layout.fillWidth: true
                    columns: isCompact ? 1 : 2
                    columnSpacing: 16
                    rowSpacing: 16

                    // Left Card: Matérias
                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 440
                        radius: Theme.radiusLg
                        color: Theme.cardBg
                        border.color: Theme.cardBorder
                        border.width: 1

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 18
                            spacing: 12

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 10
                                Label {
                                    text: "Estudar por Matéria"
                                    color: Theme.textPrimary
                                    font.pixelSize: 16
                                    font.weight: Font.Bold
                                    Layout.fillWidth: true
                                    elide: Text.ElideRight
                                }
                                TextField {
                                    placeholderText: "Filtrar matéria..."
                                    placeholderTextColor: Theme.textMuted
                                    color: Theme.textPrimary
                                    font.pixelSize: 13
                                    implicitWidth: 180
                                    implicitHeight: 36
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

                            ListView {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                clip: true
                                spacing: 8
                                model: app.disciplines
                                delegate: Rectangle {
                                    readonly property bool visibleMatch: root.discFilter === "" || modelData.name.toLowerCase().indexOf(root.discFilter) >= 0
                                    visible: visibleMatch
                                    width: ListView.view.width
                                    height: visibleMatch ? 56 : 0
                                    radius: Theme.radiusSm
                                    color: discMa.containsMouse ? Theme.cardBgElevated : Theme.bgPrimary
                                    border.color: discMa.containsMouse ? Theme.accentIndigo : Theme.cardBorder
                                    border.width: 1

                                    RowLayout {
                                        anchors.fill: parent
                                        anchors.leftMargin: 14
                                        anchors.rightMargin: 12
                                        spacing: 10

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
                                                text: modelData.count + " questões" + (modelData.hasAccuracy ? (" · " + modelData.accuracy.toFixed(0) + "% acerto") : "")
                                                color: modelData.hasAccuracy ? (modelData.accuracy >= 70 ? Theme.accentEmerald : Theme.accentAmber) : Theme.textSecondary
                                                font.pixelSize: 12
                                            }
                                        }

                                        Button {
                                            text: "Estudar"
                                            height: 32
                                            implicitHeight: 32
                                            onClicked: root.openStudy(app.homePackageFilter(), modelData.name)
                                            background: Rectangle { radius: Theme.radiusSm; color: Theme.accentIndigo }
                                            contentItem: Label {
                                                text: parent.text
                                                color: "#FFFFFF"
                                                font.pixelSize: 12
                                                font.weight: Font.DemiBold
                                                leftPadding: 12; rightPadding: 12
                                                horizontalAlignment: Text.AlignHCenter
                                                verticalAlignment: Text.AlignVCenter
                                            }
                                        }
                                    }
                                    MouseArea { id: discMa; anchors.fill: parent; hoverEnabled: true; acceptedButtons: Qt.NoButton }
                                }
                            }
                        }
                    }

                    // Right Card: Provas / Órgãos
                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 440
                        radius: Theme.radiusLg
                        color: Theme.cardBg
                        border.color: Theme.cardBorder
                        border.width: 1

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 18
                            spacing: 12

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 10
                                Label {
                                    text: "Estudar por Prova / Órgão"
                                    color: Theme.textPrimary
                                    font.pixelSize: 16
                                    font.weight: Font.Bold
                                    Layout.fillWidth: true
                                    elide: Text.ElideRight
                                }
                                TextField {
                                    placeholderText: "Filtrar órgão..."
                                    placeholderTextColor: Theme.textMuted
                                    color: Theme.textPrimary
                                    font.pixelSize: 13
                                    implicitWidth: 180
                                    implicitHeight: 36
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

                            ListView {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                clip: true
                                spacing: 8
                                model: app.orgaos
                                delegate: Rectangle {
                                    readonly property bool visibleMatch: root.orgaoFilter === "" || modelData.name.toLowerCase().indexOf(root.orgaoFilter) >= 0
                                    visible: visibleMatch
                                    width: ListView.view.width
                                    height: visibleMatch ? 56 : 0
                                    radius: Theme.radiusSm
                                    color: orgMa.containsMouse ? Theme.cardBgElevated : Theme.bgPrimary
                                    border.color: orgMa.containsMouse ? Theme.accentCyan : Theme.cardBorder
                                    border.width: 1

                                    RowLayout {
                                        anchors.fill: parent
                                        anchors.leftMargin: 14
                                        anchors.rightMargin: 12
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

                                        Button {
                                            text: "Estudo"
                                            height: 32
                                            implicitHeight: 32
                                            onClicked: root.openOrgao(app.homePackageFilter(), modelData.name, false)
                                            background: Rectangle { radius: Theme.radiusSm; color: Theme.cardBg; border.color: Theme.accentIndigo; border.width: 1 }
                                            contentItem: Label {
                                                text: parent.text
                                                color: Theme.accentIndigo
                                                font.pixelSize: 12
                                                font.weight: Font.DemiBold
                                                leftPadding: 10; rightPadding: 10
                                                horizontalAlignment: Text.AlignHCenter
                                                verticalAlignment: Text.AlignVCenter
                                            }
                                        }

                                        Button {
                                            text: "Prova"
                                            height: 32
                                            implicitHeight: 32
                                            onClicked: root.openOrgao(app.homePackageFilter(), modelData.name, true)
                                            background: Rectangle { radius: Theme.radiusSm; color: Theme.infoBg; border.color: Theme.infoBorder; border.width: 1 }
                                            contentItem: Label {
                                                text: parent.text
                                                color: Theme.accentCyan
                                                font.pixelSize: 12
                                                font.weight: Font.DemiBold
                                                leftPadding: 10; rightPadding: 10
                                                horizontalAlignment: Text.AlignHCenter
                                                verticalAlignment: Text.AlignVCenter
                                            }
                                        }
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
