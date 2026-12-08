//=================================================================================================
/*
    Copyright (C) 2015-2026 Sky kit authors. <http://omega.gg/Sky>

    Author: Benjamin Arnaud. <http://bunjee.me> <bunjee@omega.gg>

    This file is part of SkGui.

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

#ifndef WACCOUNTPUSH_H
#define WACCOUNTPUSH_H

// Qt includes
#include <QObject>

// Sk includes
#include <Sk>

#ifndef SK_NO_ACCOUNTPUSH

// Forward declarations
class WAccountPushPrivate;
class WAccount;
class WPlaylist;

class SK_GUI_EXPORT WAccountPush : public QObject, public WPrivatable
{
    Q_OBJECT

public:
    // NOTE: Pushes the source, title and cover of the track at index 0 of the playlist each time
    //       it changes, after registering this device for the app. The tracks removed from the
    //       playlist are removed too.
    WAccountPush(WAccount * account, WPlaylist * playlist, const QString & app,
                 const QString & urlDevice, const QString & urlPush, const QString & urlRemove,
                 QObject * parent = NULL);

public: // Properties
    WPlaylist * playlist() const;

private:
    W_DECLARE_PRIVATE(WAccountPush)

    Q_PRIVATE_SLOT(d_func(), void onInserted(int, int))
    Q_PRIVATE_SLOT(d_func(), void onMoved   (const QList<int> &, int))
    Q_PRIVATE_SLOT(d_func(), void onUpdated (int))

    Q_PRIVATE_SLOT(d_func(), void onPush  ())
    Q_PRIVATE_SLOT(d_func(), void onRemove())

    Q_PRIVATE_SLOT(d_func(), void onDevice())
    Q_PRIVATE_SLOT(d_func(), void onPushed())
};

#include <private/WAccountPush_p>

#endif // SK_NO_ACCOUNTPUSH
#endif // WACCOUNTPUSH_H
