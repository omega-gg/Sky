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

#ifndef WACCOUNT_H
#define WACCOUNT_H

// Qt includes
#include <QObject>

// Sk includes
#include <Sk>

#ifndef SK_NO_ACCOUNT

// Forward declarations
class WAccountPrivate;
class QNetworkReply;

class SK_CORE_EXPORT WAccount : public QObject, public WPrivatable
{
    Q_OBJECT

    Q_ENUMS(Error)

    Q_PROPERTY(QString url      READ url      WRITE setUrl      NOTIFY urlChanged)
    Q_PROPERTY(QString key      READ key      WRITE setKey      NOTIFY keyChanged)
    Q_PROPERTY(QString urlCheck READ urlCheck WRITE setUrlCheck NOTIFY urlCheckChanged)

    Q_PROPERTY(QString email READ email NOTIFY emailChanged)

    Q_PROPERTY(bool isConnected READ isConnected NOTIFY connectedChanged)
    Q_PROPERTY(bool isLoading   READ isLoading   NOTIFY loadingChanged)

    Q_PROPERTY(Error error READ error NOTIFY errorChanged)

public: // Enums
    enum Error
    {
        ErrorNone,
        ErrorCredentials,
        ErrorAccess,
        ErrorNetwork
    };

public:
    explicit WAccount(QObject * parent = NULL);

public: // Interface
    // NOTE: Restores the saved session in the background.
    Q_INVOKABLE void load();

    // NOTE: Without remember, the session is not saved and ends with the application.
    Q_INVOKABLE void login(const QString & email, const QString & password, bool remember = true);

    Q_INVOKABLE void logout();

    // NOTE: Requests with the account headers, the reply is deleted once finished.
    QNetworkReply * get (const QString & url);
    QNetworkReply * post(const QString & url, const QByteArray & json);

signals:
    void urlChanged     ();
    void keyChanged     ();
    void urlCheckChanged();

    void emailChanged();

    void connectedChanged();
    void loadingChanged  ();

    void errorChanged();

public: // Properties
    QString url() const;
    void    setUrl(const QString & url);

    QString key() const;
    void    setKey(const QString & key);

    QString urlCheck() const;
    void    setUrlCheck(const QString & url);

    QString email() const;

    bool isConnected() const;
    bool isLoading  () const;

    Error error() const;

private:
    W_DECLARE_PRIVATE(WAccount)

    Q_PRIVATE_SLOT(d_func(), void onFinished(QNetworkReply *))
    Q_PRIVATE_SLOT(d_func(), void onRefresh())
};

#include <private/WAccount_p>

#endif // SK_NO_ACCOUNT
#endif // WACCOUNT_H
