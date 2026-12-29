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
##  @file controls.cpp

File Description:
##  Segmented choice and the switches of the theme and of the language
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/ui/widgets/controls.hpp"
#include "x/ui/theme/Theme.hpp"
#include <QToolButton>
#include <QHBoxLayout>
#include <QFrame>

QWidget* x::ui::make_segmented(const x::ui::Choices& choices, const QString& current, std::function<void(const QString& id)> chosen, QWidget* parent)
{
    QFrame* row = new QFrame(parent);
    QHBoxLayout* layout = new QHBoxLayout(row);

    row->setObjectName("segmented");
    layout->setContentsMargins(1, 1, 1, 1);
    layout->setSpacing(1);
    for (const auto &[id, label]: choices) {
        QToolButton* button = new QToolButton(row);
        button->setText(label);
        button->setObjectName(id);
        button->setCheckable(true);
        button->setAutoExclusive(true);
        button->setChecked(id == current);
        button->setFocusPolicy(Qt::TabFocus);
        button->setCursor(Qt::PointingHandCursor);
        button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        (void)QObject::connect(button, &QToolButton::clicked, row, [chosen, id](void) {if (chosen) chosen(id);});
        layout->addWidget(button);
    }
    return row;
}

QWidget* x::ui::make_theme_switch(const x::design::Texts& texts, std::function<void(x::design::Mode)> saved, QWidget* parent)
{
    const x::ui::Choices choices = {
        {"system", x::ui::translate(texts, "theme.auto")},
        {"light", x::ui::translate(texts, "theme.light")},
        {"dark", x::ui::translate(texts, "theme.dark")},
    };
    const std::string_view current = x::design::mode_name(x::ui::Theme::mode());
    QWidget* row = x::ui::make_segmented(choices, QString::fromUtf8(current.data(), static_cast<qsizetype>(current.size())), [saved](const QString& id) {
        const x::design::Mode mode = x::design::parse_mode(id.toStdString());

        x::ui::Theme::setMode(mode);
        if (saved) saved(mode);
    }, parent);

    row->setAccessibleName(x::ui::translate(texts, "theme.label"));
    row->setToolTip(x::ui::translate(texts, "theme.tooltip"));
    return row;
}

QWidget* x::ui::make_language_switch(const x::design::Texts& texts, std::function<void(x::design::Language)> saved, QWidget* parent)
{
    const x::ui::Choices choices = {{"en", "EN"}, {"fr", "FR"}};
    const std::string_view current = x::design::language_code(texts.language());
    QWidget* row = x::ui::make_segmented(choices, QString::fromUtf8(current.data(), static_cast<qsizetype>(current.size())), [saved](const QString& id) {
        const x::design::Language language = x::design::parse_language(id.toStdString());

        x::ui::Theme::setLanguage(language);
        if (saved) saved(language);
    }, parent);

    row->setAccessibleName(x::ui::translate(texts, "language.label"));
    return row;
}
