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
##  @file SettingsForm.cpp

File Description:
##  A form of settings: each field told to the application as it changes
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/ui/widgets/SettingsForm.hpp"
#include "x/ui/widgets/basics.hpp"
#include <memory>

x::ui::SettingsForm::SettingsForm(QWidget* parent)
: QWidget(parent)
{
    this->_page = new QVBoxLayout(this);
    this->_page->setContentsMargins(0, 0, 0, 0);
    this->_page->setSpacing(x::design::metric::gap);
    this->_page->setAlignment(Qt::AlignTop);
}

void x::ui::SettingsForm::section(const QString& title)
{
    if (!title.isEmpty()) this->_page->addWidget(x::ui::make_label(title, x::ui::Role::Subtitle, this));
    this->_fields = new QFormLayout();
    this->_fields->setContentsMargins(0, 0, 0, 0);
    this->_fields->setSpacing(x::design::metric::gap_s);
    this->_fields->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    this->_fields->setRowWrapPolicy(QFormLayout::WrapLongRows);
    this->_page->addLayout(this->_fields);
}

void x::ui::SettingsForm::note(const QString& text)
{
    if (this->_fields == nullptr) this->section({});
    this->_fields->addRow(x::ui::make_label(text, x::ui::Role::Muted, this));
}

void x::ui::SettingsForm::add_(const QString& label, QWidget* field)
{
    if (this->_fields == nullptr) this->section({});
    field->setAccessibleName(label);
    this->_fields->addRow(label, field); // the label is the buddy of the field
}

QCheckBox* x::ui::SettingsForm::addCheck(const QString& label, const bool value, std::function<void(bool)> changed)
{
    QCheckBox* box = new QCheckBox(this);

    box->setChecked(value);
    (void)QObject::connect(box, &QCheckBox::toggled, this, [changed = std::move(changed)](const bool checked) {if (changed) changed(checked);});
    this->add_(label, box);
    return box;
}

QComboBox* x::ui::SettingsForm::addChoice(const QString& label, const x::ui::Choices& choices, const QString& current, std::function<void(const QString& id)> changed)
{
    QComboBox* combo = new QComboBox(this);

    for (const auto &[id, text]: choices)
        combo->addItem(text, id);
    combo->setCurrentIndex(combo->findData(current));
    (void)QObject::connect(combo, &QComboBox::currentIndexChanged, this, [combo, changed = std::move(changed)](const int index) {
        if (changed && index >= 0) changed(combo->itemData(index).toString());
    });
    this->add_(label, combo);
    return combo;
}

QSpinBox* x::ui::SettingsForm::addNumber(const QString& label, const int value, const int min, const int max, std::function<void(int)> changed)
{
    QSpinBox* spin = new QSpinBox(this);

    spin->setRange(min, max);
    spin->setValue(value);
    (void)QObject::connect(spin, &QSpinBox::valueChanged, this, [changed = std::move(changed)](const int number) {if (changed) changed(number);});
    this->add_(label, spin);
    return spin;
}

QLineEdit* x::ui::SettingsForm::addText(const QString& label, const QString& value, std::function<void(const QString&)> changed)
{
    QLineEdit* edit = new QLineEdit(value, this);
    const std::shared_ptr<QString> told = std::make_shared<QString>(value);

    // Also sent when the focus leaves an untouched field: only a new value is told
    (void)QObject::connect(edit, &QLineEdit::editingFinished, this, [edit, told, changed = std::move(changed)](void) {
        if (edit->text() == *told) return;
        *told = edit->text();
        if (changed) changed(*told);
    });
    this->add_(label, edit);
    return edit;
}
