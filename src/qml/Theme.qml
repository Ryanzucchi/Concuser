pragma Singleton
import QtQuick

QtObject {
    property bool dark: false

    // Glax Editorial Light-First Palette (clean SaaS aesthetic, optional dark mode)
    readonly property color bgPrimary: dark ? "#0B1120" : "#F7F9FC"
    readonly property color bgSecondary: dark ? "#111827" : "#FFFFFF"
    readonly property color cardBg: dark ? "#162033" : "#FFFFFF"
    readonly property color cardBgElevated: dark ? "#1E293B" : "#F1F5F9"
    readonly property color cardBorder: dark ? "#2B3A55" : "#E2E8F0"
    readonly property color cardBorderGlow: dark ? "#6366F1" : "#3B82F6"

    readonly property color textPrimary: dark ? "#F8FAFC" : "#0F172A"
    readonly property color textSecondary: dark ? "#94A3B8" : "#475569"
    readonly property color textMuted: dark ? "#64748B" : "#94A3B8"

    readonly property color accentIndigo: dark ? "#6366F1" : "#4F46E5"
    readonly property color accentViolet: dark ? "#8B5CF6" : "#7C3AED"
    readonly property color accentCyan: dark ? "#38BDF8" : "#0284C7"
    readonly property color accentEmerald: dark ? "#10B981" : "#059669"
    readonly property color accentCoral: dark ? "#F43F5E" : "#E11D48"
    readonly property color accentAmber: dark ? "#F59E0B" : "#D97706"

    readonly property color successBg: dark ? "#082F26" : "#ECFDF5"
    readonly property color successBorder: dark ? "#10B981" : "#86EFAC"
    readonly property color successText: dark ? "#A7F3D0" : "#065F46"

    readonly property color errorBg: dark ? "#2E0F1D" : "#FEF2F2"
    readonly property color errorBorder: dark ? "#F43F5E" : "#FCA5A5"
    readonly property color errorText: dark ? "#FECDD3" : "#991B1B"

    readonly property color infoBg: dark ? "#131C42" : "#EFF6FF"
    readonly property color infoBorder: dark ? "#3B82F6" : "#BFDBFE"
    readonly property color infoText: dark ? "#BFDBFE" : "#1E40AF"

    readonly property color warningBg: dark ? "#291D0B" : "#FFFBEB"
    readonly property color warningBorder: dark ? "#F59E0B" : "#FCD34D"
    readonly property color warningText: dark ? "#FDE68A" : "#92400E"

    readonly property int radiusSm: 8
    readonly property int radiusMd: 12
    readonly property int radiusLg: 16
    readonly property int radiusPill: 20

    readonly property string fontFamily: "Inter, Noto Sans, Roboto, Segoe UI, sans-serif"
}
