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

#include "WLoaderWeb.h"

#ifndef SK_NO_LOADERWEB

// Qt includes
#include <QBuffer>
#include <QQmlComponent>
#include <QJsonDocument>
#include <QJsonObject>
#include <QWindow>
#ifdef Q_OS_ANDROID
#include <QCoreApplication>
#include <QJniObject>
#endif

// Sk includes
#include <WControllerApplication>
#include <WControllerDownload>
#include <WControllerDeclarative>

//-------------------------------------------------------------------------------------------------
// Static variables

static const int LOADERWEB_TIMEOUT = 30000; // 30 seconds
static const int LOADERWEB_IDLE    = 60000; //  1 minute

// NOTE: The view only has to pass the checks: no images, media or background traffic.
static const char * LOADERWEB_FLAGS = "--blink-settings=imagesEnabled=false "
                                      "--autoplay-policy=user-gesture-required --mute-audio "
                                      "--disable-background-networking";

// NOTE: Qt loads the web engine when we create our first view.
static const char * LOADERWEB_VIEW =
    "import QtWebView\n"
    "WebView\n"
    "{\n"
    "    signal loaded\n"
    "    signal result(int id, variant value)\n"
    "    visible: false\n"
    "    onLoadingChanged: function(request)\n"
    "    {\n"
    "        if (request.status == WebView.LoadSucceededStatus\n"
    "            ||\n"
    "            request.status == WebView.LoadFailedStatus) loaded()\n"
    "    }\n"
    "    function run(id, script)\n"
    "    {\n"
    "        runJavaScript(script, function(value) { result(id, value) })\n"
    "    }\n"
    "}\n";

// NOTE: An Anubis or a Cloudflare challenge.
static const char * LOADERWEB_PROBE = "!!document.getElementById('anubis_challenge')"
                                      " || document.title == 'Just a moment...'";

// NOTE: A synchronous request from the page, it returns '<status> <url> <text>'.
static const char * LOADERWEB_REQUEST =
    "(function(r){try{var x=new XMLHttpRequest();x.open(r.method,r.url,false);"
    "for(var k in r.headers)x.setRequestHeader(k,r.headers[k]);x.send(r.body);"
    "return x.status+' '+x.responseURL+' '+x.responseText}"
    "catch(e){return '0 '+r.url+' '+e}})(%1)";

//=================================================================================================
// WLoaderWebPrivate
//=================================================================================================

WLoaderWebPrivate::WLoaderWebPrivate(WLoaderWeb * p) : WAbstractLoaderPrivate(p) {}

void WLoaderWebPrivate::init()
{
    Q_Q(WLoaderWeb);

    view = NULL;

    current.reply = NULL;

    parked = false;
    retry  = false;

    id = 0;

    timer.setSingleShot(true);

    QObject::connect(&timer, SIGNAL(timeout()), q, SLOT(onTimeout()));

#ifdef Q_OS_WIN
    const char * name = "WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS";
#elif defined(Q_OS_LINUX) && defined(Q_OS_ANDROID) == false
    const char * name = "QTWEBENGINE_CHROMIUM_FLAGS";
#else
    const char * name = NULL;
#endif

    if (name && qEnvironmentVariableIsEmpty(name)) qputenv(name, LOADERWEB_FLAGS);
}

//-------------------------------------------------------------------------------------------------
// Private functions
//-------------------------------------------------------------------------------------------------

void WLoaderWebPrivate::next()
{
    if (queue.isEmpty())
    {
        // NOTE: We release the engine when we're idle.
        if (view) timer.start(LOADERWEB_IDLE);

        return;
    }

    current = queue.takeFirst();

    // NOTE: The scripts of the former query are skipped.
    id++;

    retry = false;

    timer.start(LOADERWEB_TIMEOUT);

    QString base = QUrl(current.url).adjusted(QUrl::RemovePath | QUrl::RemoveQuery
                                              |
                                              QUrl::RemoveFragment).toString();

    // NOTE: The view stays parked on the origin it has cleared, the next queries skip the page.
    if (parked && origin == base)
    {
        run(current.script);

        return;
    }

    origin = base;

    parked = false;

    load(current.url);
}

void WLoaderWebPrivate::load(const QString & url)
{
    if (view == NULL)
    {
        Q_Q(WLoaderWeb);

        QQmlComponent component(wControllerDeclarative->engine());

        component.setData(LOADERWEB_VIEW, QUrl());

        view = component.create();

        // NOTE: The query times out when Qt WebView is missing.
        if (view == NULL)
        {
            qWarning("WLoaderWebPrivate::load: Failed to create the view. %s.",
                     component.errorString().C_STR);

            return;
        }

        view->setParent(q);

        QObject::connect(view, SIGNAL(loaded()), q, SLOT(onLoaded()));

        QObject::connect(view, SIGNAL(result(int, const QVariant &)),
                         q,    SLOT(onResult(int, const QVariant &)));

        // NOTE: The backend shows its native window, the item only hides it inside a scene.
        QWindow * window = view->property("window").value<QWindow *>();

        if (window)
        {
            window->setVisible(false);

#ifdef Q_OS_ANDROID
            // NOTE android: The WebView is a foreign child window, Qt keeps its handle in a
            //               private property. We skip the images, the WebView is called from
            //               its own thread.
            QWindow * child = window->findChild<QWindow *>();

            if (child)
            {
                QJniObject webView(reinterpret_cast<jobject>
                                   (child->property("_q_foreignWinId").value<WId>()));

                if (webView.isValid())
                {
                    QNativeInterface::QAndroidApplication::runOnAndroidMainThread([webView]()
                    {
                        webView.callObjectMethod("getSettings",
                                                 "()Landroid/webkit/WebSettings;")
                               .callMethod<void>("setBlockNetworkImage", "(Z)V", true);
                    });
                }
            }
#endif
        }
    }

    view->setProperty("url", url);
}

void WLoaderWebPrivate::run(const QString & script)
{
    id++;

    QMetaObject::invokeMethod(view, "run", Q_ARG(QVariant, id), Q_ARG(QVariant, script));
}

void WLoaderWebPrivate::finish(const QByteArray & data, const QString & error)
{
    Q_Q(WLoaderWeb);

    QBuffer * buffer = static_cast<QBuffer *> (current.reply);

    current.reply = NULL;

    if (error.isEmpty() == false)
    {
        q->setError(q->getData(buffer), error);
    }

    buffer->setData(data);

    buffer->open(QIODevice::ReadOnly);

    q->complete(buffer);

    // NOTE: The completion may have started the next query already.
    if (current.reply == NULL) next();
}

//-------------------------------------------------------------------------------------------------
// Private slots
//-------------------------------------------------------------------------------------------------

void WLoaderWebPrivate::onLoaded()
{
    if (current.reply == NULL) return;

    if (parked) run(current.script);
    else        run(LOADERWEB_PROBE);
}

void WLoaderWebPrivate::onResult(int script, const QVariant & value)
{
    // NOTE: Only the last script counts, a former one may answer late.
    if (script != id || current.reply == NULL) return;

    if (parked == false)
    {
        // NOTE: A challenge navigates when it's done, so we wait for the next load.
        if (value.toBool()) return;

        // NOTE: We park on a light page of the origin, this ends the scripts of the page.
        parked = true;

        load(origin + "/robots.txt");

        return;
    }

    QString text = value.toString();

    int index = text.indexOf(' ');

    int status = text.left(index).toInt();

    int indexUrl = text.indexOf(' ', index + 1);

    QString url = text.mid(index + 1, indexUrl - index - 1);

    text.remove(0, indexUrl + 1);

    // NOTE: When the clearance has expired we pass the checks again, once.
    if (retry == false
        &&
        (status == 403 || status == 503 || text.contains("anubis_challenge")))
    {
        retry = true;

        parked = false;

        load(current.url);

        return;
    }

    // NOTE: The script fails when the page navigates while it runs.
    if (status == 0)
    {
        if (text.isEmpty()) finish(QByteArray(), "Request failed");
        else                finish(QByteArray(), text);

        return;
    }

    Q_Q(WLoaderWeb);

    // NOTE: The browser follows the redirections, we apply the final url.
    q->applyUrl(q->getData(current.reply), url);

    if (status >= 400)
    {
        finish(text.toUtf8(), "HTTP " + QString::number(status));
    }
    else finish(text.toUtf8(), QString());
}

void WLoaderWebPrivate::onTimeout()
{
    if (current.reply)
    {
        parked = false;

        finish(QByteArray(), "Timeout");

        return;
    }

    delete view;

    view = NULL;

    parked = false;
}

//=================================================================================================
// WLoaderWeb
//=================================================================================================

/* explicit */ WLoaderWeb::WLoaderWeb(QObject * parent)
    : WAbstractLoader(new WLoaderWebPrivate(this), parent)
{
    Q_D(WLoaderWeb); d->init();
}

//-------------------------------------------------------------------------------------------------
// Protected WAbstractLoader implementation
//-------------------------------------------------------------------------------------------------

/* virtual */ QIODevice * WLoaderWeb::load(WRemoteData * data)
{
    Q_D(WLoaderWeb);

    QJsonObject headers;

    foreach (const QString & string, Sk::split(data->header(), '\n'))
    {
        int index = string.indexOf(':');

        if (index == -1) continue;

        headers.insert(string.left(index).trimmed(), string.mid(index + 1).trimmed());
    }

    QString body = data->body();

    QString method = data->method();

    if (method.isEmpty())
    {
        if (body.isEmpty()) method = "GET";
        else                method = "POST";
    }

    QJsonObject request;

    request.insert("method",  method);
    request.insert("url",     data->url());
    request.insert("headers", headers);

    if (body.isEmpty() == false) request.insert("body", body);

    WLoaderWebQuery query;

    query.reply = new QBuffer;

    query.url = data->url();

    query.script = QString(LOADERWEB_REQUEST).arg(QJsonDocument(request)
                                                  .toJson(QJsonDocument::Compact));

    d->queue.append(query);

    if (d->current.reply == NULL) d->next();

    return query.reply;
}

//-------------------------------------------------------------------------------------------------
// Protected WAbstractLoader reimplementation
//-------------------------------------------------------------------------------------------------

/* virtual */ void WLoaderWeb::abort(QIODevice * reply)
{
    Q_D(WLoaderWeb);

    if (d->current.reply != reply)
    {
        for (int i = 0; i < d->queue.count(); i++)
        {
            if (d->queue.at(i).reply != reply) continue;

            d->queue.removeAt(i);

            break;
        }
    }
    else d->current.reply = NULL;

    // NOTE: When the data is deleted its reply is already cleared, there's nothing to complete.
    if (getData(reply))
    {
        reply->open(QIODevice::ReadOnly);

        complete(reply);
    }

    if (d->current.reply == NULL) d->next();
}

#endif // SK_NO_LOADERWEB
