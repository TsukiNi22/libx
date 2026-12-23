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
##  @file Qt.cpp

File Description:
##  Unit tests of Qt
\**************************************************************/

#include "x/app/settings/Schema.hpp"
#include "x/app/settings/Qt.hpp"
#include <gtest/gtest.h>
#include <QString>

struct QtSettings {
    QString name = "default";
};

/* ------------------------------- Qt ------------------------------- */

TEST(Qt, StringField)
{
    x::app::Schema<QtSettings> schema;
    QtSettings settings;
    x::app::Value values = x::app::Value::object();

    schema.field("name", &QtSettings::name);
    schema.read({{"name", "été"}}, settings);
    EXPECT_EQ(settings.name, QString::fromUtf8("été"));
    schema.write(settings, values);
    EXPECT_EQ(values["name"], "été");
}
