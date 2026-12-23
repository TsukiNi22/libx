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
##  @file doctor.cpp

File Description:
##  --doctor checks of the graphical interface
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/ui/doctor.hpp"
#include <QCoreApplication>
#include <QGuiApplication>
#include <QSystemTrayIcon>
#include <QApplication>
#include <QSysInfo>
#include <QString>

//----------------------------------------------------------------//
/* FUNCTION */

void x::ui::add_checks(x::app::Doctor& doctor)
{
    // The doctor of a command line runs without a Qt application: only the environment is read then
    doctor.add("display", [](void) -> x::app::CheckResult {
        if (qGuiApp != nullptr) {
            const QString platform = QGuiApplication::platformName();
            if (platform == "offscreen" || platform == "minimal")
                return {x::app::Health::Warning, platform.toStdString(), "no window is shown with this Qt platform"};
            return {x::app::Health::Ok, platform.toStdString(), ""};
        }
        if (QSysInfo::kernelType() == "winnt") return {x::app::Health::Ok, "windows", ""};
        if (qEnvironmentVariableIsSet("WAYLAND_DISPLAY")) return {x::app::Health::Ok, "wayland", ""};
        if (qEnvironmentVariableIsSet("DISPLAY")) return {x::app::Health::Ok, "x11", ""};
        return {x::app::Health::Warning, "no display", "start it in a graphical session (WAYLAND_DISPLAY or DISPLAY)"};
    });
    doctor.add("tray", [](void) -> x::app::CheckResult {
        if (qobject_cast<QApplication*>(QCoreApplication::instance()) == nullptr) return {x::app::Health::Ok, "not checked without a window", ""};
        if (QSystemTrayIcon::isSystemTrayAvailable()) return {x::app::Health::Ok, "available", ""};
        return {x::app::Health::Warning, "no system tray", "GNOME: enable the AppIndicator extension"};
    });
}
