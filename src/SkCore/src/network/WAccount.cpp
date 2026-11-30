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

#include "WAccount.h"

#ifndef SK_NO_ACCOUNT

// Qt includes
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QSettings>

// Sk includes
#include <WControllerFile>
#include <WCrypter>

//-------------------------------------------------------------------------------------------------
// Static variables

// NOTE: The saved token is obfuscated, not encrypted: anyone with this key can read it.
static const quint64 ACCOUNT_KEY = 0x6a3f9c2e81d47b05;

//-------------------------------------------------------------------------------------------------
// Private
//-------------------------------------------------------------------------------------------------

WAccountPrivate::WAccountPrivate(WAccount * p) : WPrivate(p) {}

void WAccountPrivate::init()
{
    Q_Q(WAccount);

    manager = new QNetworkAccessManager(q);

    reply = NULL;

    connected = false;
    loading   = false;
    remember  = true;

    error = WAccount::ErrorNone;

    timer.setSingleShot(true);

    QObject::connect(manager, SIGNAL(finished(QNetworkReply *)),
                     q,       SLOT(onFinished(QNetworkReply *)));

    QObject::connect(&timer, SIGNAL(timeout()), q, SLOT(onRefresh()));
}

//-------------------------------------------------------------------------------------------------
// Private functions
//-------------------------------------------------------------------------------------------------

void WAccountPrivate::requestToken(const QString & grant, const QJsonObject & body)
{
    abort();

    access = QString();

    Q_Q(WAccount);

    reply = q->post(url + "/token?grant_type=" + grant,
                    QJsonDocument(body).toJson(QJsonDocument::Compact));

    setLoading(true);

    setError(WAccount::ErrorNone);
}

void WAccountPrivate::requestCheck()
{
    reply = manager->get(getRequest(urlCheck));
}

void WAccountPrivate::abort()
{
    if (reply == NULL) return;

    QNetworkReply * networkReply = reply;

    reply = NULL;

    networkReply->abort();
}

QNetworkRequest WAccountPrivate::getRequest(const QString & url) const
{
    QNetworkRequest request = QNetworkRequest(QUrl(url));

    request.setRawHeader("apikey", key.toUtf8());

    if (access.isEmpty() == false)
    {
        request.setRawHeader("Authorization", "Bearer " + access.toUtf8());
    }

    return request;
}

//-------------------------------------------------------------------------------------------------

void WAccountPrivate::setEmail(const QString & email)
{
    if (this->email == email) return;

    Q_Q(WAccount);

    this->email = email;

    emit q->emailChanged();
}

void WAccountPrivate::setConnected(bool connected)
{
    if (this->connected == connected) return;

    Q_Q(WAccount);

    this->connected = connected;

    emit q->connectedChanged();
}

void WAccountPrivate::setLoading(bool loading)
{
    if (this->loading == loading) return;

    Q_Q(WAccount);

    this->loading = loading;

    emit q->loadingChanged();
}

void WAccountPrivate::setError(WAccount::Error error)
{
    if (this->error == error) return;

    Q_Q(WAccount);

    this->error = error;

    emit q->errorChanged();
}

//-------------------------------------------------------------------------------------------------

void WAccountPrivate::clear()
{
    timer.stop();

    access = QString();
    token  = QString();

    setEmail(QString());

    save();

    setConnected(false);
    setLoading  (false);
}

void WAccountPrivate::save()
{
    QSettings settings(getPath(), QSettings::IniFormat);

    // NOTE: Without a session to remember, we leave nothing behind.
    if (remember == false || token.isEmpty())
    {
        settings.clear();

        return;
    }

    settings.setValue("email", email);
    settings.setValue("token", WCrypter(ACCOUNT_KEY).encryptToString(token));
}

QString WAccountPrivate::getPath() const
{
    return wControllerFile->pathStorage() + "/account.ini";
}

//-------------------------------------------------------------------------------------------------
// Private slots
//-------------------------------------------------------------------------------------------------

void WAccountPrivate::onFinished(QNetworkReply * networkReply)
{
    networkReply->deleteLater();

    // NOTE: We skip the replies we aborted.
    if (networkReply != reply) return;

    reply = NULL;

    int status = networkReply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();

    // NOTE: The server is unreachable, we keep the session for the next time.
    if (status == 0)
    {
        setLoading(false);

        setError(WAccount::ErrorNetwork);

        // NOTE: We retry the saved session in a minute.
        if (token.isEmpty() == false) timer.start(60000);

        return;
    }

    QJsonDocument document = QJsonDocument::fromJson(networkReply->readAll());

    // NOTE: The token reply comes before the check, it gives us the access token.
    if (access.isEmpty())
    {
        QJsonObject object = document.object();

        access = object.value("access_token").toString();

        if (status != 200 || access.isEmpty())
        {
            clear();

            setError(WAccount::ErrorCredentials);

            return;
        }

        // NOTE: The refresh token rotates, so we save the new one right away.
        token = object.value("refresh_token").toString();

        // NOTE: We refresh the session a minute before the access token expires.
        timer.start(qMax(object.value("expires_in").toInt() - 60, 60) * 1000);

        setEmail(object.value("user").toObject().value("email").toString());

        save();

        if (urlCheck.isEmpty() == false)
        {
            requestCheck();

            return;
        }
    }
    else if (status != 200 || document.array().isEmpty())
    {
        clear();

        setError(WAccount::ErrorAccess);

        return;
    }

    setLoading(false);

    setConnected(true);
}

void WAccountPrivate::onRefresh()
{
    QJsonObject body;

    body.insert("refresh_token", token);

    requestToken("refresh_token", body);
}

//-------------------------------------------------------------------------------------------------
// Ctor / dtor
//-------------------------------------------------------------------------------------------------

/* explicit */ WAccount::WAccount(QObject * parent)
    : QObject(parent), WPrivatable(new WAccountPrivate(this))
{
    Q_D(WAccount); d->init();
}

//-------------------------------------------------------------------------------------------------
// Interface
//-------------------------------------------------------------------------------------------------

/* Q_INVOKABLE */ void WAccount::load()
{
    Q_D(WAccount);

    QSettings settings(d->getPath(), QSettings::IniFormat);

    QString token = settings.value("token").toString();

    if (token.isEmpty()) return;

    d->token = WCrypter(ACCOUNT_KEY).decryptToString(token);

    d->setEmail(settings.value("email").toString());

    d->onRefresh();
}

/* Q_INVOKABLE */ void WAccount::login(const QString & email, const QString & password,
                                       bool            remember)
{
    Q_D(WAccount);

    d->remember = remember;

    QJsonObject body;

    body.insert("email",    email);
    body.insert("password", password);

    d->requestToken("password", body);
}

/* Q_INVOKABLE */ void WAccount::logout()
{
    Q_D(WAccount);

    d->abort();

    // NOTE: We revoke this session only, onFinished ignores the reply.
    if (d->access.isEmpty() == false)
    {
        d->manager->post(d->getRequest(d->url + "/logout?scope=local"), QByteArray());
    }

    d->clear();
}

//-------------------------------------------------------------------------------------------------

QNetworkReply * WAccount::get(const QString & url)
{
    Q_D(WAccount);

    return d->manager->get(d->getRequest(url));
}

QNetworkReply * WAccount::post(const QString & url, const QByteArray & json)
{
    Q_D(WAccount);

    QNetworkRequest request = d->getRequest(url);

    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    return d->manager->post(request, json);
}

//-------------------------------------------------------------------------------------------------
// Properties
//-------------------------------------------------------------------------------------------------

QString WAccount::url() const
{
    Q_D(const WAccount); return d->url;
}

void WAccount::setUrl(const QString & url)
{
    Q_D(WAccount);

    if (d->url == url) return;

    d->url = url;

    emit urlChanged();
}

QString WAccount::key() const
{
    Q_D(const WAccount); return d->key;
}

void WAccount::setKey(const QString & key)
{
    Q_D(WAccount);

    if (d->key == key) return;

    d->key = key;

    emit keyChanged();
}

QString WAccount::urlCheck() const
{
    Q_D(const WAccount); return d->urlCheck;
}

void WAccount::setUrlCheck(const QString & url)
{
    Q_D(WAccount);

    if (d->urlCheck == url) return;

    d->urlCheck = url;

    emit urlCheckChanged();
}

//-------------------------------------------------------------------------------------------------

QString WAccount::email() const
{
    Q_D(const WAccount); return d->email;
}

bool WAccount::isConnected() const
{
    Q_D(const WAccount); return d->connected;
}

bool WAccount::isLoading() const
{
    Q_D(const WAccount); return d->loading;
}

WAccount::Error WAccount::error() const
{
    Q_D(const WAccount); return d->error;
}

#endif // SK_NO_ACCOUNT
