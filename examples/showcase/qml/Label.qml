import QtQuick 2.12
import AppDimens 1.0

// Text in responsive sizes. role: "text", "h1", "h2" or "mono".
Text {
    property string role: "text"
    width: parent ? parent.width : implicitWidth
    wrapMode: Text.WordWrap
    color: "#1f2937"
    topPadding: role === "h2" ? AppDimens.asdp(10) : 0
    font.pixelSize: AppDimens.assp(role === "h1" ? 20 : role === "h2" ? 15 : role === "mono" ? 11 : 13)
    font.bold: role === "h1" || role === "h2"
    font.family: role === "mono" ? "monospace" : Qt.application.font.family
}
