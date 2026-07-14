#pragma once

#include <QtWidgets/QWidget>
#include <QString>

QT_BEGIN_NAMESPACE
class QKeyEvent;
class QPushButton;
namespace Ui { class WidgetClass; }
QT_END_NAMESPACE

class Widget : public QWidget
{
    Q_OBJECT

public:
    explicit Widget(QWidget* parent = nullptr);
    ~Widget() override;

protected:
    void keyPressEvent(QKeyEvent* event) override;

private slots:
    void handleButtonClick();

private:
    void appendDigit(const QString& digit);
    void appendDecimalPoint();
    void appendOperator(QChar operation);
    void appendParenthesis(QChar parenthesis);
    void clearExpression();
    void deleteLastCharacter();
    void evaluateExpression();
    void updateDisplay();

    bool currentNumberContainsDecimal() const;
    int unmatchedLeftParentheses() const;
    static bool isOperator(QChar character);

    Ui::WidgetClass* ui;
    QString expression;
    bool replaceOnNextInput = false;
};
