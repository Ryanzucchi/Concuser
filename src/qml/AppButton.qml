import QtQuick
import QtQuick.Controls.Basic

Button {
    id: root

    // "primary" | "secondary" | "outline" | "danger" | "tab" | "ghost"
    property string variant: "secondary"
    property bool active: false
    property int radius: Theme.radiusSm

    implicitHeight: 38
    implicitWidth: Math.max(72, contentLabel.implicitWidth + 26)

    background: Rectangle {
        radius: root.radius
        border.width: (root.variant === "primary" || root.variant === "ghost" || (root.variant === "tab" && root.active)) ? 0 : 1
        border.color: {
            if (!root.enabled) return Theme.cardBorder
            if (root.variant === "danger") return Theme.errorBorder
            if (root.variant === "outline") return Theme.accentIndigo
            if (root.variant === "tab" && root.active) return Theme.accentIndigo
            return root.hovered ? Theme.textMuted : Theme.cardBorder
        }
        color: {
            if (!root.enabled) return Theme.cardBgElevated
            if (root.variant === "primary") return root.hovered ? Theme.accentViolet : Theme.accentIndigo
            if (root.variant === "tab") return root.active ? Theme.accentIndigo : (root.hovered ? Theme.cardBgElevated : Theme.cardBg)
            if (root.variant === "danger") return root.hovered ? Theme.errorBorder : Theme.errorBg
            if (root.variant === "outline") return root.hovered ? Theme.infoBg : Theme.cardBg
            if (root.variant === "ghost") return root.hovered ? Theme.cardBgElevated : "transparent"
            return root.hovered ? Theme.cardBgElevated : Theme.cardBg
        }
    }

    contentItem: Label {
        id: contentLabel
        text: root.text
        font.pixelSize: 13
        font.weight: (root.variant === "primary" || root.active) ? Font.DemiBold : Font.Medium
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
        color: {
            if (!root.enabled) return Theme.textMuted
            if (root.variant === "primary" || (root.variant === "tab" && root.active)) return "#FFFFFF"
            if (root.variant === "danger") return Theme.errorText
            if (root.variant === "outline") return Theme.accentIndigo
            return Theme.textPrimary
        }
    }
}
