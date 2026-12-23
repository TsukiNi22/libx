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
##  @file application.cpp

File Description:
##  The QApplication of the tests
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/testkit/ui/UiDriver.hpp"

QApplication& x::testkit::test_application(void)
{
    if (QApplication* running = qobject_cast<QApplication*>(QCoreApplication::instance())) return *running;

    // Nothing on the screen of the machine unless a platform is asked
    if (!qEnvironmentVariableIsSet("QT_QPA_PLATFORM"))
        qputenv("QT_QPA_PLATFORM", "offscreen");

    static int count = 1;
    static char name[] = "unit_tests";
    static char* arguments[] = {name, nullptr};
    static QApplication application(count, arguments);

    return application;
}
