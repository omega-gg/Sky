//=================================================================================================
/*
    Copyright (C) 2015-2026 Sky kit authors. <http://omega.gg/Sky>

    Author: Benjamin Arnaud. <http://bunjee.me> <bunjee@omega.gg>

    This file is part of SkCore.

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

#ifndef WACCOUNT_P_H
#define WACCOUNT_P_H

/*  W A R N I N G
    -------------

    This file is not part of the Sk API. It exists purely as an
    implementation detail. This header file may change from version to
    version without notice, or even be removed.

    We mean it.
*/

// Qt includes
#include <QNetworkRequest>
#include <QTimer>

// Private includes
#include <private/Sk_p>

#ifndef SK_NO_ACCOUNT

// Forward declarations
class QNetworkAccessManager;
class QJsonObject;

class SK_CORE_EXPORT WAccountPrivate : public WPrivate
{
public:
    WAccountPrivate(WAccount * p);

    void init();

public: // Functions
    void requestToken(const QString & grant, const QJsonObject & body);

    void requestCheck();

    void abort();

    QNetworkRequest getRequest(const QString & url) const;

    void setEmail(const QString & email);

    void setConnected(bool connected);
    void setLoading  (bool loading);

    void setError(WAccount::Error error);

    void clear();
    void save ();

    QString getPath() const;

public: // Slots
    void onFinished(QNetworkReply * reply);

    void onRefresh();

public: // Variables
    QNetworkAccessManager * manager;

    QNetworkReply * reply;

    QTimer timer;

    QString url;
    QString key;
    QString urlCheck;

    QString email;
    QString token;
    QString access;

    bool connected;
    bool loading;
    bool remember;

    WAccount::Error error;

protected:
    W_DECLARE_PUBLIC(WAccount)
};

#endif // SK_NO_ACCOUNT
#endif // WACCOUNT_P_H
