// AppDimens for Qt: complete example with Widgets. One page per feature: Strategies, Custom, Resize, Units,
// Text and Window. Resize the window or drag it to another monitor: every size follows.
// `appdimens-qt-showcase --check [dir]` walks through every page in three window sizes, checks the results,
// saves the screens to `dir` when given, and exits with 1 if something is wrong.
#include <QApplication>
#include <QCheckBox>
#include <QDir>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QSlider>
#include <QTabWidget>
#include <QTextStream>
#include <QVBoxLayout>
#include <functional>
#include "showcase.hpp"

// AppDimens tokens work straight in a Qt style sheet; the scope applies it again whenever the window changes.
static const char *STYLE =
    "QWidget#page { background: white; }"
    "QLabel, QCheckBox { color: #1f2937; font-size: 13assp; }"
    "QLabel[role=\"h1\"] { font-size: 20assp; font-weight: bold; }"
    "QLabel[role=\"h2\"] { font-size: 15assp; font-weight: bold; margin-top: 10asdp; }"
    "QLabel[role=\"mono\"], QPlainTextEdit { font-family: monospace; font-size: 11assp; }"
    "QPlainTextEdit, QLineEdit { color: #1f2937; background: #f3f4f6; border: 1px solid #d1d5db; border-radius: 6asdp; padding: 4asdp; }"
    "QLineEdit { font-size: 13assp; }"
    "QPushButton { color: white; background: #1d4ed8; border: none; border-radius: 8asdp; min-height: 28asdp; padding: 2asdp 12asdp; font-size: 13assp; }"
    "QFrame[role=\"bar\"] { background: #1d4ed8; border-radius: 3asdp; }"
    "QFrame[role=\"bar2\"] { background: #15803d; border-radius: 3asdp; }";

/// A widget drawn by a function.
class Canvas : public QWidget {
public:
    explicit Canvas(std::function<void(QPainter &)> draw) : m_draw(std::move(draw)) {}
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        m_draw(p);
    }
private:
    std::function<void(QPainter &)> m_draw;
};

class Window : public QTabWidget {
public:
    Window() : ad(new AppDimens::Scope(this, this)), demo(new Showcase(ad, this)) {
        ad->setUiMode(AD_UI_DESK);
        ad->bindStyleSheet(this, STYLE);
        strategiesPage();
        customPage();
        resizePage();
        unitsPage();
        textPage();
        windowPage();
        connect(demo, &Showcase::changed, this, [this] { refresh(); });   // window, JSON or formula
        refresh();
    }
    AppDimens::Scope *ad;     // follows this window
    Showcase *demo;

private:
    using Update = std::function<void()>;
    std::vector<Update> m_updates;   // what each page does when the window changes
    qreal m_base = 64, m_box = 260;

    void refresh() { for (const auto &u : m_updates) u(); }
    void onChange(Update u) { m_updates.push_back(std::move(u)); }

    QVBoxLayout *page(const QString &tab, const QString &title, const QString &text) {
        auto *content = new QWidget;
        content->setObjectName("page");
        auto *box = new QVBoxLayout(content);
        auto *scroll = new QScrollArea;
        scroll->setWidgetResizable(true);
        scroll->setFrameShape(QFrame::NoFrame);
        scroll->setWidget(content);
        addTab(scroll, tab);
        label(box, title, "h1");
        label(box, text);
        onChange([this, box] {
            const int m = ad->px("16asdp");
            box->setContentsMargins(m, m, m, m);
            box->setSpacing(ad->px("4asdp"));
        });
        return box;
    }
    static QLabel *label(QLayout *box, const QString &text = {}, const char *role = "text") {
        auto *l = new QLabel(text);
        l->setProperty("role", role);
        l->setWordWrap(true);
        box->addWidget(l);
        return l;
    }
    QPushButton *button(QBoxLayout *box, const QString &text, std::function<void()> action) {
        auto *b = new QPushButton(text);
        connect(b, &QPushButton::clicked, this, [action] { action(); });
        box->addWidget(b, 0, Qt::AlignLeft);
        return b;
    }
    void slider(QBoxLayout *box, int from, int to, int value, std::function<void(int)> action) {
        auto *s = new QSlider(Qt::Horizontal);
        s->setRange(from, to);
        s->setValue(value);
        connect(s, &QSlider::valueChanged, this, [action](int v) { action(v); });
        box->addWidget(s);
    }
    static QFrame *bar(QBoxLayout *box, const char *role) {
        auto *f = new QFrame;
        f->setProperty("role", role);
        box->addWidget(f, 0, Qt::AlignLeft);
        return f;
    }

    void strategiesPage() {
        auto *box = page("Strategies", "12 strategies", "The same design value through each strategy. Resize the window to compare them.");
        slider(box, 8, 120, int(m_base), [this](int v) { m_base = v; refresh(); });
        for (const auto &s : STRATEGIES) {
            label(box, QString("%1: %2").arg(s.name, s.use));
            auto *b = bar(box, "bar");
            auto *value = label(box, {}, "mono");
            onChange([=] {
                const qreal px = ad->resolve(s.token, m_base);
                b->setFixedSize(qRound(px), ad->px("12asdp"));
                value->setText(QString("%1%2 = %3 px   (× %4)").arg(m_base).arg(s.token).arg(px, 0, 'f', 1).arg(px / m_base, 0, 'f', 3));
            });
        }
        label(box, "Variants", "h2");
        label(box, "h / w: height or width instead of the smallest side. a: aspect-ratio correction. i: ignores split screen. "
                   "Ph, Lw, Lh…: another axis in portrait or landscape.");
        tokens(box, demo->variants());
        box->addStretch();
    }
    void tokens(QBoxLayout *box, const QStringList &list) {
        for (const auto &expr : list) {
            auto *l = label(box, {}, "mono");
            onChange([=] { l->setText(QString("%1 = %2 px").arg(expr).arg(ad->dimen(expr, -1), 0, 'f', 2)); });
        }
    }

    void customPage() {
        auto *box = page("Custom", "Custom strategies", "The same JSON and formulas work on every AppDimens platform.");
        label(box, "JSON", "h2");
        auto *json = new QPlainTextEdit(demo->json());
        json->setLineWrapMode(QPlainTextEdit::NoWrap);
        box->addWidget(json);
        onChange([=] { json->setFixedHeight(ad->px("175asdp")); });
        auto *line = new QHBoxLayout;
        box->addLayout(line);
        QLabel *state = nullptr;
        auto *load = button(line, "Load JSON", [] {});
        state = label(line, "JSON loaded.");
        line->setStretch(1, 1);
        connect(load, &QPushButton::clicked, this, [=] {
            const QString error = demo->loadJson(json->toPlainText());   // all or nothing: on an error the old rule stays
            state->setText(error.isEmpty() ? "JSON loaded." : error);
        });
        label(box, "Text formula", "h2");
        auto *formula = new QLineEdit(demo->formula());
        connect(formula, &QLineEdit::textChanged, demo, &Showcase::setFormula);
        box->addWidget(formula);
        auto *formulaState = label(box);
        onChange([=] { formulaState->setText(demo->formulaError().isEmpty() ? "Formula accepted." : demo->formulaError()); });
        label(box, "Results", "h2");
        label(box, "brand comes from the JSON, product from a C++ function, formula from the field above; the others are the ready-made presets.");
        for (const auto &id : demo->customIds()) {
            auto *value = label(box, {}, "mono");
            auto *b = bar(box, "bar2");
            onChange([=] {
                const qreal px = demo->customDp(id, 64);
                value->setText(QString("%1: 64 → %2 px, text 14 → %3 px").arg(id).arg(px, 0, 'f', 1).arg(demo->customSp(id, 14), 0, 'f', 1));
                b->setFixedSize(qRound(px), ad->px("12asdp"));
            });
        }
        label(box, "Why this value?", "h2");
        auto *why = label(box, {}, "mono");
        onChange([=] { why->setText(demo->explain("brand")); });
        box->addStretch();
    }

    void resizePage() {
        auto *box = page("Resize", "Resize", "The largest size that fits, found by binary search. Change the width of the box.");
        slider(box, 60, 280, int(m_box), [this](int v) { m_box = v; refresh(); });
        static const QString text = "The largest text that fits";
        auto *fitText = new QLabel(text);
        fitText->setWordWrap(true);
        auto *grid = new Canvas([this](QPainter &p) {
            const qreal w = ad->asdp(m_box), c = demo->fitCell(12, w, ad->asdp(90)), gap = c * 0.06;
            const int cols = qMax(1, int(w / c));
            p.setPen(Qt::NoPen);
            p.setBrush(QColor("#15803d"));
            for (int i = 0; i < 12; i++)
                p.drawRoundedRect(QRectF((i % cols) * c + gap, (i / cols) * c + gap, c - 2 * gap, c - 2 * gap), c * 0.12, c * 0.12);
        });
        box->addWidget(fitText, 0, Qt::AlignLeft);
        box->addWidget(grid, 0, Qt::AlignLeft);
        auto *state = label(box, {}, "mono");
        onChange([=] {
            const int w = ad->px(QString::number(m_box) + "asdp"), h = ad->px("90asdp");
            const int px = int(demo->fitText(text, QFont(), w, h));
            fitText->setStyleSheet(QString("font-size: %1px; color: white; background: #1d4ed8;").arg(px));
            fitText->setFixedSize(w, h);
            grid->setFixedSize(w, h);
            grid->update();
            state->setText(QString("Box %1 × %2 px: text %3 px, 12 cells of %4 px").arg(w).arg(h).arg(px).arg(demo->fitCell(12, w, h), 0, 'f', 1));
        });
        box->addStretch();
    }

    void unitsPage() {
        auto *box = page("Units", "Physical units", "A 5 cm ruler and a 25 mm coin. They match a real ruler when the monitor reports its true size.");
        auto *ruler = new Canvas([this](QPainter &p) {
            p.fillRect(QRectF(0, 0, ad->cm(5), ad->mm(10)), QColor("#fdf2cc"));
            p.setPen(QColor("#1a1a1a"));
            for (int i = 0; i <= 50; i++)
                p.drawLine(QPointF(ad->mm(i), 0), QPointF(ad->mm(i), ad->mm(i % 10 == 0 ? 7 : i % 5 == 0 ? 5 : 3)));
            const qreal r = ad->radiusFromDiameter(ad->mm(25));
            p.setPen(Qt::NoPen);
            p.setBrush(QColor("#b5731a"));
            p.drawEllipse(QPointF(r, ad->mm(13) + r), r, r);
        });
        box->addWidget(ruler, 0, Qt::AlignLeft);
        onChange([=] { ruler->setFixedSize(int(ad->cm(5)) + 2, int(ad->mm(39)) + 1); ruler->update(); });
        tokens(box, demo->physical());
        box->addStretch();
    }

    void textPage() {
        auto *box = page("Text", "Text", "Text tokens follow the font scale of the application. em tokens do not.");
        slider(box, 80, 200, 100, [this](int v) { ad->setFontScale(v / 100.0); });
        for (const auto &expr : demo->texts()) {
            auto *l = label(box);
            ad->bindStyleSheet(l, QString("font-size: %1;").arg(expr));
            onChange([=] { l->setText(QString("%1: the quick brown fox (%2 px)").arg(expr).arg(ad->dimen(expr), 0, 'f', 1)); });
        }
        box->addStretch();
    }

    void windowPage() {
        auto *box = page("Window", "Window", "Size, orientation, density and device type.");
        auto *info = label(box, {}, "mono");
        onChange([=] {
            static const char *const modes[] = {"normal", "TV", "car", "watch", "desktop"};
            const ad_metrics *m = &ad->metrics();
            info->setText(QString("%1 × %2 px, %3\nsmallest side %4 · scale %5 · %6 dpi · font scale %7\ndevice: %8\n"
                                  "margin for this orientation: %9 px (16asdp portrait, 24asdp landscape)")
                              .arg(ad->width()).arg(ad->height()).arg(ad->landscape() ? "landscape" : "portrait").arg(ad->smallestWidth())
                              .arg(ad->density()).arg(ad->dpi(), 0, 'f', 0).arg(ad->fontScale()).arg(ad->uiMode() < 5 ? modes[ad->uiMode()] : "other")
                              .arg(ad_pick_orientation(m, ad->asdp(16), ad->asdp(24)), 0, 'f', 1) +
                          QString("\ncolumns: %1").arg(ad_pick_min_sw(m, 1, 600, 2)));
        });
        auto *line = new QHBoxLayout;
        box->addLayout(line);
        button(line, "Portrait", [this] { resize(400, 760); });
        button(line, "Landscape", [this] { resize(1000, 620); });
        line->addStretch();
        label(box, "Device type", "h2");
        label(box, "Custom strategies can have a rule per device, such as tvSafe and wearable.");
        line = new QHBoxLayout;
        box->addLayout(line);
        button(line, "Desktop", [this] { ad->setUiMode(AD_UI_DESK); });
        button(line, "TV", [this] { ad->setUiMode(AD_UI_TELEVISION); });
        button(line, "Watch", [this] { ad->setUiMode(AD_UI_WATCH); });
        button(line, "Car", [this] { ad->setUiMode(AD_UI_CAR); });
        line->addStretch();
        label(box, "Split screen", "h2");
        auto *split = new QCheckBox("Show the values of a split screen");
        box->addWidget(split);
        auto *splitInfo = label(box, {}, "mono");
        const auto update = [=] { splitInfo->setText(demo->splitScreen(split->isChecked())); };
        connect(split, &QCheckBox::toggled, this, update);
        onChange(update);
        box->addStretch();
    }
};

static int check(Window &w, const QString &shots) {
    QTextStream err(stderr), out(stdout);
    int failures = 0;
    const auto report = [&](const QStringList &bad) {
        for (const auto &b : bad) err << "FAILED at " << w.width() << " x " << w.height() << ": " << b << "\n";
        failures += int(bad.size());
    };
    if (!shots.isEmpty()) QDir().mkpath(shots);
    int screens = 0;
    for (const QSize size : {QSize(400, 760), QSize(1000, 620), QSize(1280, 900)}) {
        w.resize(size);
        for (int i = 0; i < w.count(); i++, screens++) {
            w.setCurrentIndex(i);
            for (int k = 0; k < 5; k++) QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
            report(w.demo->check());
            if (QSizeF(w.ad->width(), w.ad->height()) != QSizeF(w.size())) report({"the scope follows the window size"});
            if (w.ad->landscape() != (w.width() > w.height())) report({"the orientation follows the window"});
            if (!shots.isEmpty() && !w.grab().save(QString("%1/%2x%3-%4-%5.png").arg(shots).arg(size.width()).arg(size.height()).arg(i + 1).arg(w.tabText(i))))
                report({"saving the screen"});
        }
    }
    report(w.demo->checkControls());
    out << screens << " screens checked, " << failures << " failures\n";
    return failures ? 1 : 0;
}

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    Window w;
    w.setWindowTitle("AppDimens for Qt");
    w.resize(400, 760);
    w.show();
    const QStringList args = QCoreApplication::arguments();
    if (args.value(1) == "--check") return check(w, args.value(2));
    return app.exec();
}
