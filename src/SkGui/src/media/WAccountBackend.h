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

#ifndef WACCOUNTBACKEND_H
#define WACCOUNTBACKEND_H

// Qt includes
#include <QObject>

// Sk includes
#include <Sk>

#ifndef SK_NO_ACCOUNTBACKEND

// Forward declarations
class WAccountBackendPrivate;
class WRemoteData;

class SK_GUI_EXPORT WAccountBackend : public QObject, public WPrivatable
{
    Q_OBJECT

    Q_PROPERTY(bool isConnected READ isConnected NOTIFY accountChanged)
    Q_PROPERTY(bool isLoading   READ isLoading   NOTIFY loadingChanged)

    Q_PROPERTY(QString code READ code NOTIFY accountChanged)
    Q_PROPERTY(QString link READ link NOTIFY accountChanged)

    // NOTE: The name of the account, when the backend provides one.
    Q_PROPERTY(QString name READ name NOTIFY accountChanged)

    Q_PROPERTY(QString error READ error NOTIFY errorChanged)

public:
    // NOTE: The backend scripts the session: its createQuery builds the 'login', 'refresh' and
    //       'logout' methods, and its extractAccount reads their replies.
    explicit WAccountBackend(const QString & id, QObject * parent = NULL);

public: // Interface
    // NOTE: Restores the saved session and refreshes it in the background.
    Q_INVOKABLE void load();

    // NOTE: Without 'remember' the session is not saved.
    Q_INVOKABLE void login(bool remember = true);

    Q_INVOKABLE void logout();

signals:
    void accountChanged();
    void loadingChanged();
    void errorChanged  ();

public: // Properties
    bool isConnected() const;
    bool isLoading  () const;

    QString code() const;
    QString link() const;

    QString name() const;

    QString error() const;

private:
    W_DECLARE_PRIVATE(WAccountBackend)

    Q_PRIVATE_SLOT(d_func(), void onLoaded(WRemoteData *))

    Q_PRIVATE_SLOT(d_func(), void onRefresh())
};

#include <private/WAccountBackend_p>

#endif // SK_NO_ACCOUNTBACKEND
#endif // WACCOUNTBACKEND_H
