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
#include <QScrollBar>
#include <QKeyEvent>
#include <string>
#include <vector>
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

TEST(TerminalWidget, TellsWhatTheSessionDidNotTake)
{
    (void)x::testkit::test_application();
    std::unique_ptr<x::testkit::FakePty> owned = std::make_unique<x::testkit::FakePty>();
    x::testkit::FakePty* pty = owned.get();
    const std::shared_ptr<x::term::Session> session = std::make_shared<x::term::Session>(std::move(owned));
    x::ui::TerminalWidget terminal;
    std::string refused;

    session->start({});
    terminal.follow(session);
    terminal.onRefused([&refused](const std::string& bytes) {refused += bytes;});
    QTest::keyClicks(&terminal, "a");
    pty->finish(0);
    QTest::keyClicks(&terminal, "b");
    EXPECT_EQ(pty->written(), "a");
    EXPECT_EQ(refused, "b");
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

TEST(TerminalWidget, TellsWhatWasTyped)
{
    (void)x::testkit::test_application();
    x::ui::TerminalWidget terminal;
    std::string sent;
    std::vector<x::ui::Typed> typed;
    std::vector<std::string> before; // what was already sent at each call

    terminal.onInput([&sent](const std::string& bytes) {sent += bytes;});
    terminal.onTyped([&](const x::ui::Typed& value) {
        typed.push_back(value);
        before.push_back(sent);
    });

    x::testkit::UiDriver driver(terminal);
    terminal.setFocus();
    QTest::keyClicks(&terminal, "a");
    ASSERT_EQ(typed.size(), 1u);
    EXPECT_EQ(typed[0].bytes, "a");
    EXPECT_TRUE(typed[0].text.empty());
    EXPECT_FALSE(typed[0].pasted);
    ASSERT_TRUE(typed[0].key);
    EXPECT_EQ(typed[0].key->ch, U'a');

    QGuiApplication::clipboard()->setText("one");
    terminal.paste();
    ASSERT_EQ(typed.size(), 2u);
    EXPECT_EQ(typed[1].text, "one");
    EXPECT_EQ(typed[1].bytes, "one");
    EXPECT_TRUE(typed[1].pasted);
    EXPECT_FALSE(typed[1].key);
    EXPECT_EQ(sent, "aone");
    EXPECT_EQ(before, (std::vector<std::string>{"", "a"})); // told before the write

    terminal.feed("\x1b[6n"); // an answer of the terminal is not typed by the user
    EXPECT_EQ(typed.size(), 2u);

    terminal.setReadOnly(true);
    QTest::keyClicks(&terminal, "b");
    terminal.paste();
    EXPECT_EQ(typed.size(), 2u);
}

TEST(TerminalWidget, RevealsARowOfTheHistory)
{
    (void)x::testkit::test_application();
    x::ui::TerminalWidget terminal;

    terminal.resize(640, 400);

    x::testkit::UiDriver driver(terminal);
    for (int i = 0; i < 200; i++)
        terminal.feed("line " + std::to_string(i) + "\r\n");

    QScrollBar* bar = terminal.verticalScrollBar();

    terminal.reveal(0);
    EXPECT_EQ(bar->value(), 0);
    terminal.reveal(100000); // past the end: the last row
    EXPECT_EQ(bar->value(), bar->maximum());
    terminal.reveal(100);
    EXPECT_EQ(bar->value(), 100 - terminal.vt().size().rows / 2);
    QTest::keyClicks(&terminal, "a"); // typing returns to the live view
    EXPECT_EQ(bar->value(), bar->maximum());
}

TEST(TerminalWidget, DrawsAnOverlayOverTheScreen)
{
    (void)x::testkit::test_application();
    x::ui::TerminalWidget terminal;

    terminal.resize(640, 400);

    x::testkit::UiDriver driver(terminal);
    terminal.feed("ab");
    QCoreApplication::processEvents();

    const QImage before = terminal.viewport()->grab().toImage();

    terminal.setOverlay({{{2, 0}, U'W'}}, x::term::Point{3, 0});
    EXPECT_NE(terminal.viewport()->grab().toImage(), before);
    EXPECT_EQ(screen_line(terminal, 0), "ab"); // the screen is not touched

    // Out of the screen: nothing is drawn, nothing is read past a row
    terminal.setOverlay({{{-1, 0}, U'x'}, {{0, -1}, U'x'}, {{100000, 0}, U'x'}, {{0, 100000}, U'x'}, {{terminal.vt().size().cols - 1, 0}, U'界'}});
    EXPECT_EQ(terminal.viewport()->grab().toImage(), before);

    terminal.setOverlay({});
    EXPECT_EQ(terminal.viewport()->grab().toImage(), before);
}
