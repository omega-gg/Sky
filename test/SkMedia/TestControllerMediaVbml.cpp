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
#include <WControllerApplication>
#include <WControllerMedia>
#include <WControllerNetwork>
#include <WZipper>

// Test includes
#include <Test.h>
#include <TestServer.h>

//-------------------------------------------------------------------------------------------------
// TestControllerMediaVbml
//-------------------------------------------------------------------------------------------------

class TestControllerMediaVbml : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void init   ();
    void cleanup();

    void source_data();
    void source     ();

    void sources_data();
    void sources     ();

    void sourcesEmpty();

    void data();

    void vbml       ();
    void origin     ();
    void originLoop ();
    void originCache();
    void html       ();

    void channel();

    void interactive_data();
    void interactive     ();

    void interactiveSwap();

    void benchTimeline();

private: // Functions
    // NOTE: This loads a VBML from our server.
    WMediaReply * load(const QByteArray & vbml, int currentTime = -1,
                       const QString & fragment = QString());

    bool wait(WMediaReply * reply);

    // NOTE: The media, its times, the duration and the start.
    QString text(WMediaReply * reply);

    QString media(WMediaReply * reply);

    // NOTE: The time and the title of each chapter.
    QString chapters(WMediaReply * reply);

    QString context(const QByteArray & text);

private: // Variables
    TestServer * _server;

    // NOTE: The parent of our replies.
    QObject * _parent;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

WMediaReply * TestControllerMediaVbml::load(const QByteArray & vbml, int currentTime,
                                            const QString    & fragment)
{
    _server->add("/a.vbml", WControllerPlaylist::vbml().toUtf8() + vbml);

    WMediaReply * reply = wControllerMedia->getMedia(_server->url("/a.vbml") + fragment, _parent,
                                                     WAbstractBackend::SourceDefault,
                                                     currentTime);

    wait(reply);

    return reply;
}

bool TestControllerMediaVbml::wait(WMediaReply * reply)
{
    QSignalSpy spy(reply, SIGNAL(loaded(WMediaReply *)));

    return (reply->isLoaded() || spy.wait());
}

QString TestControllerMediaVbml::text(WMediaReply * reply)
{
    return QString("%1 %2 %3 %4 %5").arg(media(reply)).arg(reply->timeA   ())
                                                      .arg(reply->timeB   ())
                                                      .arg(reply->duration())
                                                      .arg(reply->start   ());
}

QString TestControllerMediaVbml::media(WMediaReply * reply)
{
    return reply->medias().value(WAbstractBackend::QualityDefault).section('/', -1);
}

QString TestControllerMediaVbml::chapters(WMediaReply * reply)
{
    QStringList list;

    foreach (const WChapter & chapter, reply->chapters())
    {
        list.append(QString::number(chapter.time()) + ' ' + chapter.title());
    }

    return list.join(' ');
}

QString TestControllerMediaVbml::context(const QByteArray & text)
{
    return WZipper::compressBase64(text);
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestControllerMediaVbml::initTestCase()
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

void TestControllerMediaVbml::init()
{
    _server = new TestServer;
    _parent = new QObject;
}

void TestControllerMediaVbml::cleanup()
{
    delete _parent;
    delete _server;

    wControllerMedia->clearMedias();
}

//-------------------------------------------------------------------------------------------------

void TestControllerMediaVbml::source_data()
{
    QTest::addColumn<QByteArray>("vbml");
    QTest::addColumn<int>       ("type");
    QTest::addColumn<QString>   ("result");

    QByteArray source = "source: ftp://a.gg/a.mp4\n";

    // NOTE: Without the times we play the whole media.
    QTest::newRow("track") << "type: track\n" + source
                           << (int) WTrack::Track << "a.mp4 -1 -1 -1 0";
    QTest::newRow("live")  << "type: live\n"  + source
                           << (int) WTrack::Live << "a.mp4 -1 -1 -1 0";
    QTest::newRow("hub")   << "type: hub\n"   + source
                           << (int) WTrack::Hub << "a.mp4 -1 -1 -1 0";

    QTest::newRow("duration") << source + "duration: 0:10\n"
                              << (int) WTrack::Track << "a.mp4 0 10000 10000 0";

    QTest::newRow("at") << source + "at: 0:05\nend: 0:15\n"
                        << (int) WTrack::Track << "a.mp4 0 10000 10000 5000";

    QTest::newRow("atOnly") << source + "at: 0:05\n"
                            << (int) WTrack::Track << "a.mp4 -1 -1 -1 0";

    QTest::newRow("none") << QByteArray("title: a\n")
                          << (int) WTrack::Track << "a.vbml -1 -1 -1 0";
}

void TestControllerMediaVbml::source()
{
    QFETCH(QByteArray, vbml);
    QFETCH(int,        type);
    QFETCH(QString,    result);

    WMediaReply * reply = load(vbml);

    QVERIFY(reply->isLoaded());
    QVERIFY(reply->isVbml  ());

    QCOMPARE((int) reply->typeSource(), type);

    QCOMPARE(text(reply), result);
}

//-------------------------------------------------------------------------------------------------

void TestControllerMediaVbml::sources_data()
{
    QTest::addColumn<QByteArray>("vbml");
    QTest::addColumn<int>       ("currentTime");
    QTest::addColumn<QString>   ("result");

    // NOTE: 10 seconds, a gap of 5 seconds and 20 seconds.
    QByteArray list = "source:\n"
                      "    track:\n"
                      "        title: A\n"
                      "        duration: 0:10\n"
                      "        source: ftp://a.gg/a.mp4\n"
                      "    track:\n"
                      "        title: B\n"
                      "        duration: 0:05\n"
                      "    track:\n"
                      "        title: C\n"
                      "        at: 0:05\n"
                      "        end: 0:25\n"
                      "        source: ftp://a.gg/c.mp4\n";

    QTest::newRow("default") << list <<    -1 << "a.mp4 0 10000 35000 0";
    QTest::newRow("first")   << list <<  9999 << "a.mp4 0 10000 35000 0";
    QTest::newRow("last")    << list << 15000 << "c.mp4 15000 35000 35000 5000";
    QTest::newRow("end")     << list << 34999 << "c.mp4 15000 35000 35000 5000";

    // NOTE: The time of the root skips the first sources.
    QTest::newRow("at") << "at: 0:17\n" + list << 0 << "c.mp4 0 18000 18000 7000";

    QTest::newRow("duration") << "duration: 0:20\n" + list << 0
                              << "a.mp4 0 10000 20000 0";

    // NOTE: A hub starts again when it's finished.
    QByteArray hub = "source:\n"
                     "    hub:\n"
                     "        duration: 1:00:00\n"
                     "        source:\n"
                     "            track:\n"
                     "                duration: 0:10\n"
                     "                source: ftp://a.gg/a.mp4\n"
                     "            track:\n"
                     "                duration: 0:20\n"
                     "                source: ftp://a.gg/b.mp4\n";

    QTest::newRow("hub")      << hub <<     0 << "a.mp4 0 10000 3600000 0";
    QTest::newRow("hubLast")  << hub << 15000 << "b.mp4 10000 30000 3600000 0";
    QTest::newRow("hubAgain") << hub << 35000 << "a.mp4 30000 40000 3600000 0";

    QByteArray templates = "source:\n"
                           "    track:\n"
                           "        duration: 0:10\n"
                           "        template: a\n"
                           "templates:\n"
                           "    template:\n"
                           "        id: a\n"
                           "        source: ftp://a.gg/a.mp4\n";

    QTest::newRow("template") << templates << 0 << "a.mp4 0 10000 10000 0";
}

void TestControllerMediaVbml::sources()
{
    QFETCH(QByteArray, vbml);
    QFETCH(int,        currentTime);
    QFETCH(QString,    result);

    QCOMPARE(text(load(vbml, currentTime)), result);

    // NOTE: This one is in the cache.
    currentTime = qMax(0, currentTime);

    WMediaReply * reply = wControllerMedia->getMedia(_server->url("/a.vbml"), _parent,
                                                     WAbstractBackend::SourceDefault,
                                                     currentTime);

    QVERIFY(reply->isLoaded());

    QCOMPARE(text(reply), result);

    QCOMPARE(reply->currentTime(), currentTime);
}

//-------------------------------------------------------------------------------------------------

// NOTE: There is nothing to play between these two.
void TestControllerMediaVbml::sourcesEmpty()
{
    WMediaReply * reply = load("source:\n"
                               "    track:\n"
                               "        duration: 0:10\n"
                               "        source: ftp://a.gg/a.mp4\n"
                               "    track:\n"
                               "        duration: 0:05\n"
                               "    track:\n"
                               "        duration: 0:20\n"
                               "        source: ftp://a.gg/b.mp4\n", 12000);

    QCOMPARE(reply->timeA(), 10000);

    // FIXME: An empty source goes on until the end, so we never play the next one.
    QEXPECT_FAIL("", "The empty source is too long", Continue);

    QCOMPARE(reply->timeB(), 15000);
}

void TestControllerMediaVbml::data()
{
    WMediaReply * reply = load("source:\n"
                               "    track:\n"
                               "        title: A\n"
                               "        cover: a.png\n"
                               "        duration: 0:10\n"
                               "        source: ftp://a.gg/a.mp4\n"
                               "        ambient: ftp://a.gg/ambient.mp3\n"
                               "        subtitles: ftp://a.gg/a.srt\n"
                               "    track:\n"
                               "        title: B\n"
                               "        duration: 0:10\n"
                               "        source: ftp://a.gg/b.mp4\n", 0);

    QCOMPARE(chapters(reply), QString("0 A 10000 B"));

    QCOMPARE(reply->chapters().first().cover(), _server->url("/a.png"));

    QCOMPARE(reply->ambient(), QString("ftp://a.gg/ambient.mp3"));

    QCOMPARE(reply->subtitles().count(), 1);

    QCOMPARE(reply->subtitles().first().source(), QString("ftp://a.gg/a.srt"));

    QVERIFY(reply->canDownload() == false);

    QString vbml = reply->toVbml();

    QVERIFY(vbml.contains("title: B"));
    QVERIFY(vbml.contains("ambient: ftp://a.gg/ambient.mp3"));
    QVERIFY(vbml.contains("source: ftp://a.gg/a.srt"));
}

//-------------------------------------------------------------------------------------------------

// NOTE: A source can be another VBML.
void TestControllerMediaVbml::vbml()
{
    _server->add("/b.vbml", WControllerPlaylist::vbml().toUtf8() +
                            "at: 0:02\n"
                            "duration: 0:30\n"
                            "source: ftp://a.gg/b.mp4\n");

    QByteArray source = _server->url("/b.vbml").toUtf8();

    QByteArray data = "source:\n"
                      "    track:\n"
                      "        duration: 0:10\n"
                      "        source: ftp://a.gg/a.mp4\n"
                      "    track:\n"
                      "        duration: 0:20\n"
                      "        source: " + source + '\n';

    WMediaReply * reply = load(data, 15000);

    QCOMPARE(media(reply), QString("b.mp4"));

    QCOMPARE(reply->timeA   (), 10000);
    QCOMPARE(reply->duration(), 30000);
    QCOMPARE(reply->start   (),  2000);

    // FIXME: We take the duration of the second VBML, even when it's longer than the source.
    QEXPECT_FAIL("", "The source is too long", Continue);

    QCOMPARE(reply->timeB(), 30000);

    QCOMPARE(reply->urlSource(), QString("ftp://a.gg/b.mp4"));
}

void TestControllerMediaVbml::origin()
{
    _server->add("/b.vbml", WControllerPlaylist::vbml().toUtf8() +
                            "source: ftp://a.gg/b.mp4\nduration: 0:10\n");

    WMediaReply * reply = load("origin: " + _server->url("/b.vbml").toUtf8() + '\n');

    QCOMPARE(text(reply), QString("b.mp4 0 10000 10000 0"));
}

// NOTE: These two redirect to each other.
void TestControllerMediaVbml::originLoop()
{
    _server->add("/b.vbml", WControllerPlaylist::vbml().toUtf8() +
                            "origin: " + _server->url("/a.vbml").toUtf8() + '\n');

    WMediaReply * reply = load("origin: " + _server->url("/b.vbml").toUtf8() + '\n');

    QVERIFY(reply->isLoaded() == false);

    QCOMPARE(_server->requests.count(), 101);
}

void TestControllerMediaVbml::originCache()
{
    _server->add("/b.vbml", WControllerPlaylist::vbml().toUtf8() +
                            "source: ftp://a.gg/b.mp4\n"
                            "duration: 0:10\n"
                            "ambient: ftp://a.gg/ambient.mp3\n");

    WMediaReply * reply = wControllerMedia->getMedia(_server->url("/b.vbml"), _parent);

    QVERIFY(wait(reply));

    QCOMPARE(reply->ambient(), QString("ftp://a.gg/ambient.mp3"));

    reply = load("origin: " + _server->url("/b.vbml").toUtf8() + '\n');

    QCOMPARE(text(reply), QString("b.mp4 0 10000 10000 0"));

    // FIXME: We don't copy the ambient from the cache.
    QEXPECT_FAIL("", "The ambient is missing", Continue);

    QCOMPARE(reply->ambient(), QString("ftp://a.gg/ambient.mp3"));
}

void TestControllerMediaVbml::html()
{
    _server->add("/b.vbml", WControllerPlaylist::vbml().toUtf8() + "source: ftp://a.gg/b.mp4\n");

    _server->add("/a", "<html><head><link rel=\"vbml\" href=\"/b.vbml\"/></head></html>");

    QString url = "http://localhost:" + QString::number(_server->serverPort()) + "/a";

    WMediaReply * reply = wControllerMedia->getMedia(url, _parent);

    QVERIFY(wait(reply));

    QCOMPARE(media(reply), QString("b.mp4"));
}

//-------------------------------------------------------------------------------------------------

// NOTE: One source for each day of the week.
void TestControllerMediaVbml::channel()
{
    QByteArray data = "type: channel\n"
                      "timezone: Europe/Paris\n"
                      "source:\n";

    for (int i = 0; i < 7; i++)
    {
        data.append("    track:\n"
                    "        duration: 24:00:00\n"
                    "        source: ftp://a.gg/" + QByteArray::number(i) + ".mp4\n");
    }

    WMediaReply * reply = load(data);

    QDateTime date = WControllerApplication::currentDateUtc("Europe/Paris");

    int day = WControllerApplication::getMsecsWeek(date) / 86400000;

    QCOMPARE(text(reply), QString("%1.mp4 %2 %3 604800000 0").arg(day)
                                                             .arg( day      * 86400000)
                                                             .arg((day + 1) * 86400000));

    QCOMPARE(reply->type(), WTrack::Channel);

    QCOMPARE(reply->timeZone(), QString("Europe/Paris"));

    QVERIFY(reply->currentTime() >= reply->timeA() && reply->currentTime() < reply->timeB());
}

//-------------------------------------------------------------------------------------------------

static const char * VBML_INTERACTIVE = "type: interactive\n"
                                       "context: a,b\n"
                                       "source:\n"
                                       "    track:\n"
                                       "        id: a\n"
                                       "        end: 0:04\n"
                                       "        source: ftp://a.gg/a.mp4\n"
                                       "    track:\n"
                                       "        id: b\n"
                                       "        title: B\n"
                                       "        at: 0:05\n"
                                       "        end: 0:11\n"
                                       "        source: ftp://a.gg/b.mp4\n"
                                       "    track:\n"
                                       "        id: c\n"
                                       "        duration: 0:10\n"
                                       "        source: ftp://a.gg/c.mp4\n"
                                       "KEY: |\n"
                                       "    IF (EQUAL argument '1')\n"
                                       "        RETURN \"c,b\"\n"
                                       "    ELIF (EQUAL argument '2')\n"
                                       "        RETURN (LIST \"swap\" \"c,a\")\n"
                                       "    FI\n";

void TestControllerMediaVbml::interactive_data()
{
    QTest::addColumn<QByteArray>("context");
    QTest::addColumn<QString>   ("fragment");
    QTest::addColumn<int>       ("currentTime");
    QTest::addColumn<QString>   ("result");
    QTest::addColumn<QString>   ("id");
    QTest::addColumn<QByteArray>("contextNew");

    QByteArray empty;

    QTest::newRow("first") << empty << "" << 0
                           << "a.mp4 0 4000 10000 0" << "a" << QByteArray("a,b");

    QTest::newRow("second") << empty << "" << 5000
                            << "b.mp4 4000 10000 10000 5000" << "b" << QByteArray("a,b");

    // NOTE: We go back to the start.
    QTest::newRow("end") << empty << "" << 20000
                         << "a.mp4 0 4000 10000 0" << "a" << QByteArray("a,b");

    QTest::newRow("context") << QByteArray("a,c") << "&id=c" << 5000
                             << "c.mp4 4000 14000 14000 0" << "c" << QByteArray("a,c");

    QTest::newRow("contextInvalid") << QByteArray("d,e") << "" << 0
                                    << "a.mp4 0 4000 10000 0" << "a" << QByteArray("a,b");

    // NOTE: The time is wrong, so we go where the id is.
    QTest::newRow("id") << QByteArray("a,c") << "&id=c" << 0
                        << "c.mp4 4000 14000 14000 0" << "c" << QByteArray("a,c");

    QTest::newRow("idInvalid") << QByteArray("a,c") << "&id=d" << 5000
                               << "a.mp4 0 4000 14000 0" << "a" << QByteArray("a,c");

    // NOTE: We remove the sources that are there twice.
    QTest::newRow("redundant") << QByteArray("a,b,a,b") << "&id=a" << 12000
                               << "a.mp4 0 4000 10000 0" << "a" << QByteArray("a,b");

    // NOTE: The new sources start after the current one.
    QTest::newRow("argument") << QByteArray("a,b") << "&id=a&arg=key,1" << 1000
                              << "c.mp4 4000 14000 20000 0" << "c" << QByteArray("a,c,b");

    QTest::newRow("argumentInvalid") << QByteArray("a,b") << "&id=a&arg=none,1" << 1000
                                     << "a.mp4 0 4000 10000 0" << "a" << QByteArray("a,b");
}

void TestControllerMediaVbml::interactive()
{
    QFETCH(QByteArray, context);
    QFETCH(QString,    fragment);
    QFETCH(int,        currentTime);
    QFETCH(QString,    result);
    QFETCH(QString,    id);
    QFETCH(QByteArray, contextNew);

    if (context.isEmpty() == false) fragment.prepend("#ctx=" + this->context(context));

    WMediaReply * reply = load(VBML_INTERACTIVE, currentTime, fragment);

    QCOMPARE(text(reply), result);

    QCOMPARE(reply->contextId(), id);

    QCOMPARE(reply->context(), this->context(contextNew));

    QCOMPARE(reply->type(), WTrack::Interactive);

    // NOTE: The times have to stay inside of the media.
    QVERIFY(reply->currentTime() >= reply->timeA() && reply->currentTime() < reply->timeB());
}

// NOTE: We stay at the same time and change the sources from there.
void TestControllerMediaVbml::interactiveSwap()
{
    WMediaReply * reply = load(VBML_INTERACTIVE, 1000,
                               "#ctx=" + context("a,b") + "&id=a&arg=key,2");

    QCOMPARE(text(reply), QString("c.mp4 0 10000 14000 0"));

    QCOMPARE(reply->contextId(), QString("c"));

    QCOMPARE(reply->context(), context("c,a"));

    QCOMPARE(chapters(reply), QString("0 c 10000 a"));
}

//-------------------------------------------------------------------------------------------------

// NOTE: A long timeline, we play the last source.
void TestControllerMediaVbml::benchTimeline()
{
    QByteArray data = "source:\n";

    for (int i = 0; i < 100; i++)
    {
        data.append("    track:\n"
                    "        title: Title\n"
                    "        duration: 0:10\n"
                    "        source: ftp://a.gg/a.mp4\n");
    }

    QBENCHMARK
    {
        load(data, 999000);

        wControllerMedia->clearMedias();
    }
}

W_TEST(TestControllerMediaVbml)

#include "TestControllerMediaVbml.moc"
