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
##  @file basics.cpp

File Description:
##  Cards, labels, buttons and rows shared by the windows
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/ui/widgets/basics.hpp"
#include "x/ui/theme/Theme.hpp"
#include <QStyledItemDelegate>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QScrollArea>
#include <QTableView>
#include <functional>
#include <QPainter>
#include <QStyle>

namespace {

// Rows of the tables and trees: no focus frame on one cell, a bar of the accent at the start of the selected row
class RowDelegate final: public QStyledItemDelegate {
    public:
        // ------------ Function ---------- //
        void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override
        {
            QStyleOptionViewItem item = option;

            item.state &= ~QStyle::State_HasFocus;
            QStyledItemDelegate::paint(painter, item, index);
            if ((option.state & QStyle::State_Selected) && index.column() == 0)
                painter->fillRect(QRect(option.rect.left(), option.rect.top(), 3, option.rect.height()), x::ui::Theme::color(x::design::Color::Accent));
        };

        QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override {return QStyledItemDelegate::sizeHint(option, index) + QSize(24, 8);}; // + the padding of the style sheet

        // ---------- Constructor --------- //
        explicit RowDelegate(QObject* parent): QStyledItemDelegate(parent) { /* Nothing */ };
};

x::design::Color ink_of(const x::ui::ButtonKind kind)
{
    switch (kind) {
        case x::ui::ButtonKind::Primary: return x::design::Color::AccentText;
        case x::ui::ButtonKind::Danger:  return x::design::Color::Danger;
        case x::ui::ButtonKind::Ghost:   return x::design::Color::Muted;
        default:                         return x::design::Color::Text;
    }
}

const char* kind_name(const x::ui::ButtonKind kind)
{
    switch (kind) {
        case x::ui::ButtonKind::Primary: return "primary";
        case x::ui::ButtonKind::Danger:  return "danger";
        case x::ui::ButtonKind::Ghost:   return "ghost";
        default:                         return "normal";
    }
}

const char* tone_name(const x::ui::Tone tone)
{
    switch (tone) {
        case x::ui::Tone::Muted:  return "muted";
        case x::ui::Tone::Accent: return "accent";
        case x::ui::Tone::Info:   return "info";
        case x::ui::Tone::Ok:     return "ok";
        case x::ui::Tone::Warn:   return "warn";
        case x::ui::Tone::Danger: return "danger";
        default:                  return "normal";
    }
}

} // namespace

QFrame* x::ui::make_card(QWidget* parent)
{
    QFrame* card = new QFrame(parent);

    card->setObjectName("card");
    return card;
}

QFrame* x::ui::make_panel(const QString& title, QVBoxLayout*& body, QWidget* parent)
{
    QFrame* panel = x::ui::make_card(parent);
    QVBoxLayout* layout = new QVBoxLayout(panel);
    QFrame* head = new QFrame(panel);
    QHBoxLayout* headLayout = new QHBoxLayout(head);

    layout->setContentsMargins(1, 1, 1, 1);
    layout->setSpacing(0);
    head->setObjectName("cardHead");
    headLayout->setContentsMargins(x::design::metric::pad, 0, x::design::metric::pad, 0);
    headLayout->addWidget(x::ui::make_label(title, x::ui::Role::Subtitle, head));
    headLayout->addStretch();
    layout->addWidget(head);

    body = new QVBoxLayout();
    body->setContentsMargins(x::design::metric::pad, x::design::metric::pad, x::design::metric::pad, x::design::metric::pad);
    body->setSpacing(x::design::metric::gap_s);
    layout->addLayout(body);
    panel->setAccessibleName(title);
    return panel;
}

QWidget* x::ui::make_page_head(const QString& title, const QString& text, QWidget* parent)
{
    QWidget* head = new QWidget(parent);
    QVBoxLayout* layout = new QVBoxLayout(head);

    head->setObjectName("pageHead");
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(2);
    layout->addWidget(x::ui::make_label(title, x::ui::Role::Title, head));
    if (!text.isEmpty()) layout->addWidget(x::ui::make_label(text, x::ui::Role::Muted, head));
    return head;
}

QLabel* x::ui::make_label(const QString& text, const x::ui::Role role, QWidget* parent)
{
    QLabel* label = new QLabel(role == x::ui::Role::Subtitle ? text.toUpper() : text, parent);
    Qt::TextInteractionFlags flags = Qt::TextSelectableByMouse;

    switch (role) {
        case x::ui::Role::Title:    label->setObjectName("title");    break;
        case x::ui::Role::Subtitle: label->setObjectName("subtitle"); break;
        case x::ui::Role::Muted:
            label->setObjectName("muted");
            label->setWordWrap(true);
            break;
        case x::ui::Role::Mono:
        case x::ui::Role::Code:
            // What is there to be copied is also selected with the keyboard
            label->setObjectName(role == x::ui::Role::Code ? "code" : "mono");
            flags |= Qt::TextSelectableByKeyboard;
            break;
        default: break;
    }
    // A screen reader reads the text as written, not the capitals
    if (role == x::ui::Role::Subtitle) label->setAccessibleName(text);
    label->setTextFormat(Qt::PlainText);
    label->setTextInteractionFlags(flags);
    return label;
}

QPushButton* x::ui::make_button(const QString& text, const x::ui::ButtonKind kind, const std::optional<x::ui::Icon> icon, QWidget* parent)
{
    QPushButton* button = new QPushButton(text, parent);

    button->setProperty("kind", kind_name(kind));
    button->setCursor(Qt::PointingHandCursor);
    button->setAutoDefault(false);
    if (icon) {
        const std::function<void(void)> paint = [button, kind, shape = *icon](void) {button->setIcon(x::ui::make_icon(shape, x::ui::Theme::color(ink_of(kind))));};
        paint();
        x::ui::Theme::onChange(button, paint);
    }
    return button;
}

QWidget* x::ui::scrolled(QWidget* page)
{
    QScrollArea* area = new QScrollArea();

    area->setWidget(page);
    area->setWidgetResizable(true);
    area->setFrameShape(QFrame::NoFrame);
    area->setFocusPolicy(Qt::NoFocus);
    return area;
}

void x::ui::set_style_property(QWidget* widget, const char* name, const QVariant& value)
{
    if (widget->property(name) == value) return;
    widget->setProperty(name, value);
    widget->style()->unpolish(widget);
    widget->style()->polish(widget);
    widget->update();
}

void x::ui::set_tone(QWidget* widget, const x::ui::Tone tone) // xstyle: ignore CPP-SINGLE-STATEMENT (tone_name is private to this file)
{
    x::ui::set_style_property(widget, "tone", tone_name(tone));
}

void x::ui::decorate_view(QAbstractItemView* view)
{
    view->setItemDelegate(new RowDelegate(view));
    view->setFocusPolicy(Qt::StrongFocus);
    view->setMouseTracking(true); // hover of the rows
    if (QTableView* table = qobject_cast<QTableView*>(view)) { // room for the buttons and check boxes of the cells
        table->verticalHeader()->setMinimumSectionSize(40);
        table->verticalHeader()->setDefaultSectionSize(40);
    }
}
