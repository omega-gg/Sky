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

#include "WAccountList.h"

#ifndef SK_NO_ACCOUNTLIST

// Qt includes
#include <QTimer>
#include <QJsonDocument>
#include <QJsonArray>

// Sk includes
#include <WControllerNetwork>
#include <WControllerDownload>
#include <WControllerPlaylist>
#include <WPlaylist>
#include <WAccountBackend>

//-------------------------------------------------------------------------------------------------
// Private
//-------------------------------------------------------------------------------------------------

WAccountListPrivate::WAccountListPrivate(WAccountList * p) : WPrivate(p) {}

void WAccountListPrivate::init() {}

//-------------------------------------------------------------------------------------------------
// Private functions
//-------------------------------------------------------------------------------------------------

QVariantMap WAccountListPrivate::getPlaylist(const QString & id, const QString & title,
                                             bool            feed) const
{
    QVariantMap playlist;

    playlist.insert("title", title);

    playlist.insert("source", WControllerPlaylist::createSource(id, "view", title.toLower()));

    playlist.insert("feed", feed);

    return playlist;
}

WBackendNetQuery WAccountListPrivate::getQueryRemove(WPlaylist * playlist, const QString & q) const
{
    if (playlist == NULL) return WBackendNetQuery();

    QString source = playlist->source();

    QString id = WControllerNetwork::extractUrlValue(source, "backend");

    if (objects.contains(id) == false) return WBackendNetQuery();

    WBackendNet * backend = wControllerPlaylist->backendFromId(id);

    if (backend == NULL) return WBackendNetQuery();

    QString label = WControllerNetwork::extractUrlValue(source, "label");

    WBackendNetQuery query = backend->createQuery("remove", label, q);

    backend->tryDelete();

    return query;
}

//-------------------------------------------------------------------------------------------------
// Private slots
//-------------------------------------------------------------------------------------------------

void WAccountListPrivate::onLoad()
{
    Q_Q(WAccountList);

    // NOTE: backendFromId processes events and can run this again, so we fill a local list.
    QVariantList list;

    foreach (const QString & id, ids)
    {
        WBackendNet * backend = wControllerPlaylist->backendFromId(id);

        QVariantMap account;

        if (backend) account = backend->getAccount();

        QObject * object = objects.value(id);

        if (object == NULL && account.value("login").toBool())
        {
            WAccountBackend * accountBackend = new WAccountBackend(id, q);

            accountBackend->load();

            object = accountBackend;

            objects.insert(id, object);
        }

        // NOTE: An account added by the application is always listed.
        if (object)
        {
            QVariantList playlists;

            // NOTE: The feeds come first, the label is the lowercased title.
            foreach (const QVariant & variant, account.value("feeds").toList())
            {
                playlists.append(getPlaylist(id, variant.toString(), true));
            }

            foreach (const QVariant & variant, account.value("playlists").toList())
            {
                playlists.append(getPlaylist(id, variant.toString(), false));
            }

            account.insert("id",    id);
            account.insert("title", (backend) ? backend->getTitle() : id);
            account.insert("cover", wControllerPlaylist->backendCoverFromId(id));

            account.insert("playlists", playlists);

            account.insert("account", QVariant::fromValue(object));

            list.append(account);
        }

        if (backend) backend->tryDelete();
    }

    accounts = list;

    emit q->accountsChanged();
}

//-------------------------------------------------------------------------------------------------
// Ctor / dtor
//-------------------------------------------------------------------------------------------------

/* explicit */ WAccountList::WAccountList(QObject * parent)
    : QObject(parent), WPrivatable(new WAccountListPrivate(this))
{
    Q_D(WAccountList); d->init();
}

//-------------------------------------------------------------------------------------------------
// Interface
//-------------------------------------------------------------------------------------------------

/* Q_INVOKABLE */ void WAccountList::addAccount(const QString & id, QObject * account)
{
    Q_D(WAccountList);

    d->objects.insert(id, account);

    // NOTE: The accounts of the application come first.
    d->ids.append(id);
}

/* Q_INVOKABLE */ void WAccountList::load(const QStringList & ids)
{
    Q_D(WAccountList);

    foreach (const QString & id, ids)
    {
        if (d->ids.contains(id) == false) d->ids.append(id);
    }

    // NOTE: Creating backends processes events, so we do it after the current call.
    QTimer::singleShot(0, this, SLOT(onLoad()));
}

/* Q_INVOKABLE */ bool WAccountList::canRemove(WPlaylist * playlist) const
{
    Q_D(const WAccountList);

    return d->getQueryRemove(playlist, QString()).isValid();
}

/* Q_INVOKABLE */ void WAccountList::removeTracks(WPlaylist          * playlist,
                                                  const QVariantList & indexes) const
{
    Q_D(const WAccountList);

    if (playlist == NULL) return;

    QJsonArray keys;

    foreach (const QVariant & index, indexes)
    {
        keys.append(WControllerPlaylist::cleanSource(playlist->trackSource(index.toInt())));
    }

    // NOTE: The keys are sent as a json list in 'q'.
    QString q = QJsonDocument(keys).toJson(QJsonDocument::Compact);

    WBackendNetQuery query = d->getQueryRemove(playlist, q);

    if (query.isValid() == false) return;

    WRemoteData * data = wControllerPlaylist->getData(query);

    connect(data, SIGNAL(loaded(WRemoteData *)), data, SLOT(deleteLater()));
}

//-------------------------------------------------------------------------------------------------
// Properties
//-------------------------------------------------------------------------------------------------

QVariantList WAccountList::accounts() const
{
    Q_D(const WAccountList); return d->accounts;
}

#endif // SK_NO_ACCOUNTLIST
