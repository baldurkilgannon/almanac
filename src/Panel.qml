import QtQuick
import Pixel 1.0

// A box in the style picked in Settings, in the theme's colors.
PixelPanel {
    reach: 0
    style: look.style
    radius: ({ plain: 3, soft: 12, desktop: theme.radius })[style] || 0
    color: theme.colors.lighter_background || theme.background
    glow: color.a === 0 ? "transparent" : theme.light ? Qt.darker(color, 1.045) : Qt.tint(color, Qt.alpha(theme.accent, 0.07))
}
