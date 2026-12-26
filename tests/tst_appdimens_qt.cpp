// QtTest suite — run with QT_QPA_PLATFORM=offscreen (set by CTest).
#include <QtTest/QtTest>
#include <QGuiApplication>
#include <QWindow>
#include <QSignalSpy>
#include "appdimens/appdimens_qt.hpp"
#ifdef APPDIMENS_QT_WIDGETS
#include <QApplication>
#include <QPushButton>
#endif
#ifdef HAVE_QUICK
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#endif

using AppDimens::Scope;

class TestAppDimensQt : public QObject {
    Q_OBJECT
private slots:
    void reference() {
        Scope s;
        QCOMPARE(s.dimen("16sdp"), 16.0);
        QCOMPARE(s.sdpFactor(), 1.0);
        QVERIFY(qFuzzyCompare(s.asdpFactor(), 1.0));
        QCOMPARE(s.sdp(16), 16.0);                      // the AppDimens way: token applied to a value
        QCOMPARE(s.sdp(16), s.dimen("16sdp"));
    }
    void manualInputAndTokens() {
        Scope s;
        ad_input in; ad_input_default(&in);
        in.width = 600; in.height = 1024; in.density = 2; in.font_scale = 1.25;
        QSignalSpy spy(&s, &Scope::changed);
        s.setInput(in);
        QCOMPARE(spy.count(), 1);
        s.setInput(in);                                // identical → no signal
        QCOMPARE(spy.count(), 1);
        QCOMPARE(s.dimen("16sdp"), 32.0);
        QCOMPARE(s.dimen("10ssp"), 25.0);
        QCOMPARE(s.dimen("10sem"), 20.0);
        QCOMPARE(s.resolve("sdpPx", 10), 40.0);
        QVERIFY(qAbs(s.dimen("16asdp") - 16 * (1.6 + 0.4 * std::log(1.4))) < 1e-9);
        QCOMPARE(s.dimen("bad", -1), -1.0);
        QCOMPARE(s.resolve("bad", 7), 7.0);
        QCOMPARE(s.px("16sdp"), 32);
        QCOMPARE(s.sspFactor(), 2.5);
        QCOMPARE(s.ssp(14), 35.0);
        QCOMPARE(s.hdpLwFactor(), 1024.0 / 300.0);  // portrait → height
        QCOMPARE(s.spaceW(50), 300.0);
        QVERIFY(qAbs(s.cm(2.5) - s.mm(25)) < 1e-3);
        QVERIFY(qAbs(s.inch(1) - s.mm(25.4)) < 1e-3);
        QCOMPARE(s.radiusFromDiameter(100), 50.0);
        QVERIFY(qAbs(s.radiusFromCircumference(100) - 15.9154943) < 1e-4);
        QVERIFY(s.portrait());
        QCOMPARE(s.styleSheet("QPushButton{padding:16sdp;color:#1d4ed8;border:1px}"),
                 QString("QPushButton{padding:32.00px;color:#1d4ed8;border:1px}"));
        ad_metrics m;
        ad_metrics_make(&m, 400, 760, 1, 1);
        QCOMPARE(AppDimens::expandStyleSheet(m, "a{font-size:13ssp;padding:13sdp} b{/*x*/ FONT : bold 13ssp \"Sans\";margin-top:1sdp}"),
                 QString("a{font-size:17px;padding:17.33px} b{/*x*/ FONT : bold 17px \"Sans\";margin-top:1.33px}"));
        QCOMPARE(AppDimens::expandStyleSheet(m, "<b style=\"font-size:14ssp\">font-size: 16sdp</b>"), QString("<b style=\"font-size:19px\">font-size: 21.33px</b>"));
        QCOMPARE(AppDimens::expandStyleSheet(m, "font-size: 0.1sdp"), QString("font-size: 1px"));
    }
    void tracksWindow() {
        QWindow w;
        w.resize(800, 480);
        Scope s(&w);
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w) || true);
        QTRY_COMPARE(s.width(), 800.0);
        QCOMPARE(s.height(), 480.0);
        QVERIFY(s.landscape());
        QSignalSpy spy(&s, &Scope::changed);
        w.resize(480, 800);
        QTRY_VERIFY(spy.count() >= 1);
        QTRY_COMPARE(s.width(), 480.0);
        QVERIFY(s.portrait());
        QCOMPARE(s.dimen("10sdp"), 16.0);
    }
#ifdef APPDIMENS_QT_WIDGETS
    void widgetStyleSheet() {
        QPushButton b("ok");
        b.resize(600, 300);
        Scope s(static_cast<QWidget *>(&b));
        s.bindStyleSheet(&b, "QPushButton { padding: 10sdp; }");
        b.show();
        QTRY_COMPARE(s.width(), 600.0);
        QCOMPARE(b.styleSheet(), QString("QPushButton { padding: 10.00px; }"));
        b.resize(900, 900);
        QTRY_COMPARE(b.styleSheet(), QString("QPushButton { padding: 30.00px; }"));
    }
    void widgetFontSize() {   // what Qt really applies, also in a widget that is not on screen
        QWidget w;
        QPushButton shown("ok", &w), hidden("ok", &w);
        hidden.hide();
        w.resize(400, 760);
        Scope s(&w);
        s.bindStyleSheet(&w, "QPushButton { font-size: 13ssp; }");
        w.show();
        QTRY_COMPARE(s.width(), 400.0);
        shown.ensurePolished(); hidden.ensurePolished();
        QCOMPARE(shown.font().pixelSize(), 17);
        QCOMPARE(hidden.font().pixelSize(), 17);
        w.resize(600, 1000);
        QTRY_COMPARE(shown.font().pixelSize(), 26);
        QTRY_COMPARE(hidden.font().pixelSize(), 26);
    }
#endif
#ifdef HAVE_QUICK
    void qmlBindingsAreReactive() {
        Scope::registerQmlTypes();
        Scope *g = Scope::global();
        ad_input in; ad_input_default(&in); in.width = 360; in.height = 640;
        g->setInput(in);
        QQmlEngine engine;
        QQmlComponent c(&engine);
        c.setData("import QtQuick 2.12\nimport AppDimens 1.0\n"
                  "Item { width: AppDimens.sdp(100); height: AppDimens.ssp(10);"
                  " property real a: AppDimens.dimen('16asdp', 0);"
                  " property real t: AppDimens.ftsdp(120);"
                  " property real f: AppDimens.factors.sdp;"
                  " property real r: AppDimens.resolve('sdpPh', 10) }", QUrl());
        QScopedPointer<QObject> o(c.create());
        QVERIFY2(o, qPrintable(c.errorString()));
        auto *item = qobject_cast<QQuickItem *>(o.data());
        QCOMPARE(item->width(), 120.0);
        in.width = 720; in.height = 1280;
        g->setInput(in);
        QCOMPARE(item->width(), 240.0);              // AppDimens.sdp(100) re-evaluated on change
        QCOMPARE(item->height(), 24.0);
        QCOMPARE(o->property("f").toReal(), 2.4);
        QVERIFY(qAbs(o->property("a").toReal() - g->asdp(16)) < 1e-9);   // dimen() is reactive too
        QVERIFY(qAbs(o->property("t").toReal() - g->ftsdp(120)) < 1e-9);
        QVERIFY(qAbs(o->property("r").toReal() - g->resolve("sdpPh", 10)) < 1e-9);
        QQmlComponent c2(&engine);
        c2.setData("import QtQuick 2.12\nimport AppDimens 1.0\nItem { DimensScope { id: d } width: d.sdp(50); height: d.asdp(10) }", QUrl());
        QScopedPointer<QObject> o2(c2.create());
        QVERIFY2(o2, qPrintable(c2.errorString()));
        QCOMPARE(qobject_cast<QQuickItem *>(o2.data())->width(), 50.0);
    }
#endif
    void literals() {
        using namespace AppDimens::literals;
        ad_input in; ad_input_default(&in); in.width = 900; in.height = 1600;
        Scope::global()->setInput(in);
        QCOMPARE(qreal(16_sdp), 48.0);
        QCOMPARE(qreal(2.5_sdp), 7.5);
        QCOMPARE(qreal(10_asdp), Scope::global()->asdp(10));
        QCOMPARE(qreal(10_hdpLw), Scope::global()->hdpLw(10));
        QCOMPARE(AppDimens::sdp(16), 48.0);            // free function over the global scope
        QCOMPARE(AppDimens::logssp(10), Scope::global()->logssp(10));
    }
};

int main(int argc, char **argv) {
#ifdef APPDIMENS_QT_WIDGETS
    QApplication app(argc, argv);
#else
    QGuiApplication app(argc, argv);
#endif
    TestAppDimensQt t;
    return QTest::qExec(&t, argc, argv);
}
#include "tst_appdimens_qt.moc"
