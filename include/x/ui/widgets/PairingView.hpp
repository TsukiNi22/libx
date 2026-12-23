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
##  @file PairingView.hpp

File Description:
##  Pairing page: code, QR code, time left and the paired devices
\**************************************************************/

#ifndef X_UI_PAIRINGVIEW_H
    #define X_UI_PAIRINGVIEW_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>     // _nodiscard
    #include "x/design/Texts.hpp"  // x::design::Texts
    #include <QDeadlineTimer>      // QDeadlineTimer
    #include <QTreeWidget>         // QTreeWidget
    #include <functional>          // std::function
    #include <QString>             // QString
    #include <QWidget>             // QWidget
    #include <QImage>              // QImage
    #include <QLabel>              // QLabel
    #include <QTimer>              // QTimer
    #include <chrono>              // std::chrono::seconds
    #include <vector>              // std::vector

namespace x::ui { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct PairedDevice {
    QString id;
    QString name;
    QString lastSeen; // already formatted
};

//----------------------------------------------------------------//
/* CLASS */

/*
 * Shows what x::security gives: the view holds no secret of its own and draws no QR code itself (the image is
 * given). Revoking asks for a confirmation first
*/
class PairingView: public QWidget {
    private:
        const x::design::Texts& _texts;
        QLabel* _code = nullptr;
        QLabel* _qr = nullptr;
        QLabel* _left = nullptr;
        QTreeWidget* _devices = nullptr;
        QLabel* _none = nullptr; // no device
        QTimer _tick;
        QDeadlineTimer _expiry;
        std::function<void(void)> _renew;
        std::function<void(const QString&)> _revoke;

        // ---------- Pre-Function -------- //
        void count_(void); // time left

    public:
        // ---------- Pre-Function -------- //
        /* setter */
        void setCode(const QString& code, const QImage& qr, const std::chrono::seconds left); // empty code: none shown
        void setDevices(const std::vector<x::ui::PairedDevice>& devices);

        // ------------ Function ---------- //
        void onRenew(std::function<void(void)> renew)                {this->_renew = std::move(renew);};
        void onRevoke(std::function<void(const QString& id)> revoke) {this->_revoke = std::move(revoke);};

        // ---------- Constructor --------- //
        explicit PairingView(const x::design::Texts& texts, QWidget* parent = nullptr); // `texts` must outlive the view
};

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard bool ask_pairing(QWidget* parent, const x::design::Texts& texts, const QString& device); // a device asks: Refuse has the focus

} // namespace end

#endif /* X_UI_PAIRINGVIEW_H */
