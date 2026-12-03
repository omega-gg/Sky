//=================================================================================================
/*
    Copyright (C) 2015-2026 Sky kit authors. <http://omega.gg/Sky>

    Author: Benjamin Arnaud. <http://bunjee.me> <bunjee@omega.gg>

    This file is part of SkMedia.

    - GNU Lesser General Public License Usage:
    This file may be used under the terms of the GNU Lesser General Public License version 3 as
    published by the Free Software Foundation and appearing in the LICENSE.md file included in the
    packaging of this file. Please review the following information to ensure the GNU Lesser
    General Public License requirements will be met: https://www.gnu.org/licenses/lgpl.html.

    - Private License Usage:
    Sky kit licensees holding valid private licenses may use this file in accordance with the
    private license agreement provided with the Software or, alternatively, in accordance with the
    terms contained in written agreement between you and Sky kit authors. For further information
    contact us at contact@omega.gg.
*/
//=================================================================================================

#ifndef WCHROMECASTSCANNER_P_H
#define WCHROMECASTSCANNER_P_H

/*  W A R N I N G
    -------------

    This file is not part of the Sk API. It exists purely as an
    implementation detail. This header file may change from version to
    version without notice, or even be removed.

    We mean it.
*/

// Qt includes
#include <QHash>
#include <QTimer>

// Private includes
#include <private/Sk_p>

#ifndef SK_NO_CHROMECASTSCANNER

#if defined(Q_OS_MACOS) || defined(Q_OS_IOS)
// Bonjour includes
#include <dns_sd.h>
#else
// Qt includes
#include <QNetworkInterface>
#endif

// Forward declarations
class QUdpSocket;
class QSocketNotifier;
class WChromecastScannerPrivate;

//-------------------------------------------------------------------------------------------------
// WChromecastService
//-------------------------------------------------------------------------------------------------

// NOTE: A device as we resolve it, it goes out once it has its address.
struct WChromecastService
{
    WChromecastDevice device;

    bool added;

#if defined(Q_OS_MACOS) || defined(Q_OS_IOS)
    WChromecastScannerPrivate * scanner;

    DNSServiceRef ref;

    QSocketNotifier * notifier;
#else
    // NOTE: The host of the SRV record, and the last round we heard of it.
    QString host;

    int round;
#endif
};

//-------------------------------------------------------------------------------------------------
// WChromecastScannerPrivate
//-------------------------------------------------------------------------------------------------

class SK_MEDIA_EXPORT WChromecastScannerPrivate : public WPrivate
{
public:
    WChromecastScannerPrivate(WChromecastScanner * p);

    /* virtual */ ~WChromecastScannerPrivate();

    void init();

public: // Functions
    WChromecastService * getService(const QString & id);

    void addService(WChromecastService * service);

    void removeService(const QString & id);

#if defined(Q_OS_MACOS) || defined(Q_OS_IOS)
    QSocketNotifier * watch(DNSServiceRef ref);

    void unwatch(WChromecastService * service);
#else
    void sendQuery(const QString & name, int type);

    void applyRecord(const QByteArray & data, const QString & name, int type, int index,
                     int length);

public: // Slots
    void onRead ();
    void onTimer();
#endif

public: // Variables
    QHash<QString, WChromecastService *> services;

#if defined(Q_OS_MACOS) || defined(Q_OS_IOS)
    DNSServiceRef browse;
#else
    QUdpSocket * socket;

    QList<QNetworkInterface> interfaces;

    QHash<QString, QHostAddress> addresses;

    QTimer timer;

    int round;
#endif

protected:
    W_DECLARE_PUBLIC(WChromecastScanner)
};

#endif // SK_NO_CHROMECASTSCANNER
#endif // WCHROMECASTSCANNER_P_H
