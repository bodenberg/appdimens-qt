// AppDimens for Qt: complete example in QML. One page per feature. The singleton `AppDimens` follows this window;
// an application with several windows gives each one its own `DimensScope { target: window }`.
// `showcase` is the C++ object of showcase.hpp: custom strategies and the searches of the Resize page.
import QtQuick 2.12
import QtQuick.Window 2.12
import AppDimens 1.0

Window {
    id: win
    visible: true
    width: 400; height: 760
    title: "AppDimens for QML"

    readonly property var pages: ["Strategies", "Custom", "Resize", "Units", "Text", "Window"]
    property int page: 0

    Rectangle { anchors.fill: parent; color: "white" }

    Flickable {
        id: tabs
        width: parent.width; height: AppDimens.asdp(36)
        contentWidth: row.width
        // keeps the open tab on screen
        contentX: { var t = row.children[win.page]; return t ? Math.max(0, Math.min(t.x + t.width / 2 - width / 2, contentWidth - width)) : 0 }
        Row {
            id: row
            Repeater {
                model: win.pages
                Rectangle {
                    width: name.implicitWidth + AppDimens.asdp(20); height: tabs.height
                    color: index === win.page ? "#1d4ed8" : "#e5e7eb"
                    Text { id: name; anchors.centerIn: parent; text: modelData; font.pixelSize: AppDimens.assp(12); color: index === win.page ? "white" : "#1f2937" }
                    MouseArea { anchors.fill: parent; onClicked: win.page = index }
                }
            }
        }
    }

    Item {
        anchors { top: tabs.bottom; left: parent.left; right: parent.right; bottom: parent.bottom }

        Page {
            visible: win.page === 0
            title: "12 strategies"
            text: "The same design value through each strategy. Resize the window to compare them."
            Slider { id: base; from: 8; to: 120; value: 64 }
            Repeater {
                model: showcase.strategies
                Column {
                    readonly property real px: AppDimens.resolve(modelData.token, base.value)
                    width: parent.width
                    Label { text: modelData.name + ": " + modelData.use }
                    Rectangle { width: px; height: AppDimens.asdp(12); radius: AppDimens.asdp(3); color: "#1d4ed8" }
                    Label { role: "mono"; text: base.value.toFixed(0) + modelData.token + " = " + px.toFixed(1) + " px   (× " + (px / base.value).toFixed(3) + ")" }
                }
            }
            Label { role: "h2"; text: "Variants" }
            Label { text: "h / w: height or width instead of the smallest side. a: aspect-ratio correction. i: ignores split screen. Ph, Lw, Lh…: another axis in portrait or landscape." }
            Repeater { model: showcase.variants; Label { role: "mono"; text: modelData + " = " + AppDimens.dimen(modelData).toFixed(2) + " px" } }
        }

        Page {
            visible: win.page === 1
            title: "Custom strategies"
            text: "The same JSON and formulas work on every AppDimens platform."
            Label { role: "h2"; text: "JSON" }
            Rectangle {
                width: parent.width; height: json.height + AppDimens.asdp(12)
                color: "#f3f4f6"; radius: AppDimens.asdp(6); clip: true
                TextEdit { id: json; x: AppDimens.asdp(6); y: x; text: showcase.json; font.family: "monospace"; font.pixelSize: AppDimens.assp(11); color: "#1f2937"; selectByMouse: true }
            }
            PushButton { text: "Load JSON"; onClicked: { var e = showcase.loadJson(json.text); jsonState.text = e === "" ? "JSON loaded." : e } }
            Label { id: jsonState; text: "JSON loaded." }
            Label { role: "h2"; text: "Text formula" }
            Rectangle {
                width: parent.width; height: AppDimens.asdp(30)
                color: "#f3f4f6"; radius: AppDimens.asdp(6); clip: true
                TextInput {
                    anchors.fill: parent; anchors.leftMargin: AppDimens.asdp(6); verticalAlignment: TextInput.AlignVCenter
                    text: showcase.formula; font.pixelSize: AppDimens.assp(13); color: "#1f2937"; selectByMouse: true
                    onTextEdited: showcase.formula = text
                }
            }
            Label { text: showcase.formulaError === "" ? "Formula accepted." : showcase.formulaError }
            Label { role: "h2"; text: "Results" }
            Label { text: "brand comes from the JSON, product from a C++ function, formula from the field above; the others are the ready-made presets." }
            Repeater {
                model: showcase.customIds
                Column {
                    readonly property real px: { void showcase.revision; return showcase.customDp(modelData, 64) }
                    readonly property real sp: { void showcase.revision; return showcase.customSp(modelData, 14) }
                    width: parent.width
                    Label { role: "mono"; text: modelData + ": 64 → " + px.toFixed(1) + " px, text 14 → " + sp.toFixed(1) + " px" }
                    Rectangle { width: px; height: AppDimens.asdp(12); radius: AppDimens.asdp(3); color: "#15803d" }
                }
            }
            Label { role: "h2"; text: "Why this value?" }
            Label { role: "mono"; text: { void showcase.revision; return showcase.explain("brand") } }
        }

        Page {
            visible: win.page === 2
            title: "Resize"
            text: "The largest size that fits, found by binary search. Change the width of the box."
            Slider { id: box; from: 60; to: 280; value: 260 }
            Rectangle {
                id: fit
                width: AppDimens.asdp(box.value); height: AppDimens.asdp(90)
                color: "#1d4ed8"
                Text {
                    id: fitted
                    width: parent.width; wrapMode: Text.WordWrap; color: "white"
                    text: "The largest text that fits"
                    font.pixelSize: { void showcase.revision; return Math.floor(showcase.fitText(text, Qt.application.font, fit.width, fit.height)) }
                }
            }
            Grid {
                readonly property real cell: { void showcase.revision; return showcase.fitCell(12, fit.width, fit.height) }
                id: grid
                columns: Math.max(1, Math.floor(fit.width / cell + 1e-6))
                Repeater {
                    model: 12
                    Item { width: grid.cell; height: width; Rectangle { anchors.fill: parent; anchors.margins: parent.width * 0.06; radius: width * 0.12; color: "#15803d" } }
                }
            }
            Label { role: "mono"; text: "Box " + fit.width.toFixed(0) + " × " + fit.height.toFixed(0) + " px: text " + fitted.font.pixelSize + " px, 12 cells of " + grid.cell.toFixed(1) + " px" }
        }

        Page {
            visible: win.page === 3
            title: "Physical units"
            text: "A 5 cm ruler and a 25 mm coin. They match a real ruler when the monitor reports its true size."
            Rectangle {
                width: AppDimens.cm(5); height: AppDimens.mm(10); color: "#fdf2cc"
                Repeater {
                    model: 51
                    Rectangle { x: AppDimens.mm(index); width: 1; height: AppDimens.mm(index % 10 === 0 ? 7 : index % 5 === 0 ? 5 : 3); color: "#1a1a1a" }
                }
            }
            Rectangle { width: AppDimens.mm(25); height: width; radius: AppDimens.radiusFromDiameter(width); color: "#b5731a" }
            Repeater { model: showcase.physical; Label { role: "mono"; text: modelData + " = " + AppDimens.dimen(modelData).toFixed(2) + " px" } }
        }

        Page {
            visible: win.page === 4
            title: "Text"
            text: "Text tokens follow the font scale of the application. em tokens do not."
            Slider { from: 0.8; to: 2; value: 1; onValueChanged: AppDimens.factors.fontScale = value }
            Repeater {
                model: showcase.texts
                Label { font.pixelSize: Math.max(1, AppDimens.dimen(modelData)); text: modelData + ": the quick brown fox (" + AppDimens.dimen(modelData).toFixed(1) + " px)" }
            }
        }

        Page {
            visible: win.page === 5
            title: "Window"
            text: "Size, orientation, density and device type."
            Label {
                role: "mono"
                text: AppDimens.width + " × " + AppDimens.height + " px, " + (AppDimens.landscape ? "landscape" : "portrait")
                      + "\nsmallest side " + AppDimens.smallestWidth + " · scale " + AppDimens.density + " · " + AppDimens.dpi.toFixed(0) + " dpi · font scale " + AppDimens.fontScale.toFixed(2)
                      + "\ndevice: " + (["normal", "TV", "car", "watch", "desktop"][AppDimens.uiMode] || "other")
                      + "\nmargin for this orientation: " + (AppDimens.landscape ? AppDimens.asdp(24) : AppDimens.asdp(16)).toFixed(1) + " px (16asdp portrait, 24asdp landscape)"
                      + "\ncolumns: " + (AppDimens.smallestWidth >= 600 ? 2 : 1)
            }
            Row {
                spacing: AppDimens.asdp(6)
                PushButton { text: "Portrait"; onClicked: { win.width = 400; win.height = 760 } }
                PushButton { text: "Landscape"; onClicked: { win.width = 1000; win.height = 620 } }
            }
            Label { role: "h2"; text: "Device type" }
            Label { text: "Custom strategies can have a rule per device, such as tvSafe and wearable." }
            Row {
                spacing: AppDimens.asdp(6)
                Repeater {
                    model: [["Desktop", 4], ["TV", 1], ["Watch", 3], ["Car", 2]]   // ad_ui_mode
                    PushButton { text: modelData[0]; onClicked: AppDimens.factors.uiMode = modelData[1] }
                }
            }
            Label { role: "h2"; text: "Split screen" }
            PushButton { id: split; property bool on: false; text: on ? "Back to the whole screen" : "Show the values of a split screen"; onClicked: on = !on }
            Label { role: "mono"; text: { void showcase.revision; return showcase.splitScreen(split.on) } }
        }
    }
}
