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

#ifndef WACCOUNTLIST_H
#define WACCOUNTLIST_H

// Qt includes
#include <QObject>
#include <QVariant>

// Sk includes
#include <Sk>

#ifndef SK_NO_ACCOUNTLIST

// Forward declarations
class WAccountListPrivate;
class WPlaylist;

class SK_GUI_EXPORT WAccountList : public QObject, public WPrivatable
{
    Q_OBJECT

    Q_PROPERTY(QVariantList accounts READ accounts NOTIFY accountsChanged)

public:
    explicit WAccountList(QObject * parent = NULL);

public: // Interface
    // NOTE: An account the application logs in itself, it's always listed.
    Q_INVOKABLE void addAccount(const QString & id, QObject * account);

    // NOTE: Lists the backends that declare an account, the scripted ones log in the background.
    Q_INVOKABLE void load(const QStringList & ids);

    // NOTE: An account playlist can remove its tracks when its backend scripts 'remove'.
    Q_INVOKABLE bool canRemove(WPlaylist * playlist) const;

    Q_INVOKABLE void removeTracks(WPlaylist * playlist, const QVariantList & indexes) const;

signals:
    void accountsChanged();

public: // Properties
    QVariantList accounts() const;

private:
    W_DECLARE_PRIVATE(WAccountList)

    Q_PRIVATE_SLOT(d_func(), void onLoad())
};

#include <private/WAccountList_p>

#endif // SK_NO_ACCOUNTLIST
#endif // WACCOUNTLIST_H
