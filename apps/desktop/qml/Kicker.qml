import QtQuick

// The small upper-case line above a heading or a section.
Text {
    color: theme.muted
    font.pixelSize: 12
    font.letterSpacing: 0.8
    font.capitalization: Font.AllUppercase
    wrapMode: Text.Wrap
    width: parent ? parent.width : implicitWidth
}
