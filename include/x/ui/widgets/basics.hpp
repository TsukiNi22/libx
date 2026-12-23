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
##  @file basics.hpp

File Description:
##  Cards, labels and buttons with the look of the theme
\**************************************************************/

#ifndef X_UI_BASICS_H
    #define X_UI_BASICS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>      // _nodiscard
    #include "x/ui/theme/icons.hpp" // x::ui::Icon
    #include "x/design/Texts.hpp"   // x::design::Texts
    #include "x/design/tone.hpp"    // x::design::Tone
    #include <QAbstractItemView>    // QAbstractItemView
    #include <QPushButton>          // QPushButton
    #include <QVBoxLayout>          // QVBoxLayout
    #include <string_view>          // std::string_view
    #include <optional>             // std::optional
    #include <QVariant>             // QVariant
    #include <QString>              // QString
    #include <QWidget>              // QWidget
    #include <QFrame>               // QFrame
    #include <QLabel>               // QLabel

namespace x::ui { // namespace start

//----------------------------------------------------------------//
/* TYPEDEF */
using Tone = x::design::Tone; // intent of a text: its color

//----------------------------------------------------------------//
/* ENUM */
enum class ButtonKind {
    Normal,
    Primary,
    Danger,
    Ghost,
};

// What a label is: the style sheet gives its size and weight
enum class Role {
    Body,
    Title, // of a page
    Subtitle, // of a card, small capitals
    Muted, // wrapped
    Mono, // to copy: code, address, id
    Code, // the pairing code, large
};

//----------------------------------------------------------------//
/* PROTOTYPE */
/* text */
_nodiscard inline QString translate(const x::design::Texts& texts, std::string_view key) {return QString::fromStdString(texts.get(key));};

/* widgets */
_nodiscard QFrame* make_card(QWidget* parent = nullptr);
_nodiscard QFrame* make_panel(const QString& title, QVBoxLayout*& body, QWidget* parent = nullptr); // card with a title, `body` to fill
_nodiscard QWidget* make_page_head(const QString& title, const QString& text, QWidget* parent = nullptr);
_nodiscard QLabel* make_label(const QString& text, const x::ui::Role role = x::ui::Role::Body, QWidget* parent = nullptr); // selectable
_nodiscard QPushButton* make_button(const QString& text, const x::ui::ButtonKind kind = x::ui::ButtonKind::Normal, const std::optional<x::ui::Icon> icon = std::nullopt, QWidget* parent = nullptr);
_nodiscard QWidget* scrolled(QWidget* page); // page in a scroll area

/* style */
void set_style_property(QWidget* widget, const char* name, const QVariant& value); // styled again only when it changes
void set_tone(QWidget* widget, const x::ui::Tone tone);
void decorate_view(QAbstractItemView* view); // rows of a table or a tree: selection bar, height, hover

} // namespace end

#endif /* X_UI_BASICS_H */
