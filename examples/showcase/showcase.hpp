// What the Widgets and the QML versions of the example share: the list of strategies, the custom strategies
// (appdimens_custom.h) and the searches of the Resize page. The object is also what QML sees as `showcase`.
#pragma once

#include "appdimens/appdimens_qt.hpp"   // before appdimens_custom.h: it selects double precision
#include "appdimens/appdimens_custom.h"

#include <QFont>
#include <QObject>
#include <QStringList>
#include <QVariantList>

struct StrategyInfo { ad_strategy id; const char *token, *name, *use; };
extern const StrategyInfo STRATEGIES[AD_STRATEGY_COUNT];

class Showcase : public QObject {
    Q_OBJECT
    Q_PROPERTY(int revision READ revision NOTIFY changed)   // read it in a QML binding that calls the functions below
    Q_PROPERTY(QVariantList strategies READ strategies CONSTANT)
    Q_PROPERTY(QStringList variants READ variants CONSTANT)
    Q_PROPERTY(QStringList physical READ physical CONSTANT)
    Q_PROPERTY(QStringList texts READ texts CONSTANT)
    Q_PROPERTY(QStringList customIds READ customIds CONSTANT)
    Q_PROPERTY(QString json READ json CONSTANT)
    Q_PROPERTY(QString formula READ formula WRITE setFormula NOTIFY changed)
    Q_PROPERTY(QString formulaError READ formulaError NOTIFY changed)

public:
    explicit Showcase(AppDimens::Scope *scope, QObject *parent = nullptr);
    ~Showcase() override;

    int revision() const { return m_revision; }
    QVariantList strategies() const;
    QStringList variants() const;
    QStringList physical() const;
    QStringList texts() const;
    QStringList customIds() const;   // "formula" is the text formula being edited
    QString json() const;
    QString formula() const { return m_formula; }
    void setFormula(const QString &text);
    QString formulaError() const { return m_formulaError; }

    /// Registers the strategies of a JSON document. Returns the error, or an empty text. All or nothing.
    Q_INVOKABLE QString loadJson(const QString &json);
    Q_INVOKABLE qreal customDp(const QString &id, qreal value) const;
    Q_INVOKABLE qreal customSp(const QString &id, qreal value) const;
    /// One line that says which axis, reference, rules and limits produced the factor.
    Q_INVOKABLE QString explain(const QString &id) const;

    /// Largest text size (px), from 8assp to 72assp, whose wrapped text fits width × height.
    Q_INVOKABLE qreal fitText(const QString &text, const QFont &font, qreal width, qreal height) const;
    /// Largest square cell (px), from 8asdp to 120asdp, so that `count` cells fit width × height.
    Q_INVOKABLE qreal fitCell(int count, qreal width, qreal height) const;
    /// 16sdp and 16sdpi as they would be with the window in split screen.
    Q_INVOKABLE QString splitScreen(bool split) const;

    static bool textFits(const QString &text, QFont font, qreal px, qreal width, qreal height);
    static bool cellsFit(int count, qreal cell, qreal width, qreal height);

    /// The checks behind --check, for the current window size. Returns what is wrong.
    QStringList check() const;
    /// The checks of the controls: font scale, wrong JSON, wrong formula, device type.
    QStringList checkControls();

signals:
    void changed();

private:
    const adc_strategy *strategy(const QString &id) const;

    AppDimens::Scope *m_scope;
    int m_revision = 0;
    QString m_formula, m_formulaError;
};
