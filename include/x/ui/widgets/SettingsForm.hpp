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
##  @file SettingsForm.hpp

File Description:
##  Settings page: cards of labelled fields, each change told to the application
\**************************************************************/

#ifndef X_UI_SETTINGSFORM_H
    #define X_UI_SETTINGSFORM_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>           // _nodiscard
    #include "x/ui/widgets/controls.hpp" // x::ui::Choices
    #include <QFormLayout>               // QFormLayout
    #include <QVBoxLayout>               // QVBoxLayout
    #include <functional>                // std::function
    #include <QCheckBox>                 // QCheckBox
    #include <QComboBox>                 // QComboBox
    #include <QLineEdit>                 // QLineEdit
    #include <QSpinBox>                  // QSpinBox
    #include <QString>                   // QString
    #include <QWidget>                   // QWidget

namespace x::ui { // namespace start

//----------------------------------------------------------------//
/* CLASS */

// Every field has its label as accessible name. A field is in the last section(), or in an untitled one
class SettingsForm: public QWidget {
    private:
        QVBoxLayout* _page = nullptr;
        QFormLayout* _fields = nullptr; // of the current section

        // ---------- Pre-Function -------- //
        void add_(const QString& label, QWidget* field);

    public:
        // ---------- Pre-Function -------- //
        /* layout */
        void section(const QString& title);
        void note(const QString& text); // under the last field

        /* fields */
        QCheckBox* addCheck(const QString& label, const bool value, std::function<void(bool)> changed);
        QComboBox* addChoice(const QString& label, const x::ui::Choices& choices, const QString& current, std::function<void(const QString& id)> changed);
        QSpinBox* addNumber(const QString& label, const int value, const int min, const int max, std::function<void(int)> changed);
        QLineEdit* addText(const QString& label, const QString& value, std::function<void(const QString&)> changed); // told when the edition ends

        // ---------- Constructor --------- //
        explicit SettingsForm(QWidget* parent = nullptr);
};

} // namespace end

#endif /* X_UI_SETTINGSFORM_H */
