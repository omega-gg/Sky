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

#ifndef WLOADERACCOUNT_H
#define WLOADERACCOUNT_H

// Sk includes
#include <WAbstractLoader>

#ifndef SK_NO_LOADERACCOUNT

// Forward declarations
class WLoaderAccountPrivate;
class WAccount;

class SK_GUI_EXPORT WLoaderAccount : public WAbstractLoader
{
    Q_OBJECT

public:
    // NOTE: 'account:<path>' is fetched from '<url>/<path>' with the account headers.
    WLoaderAccount(WAccount * account, const QString & url, QObject * parent = NULL);

protected: // WAbstractLoader implementation
    /* virtual */ QIODevice * load(WRemoteData * data);

protected: // WAbstractLoader reimplementation
    /* virtual */ void abort(QIODevice * reply);

private:
    W_DECLARE_PRIVATE(WLoaderAccount)

    Q_PRIVATE_SLOT(d_func(), void onFinished())
};

#include <private/WLoaderAccount_p>

#endif // SK_NO_LOADERACCOUNT
#endif // WLOADERACCOUNT_H
