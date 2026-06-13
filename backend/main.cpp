#include <QGuiApplication>
#include <QQuickView>
#include <QQmlContext>
#include <QDir>
#include <QCoreApplication>
#include "blecontroller.h"

int main(int argc, char *argv[])
{
    // Abilita l'High DPI scaling prima di creare l'applicazione
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);

    QGuiApplication app(argc, argv);
    app.setApplicationName("smartirrigator.pink-floyd");

    BleController bleController;

    QQuickView *view = new QQuickView();

    // FONDAMENTALE: imposta il ResizeMode PRIMA di setSource.
    // In questo modo, Qt lega le dimensioni del root QML (MainView)
    // a quelle della finestra del visualizzatore prima dell'inizializzazione del layout.
    view->setResizeMode(QQuickView::SizeRootObjectToView);

    // Espone il controller BLE al contesto QML
    view->rootContext()->setContextProperty("bleController", &bleController);

    // Individua il file Main.qml
    QString qmlPath = QCoreApplication::applicationDirPath() + "/qml/Main.qml";
    if (!QFile::exists(qmlPath)) {
        // Fallback per test su desktop
        qmlPath = QCoreApplication::applicationDirPath() + "/../qml/Main.qml";
    }
    
    // Carica il file QML
    view->setSource(QUrl::fromLocalFile(qmlPath));
    
    // Mostra a schermo intero per adattarsi a Lomiri
    view->showFullScreen();

    return app.exec();
}
