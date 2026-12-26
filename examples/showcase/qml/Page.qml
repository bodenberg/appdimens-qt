import QtQuick 2.12
import AppDimens 1.0

// A page that scrolls: title, one sentence, and the content.
Flickable {
    property string title
    property string text
    default property alias content: body.data
    anchors.fill: parent
    clip: true
    contentHeight: column.height + 2 * AppDimens.asdp(16)
    Column {
        id: column
        x: AppDimens.asdp(16); y: x
        width: parent.width - 2 * x
        spacing: AppDimens.asdp(4)
        Label { role: "h1"; text: parent.parent.parent.title }
        Label { text: parent.parent.parent.text }
        Column { id: body; width: parent.width; spacing: parent.spacing }
    }
}
