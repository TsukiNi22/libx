/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 23/12/2026 by @author Tsukini

File Name:
##  @file probe.cpp

File Description:
##  Text and name of a widget
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/testkit/ui/probe.hpp"
#include <QTextDocumentFragment>
#include <QAbstractSpinBox>
#include <QAbstractButton>
#include <QPlainTextEdit>
#include <QTabWidget>
#include <QGroupBox>
#include <QLineEdit>
#include <QComboBox>
#include <QTextEdit>
#include <QLabel>

// Without the mnemonics: "&Save" is shown "Save", "&&" is "&"
static QString unmarked(const QString& text)
{
    QString shown;

    for (qsizetype i = 0; i < text.size(); ++i) {
        if (text[i] == QLatin1Char('&') && ++i == text.size()) break;
        shown += text[i];
    }
    return shown;
}

static QString shown_text(const QWidget& widget)
{
    if (const QAbstractButton* button = qobject_cast<const QAbstractButton*>(&widget)) return unmarked(button->text());
    if (const QLabel* label = qobject_cast<const QLabel*>(&widget)) {
        const bool rich = label->textFormat() == Qt::RichText || (label->textFormat() == Qt::AutoText && Qt::mightBeRichText(label->text()));
        return rich ? QTextDocumentFragment::fromHtml(label->text()).toPlainText() : label->text();
    }
    if (const QLineEdit* line = qobject_cast<const QLineEdit*>(&widget)) return line->displayText();
    if (const QComboBox* combo = qobject_cast<const QComboBox*>(&widget)) return combo->currentText();
    if (const QAbstractSpinBox* spin = qobject_cast<const QAbstractSpinBox*>(&widget)) return spin->text();
    if (const QPlainTextEdit* plain = qobject_cast<const QPlainTextEdit*>(&widget)) return plain->toPlainText();
    if (const QTextEdit* rich = qobject_cast<const QTextEdit*>(&widget)) return rich->toPlainText();
    if (const QGroupBox* group = qobject_cast<const QGroupBox*>(&widget)) return unmarked(group->title());
    if (const QTabWidget* tabs = qobject_cast<const QTabWidget*>(&widget)) return unmarked(tabs->tabText(tabs->currentIndex()));
    return widget.isWindow() ? widget.windowTitle() : QString();
}

std::string x::testkit::probe::text_of(const QWidget& widget) // xstyle: ignore CPP-SINGLE-STATEMENT (shown_text is private to this file)
{
    return shown_text(widget).toStdString();
}

std::string x::testkit::probe::name_of(const QWidget& widget)
{
    if (!widget.objectName().isEmpty()) return widget.objectName().toStdString();
    if (!widget.accessibleName().isEmpty()) return widget.accessibleName().toStdString();

    const std::string text = x::testkit::probe::text_of(widget);
    return text.empty() ? widget.metaObject()->className() : text;
}
