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

#include "WAccountPush.h"

#ifndef SK_NO_ACCOUNTPUSH

// Qt includes
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QSettings>
#include <QSysInfo>

// Sk includes
#include <WControllerFile>
#include <WControllerPlaylist>
#include <WAccount>
#include <WPlaylist>

//-------------------------------------------------------------------------------------------------
// Private
//-------------------------------------------------------------------------------------------------

WAccountPushPrivate::WAccountPushPrivate(WAccountPush * p) : WPrivate(p) {}

/* virtual */ WAccountPushPrivate::~WAccountPushPrivate()
{
    if (playlist) playlist->unregisterWatcher(this);
}

void WAccountPushPrivate::init(WAccount * account, WPlaylist * playlist, const QString & app,
                               const QString & urlDevice, const QString & urlPush,
                               const QString & urlRemove)
{
    Q_Q(WAccountPush);

    this->account  = account;
    this->playlist = playlist;

    this->app = app;

    this->urlDevice = urlDevice;
    this->urlPush   = urlPush;
    this->urlRemove = urlRemove;

    device = QSettings(getPath(), QSettings::IniFormat).value("id").toString();

    pending = false;

    // NOTE: The updates that follow each other become a single push.
    timer.setSingleShot(true);
    timer.setInterval(1000);

    QObject::connect(playlist, SIGNAL(tracksInserted(int, int)), q, SLOT(onInserted(int, int)));

    QObject::connect(playlist, SIGNAL(tracksMoved(const QList<int> &, int)),
                     q,        SLOT(onMoved(const QList<int> &, int)));

    QObject::connect(playlist, SIGNAL(trackUpdated(int)), q, SLOT(onUpdated(int)));

    QObject::connect(&timer, SIGNAL(timeout()), q, SLOT(onPush()));

    playlist->registerWatcher(this);

    registerDevice();
}

//-------------------------------------------------------------------------------------------------
// Private functions
//-------------------------------------------------------------------------------------------------

void WAccountPushPrivate::registerDevice()
{
    Q_Q(WAccountPush);

    QJsonObject body;

    body.insert("p_id",   device.isEmpty() ? QJsonValue() : QJsonValue(device));
    body.insert("p_app",  app);
    body.insert("p_name", QSysInfo::machineHostName());

    QNetworkReply * reply = account->post(urlDevice,
                                          QJsonDocument(body).toJson(QJsonDocument::Compact));

    QObject::connect(reply, SIGNAL(finished()), q, SLOT(onDevice()));
}

void WAccountPushPrivate::schedule()
{
    // NOTE: Loading from the disk inserts the tracks again, that's not a play.
    if (playlist->isLoading() == false) timer.start();
}

QString WAccountPushPrivate::getPath() const
{
    return wControllerFile->pathStorage() + "/device.ini";
}

//-------------------------------------------------------------------------------------------------
// Private slots
//-------------------------------------------------------------------------------------------------

void WAccountPushPrivate::onInserted(int index, int)
{
    if (index == 0) schedule();
}

void WAccountPushPrivate::onMoved(const QList<int> &, int to)
{
    if (to == 0) schedule();
}

void WAccountPushPrivate::onUpdated(int index)
{
    if (index == 0) schedule();
}

//-------------------------------------------------------------------------------------------------

void WAccountPushPrivate::onPush()
{
    Q_Q(WAccountPush);

    QString source = playlist->trackSource(0);

    if (source.isEmpty()) return;

    if (device.isEmpty())
    {
        pending = true;

        return;
    }

    QJsonObject body;

    body.insert("p_device", device);
    body.insert("p_key",    WControllerPlaylist::cleanSource(source));
    body.insert("p_url",    source);
    body.insert("p_title",  playlist->trackTitle(0));
    body.insert("p_cover",  playlist->trackCover(0));

    QNetworkReply * reply = account->post(urlPush,
                                          QJsonDocument(body).toJson(QJsonDocument::Compact));

    QObject::connect(reply, SIGNAL(finished()), q, SLOT(onPushed()));
}

//-------------------------------------------------------------------------------------------------

void WAccountPushPrivate::onDevice()
{
    Q_Q(WAccountPush);

    QNetworkReply * reply = static_cast<QNetworkReply *> (q->sender());

    if (reply->error()) return;

    // NOTE: The reply is the device id as a json string.
    device = QString::fromUtf8(reply->readAll()).remove('"');

    QSettings(getPath(), QSettings::IniFormat).setValue("id", device);

    if (pending == false) return;

    pending = false;

    onPush();
}

void WAccountPushPrivate::onRemove()
{
    QJsonObject body;

    body.insert("p_keys", QJsonArray::fromStringList(keys));
    body.insert("p_app",  app);

    account->post(urlRemove, QJsonDocument(body).toJson(QJsonDocument::Compact));

    keys.clear();
}

void WAccountPushPrivate::onPushed()
{
    Q_Q(WAccountPush);

    QNetworkReply * reply = static_cast<QNetworkReply *> (q->sender());

    // NOTE: The device was replaced by a newer one, we register again and push after.
    if (reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() != 404) return;

    device = QString();

    pending = true;

    registerDevice();
}

//-------------------------------------------------------------------------------------------------
// Protected WPlaylistWatcher reimplementation
//-------------------------------------------------------------------------------------------------

/* virtual */ void WAccountPushPrivate::beginTracksRemove(int first, int last)
{
    Q_Q(WAccountPush);

    // NOTE: A full playlist drops its last track before an insert, the push trims the server.
    if (playlist->isFull() && last == playlist->count() - 1) return;

    // NOTE: The tracks removed in a row are sent once.
    if (keys.isEmpty()) QTimer::singleShot(0, q, SLOT(onRemove()));

    for (int i = first; i <= last; i++)
    {
        keys.append(WControllerPlaylist::cleanSource(playlist->trackSource(i)));
    }
}

/* virtual */ void WAccountPushPrivate::playlistDestroyed() { playlist = NULL; }

//-------------------------------------------------------------------------------------------------
// Ctor / dtor
//-------------------------------------------------------------------------------------------------

WAccountPush::WAccountPush(WAccount * account, WPlaylist * playlist, const QString & app,
                           const QString & urlDevice, const QString & urlPush,
                           const QString & urlRemove, QObject * parent)
    : QObject(parent), WPrivatable(new WAccountPushPrivate(this))
{
    Q_D(WAccountPush); d->init(account, playlist, app, urlDevice, urlPush, urlRemove);
}

//-------------------------------------------------------------------------------------------------
// Properties
//-------------------------------------------------------------------------------------------------

WPlaylist * WAccountPush::playlist() const
{
    Q_D(const WAccountPush); return d->playlist;
}

#endif // SK_NO_ACCOUNTPUSH
