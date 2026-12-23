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
##  @file TerminalWidget.cpp

File Description:
##  Unit tests of the TerminalWidget: output, keys, selection, session
\**************************************************************/

// xstyle: ignore-file LU-ANSI (terminal sequences are what is written here)

#include "x/ui/terminal/TerminalWidget.hpp"
#include "x/testkit/term/FakePty.hpp"
#include "x/testkit/ui/UiDriver.hpp"
#include <gtest/gtest.h>
#include <QApplication>
#include <QClipboard>
#include <QKeyEvent>
#include <QTest>

static std::string screen_line(const x::ui::TerminalWidget& terminal, const int y)
{
    std::string line;

    for (const x::term::Cell& cell: terminal.vt().screen().row(y))
        x::term::append_cell(cell, line);
    line.erase(line.find_last_not_of(' ') + 1);
    return line;
}

TEST(TerminalWidget, ShowsWhatIsFed)
{
    (void)x::testkit::test_application();
    x::ui::TerminalWidget terminal;
    QString title;

    terminal.onTitle([&title](const QString& value) {title = value;});
    terminal.resize(640, 400);

    x::testkit::UiDriver driver(terminal);
    terminal.feed("hel");
    terminal.feed("lo\r\nworld\x1b]0;name\x07");
    EXPECT_EQ(screen_line(terminal, 0), "hello");
    EXPECT_EQ(screen_line(terminal, 1), "world");
    EXPECT_TRUE(driver.wait([&title](void) {return title == "name";}));
    EXPECT_GT(terminal.vt().size().cols, 20);
    terminal.clear();
    EXPECT_EQ(screen_line(terminal, 0), "");
}

TEST(TerminalWidget, KeysAndReportsGoOut)
{
    (void)x::testkit::test_application();
    x::ui::TerminalWidget terminal;
    std::string typed;

    terminal.onInput([&typed](const std::string& bytes) {typed += bytes;});

    x::testkit::UiDriver driver(terminal);
    terminal.setFocus();
    QTest::keyClicks(&terminal, "ls");
    QTest::keyClick(&terminal, Qt::Key_Return);
    QTest::keyClick(&terminal, Qt::Key_C, Qt::ControlModifier);
    QTest::keyClick(&terminal, Qt::Key_Tab);
    EXPECT_EQ(typed, "ls\r\x03\t");

    typed.clear();
    terminal.feed("\x1b[6n"); // where is the cursor
    EXPECT_EQ(typed, "\x1b[1;1R");
}

TEST(TerminalWidget, ReadOnlySendsNothing)
{
    (void)x::testkit::test_application();
    x::ui::TerminalWidget terminal;
    std::string typed;

    terminal.onInput([&typed](const std::string& bytes) {typed += bytes;});
    terminal.setReadOnly(true);

    x::testkit::UiDriver driver(terminal);
    QTest::keyClicks(&terminal, "rm");
    terminal.feed("\x1b[6n");
    EXPECT_TRUE(typed.empty());
    EXPECT_TRUE(terminal.readOnly());
}

TEST(TerminalWidget, SelectWordCopyAndPaste)
{
    (void)x::testkit::test_application();
    x::ui::TerminalWidget terminal;
    std::string typed;

    terminal.onInput([&typed](const std::string& bytes) {typed += bytes;});
    terminal.resize(640, 400);

    x::testkit::UiDriver driver(terminal);
    terminal.feed("hello world");
    EXPECT_EQ(terminal.selectedText(), "");
    QTest::mouseDClick(terminal.viewport(), Qt::LeftButton, Qt::NoModifier, QPoint(x::design::metric::gap_s + 2, x::design::metric::gap_s + 2));
    EXPECT_EQ(terminal.selectedText(), "hello");
    EXPECT_EQ(QApplication::clipboard()->text(), "hello");

    typed.clear();
    terminal.paste();
    EXPECT_EQ(typed, "hello");
}

TEST(TerminalWidget, FollowsASession)
{
    (void)x::testkit::test_application();
    std::unique_ptr<x::testkit::FakePty> owned = std::make_unique<x::testkit::FakePty>();
    x::testkit::FakePty* pty = owned.get();
    const std::shared_ptr<x::term::Session> session = std::make_shared<x::term::Session>(std::move(owned));
    x::ui::TerminalWidget terminal;

    session->start({});
    pty->produce("before");

    x::testkit::UiDriver driver(terminal);
    terminal.follow(session);
    EXPECT_TRUE(driver.wait([&terminal](void) {return screen_line(terminal, 0) == "before";}));
    pty->produce(" after");
    EXPECT_TRUE(driver.wait([&terminal](void) {return screen_line(terminal, 0) == "before after";}));

    QTest::keyClicks(&terminal, "ok");
    EXPECT_TRUE(driver.wait([pty](void) {return pty->written() == "ok";}));

    terminal.unfollow();
    pty->produce(" late");
    pty->finish(0);
}

TEST(TerminalWidget, KeysOfQt)
{
    (void)x::testkit::test_application();

    const std::optional<x::term::Key> letter = x::ui::to_term_key(QKeyEvent(QEvent::KeyPress, Qt::Key_A, Qt::NoModifier, "a"));
    ASSERT_TRUE(letter);
    EXPECT_EQ(letter->ch, U'a');
    const std::optional<x::term::Key> enter = x::ui::to_term_key(QKeyEvent(QEvent::KeyPress, Qt::Key_Return, Qt::NoModifier, "\r"));
    ASSERT_TRUE(enter);
    EXPECT_EQ(enter->code, x::term::KeyCode::Enter);
    EXPECT_FALSE(x::ui::to_term_key(QKeyEvent(QEvent::KeyPress, Qt::Key_Shift, Qt::ShiftModifier)));
}
