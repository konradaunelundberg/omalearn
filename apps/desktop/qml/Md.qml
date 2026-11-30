import QtQuick

// Course text: Markdown, with the maths between dollar signs shown as Unicode.
Text {
    property string source: ""
    width: parent ? parent.width : implicitWidth
    visible: source !== ""
    text: study.markdown(source)
    textFormat: Text.MarkdownText
    wrapMode: Text.Wrap
    color: theme.text
    linkColor: theme.accent
    font.pixelSize: 16
    lineHeight: 1.15
    baseUrl: study.mediaBase
    onLinkActivated: link => Qt.openUrlExternally(link)
}
