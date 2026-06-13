import QtQuick 2.4
import Lomiri.Components 1.3
import Morph.Web 0.1

MainView {
    id: root
    applicationName: "smartirrigator.pink-floyd"
    automaticOrientation: true

    width: units.gu(45)
    height: units.gu(75)

    Connections {
        target: bleController
        onStatusChanged: {
            var escaped = status.replace(/'/g, "\\'")
            webView.runJavaScript("window.onBleStatusChanged('" + escaped + "')")
        }
        onDataReceived: {
            var escaped = data.replace(/\n/g, "\\n").replace(/\r/g, "\\r").replace(/'/g, "\\'")
            webView.runJavaScript("window.onBleDataReceived('" + escaped + "')")
        }
    }

    WebView {
        id: webView
        anchors.fill: parent
        url: Qt.resolvedUrl("../www/index.html")

        onTitleChanged: {
            if (title === "CMD:CONNECT") {
                bleController.startScan()
            } else if (title === "CMD:DISCONNECT") {
                bleController.disconnectDevice()
            }
        }
    }
}
