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
##  @file base.cpp

File Description:
##  Style of the windows, cards, texts and buttons
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/ui/theme/sheets.hpp"

QString x::ui::sheets::base(void)
{
    return QStringLiteral(R"(
* { color: @text; outline: 0; }
QMainWindow, QDialog, QStackedWidget > QWidget, QScrollArea, QScrollArea > QWidget > QWidget { background: @bg; }
QToolTip { background: @surface; color: @text; border: 1px solid @border; padding: 5px 8px; }

#sidebar { background: @sidebar; border-right: 1px solid @border; }
#sidebar QListWidget { background: transparent; border: none; }
#sidebar QListWidget::item { padding: 9px 12px; border: none; border-left: 3px solid transparent; color: @muted; }
#sidebar QListWidget::item:hover { background: @code-bg; color: @text; }
#sidebar QListWidget::item:selected { background: @accent-soft; color: @text; border-left: 3px solid @accent; }

#card { background: @surface; border: 1px solid @border; border-radius: @radius-l; }
#card[accent="true"] { border-top: 2px solid @accent; }
#cardHead { background: @surface-head; border: none; border-bottom: 1px solid @border; border-top-left-radius: @radius; border-top-right-radius: @radius; min-height: @head-h; }
#cardHead #subtitle { color: @text; }
#card QTableView, #card QTreeView, #card QPlainTextEdit { border: none; border-radius: 0; }
#card QTabWidget::pane { border: none; border-top: 1px solid @border; }

#title { font-size: @h1; font-weight: 700; }
#subtitle { font-size: @fs-xs; font-weight: 700; letter-spacing: 1px; color: @muted; }
#muted { color: @muted; }
#mono { font-family: "@mono"; }
#code { font-family: "@mono"; font-size: 40px; font-weight: 700; letter-spacing: 6px; color: @accent; background: @code-bg; border-left: 3px solid @accent; padding: 4px 14px; }
#qr { background: white; border: 1px solid @border; border-radius: @radius-l; padding: 10px; }
#toast { background: @surface; border: 1px solid @border-hover; border-left: 3px solid @accent; border-radius: @radius; padding: 8px 14px; font-weight: 600; }
#toast[tone="warn"] { border-left-color: @warn; }
#toast[tone="danger"] { border-left-color: @danger; }
QLabel[tone="info"] { color: @info; }
QLabel[tone="ok"] { color: @ok; }
QLabel[tone="warn"] { color: @warn; }
QLabel[tone="danger"] { color: @danger; }
QLabel[tone="accent"] { color: @accent; }
QLabel[tone="muted"] { color: @muted; }

QPushButton, QToolButton { background: @code-bg; border: 1px solid @border; border-radius: @radius; padding: 6px 14px; font-weight: 600; }
QPushButton:hover, QToolButton:hover { border-color: @accent; }
QPushButton:pressed, QToolButton:pressed { background: @border; }
QPushButton:disabled, QToolButton:disabled { color: @muted; background: @surface; }
QPushButton:focus, QToolButton:focus { border: 2px solid @accent; padding: 5px 13px; }
QToolButton:checked { background: @accent-soft; border-color: @accent; color: @text; }
QPushButton[kind="primary"] { background: @accent; color: @accent-text; border-color: @accent; }
QPushButton[kind="primary"]:hover { background: @accent-hover; }
QPushButton[kind="primary"]:focus { border-color: @text; }
QPushButton[kind="primary"]:disabled { background: @border; border-color: @border; color: @muted; }
QPushButton[kind="danger"] { background: transparent; color: @danger; border-color: @danger; }
QPushButton[kind="danger"]:hover { background: @danger; color: @danger-text; }
QPushButton[kind="ghost"] { background: transparent; border-color: transparent; color: @muted; padding: 6px 8px; }
QPushButton[kind="ghost"]:hover { color: @text; border-color: @border; }
QPushButton[kind="ghost"]:focus { border-color: @accent; padding: 5px 7px; }

#segmented { background: @code-bg; border: 1px solid @border; border-radius: @radius; }
#segmented QToolButton { background: transparent; border: 2px solid transparent; border-radius: 0; padding: 3px 8px; color: @muted; font-size: @fs-xs; }
#segmented QToolButton:hover { color: @text; }
#segmented QToolButton:checked { background: @accent; color: @accent-text; }
#segmented QToolButton:focus { border-color: @text; }
)");
}
