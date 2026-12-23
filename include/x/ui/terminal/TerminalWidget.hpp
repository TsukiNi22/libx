/*******************************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 23/12/2026 by @author Tsukini

File Name:
##  @file TerminalWidget.hpp

File Description:
##  Qt terminal: the screen of x::term::Vt, keys, mouse, selection and history
\*******************************************************************************/

#ifndef X_UI_TERMINALWIDGET_H
    #define X_UI_TERMINALWIDGET_H

    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>              // _hot, _cold, _nodiscard
    #include "../../term/pty/Session.hpp"   // x::term::Session
    #include "../../term/vt/encode.hpp"     // x::term::Vt, Key, Mouse, Modes
    #include "../../design/Texts.hpp"       // x::design::Language
    #include <QAbstractScrollArea>          // QAbstractScrollArea
    #include <string_view>                  // std::string_view
    #include <functional>                   // std::function
    #include <QKeyEvent>                    // QKeyEvent
    #include <optional>                     // std::optional
    #include <cstdint>                      // std::uint64_t
    #include <QString>                      // QString
    #include <QPoint>                       // QPoint
    #include <QTimer>                       // QTimer
    #include <memory>                       // std::shared_ptr
    #include <string>                       // std::string
    #include <mutex>                        // std::mutex

namespace x::ui { // namespace start

//----------------------------------------------------------------//
/* STRUCT */

// Link from the thread of a session to its widget, cut when the widget goes away
struct TerminalRelay {
    std::mutex mutex;
    QWidget* widget = nullptr;
};

//----------------------------------------------------------------//
/* CLASS */

/*
 * Terminal of a Qt interface. Fed by hand (bytes of a remote one) or following a local session.
 * Ctrl+Shift+C / V copy and paste, Shift+PageUp / PageDown read the history, Ctrl+Tab and Ctrl+Shift+Tab leave
*/
class TerminalWidget: public QAbstractScrollArea {
    private:
        x::term::Vt _vt;
        std::shared_ptr<x::term::Session> _session;
        std::shared_ptr<x::ui::TerminalRelay> _relay;
        std::uint64_t _offset = 0; // next byte to read of the session
        std::function<void(const std::string&)> _input;
        std::function<void(x::term::Size)> _resized;
        std::function<void(const QString&)> _titled;
        std::string _title;
        x::design::Language _language = x::design::system_language(); // of the context menu
        QTimer _repaint; // a burst of output: one paint
        int _cellWidth = 8;
        int _cellHeight = 16;
        int _ascent = 12;
        bool _readOnly = false;
        bool _fixedSize = false; // mirror of a remote terminal: its size, not the one of the widget
        bool _selecting = false;
        bool _selected = false;
        QPoint _from; // selection: column, row counted from the oldest of the history
        QPoint _to;

        // ---------- Pre-Function -------- //
        void measure_(void);
        void drain_(void); // what the session wrote since the last call
        void refresh_(void); // scroll range, title, paint
        void send_(const std::string& bytes);
        void sendMouse_(const QPointF& at, const x::term::MouseButton button, const x::term::MouseAction action, const Qt::KeyboardModifiers modifiers);
        _nodiscard QPoint cellAt_(const QPointF& at) const; // column, row of the history + screen
        _nodiscard std::span<const x::term::Cell> row_(const int row) const;

    protected:
        // ---------- Pre-Function -------- //
        bool event(QEvent* event) override; // the keys of the terminal are not shortcuts of the window
        _hot void paintEvent(QPaintEvent* event) override;
        void resizeEvent(QResizeEvent* event) override;
        void keyPressEvent(QKeyEvent* event) override;
        void inputMethodEvent(QInputMethodEvent* event) override;
        void mousePressEvent(QMouseEvent* event) override;
        void mouseMoveEvent(QMouseEvent* event) override;
        void mouseReleaseEvent(QMouseEvent* event) override;
        void mouseDoubleClickEvent(QMouseEvent* event) override;
        void wheelEvent(QWheelEvent* event) override;
        void contextMenuEvent(QContextMenuEvent* event) override;
        void focusInEvent(QFocusEvent* event) override;
        void focusOutEvent(QFocusEvent* event) override;
        bool focusNextPrevChild(bool next) override; // Tab goes to the terminal

    public:
        static constexpr std::size_t HISTORY = 5000; // rows kept by default

        // ---------- Pre-Function -------- //
        void feed(std::string_view bytes); // output to show, cut anywhere
        void follow(std::shared_ptr<x::term::Session> session); // shows it and types into it, takes its listener
        void unfollow(void);
        void setGridSize(const x::term::Size size); // fixed: the widget no longer resizes the screen
        void setReadOnly(const bool read_only);
        void setPointSize(const double size);
        _nodiscard std::string selectedText(void) const; // empty: nothing selected
        void copySelection(void);
        void paste(void);
        void clear(void); // screen and history

        // ------------ Function ---------- //
        /* setter */
        _cold inline void setLanguage(const x::design::Language language)        {this->_language = language;};
        _cold inline void onInput(std::function<void(const std::string&)> input) {this->_input = std::move(input);}; // bytes typed (without a session)
        _cold inline void onResize(std::function<void(x::term::Size)> resized)   {this->_resized = std::move(resized);};
        _cold inline void onTitle(std::function<void(const QString&)> titled)    {this->_titled = std::move(titled);};

        /* getter */
        _nodiscard inline const x::term::Vt& vt(void) const {return this->_vt;};
        _nodiscard inline bool readOnly(void) const         {return this->_readOnly;};

        // ---------- Constructor --------- //
        explicit TerminalWidget(QWidget* parent = nullptr, const std::size_t history = TerminalWidget::HISTORY);

        // ----------- Destructor --------- //
        ~TerminalWidget() override;
};

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard std::optional<x::term::Key> to_term_key(const QKeyEvent& event); // nullopt: a key alone (a modifier...)

} // namespace end

#endif /* X_UI_TERMINALWIDGET_H */
