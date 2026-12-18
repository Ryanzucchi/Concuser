import QtQuick
import QtQuick.Controls.Basic

ComboBox {
    id: root

    implicitHeight: 38
    implicitWidth: 240

    background: Rectangle {
        radius: Theme.radiusSm
        color: root.hovered ? Theme.cardBgElevated : Theme.cardBg
        border.color: root.activeFocus || root.pressed ? Theme.accentIndigo : Theme.cardBorder
        border.width: 1
    }

    contentItem: Label {
        leftPadding: 12
        rightPadding: 28
        text: root.displayText
        color: Theme.textPrimary
        font.pixelSize: 13
        font.weight: Font.Medium
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    indicator: Canvas {
        x: root.width - width - 10
        y: (root.availableHeight - height) / 2
        width: 10
        height: 6
        contextType: "2d"
        onPaint: {
            const ctx = getContext("2d")
            ctx.reset()
            ctx.moveTo(0, 0)
            ctx.lineTo(width, 0)
            ctx.lineTo(width / 2, height)
            ctx.closePath()
            ctx.fillStyle = Theme.textSecondary
            ctx.fill()
        }
    }

    popup: Popup {
        y: root.height + 4
        width: root.width
        implicitHeight: Math.min(contentItem.implicitHeight + 8, 320)
        padding: 4

        background: Rectangle {
            radius: Theme.radiusSm
            color: Theme.cardBg
            border.color: Theme.cardBorder
            border.width: 1
        }

        contentItem: ListView {
            clip: true
            implicitHeight: contentHeight
            model: root.popup.visible ? root.delegateModel : null
            currentIndex: root.highlightedIndex
            ScrollIndicator.vertical: ScrollIndicator {}
        }
    }

    delegate: ItemDelegate {
        width: root.width - 8
        height: 36
        highlighted: root.highlightedIndex === index

        background: Rectangle {
            radius: 6
            color: highlighted ? Theme.infoBg : "transparent"
        }

        contentItem: Label {
            text: root.textRole ? (modelData[root.textRole] !== undefined ? modelData[root.textRole] : modelData) : modelData
            color: highlighted ? Theme.infoText : Theme.textPrimary
            font.pixelSize: 13
            font.weight: highlighted ? Font.DemiBold : Font.Normal
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
        }
    }
}
