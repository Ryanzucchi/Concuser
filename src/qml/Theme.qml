pragma Singleton
import QtQuick

QtObject {
    id: root
    property bool dark: false

    // Editorial Exam Desk Palette — Crisp Paper + Cobalt Ink
    readonly property color bgPrimary: dark ? "#0D1117" : "#F6F7F9"
    readonly property color bgSecondary: dark ? "#161B22" : "#FFFFFF"
    readonly property color cardBg: dark ? "#161B22" : "#FFFFFF"
    readonly property color cardBgElevated: dark ? "#21262D" : "#F1F3F6"
    readonly property color cardBorder: dark ? "#30363D" : "#E5E7EB"
    readonly property color hairline: dark ? "#21262D" : "#EEF0F4"
    readonly property color cardBorderGlow: dark ? "#3B82F6" : "#1D4ED8"

    readonly property color textPrimary: dark ? "#F0F6FC" : "#111827"
    readonly property color textSecondary: dark ? "#8B949E" : "#4B5563"
    readonly property color textMuted: dark ? "#6E7681" : "#9CA3AF"

    // Decisive Cobalt Ink accent (no generic purple gradients)
    readonly property color accentIndigo: dark ? "#3B82F6" : "#1D4ED8"
    readonly property color accentViolet: dark ? "#2563EB" : "#1E40AF"
    readonly property color accentCyan: dark ? "#38BDF8" : "#0369A1"
    readonly property color accentEmerald: dark ? "#10B981" : "#047857"
    readonly property color accentCoral: dark ? "#F87171" : "#B91C1C"
    readonly property color accentAmber: dark ? "#FBBF24" : "#B45309"

    readonly property color successBg: dark ? "#0B291E" : "#ECFDF5"
    readonly property color successBorder: dark ? "#10B981" : "#A7F3D0"
    readonly property color successText: dark ? "#A7F3D0" : "#065F46"

    readonly property color errorBg: dark ? "#2D1215" : "#FEF2F2"
    readonly property color errorBorder: dark ? "#F87171" : "#FECACA"
    readonly property color errorText: dark ? "#FECACA" : "#991B1B"

    readonly property color infoBg: dark ? "#12233E" : "#EFF6FF"
    readonly property color infoBorder: dark ? "#3B82F6" : "#BFDBFE"
    readonly property color infoText: dark ? "#BFDBFE" : "#1E40AF"

    readonly property color warningBg: dark ? "#2A1F0D" : "#FFFBEB"
    readonly property color warningBorder: dark ? "#F59E0B" : "#FDE68A"
    readonly property color warningText: dark ? "#FDE68A" : "#92400E"

    readonly property int radiusSm: 6
    readonly property int radiusMd: 10
    readonly property int radiusLg: 12
    readonly property int radiusPill: 20

    readonly property string fontFamily: "Inter, Noto Sans, Roboto, Segoe UI, sans-serif"
}
