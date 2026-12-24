/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 24/12/2026 by @author Tsukini

File Name:
##  @file Overlay.cpp

File Description:
##  Cursors, lines and frames of agents drawn over the desktop, clicks go through
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/ui/overlay/Overlay.hpp"
#include "x/ui/overlay/layout.hpp"
#include "x/ui/theme/Theme.hpp"
#include <QGuiApplication>
#include <QPainterPath>
#include <QHBoxLayout>
#include <QPushButton>
#include <algorithm>
#include <QPainter>
#include <QScreen>
#include <QWindow>
#include <QRegion>
#include <QLabel>
#include <QTimer>

static constexpr int RAISE_PERIOD = 2000; // ms: new windows may come above
// Flags of the windows of the overlay: above the others, never focused
static constexpr Qt::WindowFlags ABOVE = Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool | Qt::WindowDoesNotAcceptFocus;

static QColor dark(const x::design::Color name)
{
    return x::ui::color(x::design::Scheme::Dark, name);
}

// One per screen, everything goes through it
class Layer: public QWidget {
    private:
        void paintArrow(QPainter& painter, const x::ui::overlay::Mark& mark) const
        {
            const double s = area.scale;
            const QPointF tip(mark.rect.x() + 2, mark.rect.y() + 2);
            QPainterPath path;

            path.moveTo(tip);
            for (const QPointF& point: {QPointF(0, 17), QPointF(4.4, 13), QPointF(7.6, 19.4), QPointF(10.2, 18.2), QPointF(7.1, 12), QPointF(12.6, 12)})
                path.lineTo(tip + point * s);
            path.closeSubpath();
            painter.setPen(QPen(Qt::white, 1.5 * s));
            painter.setBrush(mark.color);
            painter.drawPath(path);
        }

        void paintTag(QPainter& painter, const x::ui::overlay::Mark& mark) const
        {
            const int height = painter.fontMetrics().height();
            const int left = static_cast<int>(6 * area.scale);
            int top = mark.rect.y() + static_cast<int>(3 * area.scale);

            painter.setPen(Qt::NoPen);
            painter.setBrush(mark.color);
            painter.drawRoundedRect(mark.rect, 4 * area.scale, 4 * area.scale);
            painter.setPen(mark.color.lightnessF() > 0.55 ? QColor(Qt::black) : QColor(Qt::white)); // readable on its color
            for (const x::ui::overlay::Row& row: mark.rows) {
                painter.drawText(QRect(mark.rect.x() + left, top, mark.rect.width() - left, height), Qt::AlignLeft | Qt::AlignVCenter, row.text);
                top += height;
            }
        }

        void paintFrame(QPainter& painter, const x::ui::overlay::Mark& mark) const
        {
            const double half = x::ui::overlay::frame_width(area.scale) / 2.0;

            painter.setPen(QPen(mark.color, half * 2));
            painter.setBrush(Qt::NoBrush);
            painter.drawRect(QRectF(mark.rect).adjusted(half, half, -half, -half));
        }

        void paintList(QPainter& painter, const x::ui::overlay::Mark& mark) const
        {
            const int height = painter.fontMetrics().height();
            const double s = area.scale;
            int top = mark.rect.y() + static_cast<int>(3 * s);

            painter.setPen(QPen(dark(x::design::Color::Border), 1));
            painter.setBrush(dark(x::design::Color::Surface));
            painter.drawRoundedRect(mark.rect, 4 * s, 4 * s);
            for (const x::ui::overlay::Row& row: mark.rows) {
                painter.setPen(Qt::NoPen);
                painter.setBrush(row.color);
                painter.drawEllipse(QPointF(mark.rect.x() + 10 * s, top + height / 2.0), 4 * s, 4 * s);
                painter.setPen(dark(x::design::Color::Text));
                painter.drawText(QRectF(mark.rect.x() + 20 * s, top, mark.rect.width() - 20 * s, height), Qt::AlignLeft | Qt::AlignVCenter, row.text);
                top += height;
            }
        }

    protected:
        void paintEvent(QPaintEvent*) override
        {
            QPainter painter(this);

            painter.setRenderHint(QPainter::Antialiasing);
            painter.setFont(x::ui::overlay::overlay_font(area.scale));
            for (const x::ui::overlay::Mark& mark: marks) {
                switch (mark.shape) {
                    case x::ui::overlay::Shape::Arrow: paintArrow(painter, mark); break;
                    case x::ui::overlay::Shape::Tag: paintTag(painter, mark); break;
                    case x::ui::overlay::Shape::Frame: paintFrame(painter, mark); break;
                    case x::ui::overlay::Shape::List: paintList(painter, mark); break;
                }
            }
        }

    public:
        x::ui::overlay::Screen area; // its screen
        std::vector<x::ui::overlay::Mark> marks;

        Layer(const x::ui::overlay::Screen& covered, const QRect& geometry):
            QWidget(nullptr, ABOVE | Qt::WindowTransparentForInput | Qt::X11BypassWindowManagerHint), area(covered)
        {
            setAttribute(Qt::WA_TranslucentBackground);
            setAttribute(Qt::WA_TransparentForMouseEvents);
            setAttribute(Qt::WA_ShowWithoutActivating);
            setAttribute(Qt::WA_NoSystemBackground);
            setFocusPolicy(Qt::NoFocus);
            setObjectName("x-agent-layer");
            setGeometry(geometry);
        }

        // Shows what changed, hidden when there is nothing
        void draw(std::vector<x::ui::overlay::Mark> next)
        {
            QRegion dirty;

            for (const std::vector<x::ui::overlay::Mark>* all: {&marks, &next})
                for (const x::ui::overlay::Mark& mark: *all)
                    dirty += mark.rect.adjusted(-4, -4, 4, 4);
            marks = std::move(next);
            if (marks.empty()) {
                hide();
                return;
            }
            if (!isVisible()) {
                setVisible(true);
                if (windowHandle() != nullptr) windowHandle()->setFlag(Qt::WindowTransparentForInput); // lost by some platforms
                raise();
            }
            update(dirty);
        }
};

// The counter in the bottom right corner, its buttons shown while the pointer is on it
class PillBox: public QWidget {
    private:
        bool _open = false;
        int _desktops = 0;

        void open(const bool shown)
        {
            this->_open = shown;
            toggle->setVisible(shown);
            desktops->setVisible(shown && this->_desktops > 0);
            stop->setVisible(shown);
            anchor();
        }

        // Keeps its corner when its size changes
        void anchor(void)
        {
            const QScreen* screen = QGuiApplication::primaryScreen();

            layout()->activate();
            resize(layout()->sizeHint());
            if (screen == nullptr) return;
            const QRect available = screen->availableGeometry();
            move(available.x() + available.width() - width() - 12, available.y() + available.height() - height() - 12);
        }

    protected:
        void enterEvent(QEnterEvent*) override {open(true);};
        void leaveEvent(QEvent*) override      {open(false);};

    public:
        QLabel* count = new QLabel(this);
        QPushButton* toggle = new QPushButton(this);
        QPushButton* desktops = new QPushButton(this);
        QPushButton* stop = new QPushButton("Stop", this);

        PillBox(void): QWidget(nullptr, ABOVE)
        {
            QHBoxLayout* row = new QHBoxLayout(this);

            setAttribute(Qt::WA_ShowWithoutActivating);
            setAttribute(Qt::WA_StyledBackground);
            setObjectName("x-agent-pill");
            count->setObjectName("count");
            toggle->setObjectName("toggle");
            desktops->setObjectName("desktops");
            stop->setObjectName("stop");
            // Its own colors: it is over any content, and an application may have no theme
            setStyleSheet(QString("#x-agent-pill { background: %1; border: 1px solid %2; } QLabel { color: %3; font-weight: 600; }"
                " QPushButton { background: %1; color: %3; border: 1px solid %2; border-radius: 2px; padding: 3px 8px; }"
                " QPushButton:hover { border-color: %4; } QPushButton#stop { color: %5; border-color: %5; }")
                .arg(dark(x::design::Color::Surface).name(), dark(x::design::Color::Border).name(), dark(x::design::Color::Text).name(),
                    dark(x::design::Color::Accent).name(), dark(x::design::Color::Danger).name()));
            row->setContentsMargins(8, 4, 8, 4);
            row->addWidget(count);
            row->addWidget(toggle);
            row->addWidget(desktops);
            row->addWidget(stop);
            open(false);
        }

        void set(const x::ui::Pill& pill)
        {
            count->setText(QString("● %1").arg(pill.agents));
            toggle->setText(pill.cursorsHidden ? "Show cursors" : "Hide cursors");
            desktops->setText(QString("Hidden desktops (%1)").arg(pill.desktops));
            this->_desktops = pill.desktops;
            open(this->_open);
        }
};

struct x::ui::Overlay::Impl {
    x::ui::CursorStyle style = x::ui::CursorStyle::Name;
    std::vector<x::ui::AgentCursor> cursors;
    std::optional<x::ui::Pill> pill;
    std::function<void(x::ui::PillAction)> pressed;
    std::vector<std::unique_ptr<Layer>> layers;
    std::unique_ptr<PillBox> box;
    bool hidden = false; // every window is kept out of the screen pictures
    QTimer timer;
    QObject context; // last: its connections end first

    // A layer per screen
    void build(void)
    {
        const bool points = QGuiApplication::platformName() == "cocoa"; // desktop pixels are its logical ones

        hidden = x::ui::hide_from_capture(box.get());
        layers.clear();
        for (QScreen* screen: QGuiApplication::screens()) {
            x::ui::overlay::Screen covered;
            covered.origin = screen->geometry().topLeft();
            covered.size = screen->geometry().size();
            covered.factor = points ? 1.0 : screen->devicePixelRatio();
            covered.scale = std::clamp(screen->logicalDotsPerInch() / 96.0, 1.0, 3.0);
            covered.primary = screen == QGuiApplication::primaryScreen();
            layers.push_back(std::make_unique<Layer>(covered, screen->geometry()));
            hidden = x::ui::hide_from_capture(layers.back().get()) && hidden;
        }
    }

    void refresh(void)
    {
        const bool shown = !(pill.has_value() && pill->cursorsHidden);

        for (const std::unique_ptr<Layer>& layer: layers)
            layer->draw(shown ? x::ui::overlay::layout(layer->area, cursors, style) : std::vector<x::ui::overlay::Mark>());
        if (pill.has_value() && pill->agents > 0) {
            box->set(*pill);
            box->show();
            box->raise();
        } else
            box->hide();
    }

    void press(const x::ui::PillAction action)
    {
        // Later: the callback may destroy the overlay, not while its button is being clicked
        if (pressed) QTimer::singleShot(0, &context, [callback = pressed, action](void) {callback(action);});
    }

    void later(void)
    {
        QTimer::singleShot(0, &context, [this](void) {
            build();
            refresh();
        });
    }

    void watch(QScreen* screen)
    {
        (void)QObject::connect(screen, &QScreen::geometryChanged, &context, [this](void) {later();});
    }
};

x::ui::Overlay::Overlay(void): _impl(std::make_unique<Impl>())
{
    Impl* impl = this->_impl.get();

    impl->box = std::make_unique<PillBox>();
    impl->build();
    (void)QObject::connect(impl->box->toggle, &QPushButton::clicked, &impl->context, [impl](void) {impl->press(x::ui::PillAction::ToggleCursors);});
    (void)QObject::connect(impl->box->desktops, &QPushButton::clicked, &impl->context, [impl](void) {impl->press(x::ui::PillAction::ShowDesktops);});
    (void)QObject::connect(impl->box->stop, &QPushButton::clicked, &impl->context, [impl](void) {impl->press(x::ui::PillAction::Stop);});

    // Screens plugged, removed or moved
    for (QScreen* screen: QGuiApplication::screens())
        impl->watch(screen);
    (void)QObject::connect(qGuiApp, &QGuiApplication::screenAdded, &impl->context, [impl](QScreen* screen) {
        impl->watch(screen);
        impl->later();
    });
    (void)QObject::connect(qGuiApp, &QGuiApplication::screenRemoved, &impl->context, [impl](QScreen*) {impl->later();});

    impl->timer.setInterval(RAISE_PERIOD);
    (void)QObject::connect(&impl->timer, &QTimer::timeout, &impl->context, [impl](void) {
        for (const std::unique_ptr<Layer>& layer: impl->layers)
            if (layer->isVisible()) layer->raise();
        if (impl->box->isVisible()) impl->box->raise();
    });
    impl->timer.start();
}

x::ui::Overlay::~Overlay() = default;

void x::ui::Overlay::setStyle(const x::ui::CursorStyle style)
{
    this->_impl->style = style;
    this->_impl->refresh();
}

void x::ui::Overlay::set(const std::vector<x::ui::AgentCursor>& cursors)
{
    this->_impl->cursors = cursors;
    this->_impl->refresh();
}

void x::ui::Overlay::setPill(const std::optional<x::ui::Pill>& pill)
{
    this->_impl->pill = pill;
    this->_impl->refresh();
}

void x::ui::Overlay::onPill(std::function<void(x::ui::PillAction)> pressed) // xstyle: ignore CPP-SINGLE-STATEMENT (Impl is private to this file)
{
    this->_impl->pressed = std::move(pressed);
}

_nodiscard bool x::ui::Overlay::hiddenFromCapture(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (Impl is private to this file)
{
    return this->_impl->hidden;
}

_nodiscard std::vector<QRect> x::ui::Overlay::areas(void) const
{
    std::vector<QRect> areas;

    for (const std::unique_ptr<Layer>& layer: this->_impl->layers) {
        std::vector<x::ui::overlay::Mark> marks = layer->marks;
        if (layer->area.primary && this->_impl->box->isVisible())
            marks.push_back({x::ui::overlay::Shape::Tag, this->_impl->box->geometry().translated(-layer->area.origin), QColor(), {}});
        const std::vector<QRect> covered = x::ui::overlay::covered(layer->area, marks);
        areas.insert(areas.end(), covered.begin(), covered.end());
    }
    return areas;
}
