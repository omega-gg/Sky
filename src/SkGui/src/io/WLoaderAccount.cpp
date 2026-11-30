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

#include "WLoaderAccount.h"

#ifndef SK_NO_LOADERACCOUNT

// Qt includes
#include <QBuffer>
#include <QNetworkReply>
#include <QUrlQuery>
#include <QJsonDocument>
#include <QJsonArray>

// Sk includes
#include <WControllerApplication>
#include <WControllerDownload>
#include <WControllerPlaylist>
#include <WAccount>

//=================================================================================================
// WLoaderAccountPrivate
//=================================================================================================

WLoaderAccountPrivate::WLoaderAccountPrivate(WLoaderAccount * p) : WAbstractLoaderPrivate(p) {}

void WLoaderAccountPrivate::init(WAccount * account, const QString & url)
{
    this->account = account;
    this->url     = url;
}

//-------------------------------------------------------------------------------------------------
// Private slots
//-------------------------------------------------------------------------------------------------

void WLoaderAccountPrivate::onFinished()
{
    Q_Q(WLoaderAccount);

    QNetworkReply * reply = static_cast<QNetworkReply *> (q->sender());

    QBuffer * buffer = static_cast<QBuffer *> (replies.key(reply));

    replies.remove(buffer);

    if (reply->error())
    {
        q->setError(q->getData(buffer), reply->errorString());
    }
    else
    {
        // NOTE: The reply is a json array of urls, we turn it into a vbml playlist.
        QJsonArray urls = QJsonDocument::fromJson(reply->readAll()).array();

        QString vbml = WControllerPlaylist::vbml();

        Sk::bmlPair(vbml, "type",  "playlist",                          "\n\n");
        Sk::bmlPair(vbml, "title", reply->property("title").toString(), "\n\n");

        // NOTE: An empty list has no tracks block, like WPlaylist::toVbml.
        if (urls.isEmpty() == false)
        {
            Sk::bmlList(vbml, "tracks");

            QString tab = Sk::tabs(1);

            foreach (const QJsonValue & value, urls)
            {
                Sk::bmlValue(vbml, tab + value.toString());
            }
        }

        buffer->setData(vbml.toUtf8());
    }

    buffer->open(QIODevice::ReadOnly);

    q->complete(buffer);
}

//=================================================================================================
// WLoaderAccount
//=================================================================================================

WLoaderAccount::WLoaderAccount(WAccount * account, const QString & url, QObject * parent)
    : WAbstractLoader(new WLoaderAccountPrivate(this), parent)
{
    Q_D(WLoaderAccount); d->init(account, url);
}

//-------------------------------------------------------------------------------------------------
// Protected WAbstractLoader implementation
//-------------------------------------------------------------------------------------------------

/* virtual */ QIODevice * WLoaderAccount::load(WRemoteData * data)
{
    Q_D(WLoaderAccount);

    // NOTE: We skip the 'account:' prefix, the 'title' item names the playlist.
    QUrl url(d->url + '/' + data->url().mid(8));

    QUrlQuery query(url);

    QString title = query.queryItemValue("title", QUrl::FullyDecoded);

    query.removeQueryItem("title");

    url.setQuery(query);

    QNetworkReply * reply = d->account->get(url.toString());

    reply->setProperty("title", title);

    QBuffer * buffer = new QBuffer;

    d->replies.insert(buffer, reply);

    connect(reply, SIGNAL(finished()), this, SLOT(onFinished()));

    return buffer;
}

//-------------------------------------------------------------------------------------------------
// Protected WAbstractLoader reimplementation
//-------------------------------------------------------------------------------------------------

/* virtual */ void WLoaderAccount::abort(QIODevice * reply)
{
    Q_D(WLoaderAccount);

    QNetworkReply * networkReply = d->replies.take(reply);

    disconnect(networkReply, 0, this, 0);

    networkReply->abort();

    reply->open(QIODevice::ReadOnly);

    complete(reply);
}

#endif // SK_NO_LOADERACCOUNT
