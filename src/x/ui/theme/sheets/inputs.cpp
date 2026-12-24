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
##  @file inputs.cpp

File Description:
##  Style of the fields, combo boxes, check boxes and sliders
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/ui/theme/sheets.hpp"

QString x::ui::sheets::inputs(void)
{
    return QStringLiteral(R"(
QLineEdit, QSpinBox, QDoubleSpinBox, QComboBox, QPlainTextEdit, QTextEdit {
    background: @code-bg; border: 1px solid @border; border-radius: @radius; padding: 5px 8px;
    selection-background-color: @accent; selection-color: @accent-text;
}
QLineEdit#codeInput { font-family: "@mono"; font-size: 16px; letter-spacing: 2px; padding: 7px 10px; }
QLineEdit:hover, QSpinBox:hover, QDoubleSpinBox:hover, QComboBox:hover { border-color: @border-hover; }
QLineEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus, QComboBox:focus, QPlainTextEdit:focus, QTextEdit:focus { border-color: @accent; }
QLineEdit:disabled, QSpinBox:disabled, QDoubleSpinBox:disabled, QComboBox:disabled { color: @muted; background: @surface; }

QComboBox { padding-right: 30px; }
QComboBox::drop-down { subcontrol-origin: border; subcontrol-position: center right; width: 26px; border: none; border-left: 1px solid @border; }
QComboBox::down-arrow { image: url("@glyph-down"); width: 14px; height: 14px; }
QComboBox::down-arrow:on { image: url("@glyph-up"); }
QComboBox::down-arrow:disabled { image: url("@glyph-down-off"); }
QComboBox QAbstractItemView { background: @surface; border: 1px solid @border; padding: 4px; selection-background-color: @accent-soft; selection-color: @text; }
QComboBox QAbstractItemView::item { min-height: 28px; padding: 0 8px; }

QSpinBox, QDoubleSpinBox { padding-right: 26px; }
QSpinBox::up-button, QDoubleSpinBox::up-button { subcontrol-origin: border; subcontrol-position: top right; width: 22px; border: none; border-left: 1px solid @border; border-bottom: 1px solid @border; border-top-right-radius: @radius; }
QSpinBox::down-button, QDoubleSpinBox::down-button { subcontrol-origin: border; subcontrol-position: bottom right; width: 22px; border: none; border-left: 1px solid @border; border-bottom-right-radius: @radius; }
QSpinBox::up-button:hover, QDoubleSpinBox::up-button:hover, QSpinBox::down-button:hover, QDoubleSpinBox::down-button:hover { background: @accent-soft; }
QSpinBox::up-arrow, QDoubleSpinBox::up-arrow { image: url("@glyph-up"); width: 11px; height: 11px; }
QSpinBox::down-arrow, QDoubleSpinBox::down-arrow { image: url("@glyph-down"); width: 11px; height: 11px; }
QSpinBox::up-arrow:disabled, QSpinBox::up-arrow:off, QDoubleSpinBox::up-arrow:disabled, QDoubleSpinBox::up-arrow:off { image: url("@glyph-up-off"); }
QSpinBox::down-arrow:disabled, QSpinBox::down-arrow:off, QDoubleSpinBox::down-arrow:disabled, QDoubleSpinBox::down-arrow:off { image: url("@glyph-down-off"); }

QCheckBox, QRadioButton { spacing: 8px; }
QCheckBox::indicator { width: 16px; height: 16px; border-radius: 2px; border: 1px solid @muted; background: @code-bg; }
QCheckBox::indicator:hover { border-color: @accent; }
QCheckBox::indicator:checked { background: @accent; border-color: @accent; image: url("@glyph-check"); }
QCheckBox::indicator:checked:disabled { background: @border; border-color: @border; image: url("@glyph-check-off"); }
QCheckBox::indicator:disabled { background: @surface; border-color: @border; }
QCheckBox:focus, QRadioButton:focus { color: @accent; }
QCheckBox::indicator:focus { border: 2px solid @accent; }
QCheckBox:disabled, QRadioButton:disabled { color: @muted; }

QSlider::groove:horizontal { height: 3px; background: @border; }
QSlider::sub-page:horizontal { background: @accent; }
QSlider::handle:horizontal { background: @accent; width: 10px; height: 14px; margin: -6px 0; border-radius: 1px; }
QSlider::handle:horizontal:focus { background: @text; }
QProgressBar { background: @code-bg; border: none; max-height: 3px; }
QProgressBar::chunk { background: @accent; }
)");
}
