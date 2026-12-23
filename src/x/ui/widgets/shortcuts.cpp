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
##  @file shortcuts.cpp

File Description:
##  The dialog listing the keyboard shortcuts
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/ui/widgets/keyboard.hpp"
#include "x/ui/widgets/basics.hpp"
#include <QDialogButtonBox>
#include <QHeaderView>
#include <QPushButton>
#include <QTreeWidget>
#include <QVBoxLayout>

QDialog* x::ui::make_shortcuts_dialog(const x::design::Texts& texts, const std::vector<x::design::Shortcut>& shortcuts, QWidget* parent)
{
    QDialog* dialog = new QDialog(parent);
    QVBoxLayout* layout = new QVBoxLayout(dialog);
    QTreeWidget* list = new QTreeWidget(dialog);
    QDialogButtonBox* buttons = new QDialogButtonBox(dialog);
    QPushButton* close = buttons->addButton(x::ui::translate(texts, "action.close"), QDialogButtonBox::RejectRole);

    dialog->setObjectName("shortcuts");
    dialog->setWindowTitle(x::ui::translate(texts, "shortcut.title"));
    close->setObjectName("close");
    list->setHeaderLabels({x::ui::translate(texts, "shortcut.action"), x::ui::translate(texts, "shortcut.keys")});
    list->setAccessibleName(dialog->windowTitle());
    list->setRootIsDecorated(false);
    x::ui::decorate_view(list);
    for (const x::design::Shortcut& shortcut: shortcuts) {
        QStringList keys;
        for (const QKeySequence& sequence: x::ui::key_sequences(shortcut.keys))
            keys << sequence.toString(QKeySequence::NativeText);
        if (!keys.isEmpty()) (void)new QTreeWidgetItem(list, {x::ui::translate(texts, shortcut.text), keys.join(", ")});
    }
    list->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    list->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    list->header()->setStretchLastSection(false);

    layout->addWidget(list);
    layout->addWidget(buttons);
    (void)QObject::connect(buttons, &QDialogButtonBox::rejected, dialog, &QDialog::reject);
    dialog->resize(480, 420);
    list->setFocus();
    return dialog;
}
