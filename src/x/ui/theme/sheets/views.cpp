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
##  @file views.cpp

File Description:
##  Style of the tables, tabs, toolbars, menus and scroll bars
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/ui/theme/sheets.hpp"

QString x::ui::sheets::views(void)
{
    return QStringLiteral(R"(
QTableView, QTreeView, QListView {
    background: @surface; border: 1px solid @border; border-radius: 0; gridline-color: transparent;
    alternate-background-color: @code-bg; selection-background-color: @accent-soft; selection-color: @text;
}
QTableView:focus, QTreeView:focus, QListView:focus { border-color: @accent; }
QTableView::item, QTreeView::item { padding: 6px 10px; border: none; }
QTableView::item:hover, QTreeView::item:hover { background: @row-hover; }
QTableView::item:selected, QTreeView::item:selected { background: @accent-soft; color: @text; }
QHeaderView::section { background: @surface-head; color: @muted; border: none; border-bottom: 1px solid @border; padding: 8px 10px; font-weight: 700; font-size: @fs-xs; }
QTableCornerButton::section { background: @surface; border: none; }

QTabWidget::pane { border: 1px solid @border; top: -1px; background: @surface; }
QTabBar { qproperty-drawBase: 0; }
QTabBar:focus { outline: none; }
QTabBar::tab { background: transparent; color: @muted; padding: 7px 16px; border: none; border-bottom: 2px solid transparent; font-weight: 600; }
QTabBar::tab:selected { color: @text; border-bottom: 2px solid @accent; }
QTabBar::tab:hover { color: @text; }
QTabBar::tab:focus { background: @accent-soft; }

QToolBar { background: @surface; border: none; border-bottom: 1px solid @border; padding: 3px; spacing: 4px; }
QToolBar QToolButton { background: transparent; border: 1px solid transparent; padding: 5px 9px; }
QToolBar QToolButton:hover { border-color: @border; background: @code-bg; }
QToolBar QToolButton:focus { border-color: @accent; }
QStatusBar { background: @surface; color: @muted; border-top: 1px solid @border; }
QMenu { background: @surface; border: 1px solid @border; padding: 4px; }
QMenu::item { padding: 6px 18px; border-left: 2px solid transparent; }
QMenu::item:selected { background: @accent-soft; border-left: 2px solid @accent; }
QMenu::item:disabled { color: @muted; }
QMenu::separator { height: 1px; background: @border; margin: 4px 6px; }

QScrollBar:vertical { background: transparent; width: 10px; margin: 0; }
QScrollBar::handle:vertical { background: @border; min-height: 30px; }
QScrollBar::handle:vertical:hover { background: @muted; }
QScrollBar:horizontal { background: transparent; height: 10px; margin: 0; }
QScrollBar::handle:horizontal { background: @border; min-width: 30px; }
QScrollBar::handle:horizontal:hover { background: @muted; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }
QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }
QSplitter::handle { background: @border; }
QSplitter#gap::handle { background: transparent; }
QSplitter::handle:horizontal { width: 1px; }
QSplitter::handle:vertical { height: 1px; }
)");
}
