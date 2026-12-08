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

#ifndef WLOADERWEB_P_H
#define WLOADERWEB_P_H

/*  W A R N I N G
    -------------

    This file is not part of the Sk API. It exists purely as an
    implementation detail. This header file may change from version to
    version without notice, or even be removed.

    We mean it.
*/

// Qt includes
#include <QTimer>

// Private includes
#include <private/WAbstractLoader_p>

#ifndef SK_NO_LOADERWEB

struct WLoaderWebQuery
{
    QIODevice * reply;

    QString url;
    QString script;
};

class SK_GUI_EXPORT WLoaderWebPrivate : public WAbstractLoaderPrivate
{
public:
    WLoaderWebPrivate(WLoaderWeb * p);

    void init();

public: // Functions
    void next();

    void load(const QString & url);

    void run(const QString & script);

    void finish(const QByteArray & data, const QString & error);

public: // Slots
    void onLoaded();

    void onResult(int script, const QVariant & value);

    void onTimeout();

public: // Variables
    QObject * view;

    QList<WLoaderWebQuery> queue;

    WLoaderWebQuery current;

    QString origin;

    bool parked;
    bool retry;

    int id;

    QTimer timer;

protected:
    W_DECLARE_PUBLIC(WLoaderWeb)
};

#endif // SK_NO_LOADERWEB
#endif // WLOADERWEB_P_H
