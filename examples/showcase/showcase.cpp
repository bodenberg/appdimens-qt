#define ADC_IMPLEMENTATION
#include "showcase.hpp"

#include <QFontMetricsF>
#include <QVariantMap>
#include <cmath>

const StrategyInfo STRATEGIES[AD_STRATEGY_COUNT] = {
    {AD_SCALED, "sdp", "scaled", "in proportion to the smallest side"},
    {AD_AUTO, "asdp", "auto", "in proportion up to 480, then calmer"},
    {AD_PERCENT, "psdp", "percent", "a share of the screen"},
    {AD_POWER, "pwsdp", "power", "softened growth"},
    {AD_FLUID, "fsdp", "fluid", "between a smallest and a largest size"},
    {AD_INTERPOLATED, "isdp", "interpolated", "halfway between fixed and scaled"},
    {AD_LOGARITHMIC, "logsdp", "logarithmic", "slows down on large screens"},
    {AD_DIAGONAL, "dgsdp", "diagonal", "follows the diagonal"},
    {AD_PERIMETER, "prsdp", "perimeter", "follows width + height"},
    {AD_FIT, "ftsdp", "fit", "whole design visible (game HUD)"},
    {AD_FILL, "flsdp", "fill", "design covers the screen"},
    {AD_DENSITY, "dsdp", "density", "follows the pixel density"},
};

// The same document works on every AppDimens platform.
static const char *BRAND_JSON = R"({ "version": 1, "strategies": [
  { "id": "brand", "extends": "power",
    "reference": { "width": 360, "height": 640 },
    "curve": { "type": "power", "exponent": 0.8 },
    "clamp": { "min": 0.85, "max": 1.6 },
    "fontScale": { "max": 1.3 },
    "rules": [ { "name": "wide",
      "when": { "width": { "min": 840 } },
      "set": { "multiplier": 0.9 } } ] }
] })";

// A rule written in C++: grows with the width, between 0.85 and 1.8.
static double productFactor(const adc_screen *s, void *) { return qBound(0.85, s->width / 360.0, 1.8); }

Showcase::Showcase(AppDimens::Scope *scope, QObject *parent) : QObject(parent), m_scope(scope) {
    adc_register(adc_custom_factor("product", productFactor, nullptr));
    loadJson(json());
    setFormula(QStringLiteral("base * clamp(pow(sw / 360, 0.6), 0.9, 1.5)"));
    connect(scope, &AppDimens::Scope::changed, this, [this] { ++m_revision; emit changed(); });
}
Showcase::~Showcase() { adc_reset(); }

QVariantList Showcase::strategies() const {
    QVariantList l;
    for (const auto &s : STRATEGIES)
        l << QVariantMap{{"token", QString(s.token)}, {"name", QString(s.name)}, {"use", QString(s.use)}};
    return l;
}
QStringList Showcase::variants() const {
    return {"16sdp", "16hdp", "16wdp", "16sdpa", "16sdpi", "16sdpia", "16sdpPh", "16sdpLw", "16hdpLw", "16wdpLh"};
}
QStringList Showcase::physical() const { return {"10mm", "1cm", "1inch", "50spaceW", "50spaceH", "50spaceSw"}; }
QStringList Showcase::texts() const { return {"14ssp", "14sem", "14assp", "14logssp", "14fssp"}; }
QStringList Showcase::customIds() const {
    return {"brand", "product", "formula", "tabletFriendly", "compactFirst", "tvSafe", "wearable", "gameHud", "readableText"};
}
QString Showcase::json() const { return QString::fromUtf8(BRAND_JSON); }

QString Showcase::loadJson(const QString &json) {
    char err[200] = "";
    if (!adc_load_json(json.toUtf8().constData(), err, sizeof err)) return QString::fromUtf8(err);   // the old rules stay
    ++m_revision;
    emit changed();
    return {};
}
void Showcase::setFormula(const QString &text) {
    if (text == m_formula) return;
    char err[200] = "";
    m_formula = text;
    m_formulaError = adc_formula(text.toUtf8().constData(), err, sizeof err) ? QString() : QString::fromUtf8(err);
    ++m_revision;
    emit changed();
}
const adc_strategy *Showcase::strategy(const QString &id) const {
    if (id == QLatin1String("formula")) return adc_formula(m_formula.toUtf8().constData(), nullptr, 0);   // cached per text
    return adc_get(id.toUtf8().constData());
}
qreal Showcase::customDp(const QString &id, qreal v) const {
    const auto *s = strategy(id);
    return s ? qreal(adc_dp(s, &m_scope->metrics(), float(v))) : 0;
}
qreal Showcase::customSp(const QString &id, qreal v) const {
    const auto *s = strategy(id);
    return s ? qreal(adc_sp(s, &m_scope->metrics(), float(v))) : 0;
}
QString Showcase::explain(const QString &id) const {
    const auto *s = strategy(id);
    if (!s) return {};
    char line[512];
    const adc_screen screen = adc_screen_from_metrics(&m_scope->metrics());
    return QString::fromUtf8(adc_explain(s, &screen, line, sizeof line));
}

bool Showcase::textFits(const QString &text, QFont font, qreal px, qreal width, qreal height) {
    font.setPixelSize(qMax(1, int(px)));
    const QRectF r = QFontMetricsF(font).boundingRect(QRectF(0, 0, width, 1e6), Qt::TextWordWrap, text);
    return r.width() <= width && r.height() <= height;
}
bool Showcase::cellsFit(int count, qreal cell, qreal width, qreal height) {
    const int cols = cell > 0 ? int(width / cell) : 0;
    return cols > 0 && ((count + cols - 1) / cols) * cell <= height;
}
qreal Showcase::fitText(const QString &text, const QFont &font, qreal width, qreal height) const {
    struct Box { QString text; QFont font; qreal w, h; } box{text, font, width, height};
    const auto fits = [](ad_real px, void *user) -> int {
        const auto *b = static_cast<const Box *>(user);
        return textFits(b->text, b->font, px, b->w, b->h);
    };
    return ad_resize_fit(m_scope->assp(8), m_scope->assp(72), m_scope->asdp(1), fits, &box);
}
qreal Showcase::fitCell(int count, qreal width, qreal height) const {
    struct Box { int count; qreal w, h; } box{count, width, height};
    const auto fits = [](ad_real cell, void *user) -> int {
        const auto *b = static_cast<const Box *>(user);
        return cellsFit(b->count, cell, b->w, b->h);
    };
    return ad_resize_fit(m_scope->asdp(8), m_scope->asdp(120), m_scope->asdp(1), fits, &box);
}
QString Showcase::splitScreen(bool split) const {
    // The scope knows split screen by itself on Android and iOS; here the same snapshot is rebuilt by hand.
    ad_input in = m_scope->metrics().in;
    in.multi_window = split;
    ad_metrics m;
    ad_metrics_init(&m, &in);
    return QStringLiteral("%1: 16sdp = %2 px, 16sdpi = %3 px")
        .arg(split ? "Split screen" : "Whole screen").arg(ad_sdp(&m, 16), 0, 'f', 1).arg(ad_sdp_i(&m, 16), 0, 'f', 1);
}

QStringList Showcase::check() const {
    QStringList bad;
    const auto expect = [&bad](bool ok, const QString &what) { if (!ok) bad << what; };
    for (const auto &list : {variants(), physical(), texts()})
        for (const auto &expr : list) expect(m_scope->dimen(expr, -1) > 0, expr);
    for (const auto &id : customIds()) expect(customDp(id, 64) > 0 && customSp(id, 14) > 0, id);
    expect(m_formulaError.isEmpty(), "the formula is valid");
    expect(!explain("brand").isEmpty(), "explain");
    const QString text = "The largest text that fits";
    const qreal w = m_scope->asdp(260), h = m_scope->asdp(90), px = fitText(text, QFont(), w, h), cell = fitCell(12, w, h);
    expect(textFits(text, QFont(), px, w, h), "the text fits");
    expect(px >= m_scope->assp(72) || !textFits(text, QFont(), px + 2 * m_scope->asdp(1), w, h), "the text is the largest that fits");
    expect(cellsFit(12, cell, w, h), "the cells fit");
    return bad;
}
QStringList Showcase::checkControls() {
    QStringList bad;
    const auto expect = [&bad](bool ok, const QString &what) { if (!ok) bad << what; };
    const qreal ssp = m_scope->dimen("14ssp"), sem = m_scope->dimen("14sem"), brand = customDp("brand", 64), tv = customDp("tvSafe", 64);
    m_scope->setFontScale(1.5);
    expect(std::abs(m_scope->dimen("14ssp") - 1.5 * ssp) < 0.01, "ssp follows the font scale");
    expect(std::abs(m_scope->dimen("14sem") - sem) < 0.01, "sem ignores the font scale");
    m_scope->setFontScale(1);
    expect(!loadJson(R"({ "strategies": [ { "id": "brand", "axis": "depth" } ] })").isEmpty(), "a wrong JSON is refused");
    expect(qFuzzyCompare(customDp("brand", 64), brand), "the old rule stays after a wrong JSON");
    const QString good = m_formula;
    setFormula("base * (");
    expect(!m_formulaError.isEmpty(), "a wrong formula shows its error");
    setFormula(good);
    expect(m_formulaError.isEmpty(), "the right formula is accepted again");
    const int mode = m_scope->uiMode();
    m_scope->setUiMode(AD_UI_TELEVISION);
    expect(!qFuzzyCompare(customDp("tvSafe", 64), tv), "tvSafe reacts to the device type");
    m_scope->setUiMode(mode);
    expect(splitScreen(true) != splitScreen(false), "split screen changes 16sdpi");
    return bad;
}
