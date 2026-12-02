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

#ifndef WACCOUNTPUSH_P_H
#define WACCOUNTPUSH_P_H

/*  W A R N I N G
    -------------

    This file is not part of the Sk API. It exists purely as an
    implementation detail. This header file may change from version to
    version without notice, or even be removed.

    We mean it.
*/

// Qt includes
#include <QTimer>

// Sk includes
#include <WPlaylist>

// Private includes
#include <private/Sk_p>

#ifndef SK_NO_ACCOUNTPUSH

class SK_GUI_EXPORT WAccountPushPrivate : public WPrivate, public WPlaylistWatcher
{
public:
    WAccountPushPrivate(WAccountPush * p);

    /* virtual */ ~WAccountPushPrivate();

    void init(WAccount * account, WPlaylist * playlist, const QString & app,
              const QString & urlDevice, const QString & urlPush, const QString & urlRemove);

public: // Functions
    void registerDevice();

    void schedule();

    QString getPath() const;

public: // Slots
    void onInserted(int index, int count);
    void onMoved   (const QList<int> & indexes, int to);
    void onUpdated (int index);

    void onPush  ();
    void onRemove();

    void onDevice();
    void onPushed();

public: // Variables
    WAccount  * account;
    WPlaylist * playlist;

    QString app;

    QString urlDevice;
    QString urlPush;
    QString urlRemove;

    QString device;

    // NOTE: A push is waiting for the device id.
    bool pending;

    QTimer timer;

    // NOTE: The keys of the removed tracks, sent together.
    QStringList keys;

protected: // WPlaylistWatcher reimplementation
    /* virtual */ void beginTracksRemove(int first, int last);

    /* virtual */ void playlistDestroyed();

protected:
    W_DECLARE_PUBLIC(WAccountPush)
};

#endif // SK_NO_ACCOUNTPUSH
#endif // WACCOUNTPUSH_P_H
