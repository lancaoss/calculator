#include "Widget.h"

#include "ui_Widget.h"

#include <QKeyEvent>
#include <QPushButton>
#include <QtGlobal>

#include <stdexcept>

namespace {

class ExpressionParser
{
public:
    explicit ExpressionParser(const QString& source)
        : m_source(source)
    {
    }

    double parse()
    {
        const double result = parseExpression();
        skipWhitespace();
        if (m_position != m_source.size()) {
            throw std::runtime_error("Unexpected character");
        }
        return result;
    }

private:
    double parseExpression()
    {
        double value = parseTerm();

        while (true) {
            skipWhitespace();
            if (match('+')) {
                value += parseTerm();
            } else if (match('-')) {
                value -= parseTerm();
            } else {
                return value;
            }
        }
    }

    double parseTerm()
    {
        double value = parseFactor();

        while (true) {
            skipWhitespace();
            if (match('*')) {
                value *= parseFactor();
            } else if (match('/')) {
                const double divisor = parseFactor();
                if (divisor == 0.0) {
                    throw std::runtime_error("Division by zero");
                }
                value /= divisor;
            } else {
                return value;
            }
        }
    }

    double parseFactor()
    {
        skipWhitespace();
        if (match('+')) {
            return parseFactor();
        }
        if (match('-')) {
            return -parseFactor();
        }
        if (match('(')) {
            const double value = parseExpression();
            skipWhitespace();
            if (!match(')')) {
                throw std::runtime_error("Missing closing parenthesis");
            }
            return value;
        }
        return parseNumber();
    }

    double parseNumber()
    {
        skipWhitespace();
        const int start = m_position;
        bool hasDigit = false;

        while (m_position < m_source.size() && m_source.at(m_position).isDigit()) {
            hasDigit = true;
            ++m_position;
        }

        if (m_position < m_source.size() && m_source.at(m_position) == '.') {
            ++m_position;
            while (m_position < m_source.size() && m_source.at(m_position).isDigit()) {
                hasDigit = true;
                ++m_position;
            }
        }

        if (!hasDigit) {
            throw std::runtime_error("Expected number");
        }

        bool converted = false;
        const double value = m_source.mid(start, m_position - start).toDouble(&converted);
        if (!converted) {
            throw std::runtime_error("Invalid number");
        }
        return value;
    }

    void skipWhitespace()
    {
        while (m_position < m_source.size() && m_source.at(m_position).isSpace()) {
            ++m_position;
        }
    }

    bool match(QChar character)
    {
        if (m_position < m_source.size() && m_source.at(m_position) == character) {
            ++m_position;
            return true;
        }
        return false;
    }

    const QString& m_source;
    int m_position = 0;
};

} // namespace

Widget::Widget(QWidget* parent)
    : QWidget(parent)
    , ui(new Ui::WidgetClass)
{
    ui->setupUi(this);
    setWindowTitle(QStringLiteral("calculator"));
    setFixedSize(356, 500);
    setFocusPolicy(Qt::StrongFocus);

    ui->mainLineEdit->setReadOnly(true);
    ui->mainLineEdit->setFocusPolicy(Qt::NoFocus);
    ui->clearButton->setProperty("kind", "clear");
    ui->delButton->setProperty("kind", "utility");
    ui->equalButton->setProperty("kind", "primary");

    const QList<QPushButton*> buttons = findChildren<QPushButton*>();
    for (QPushButton* button : buttons) {
        if (button != ui->clearButton && button != ui->delButton && button != ui->equalButton
            && !button->text().at(0).isDigit()) {
            button->setProperty("kind", "operator");
        }
        connect(button, &QPushButton::clicked, this, &Widget::handleButtonClick);
    }

    setStyleSheet(QStringLiteral(R"(
        QWidget#WidgetClass {
            background: qlineargradient(x1: 0, y1: 0, x2: 1, y2: 1,
                stop: 0 #101827, stop: 1 #1f2a44);
        }
        QFrame#displayFrame {
            background: #0b1220;
            border: 1px solid #334155;
            border-radius: 20px;
        }
        QLineEdit#mainLineEdit {
            background: transparent;
            border: none;
            color: #f8fafc;
            font: 700 29px "Microsoft YaHei UI";
            padding: 7px 12px;
        }
        QLabel#captionLabel {
            color: #94a3b8;
            font: 600 11px "Microsoft YaHei UI";
            letter-spacing: 1px;
        }
        QPushButton {
            background: #f8fafc;
            border: none;
            border-radius: 15px;
            color: #172033;
            font: 700 18px "Microsoft YaHei UI";
            min-height: 54px;
        }
        QPushButton:hover { background: #e2e8f0; }
        QPushButton:pressed { background: #cbd5e1; padding-top: 2px; }
        QPushButton[kind="operator"] { background: #dbeafe; color: #1d4ed8; }
        QPushButton[kind="operator"]:hover { background: #bfdbfe; }
        QPushButton[kind="utility"] { background: #334155; color: #e2e8f0; }
        QPushButton[kind="utility"]:hover { background: #475569; }
        QPushButton[kind="clear"] { background: #fee2e2; color: #dc2626; }
        QPushButton[kind="clear"]:hover { background: #fecaca; }
        QPushButton[kind="primary"] { background: #4f46e5; color: white; }
        QPushButton[kind="primary"]:hover { background: #4338ca; }
        QPushButton[kind="primary"]:pressed { background: #3730a3; }
    )"));

    updateDisplay();
}

Widget::~Widget()
{
    delete ui;
}

bool Widget::isOperator(QChar character)
{
    return character == '+' || character == '-' || character == '*' || character == '/';
}

bool Widget::currentNumberContainsDecimal() const
{
    for (int i = expression.size() - 1; i >= 0; --i) {
        const QChar character = expression.at(i);
        if (character == '.') {
            return true;
        }
        if (isOperator(character) || character == '(' || character == ')') {
            return false;
        }
    }
    return false;
}

int Widget::unmatchedLeftParentheses() const
{
    int count = 0;
    for (QChar character : expression) {
        if (character == '(') {
            ++count;
        } else if (character == ')') {
            --count;
        }
    }
    return count;
}

void Widget::updateDisplay()
{
    ui->mainLineEdit->setText(expression.isEmpty() ? QStringLiteral("0") : expression);
    ui->mainLineEdit->setCursorPosition(ui->mainLineEdit->text().size());
}

void Widget::appendDigit(const QString& digit)
{
    if (replaceOnNextInput || expression == QStringLiteral("Error")) {
        expression.clear();
        replaceOnNextInput = false;
    }

    if (expression == QStringLiteral("0")) {
        expression = digit;
    } else if (!expression.isEmpty() && expression.endsWith('0')) {
        const int previous = expression.size() - 2;
        if (previous < 0 || isOperator(expression.at(previous)) || expression.at(previous) == '(') {
            expression.chop(1);
            expression += digit;
        } else {
            expression += digit;
        }
    } else {
        expression += digit;
    }
    updateDisplay();
}

void Widget::appendDecimalPoint()
{
    if (replaceOnNextInput || expression == QStringLiteral("Error")) {
        expression.clear();
        replaceOnNextInput = false;
    }

    if (expression.isEmpty() || isOperator(expression.back()) || expression.endsWith('(')) {
        expression += QStringLiteral("0.");
    } else if (!expression.endsWith(')') && !currentNumberContainsDecimal()) {
        expression += '.';
    }
    updateDisplay();
}

void Widget::appendOperator(QChar operation)
{
    if (expression == QStringLiteral("Error")) {
        return;
    }

    if (expression.isEmpty()) {
        if (operation == '-') {
            expression = operation;
        }
    } else {
        const QChar last = expression.back();
        if (last.isDigit() || last == '.' || last == ')') {
            expression += operation;
        } else if (isOperator(last)) {
            if (operation == '-' && last != '-') {
                expression += operation;
            } else {
                expression.chop(1);
                expression += operation;
            }
        } else if (last == '(' && operation == '-') {
            expression += operation;
        }
    }

    replaceOnNextInput = false;
    updateDisplay();
}

void Widget::appendParenthesis(QChar parenthesis)
{
    if (replaceOnNextInput || expression == QStringLiteral("Error")) {
        expression.clear();
        replaceOnNextInput = false;
    }

    if (parenthesis == '(') {
        if (expression.isEmpty() || isOperator(expression.back()) || expression.endsWith('(')) {
            expression += parenthesis;
        } else {
            expression += QStringLiteral("*(");
        }
    } else if (unmatchedLeftParentheses() > 0
        && !expression.isEmpty()
        && (expression.back().isDigit() || expression.endsWith(')'))) {
        expression += parenthesis;
    }
    updateDisplay();
}

void Widget::clearExpression()
{
    expression.clear();
    replaceOnNextInput = false;
    updateDisplay();
}

void Widget::deleteLastCharacter()
{
    if (expression == QStringLiteral("Error")) {
        clearExpression();
        return;
    }
    if (!expression.isEmpty()) {
        expression.chop(1);
    }
    replaceOnNextInput = false;
    updateDisplay();
}

void Widget::evaluateExpression()
{
    if (expression.isEmpty() || expression == QStringLiteral("Error")) {
        return;
    }

    try {
        const double result = ExpressionParser(expression).parse();
        if (!qIsFinite(result)) {
            throw std::runtime_error("Non-finite result");
        }
        expression = QString::number(qFuzzyIsNull(result) ? 0.0 : result, 'g', 15);
        replaceOnNextInput = true;
    } catch (const std::exception&) {
        expression = QStringLiteral("Error");
        replaceOnNextInput = true;
    }
    updateDisplay();
}

void Widget::handleButtonClick()
{
    const auto* button = qobject_cast<QPushButton*>(sender());
    if (!button) {
        return;
    }

    if (button == ui->clearButton) {
        clearExpression();
    } else if (button == ui->delButton) {
        deleteLastCharacter();
    } else if (button == ui->equalButton) {
        evaluateExpression();
    } else if (button == ui->decimalButton) {
        appendDecimalPoint();
    } else if (button == ui->leftButton) {
        appendParenthesis('(');
    } else if (button == ui->rightButton) {
        appendParenthesis(')');
    } else if (button == ui->addButton) {
        appendOperator('+');
    } else if (button == ui->subButton) {
        appendOperator('-');
    } else if (button == ui->mulButton) {
        appendOperator('*');
    } else if (button == ui->divButton) {
        appendOperator('/');
    } else if (button->text().size() == 1 && button->text().at(0).isDigit()) {
        appendDigit(button->text());
    }

    setFocus();
}

void Widget::keyPressEvent(QKeyEvent* event)
{
    const QString key = event->text();
    if (key.size() == 1 && key.at(0).isDigit()) {
        appendDigit(key);
    } else if (key == QStringLiteral(".")) {
        appendDecimalPoint();
    } else if (key == QStringLiteral("+") || key == QStringLiteral("-")
        || key == QStringLiteral("*") || key == QStringLiteral("/")) {
        appendOperator(key.at(0));
    } else if (key == QStringLiteral("(" ) || key == QStringLiteral(")")) {
        appendParenthesis(key.at(0));
    } else if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter || event->key() == Qt::Key_Equal) {
        evaluateExpression();
    } else if (event->key() == Qt::Key_Backspace) {
        deleteLastCharacter();
    } else if (event->key() == Qt::Key_Delete || event->key() == Qt::Key_Escape) {
        clearExpression();
    } else {
        QWidget::keyPressEvent(event);
        return;
    }
    event->accept();
}
