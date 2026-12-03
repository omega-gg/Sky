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

#ifndef WCHROMECASTSCANNER_H
#define WCHROMECASTSCANNER_H

// Qt includes
#include <QObject>
#include <QHostAddress>

// Sk includes
#include <Sk>

#ifndef SK_NO_CHROMECASTSCANNER

class WChromecastScannerPrivate;

//-------------------------------------------------------------------------------------------------
// WChromecastDevice
//-------------------------------------------------------------------------------------------------

// NOTE: The id is the name of the mDNS service, the name and the model come from its 'fn' and
//       'md' entries. A device without a screen has no video.
struct WChromecastDevice
{
    QString id;

    QString name;
    QString model;

    QHostAddress address;

    int port;

    bool video;
};

//-------------------------------------------------------------------------------------------------
// WChromecastScanner
//-------------------------------------------------------------------------------------------------

// NOTE: The Chromecast devices of the local network, found from the creation on.
class SK_MEDIA_EXPORT WChromecastScanner : public QObject, public WPrivatable
{
    Q_OBJECT

public:
    explicit WChromecastScanner(QObject * parent = NULL);

signals:
    void deviceAdded(const WChromecastDevice & device);

    void deviceRemoved(const QString & id);

private:
    W_DECLARE_PRIVATE(WChromecastScanner)

#if defined(Q_OS_MACOS) == false && defined(Q_OS_IOS) == false
    Q_PRIVATE_SLOT(d_func(), void onRead ())
    Q_PRIVATE_SLOT(d_func(), void onTimer())
#endif
};

#include <private/WChromecastScanner_p>

#endif // SK_NO_CHROMECASTSCANNER
#endif // WCHROMECASTSCANNER_H
