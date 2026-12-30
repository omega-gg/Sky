//=================================================================================================
/*
    Copyright (C) 2015-2026 Sky kit authors. <http://omega.gg/Sky>

    Author: Benjamin Arnaud. <http://bunjee.me> <bunjee@omega.gg>

    This file is part of the tests for Sky kit.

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

// Sk includes
#include <WControllerMedia>
#include <WLoaderNetwork>

// Test includes
#include <Test.h>
#include <TestBackend.h>
#include <TestServer.h>

//-------------------------------------------------------------------------------------------------
// TestControllerMedia
//-------------------------------------------------------------------------------------------------

class TestControllerMedia : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase   ();
    void cleanupTestCase();

    void init   ();
    void cleanup();

    void properties();

    void generateSource_data();
    void generateSource     ();

    void getMediaFile_data();
    void getMediaFile     ();

    void getMedia       ();
    void getMediaCached ();
    void getMediaMode   ();
    void getMediaShared ();
    void getMediaNext   ();
    void getMediaNextMax();
    void getMediaReload ();
    void getMediaError  ();
    void getMediaInvalid();
    void getMediaHttp   ();
    void getMediaMax    ();

    void m3u_data();
    void m3u     ();

    void deleteReply ();
    void deleteLoaded();

    void clearMedia ();
    void clearMedias();

    void canDownload  ();
    void toVbml       ();
    void startDownload();

    void log();

private: // Functions
    WMediaReply * get(const QString & url, WAbstractBackend::SourceMode mode
                                           = WAbstractBackend::SourceDefault);

    bool wait(WMediaReply * reply);

    QString media(WMediaReply * reply);

private: // Variables
    TestServer * _server;
    TestLoader * _loader;

    // NOTE: The parent of our replies.
    QObject * _parent;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

WMediaReply * TestControllerMedia::get(const QString & url, WAbstractBackend::SourceMode mode)
{
    return wControllerMedia->getMedia(url, _parent, mode);
}

bool TestControllerMedia::wait(WMediaReply * reply)
{
    QSignalSpy spy(reply, SIGNAL(loaded(WMediaReply *)));

    return (reply->isLoaded() || spy.wait());
}

QString TestControllerMedia::media(WMediaReply * reply)
{
    return reply->medias().value(WAbstractBackend::QualityDefault);
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestControllerMedia::initTestCase()
{
    if (WControllerPlaylist::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER(WControllerPlaylist);
    }

    if (WControllerMedia::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER(WControllerMedia);
    }
}

void TestControllerMedia::cleanupTestCase()
{
    wControllerMedia->clearMedias();
}

void TestControllerMedia::init()
{
    _server = new TestServer;
    _loader = new TestLoader(_server->url(""));
    _parent = new QObject;

    wControllerMedia->clearMedias();
}

void TestControllerMedia::cleanup()
{
    delete _parent;
    delete _loader;
    delete _server;
}

//-------------------------------------------------------------------------------------------------

void TestControllerMedia::properties()
{
#ifdef SK_VLC
    QVERIFY(WControllerMedia::versionVlc().isEmpty() == false);
#else
    QVERIFY(WControllerMedia::versionFfmpeg().isEmpty() == false);
#endif

    QVERIFY(wControllerMedia->loader() == NULL);

    WLoaderNetwork loader;

    QSignalSpy spy(wControllerMedia, SIGNAL(loaderChanged()));

    for (int i = 0; i < 2; i++)
    {
        wControllerMedia->setLoader(&loader);
    }

    QCOMPARE(wControllerMedia->loader(), &loader);

    QCOMPARE(spy.count(), 1);

    _server->add("/source/a", "media: a.mp4");

    WMediaReply * reply = get("http://test.gg/source/a");

    QVERIFY(wait(reply));

    QCOMPARE(media(reply), QString("a.mp4"));

    wControllerMedia->setLoader(NULL);
}

void TestControllerMedia::generateSource_data()
{
    QTest::addColumn<QString>("url");
    QTest::addColumn<QString>("result");

    QTest::newRow("file")    << "/a.mp4"          << "/a.mp4";
    QTest::newRow("drive")   << "C:/a.mp4"        << "C:/a.mp4";
    QTest::newRow("scheme")  << "file:///a.mp4"   << "file:///a.mp4";
    QTest::newRow("host")    << "a.gg/a"          << "https://a.gg/a";
    QTest::newRow("http")    << "http://a.gg/a"   << "http://a.gg/a";
    QTest::newRow("magnet")  << "magnet:?a"       << "magnet:?a";

    QTest::newRow("vbml") << "https://vbml.a.gg/a"
                          << WControllerPlaylist::vbmlUriFromUrl("vbml.a.gg/a");
}

void TestControllerMedia::generateSource()
{
    QFETCH(QString, url);
    QFETCH(QString, result);

    QCOMPARE(WControllerMedia::generateSource(url), result);
}

//-------------------------------------------------------------------------------------------------

void TestControllerMedia::getMediaFile_data()
{
    QTest::addColumn<QString>("url");

    QTest::newRow("path")   << "/a.mp4";
    QTest::newRow("file")   << "file:///a.mp4";
    QTest::newRow("ftp")    << "ftp://a.gg/a";
    QTest::newRow("ip")     << "http://1.2.3.4:8000";
    QTest::newRow("magnet") << "magnet:?a";

    // NOTE: The backend doesn't have a query for this one.
    QTest::newRow("backend") << "http://test.gg/none";
}

void TestControllerMedia::getMediaFile()
{
    QFETCH(QString, url);

    WMediaReply * reply = get(url);

    QVERIFY(reply->isLoaded());

    QCOMPARE(reply->parent(), _parent);

    QCOMPARE(reply->url(), url);

    QCOMPARE(media(reply), url);

    QCOMPARE(reply->type      (), WTrack::Track);
    QCOMPARE(reply->typeSource(), WTrack::Track);

    QCOMPARE(reply->duration(), -1);
    QCOMPARE(reply->timeA   (), -1);
    QCOMPARE(reply->timeB   (), -1);
    QCOMPARE(reply->start   (),  0);

    QCOMPARE(reply->isVbml  (), false);
    QCOMPARE(reply->hasError(), false);
}

void TestControllerMedia::getMedia()
{
    QVERIFY(get(QString()) == NULL);

    _server->add("/source/a", "media: a.mp4\naudio: a.m4a");

    // NOTE: The controller is the parent by default.
    WMediaReply * reply = wControllerMedia->getMedia("http://test.gg/source/a");

    QCOMPARE(reply->parent(), wControllerMedia);

    QVERIFY(reply->isLoaded() == false);
    QVERIFY(wait(reply));

    QCOMPARE(reply->url      (), QString("http://test.gg/source/a"));
    QCOMPARE(reply->urlSource(), QString("http://test.gg/source/a"));

    QCOMPARE(media(reply), QString("a.mp4"));

    QCOMPARE(reply->audios().value(WAbstractBackend::QualityDefault), QString("a.m4a"));

    QCOMPARE(reply->type(), WTrack::Track);

    reply->setType      (WTrack::Live);
    reply->setTypeSource(WTrack::Hub);

    QCOMPARE(reply->type      (), WTrack::Live);
    QCOMPARE(reply->typeSource(), WTrack::Hub);

    delete reply;
}

void TestControllerMedia::getMediaCached()
{
    _server->add("/source/a", "media: a.mp4\naudio: a.m4a");

    QVERIFY(wait(get("http://test.gg/source/a")));

    // NOTE: The time is not a part of the url.
    WMediaReply * reply = get("http://test.gg/source/a#t=5");

    QVERIFY(reply->isLoaded());

    QCOMPARE(media(reply), QString("a.mp4"));

    QCOMPARE(reply->audios().value(WAbstractBackend::QualityDefault), QString("a.m4a"));

    QCOMPARE(_server->requests.count(), 1);
}

// NOTE: Each mode has its own sources.
void TestControllerMedia::getMediaMode()
{
    _server->add("/source/a",      "media: a.mp4");
    _server->add("/source/a/safe", "media: safe.mp4");

    QVERIFY(wait(get("http://test.gg/source/a")));

    WMediaReply * reply = wControllerMedia->getMedia("http://test.gg/source/a",
                                                     WAbstractBackend::SourceSafe);

    QVERIFY(wait(reply));

    QCOMPARE(media(reply), QString("safe.mp4"));

    delete reply;

    QCOMPARE(media(get("http://test.gg/source/a")), QString("a.mp4"));

    QCOMPARE(media(get("http://test.gg/source/a", WAbstractBackend::SourceSafe)),
             QString("safe.mp4"));
}

void TestControllerMedia::getMediaShared()
{
    QString url = "http://test.gg/source/a";

    // NOTE: We only share the query when we have a time.
    WMediaReply * replyA = wControllerMedia->getMedia(url, _parent,
                                                      WAbstractBackend::SourceDefault, 0);

    WMediaReply * replyB = wControllerMedia->getMedia(url, _parent,
                                                      WAbstractBackend::SourceDefault, 0);

    WMediaReply * replyC = wControllerMedia->getMedia(url, _parent,
                                                      WAbstractBackend::SourceSafe, 0);

    QTRY_COMPARE(_server->requests.count(), 1);

    _server->add("/source/a",      "media: a.mp4");
    _server->add("/source/a/safe", "media: safe.mp4");

    QVERIFY(wait(replyA));
    QVERIFY(wait(replyB));
    QVERIFY(wait(replyC));

    QCOMPARE(media(replyA), QString("a.mp4"));
    QCOMPARE(media(replyB), QString("a.mp4"));

    // FIXME: We don't compare the mode of the media that are loading.
    QEXPECT_FAIL("", "We get the media of the other mode", Continue);

    QCOMPARE(media(replyC), QString("safe.mp4"));
}

void TestControllerMedia::getMediaNext()
{
    _server->add("/source/a", "media: a.mp4\nnext: source/b");
    _server->add("/source/b", "media: b.mp4");

    WMediaReply * reply = get("http://test.gg/source/a");

    QVERIFY(wait(reply));

    QCOMPARE(media(reply), QString("b.mp4"));

    QCOMPARE(_server->requests.count(), 2);
}

void TestControllerMedia::getMediaNextMax()
{
    _server->add("/source/a", "media: a.mp4\nnext: source/a");

    WMediaReply * reply = get("http://test.gg/source/a");

    QVERIFY(wait(reply));

    QCOMPARE(media(reply), QString("a.mp4"));

    QCOMPARE(_server->requests.count(), 101);
}

void TestControllerMedia::getMediaReload()
{
    _server->add("/source/a", "media: a.mp4\nreload");

    WMediaReply * reply = get("http://test.gg/source/a");

    QVERIFY(wait(reply));

    QCOMPARE(media(reply), QString("a.mp4"));

    QCOMPARE(_server->requests.count(), 11);

    QPointer<WBackendNet> backend = _loader->findChild<WBackendNet *>();

    _loader->clearCache();

    QCoreApplication::sendPostedEvents(NULL, QEvent::DeferredDelete);

    // FIXME: We don't release the backend when it asks for a reload.
    QEXPECT_FAIL("", "The backend is not deleted", Continue);

    QVERIFY(backend == NULL);

    for (int i = 0; i < 10; i++)
    {
        if (backend) backend->tryDelete();
    }
}

void TestControllerMedia::getMediaError()
{
    TestBackend * backend = _loader->get("test");

    _server->add("/source/a", QByteArray(), "Content-Type: text/plain", "404 Not Found");

    WMediaReply * reply = get("http://test.gg/source/a");

    QVERIFY(wait(reply));

    QVERIFY(reply->hasError());

    QVERIFY(reply->error().isEmpty() == false);

    QVERIFY(reply->isLoaded() == false);

    QCOMPARE(backend->calls, QStringList("failed /source/a"));

    // NOTE: We don't keep the errors in the cache.
    _server->add("/source/a", "media: a.mp4");

    reply = get("http://test.gg/source/a");

    QVERIFY(wait(reply));

    QCOMPARE(media(reply), QString("a.mp4"));
}

void TestControllerMedia::getMediaInvalid()
{
    _server->add("/source/a", "invalid");

    WMediaReply * reply = get("http://test.gg/source/a");

    QVERIFY(wait(reply));

    QVERIFY(reply->hasError() == false);

    QCOMPARE(media(reply), QString());
}

// NOTE: An http url could be a VBML, so we load it.
void TestControllerMedia::getMediaHttp()
{
    _server->add("/a", "a");

    QString url = "http://localhost:" + QString::number(_server->serverPort()) + "/a";

    WMediaReply * reply = get(url);

    QVERIFY(reply->isLoaded() == false);
    QVERIFY(wait(reply));

    QCOMPARE(media(reply), url);
}

// NOTE: We keep the last 100 urls.
void TestControllerMedia::getMediaMax()
{
    for (int i = 0; i < 101; i++)
    {
        QString name = QString::number(i);

        _server->add("/source/" + name, "media: " + name.toUtf8() + ".mp4");

        QVERIFY(wait(get("http://test.gg/source/" + name)));
    }

    QVERIFY(get("http://test.gg/source/1")  ->isLoaded());
    QVERIFY(get("http://test.gg/source/100")->isLoaded());
    QVERIFY(get("http://test.gg/source/0")  ->isLoaded() == false);
}

//-------------------------------------------------------------------------------------------------

void TestControllerMedia::m3u_data()
{
    QTest::addColumn<QByteArray>("data");
    QTest::addColumn<QString>   ("result");

    // NOTE: The 'url' is the one of the m3u.
    QTest::newRow("empty") << QByteArray()                              << "0 url";
    QTest::newRow("files") << QByteArray("#EXTM3U\n#EXTINF:1,\na.ts\n") << "0 url";

    QByteArray stream = "#EXT-X-STREAM-INF:BANDWIDTH=1,RESOLUTION=";

    QTest::newRow("qualities") << "#EXTM3U\n" + stream + "640x360\nhttp://a.gg/a.m3u8\n"
                                              + stream + "1280x720,FRAME-RATE=30\n"
                                                         "http://a.gg/b.m3u8\n"
                               << "3 http://a.gg/a.m3u8 5 http://a.gg/b.m3u8";

    QTest::newRow("same") << "#EXTM3U\n" + stream + "640x360\nhttp://a.gg/a.m3u8\n"
                                         + stream + "640x360\nhttp://a.gg/b.m3u8\n"
                          << "3 http://a.gg/a.m3u8";

    QTest::newRow("unknown") << "#EXTM3U\n" + stream + "10x10\nhttp://a.gg/a.m3u8\n" << "0 url";

    QTest::newRow("media") << "#EXTM3U\n#EXT-X-MEDIA:TYPE=AUDIO\n"
                              + stream + "640x360\nhttp://a.gg/a.m3u8\n"
                           << "0 url";
}

void TestControllerMedia::m3u()
{
    QFETCH(QByteArray, data);
    QFETCH(QString,    result);

    _server->add("/a.m3u8", data);

    QString url = _server->url("/a.m3u8");

    WMediaReply * reply = get(url);

    QVERIFY(wait(reply));

    QMap<int, QString> medias;

    QHashIterator<WAbstractBackend::Quality, QString> i(reply->medias());

    while (i.hasNext())
    {
        i.next();

        medias.insert(i.key(), i.value());
    }

    QStringList list;

    foreach (int quality, medias.keys())
    {
        list.append(QString::number(quality) + ' ' + medias.value(quality).replace(url, "url"));
    }

    QCOMPARE(list.join(' '), result);
}

//-------------------------------------------------------------------------------------------------

void TestControllerMedia::deleteReply()
{
    WMediaReply * replyA = get("http://test.gg/source/a");
    WMediaReply * replyB = get("http://test.gg/source/a");

    delete replyA;

    _server->add("/source/a", "media: a.mp4");

    QVERIFY(wait(replyB));

    QCOMPARE(media(replyB), QString("a.mp4"));

    // NOTE: This cancels the query.
    delete get("http://test.gg/source/b");

    QTest::qWait(20);

    QVERIFY(get("http://test.gg/source/b")->isLoaded() == false);
}

void TestControllerMedia::deleteLoaded()
{
    _server->add("/source/a", "media: a.mp4");

    WMediaReply * reply = get("http://test.gg/source/a");

    QPointer<WMediaReply> pointer = reply;

    connect(reply, &WMediaReply::loaded, reply, &QObject::deleteLater);

    QTRY_VERIFY(pointer == NULL);

    QVERIFY(get("http://test.gg/source/a")->isLoaded());
}

void TestControllerMedia::clearMedia()
{
    _server->add("/source/a", "media: a.mp4");
    _server->add("/source/b", "media: b.mp4");

    QVERIFY(wait(get("http://test.gg/source/a")));
    QVERIFY(wait(get("http://test.gg/source/b")));

    wControllerMedia->clearMedia("http://test.gg/source/a#t=5");

    QPointer<WMediaReply> replyA = get("http://test.gg/source/a");
    QPointer<WMediaReply> replyB = get("http://test.gg/source/b");

    QVERIFY(replyA->isLoaded() == false);
    QVERIFY(replyB->isLoaded());

    // NOTE: This deletes the replies that are loading.
    wControllerMedia->clearMedia("http://test.gg/source/a");
    wControllerMedia->clearMedia("http://test.gg/source/b");

    QVERIFY(replyA == NULL);
    QVERIFY(replyB);
}

void TestControllerMedia::clearMedias()
{
    _server->add("/source/a", "media: a.mp4");

    QVERIFY(wait(get("http://test.gg/source/a")));

    QPointer<WMediaReply> reply = get("http://test.gg/source/b");

    wControllerMedia->clearMedias();

    QVERIFY(reply == NULL);

    QVERIFY(get("http://test.gg/source/a")->isLoaded() == false);
}

//-------------------------------------------------------------------------------------------------

void TestControllerMedia::canDownload()
{
#ifndef SK_NO_MEDIADOWNLOAD
    WMediaReply * reply = get("ftp://a.gg/a");

    QVERIFY(reply->canDownload());

    reply->setTypeSource(WTrack::Live);

    QVERIFY(reply->canDownload() == false);

    QVERIFY(get("file:///a.mp4")->canDownload() == false);
#endif
}

void TestControllerMedia::toVbml()
{
    _server->add("/source/a", "media: a.mp4\naudio: a.m4a");

    WMediaReply * reply = get("http://test.gg/source/a");

    QVERIFY(wait(reply));

    QCOMPARE(reply->toVbml(), WControllerPlaylist::vbml() + "type: media\n\n"
                                                            "medias:\n"
                                                            "    default: a.mp4\n\n"
                                                            "audios:\n"
                                                            "    default: a.m4a\n");
}

// NOTE: These don't start anything.
void TestControllerMedia::startDownload()
{
#ifndef SK_NO_MEDIADOWNLOAD
    QVERIFY(wControllerMedia->startDownload(NULL, QVariantMap(),
                                            WAbstractBackend::QualityDefault, false) == NULL);

    WMediaReply * reply = get("ftp://a.gg/a");

    QVERIFY(wControllerMedia->startDownload(reply, QVariantMap(),
                                            WAbstractBackend::Quality720, false) == NULL);

    // NOTE: There is no audio.
    QVERIFY(wControllerMedia->startDownload(reply, QVariantMap(),
                                            WAbstractBackend::QualityDefault, true) == NULL);
#endif
}

void TestControllerMedia::log()
{
#ifndef SK_VLC
    WControllerMedia::setLogVerbosity(-8);

    WControllerMedia::startLog();
#endif
}

W_TEST(TestControllerMedia)

#include "TestControllerMedia.moc"
