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
    #include <QPainter>                     // QPainter
    #include <optional>                     // std::optional
    #include <utility>                      // std::pair
    #include <cstdint>                      // std::uint64_t
    #include <QString>                      // QString
    #include <vector>                       // std::vector
    #include <QPoint>                       // QPoint
    #include <QTimer>                       // QTimer
    #include <memory>                       // std::shared_ptr
    #include <string>                       // std::string
    #include <QFont>                        // QFont
    #include <mutex>                        // std::mutex

namespace x::ui { // namespace start

//----------------------------------------------------------------//
/* STRUCT */

// Link from the thread of a session to its widget, cut when the widget goes away
struct TerminalRelay {
    std::mutex mutex;
    QWidget* widget = nullptr;
};

// What the user just typed or pasted, told before the terminal sends it
struct Typed {
    std::string bytes;                 // sent to this terminal, encoded for the modes of its screen
    std::string text;                  // composed or pasted text before the encoding, empty for a key
    std::optional<x::term::Key> key;   // set for a key: encode it again for another screen
    bool pasted = false;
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
        std::function<void(const x::ui::Typed&)> _typed;
        std::function<void(const std::string&)> _refused;
        std::vector<std::pair<x::term::Point, char32_t>> _overlay; // drawn over the live screen
        std::optional<x::term::Point> _overlayCursor;
        int _mark = -1; // row shown by reveal(), from the oldest of the history, -1 none
        std::string _title;
        QFont _font; // kept here: the style sheet of the theme replaces the font of a shown widget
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
        void paintOverlay_(QPainter& p, const int padding) const;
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
        /*
         * Scrolls to a row and marks it until the next key or click; counted from the oldest of the history.
         * A full history that drops rows afterwards moves the content under the mark
        */
        void reveal(const std::size_t row);
        /*
         * Characters drawn underlined over the screen, in the style of the cell under them, without touching it
         * (a predicted echo). Screen coordinates, live view only, kept until the next call; empty removes them.
         * `cursor`: the cursor is drawn there instead of where the screen has it
        */
        void setOverlay(std::vector<std::pair<x::term::Point, char32_t>> cells, const std::optional<x::term::Point> cursor = std::nullopt);

        // ------------ Function ---------- //
        /* setter */
        _cold inline void setLanguage(const x::design::Language language)        {this->_language = language;};
        _cold inline void onInput(std::function<void(const std::string&)> input) {this->_input = std::move(input);}; // bytes typed (without a session)
        _cold inline void onResize(std::function<void(x::term::Size)> resized)   {this->_resized = std::move(resized);};
        _cold inline void onTitle(std::function<void(const QString&)> titled)    {this->_titled = std::move(titled);};
        // Every key, composed text and paste (shortcut, menu, middle click); not the mouse reports. Called before the
        // bytes are written: what it draws (a local echo) is there before the real echo
        _cold inline void onTyped(std::function<void(const x::ui::Typed&)> typed) {this->_typed = std::move(typed);};
        // Bytes the session did not take (its input is full or its process ended): to be told, they are not sent again
        _cold inline void onRefused(std::function<void(const std::string&)> refused) {this->_refused = std::move(refused);};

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
