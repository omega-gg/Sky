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

#include "WAccountBackend.h"

#ifndef SK_NO_ACCOUNTBACKEND

// Qt includes
#include <QJsonDocument>
#include <QJsonObject>
#include <QSettings>

// Sk includes
#include <WControllerFile>
#include <WControllerDownload>
#include <WControllerPlaylist>
#include <WCrypter>

//-------------------------------------------------------------------------------------------------
// Static variables

// NOTE: The saved session is obfuscated, not encrypted: anyone with this key can read it.
static const quint64 ACCOUNTBACKEND_KEY = 0x2c81f05e9a3d674b;

// NOTE: We retry a refresh that failed on the network after a minute.
static const int ACCOUNTBACKEND_RETRY = 60000;

//-------------------------------------------------------------------------------------------------
// Private
//-------------------------------------------------------------------------------------------------

WAccountBackendPrivate::WAccountBackendPrivate(WAccountBackend * p) : WPrivate(p) {}

/* virtual */ WAccountBackendPrivate::~WAccountBackendPrivate()
{
    if (backend) backend->tryDelete();
}

void WAccountBackendPrivate::init(const QString & id)
{
    Q_Q(WAccountBackend);

    this->id = id;

    // NOTE: We keep the backend loaded because it holds the session.
    backend = wControllerPlaylist->backendFromId(id);

    data = NULL;

    loading  = false;
    remember = true;

    timer.setSingleShot(true);

    QObject::connect(&timer, SIGNAL(timeout()), q, SLOT(onRefresh()));
}

//-------------------------------------------------------------------------------------------------
// Private functions
//-------------------------------------------------------------------------------------------------

void WAccountBackendPrivate::run(const QString & method)
{
    if (backend == NULL) return;

    Q_Q(WAccountBackend);

    abort();

    query = backend->createQuery(method, QString(), QString());

    if (query.isValid() == false)
    {
        setLoading(false);

        return;
    }

    data = WControllerPlaylist::getDataQuery(NULL, query, q);

    QObject::connect(data, SIGNAL(loaded(WRemoteData *)), q, SLOT(onLoaded(WRemoteData *)));

    setLoading(true);
}

void WAccountBackendPrivate::abort()
{
    if (data == NULL) return;

    delete data;

    data = NULL;
}

//-------------------------------------------------------------------------------------------------

void WAccountBackendPrivate::applyAccount(const QVariant & account)
{
    Q_Q(WAccountBackend);

    WBackendNetAccount reply;

    reply.account = account;

    backend->applyAccount(reply);

    this->account = account.toHash();

    save();

    emit q->accountChanged();
}

void WAccountBackendPrivate::save()
{
    Q_Q(WAccountBackend);

    QSettings settings(getPath(), QSettings::IniFormat);

    // NOTE: We only remember a connected session.
    if (remember == false || q->isConnected() == false)
    {
        settings.clear();

        return;
    }

    QJsonDocument document(QJsonObject::fromVariantHash(account));

    settings.setValue("account", WCrypter(ACCOUNTBACKEND_KEY)
                                 .encryptToString(document.toJson(QJsonDocument::Compact)));
}

//-------------------------------------------------------------------------------------------------

void WAccountBackendPrivate::setLoading(bool loading)
{
    if (this->loading == loading) return;

    Q_Q(WAccountBackend);

    this->loading = loading;

    emit q->loadingChanged();
}

void WAccountBackendPrivate::setError(const QString & error)
{
    if (this->error == error) return;

    Q_Q(WAccountBackend);

    this->error = error;

    emit q->errorChanged();
}

//-------------------------------------------------------------------------------------------------

QString WAccountBackendPrivate::getPath() const
{
    return wControllerFile->pathStorage() + "/account-" + id + ".ini";
}

//-------------------------------------------------------------------------------------------------
// Private slots
//-------------------------------------------------------------------------------------------------

void WAccountBackendPrivate::onLoaded(WRemoteData * data)
{
    Q_Q(WAccountBackend);

    QByteArray array = data->readAll();

    bool error = (data->hasError() && array.isEmpty());

    data->deleteLater();

    this->data = NULL;

    // NOTE: Without an answer we keep the session and try again later.
    if (error)
    {
        setLoading(false);

        if (q->isConnected()) timer.start(ACCOUNTBACKEND_RETRY);

        return;
    }

    WBackendNetAccount reply = backend->extractAccount(array, query);

    setError(reply.error);

    applyAccount(reply.account);

    if (reply.expiry.isValid())
    {
        // NOTE: We refresh the session a minute before it expires.
        qint64 msecs = QDateTime::currentDateTime().msecsTo(reply.expiry) - ACCOUNTBACKEND_RETRY;

        timer.start(qMax(msecs, (qint64) ACCOUNTBACKEND_RETRY));
    }

    if (reply.next.isEmpty())
    {
        setLoading(false);
    }
    else run(reply.next);
}

void WAccountBackendPrivate::onRefresh()
{
    run("refresh");
}

//-------------------------------------------------------------------------------------------------
// Ctor / dtor
//-------------------------------------------------------------------------------------------------

/* explicit */ WAccountBackend::WAccountBackend(const QString & id, QObject * parent)
    : QObject(parent), WPrivatable(new WAccountBackendPrivate(this))
{
    Q_D(WAccountBackend); d->init(id);
}

//-------------------------------------------------------------------------------------------------
// Interface
//-------------------------------------------------------------------------------------------------

/* Q_INVOKABLE */ void WAccountBackend::load()
{
    Q_D(WAccountBackend);

    if (d->backend == NULL) return;

    QSettings settings(d->getPath(), QSettings::IniFormat);

    QString string = settings.value("account").toString();

    if (string.isEmpty()) return;

    QByteArray json = WCrypter(ACCOUNTBACKEND_KEY).decryptToString(string).toUtf8();

    d->applyAccount(QJsonDocument::fromJson(json).object().toVariantHash());

    d->run("refresh");
}

/* Q_INVOKABLE */ void WAccountBackend::login(bool remember)
{
    Q_D(WAccountBackend);

    d->remember = remember;

    d->setError(QString());

    d->run("login");
}

/* Q_INVOKABLE */ void WAccountBackend::logout()
{
    Q_D(WAccountBackend);

    if (d->backend == NULL) return;

    d->abort();

    d->timer.stop();

    WBackendNetQuery query = d->backend->createQuery("logout", QString(), QString());

    // NOTE: We don't wait for the logout reply, the session is cleared right away.
    if (query.isValid())
    {
        WRemoteData * data = WControllerPlaylist::getDataQuery(NULL, query, this);

        connect(data, SIGNAL(loaded(WRemoteData *)), data, SLOT(deleteLater()));
    }

    d->setLoading(false);

    d->setError(QString());

    d->applyAccount(QVariant());
}

//-------------------------------------------------------------------------------------------------
// Properties
//-------------------------------------------------------------------------------------------------

bool WAccountBackend::isConnected() const
{
    Q_D(const WAccountBackend);

    return (d->account.isEmpty() == false && code().isEmpty());
}

bool WAccountBackend::isLoading() const
{
    Q_D(const WAccountBackend); return d->loading;
}

QString WAccountBackend::code() const
{
    Q_D(const WAccountBackend); return d->account.value("code").toString();
}

QString WAccountBackend::link() const
{
    Q_D(const WAccountBackend); return d->account.value("link").toString();
}

QString WAccountBackend::name() const
{
    Q_D(const WAccountBackend); return d->account.value("name").toString();
}

QString WAccountBackend::error() const
{
    Q_D(const WAccountBackend); return d->error;
}

#endif // SK_NO_ACCOUNTBACKEND
