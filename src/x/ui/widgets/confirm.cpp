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
##  @file confirm.cpp

File Description:
##  The question asked before an action
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/ui/widgets/controls.hpp"
#include <QMessageBox>
#include <QPushButton>

bool x::ui::confirm(QWidget* parent, const x::design::Texts& texts, const QString& title, const QString& text, const bool danger)
{
    QMessageBox box(parent);

    box.setObjectName("confirm");
    box.setWindowTitle(title);
    box.setTextFormat(Qt::PlainText);
    box.setText(text);
    box.setIcon(danger ? QMessageBox::Warning : QMessageBox::Question);

    QPushButton* yes = box.addButton(x::ui::translate(texts, "action.confirm"), danger ? QMessageBox::DestructiveRole : QMessageBox::AcceptRole);
    QPushButton* no = box.addButton(x::ui::translate(texts, "action.cancel"), QMessageBox::RejectRole);
    yes->setObjectName("yes");
    no->setObjectName("no");
    if (danger) yes->setProperty("kind", "danger");
    box.setDefaultButton(danger ? no : yes);
    box.setEscapeButton(no);
    (void)box.exec();
    return box.clickedButton() == yes;
}
