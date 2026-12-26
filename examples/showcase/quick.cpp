// AppDimens for Qt: complete example in QML (the pages are in qml/Main.qml).
// `appdimens-qt-showcase-qml --check [dir]` walks through every page in three window sizes, checks the results,
// saves the screens to `dir` when given, and exits with 1 if something is wrong.
#include <QDir>
#include <QElapsedTimer>
#include <QGuiApplication>
#include <QImage>
#include <QPainter>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickItemGrabResult>
#include <QQuickWindow>
#include <QTextStream>
#include "showcase.hpp"

static int warnings = 0;
static void countWarnings(QtMsgType type, const QMessageLogContext &, const QString &message) {
    if (type != QtDebugMsg && type != QtInfoMsg && message.contains(".qml")) warnings++;   // a broken binding
    QTextStream(stderr) << message << "\n";
}

// QQuickWindow::grabWindow() returns an empty image in Qt 5 without a screen (offscreen platform), so grab the content.
static QImage grab(QQuickWindow *w) {
    const auto result = w->contentItem()->grabToImage();
    if (!result) return QImage();
    bool ready = false;
    QObject::connect(result.data(), &QQuickItemGrabResult::ready, [&ready] { ready = true; });
    QElapsedTimer timer;
    timer.start();
    while (!ready && timer.elapsed() < 5000) QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    if (!ready || result->image().isNull()) return QImage();
    QImage image(result->image().size(), QImage::Format_RGB32);
    image.fill(w->color());
    QPainter(&image).drawImage(0, 0, result->image());
    return image;
}

static int check(QQuickWindow *w, Showcase &demo, const QString &shots) {
    QTextStream err(stderr), out(stdout);
    AppDimens::Scope *ad = AppDimens::Scope::global();
    int failures = 0, screens = 0;
    const auto report = [&](const QStringList &bad) {
        for (const auto &b : bad) err << "FAILED at " << w->width() << " x " << w->height() << ": " << b << "\n";
        failures += int(bad.size());
    };
    if (!shots.isEmpty()) QDir().mkpath(shots);
    const QStringList pages = w->property("pages").toStringList();
    for (const QSize size : {QSize(400, 760), QSize(1000, 620), QSize(1280, 900)}) {
        w->resize(size);
        for (int i = 0; i < pages.size(); i++, screens++) {
            w->setProperty("page", i);
            for (int k = 0; k < 5; k++) QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
            report(demo.check());
            if (QSizeF(ad->width(), ad->height()) != QSizeF(w->size())) report({"the scope follows the window size"});
            if (ad->landscape() != (w->width() > w->height())) report({"the orientation follows the window"});
            const QImage image = grab(w);
            if (image.isNull()) report({"drawing the screen"});
            else if (!shots.isEmpty() && !image.save(QString("%1/%2x%3-%4-%5.png").arg(shots).arg(size.width()).arg(size.height()).arg(i + 1).arg(pages[i])))
                report({"saving the screen"});
        }
    }
    report(demo.checkControls());
    for (int k = 0; k < 5; k++) QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    if (warnings) report({QString("%1 QML warnings").arg(warnings)});
    out << screens << " screens checked, " << failures << " failures\n";
    return failures ? 1 : 0;
}

int main(int argc, char **argv) {
    QGuiApplication app(argc, argv);
    qInstallMessageHandler(countWarnings);
    AppDimens::Scope::registerQmlTypes();
    AppDimens::Scope *ad = AppDimens::Scope::global();   // what `AppDimens` is in QML
    ad->setUiMode(AD_UI_DESK);
    Showcase demo(ad);
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("showcase", &demo);
    engine.load(QUrl("qrc:/showcase/Main.qml"));
    if (engine.rootObjects().isEmpty()) return 1;
    auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
    ad->setTarget(window);
    const QStringList args = QCoreApplication::arguments();
    if (args.value(1) == "--check") return check(window, demo, args.value(2));
    return app.exec();
}
