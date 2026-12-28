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
#include <WControllerFile>
#include <WControllerPlaylist>

// Test includes
#include <Test.h>

typedef WControllerPlaylist Controller;

Q_DECLARE_METATYPE(WControllerPlaylist::Type)
Q_DECLARE_METATYPE(WTrack::Type)

class TestControllerPlaylistData : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void track_data();
    void track();

    void playlist    ();
    void playlistList();
    void playlistNone();

    void redirect_data();
    void redirect();

    void patch();

    void related_data();
    void related();

    void relatedRedirect_data();
    void relatedRedirect();

    void relatedPatch();

    void html     ();
    void htmlSlice();
    void htmlText ();
    void htmlVbml ();
    void htmlLink ();

    void m3u    ();
    void m3uLine();
    void m3uNone();

    void folder();
    void file  ();

    void generateUrl_data();
    void generateUrl();

    void benchHtml();

private: // Functions
    QByteArray vbml(const QString & text) const;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

QByteArray TestControllerPlaylistData::vbml(const QString & text) const
{
    return QString(Controller::vbml() + text).toUtf8();
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestControllerPlaylistData::initTestCase()
{
    if (Controller::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER(WControllerPlaylist);
    }
}

//-------------------------------------------------------------------------------------------------

void TestControllerPlaylistData::track_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<WTrack::Type>("type");
    QTest::addColumn<QString>("source");
    QTest::addColumn<int>("duration");

    QString url = "http://a.gg/b.vbml";

    QTest::newRow("origin") << "type: track\norigin: http://c.gg\nduration: 10"
                            << WTrack::Track << "http://c.gg" << -1;

    // NOTE: An origin with the url of the VBML is the same thing as no origin.
    QTest::newRow("same") << "type: live\norigin: https://www.a.gg/b.vbml\nsource: c.mp4"
                          << WTrack::Live << url << -1;

    QTest::newRow("lite") << "type: track" << WTrack::Lite << url << -1;

    QTest::newRow("source")   << "type: track\nsource: c.mp4\nduration: 10"
                              << WTrack::Track << url << 10000;

    QTest::newRow("end")      << "type: track\nsource: c.mp4\nat: 2\nend: 10"
                              << WTrack::Track << url << 8000;

    QTest::newRow("multiple") << "type: track\n"
                                 "source:\n"
                                 "    track:\n"
                                 "        source: c.mp4\n"
                                 "        duration: 10\n"
                                 "    track:\n"
                                 "        source: d.mp4\n"
                                 "        at: 1\n"
                                 "        end: 0:03\n"
                              << WTrack::Track << url << 12000;

    QTest::newRow("total")    << "type: track\n"
                                 "duration: 5\n"
                                 "source:\n"
                                 "    track:\n"
                                 "        source: c.mp4\n"
                                 "        duration: 10\n"
                              << WTrack::Track << url << 5000;

    QTest::newRow("channel")  << "type: channel\nsource: c.mp4"
                              << WTrack::Channel << url << 7 * 24 * 60 * 60 * 1000;

    QTest::newRow("interactive") << "type: interactive\n"
                                    "context: a,b,a\n"
                                    "source:\n"
                                    "    track:\n"
                                    "        id: a\n"
                                    "        source: c.mp4\n"
                                    "        duration: 10\n"
                                    "    track:\n"
                                    "        id: b\n"
                                    "        source: d.mp4\n"
                                    "        duration: 1\n"
                                 << WTrack::Interactive << url << 21000;
}

void TestControllerPlaylistData::track()
{
    QFETCH(QString,      text);
    QFETCH(WTrack::Type, type);
    QFETCH(QString,      source);
    QFETCH(int,          duration);

    text.append("\ntitle: Title\n"
                "cover: /cover.png\n"
                "author: Author\n"
                "feed: /feed\n"
                "date: 2026-01-02T03:04:05\n");

    WControllerPlaylistData data;

    data.applyVbml(vbml(text), "http://a.gg/b.vbml", "http://a.gg/b.vbml");

    QVERIFY(Controller::vbmlTypeTrack(data.type));

    QCOMPARE(data.title, QString("Title"));
    QCOMPARE(data.cover, QString("http://a.gg/cover.png"));

    QCOMPARE(data.tracks.count(), 1);

    const WTrack & track = data.tracks.first();

    QCOMPARE(track.type    (), type);
    QCOMPARE(track.state   (), WTrack::Default);
    QCOMPARE(track.source  (), source);
    QCOMPARE(track.title   (), QString("Title"));
    QCOMPARE(track.cover   (), QString("http://a.gg/cover.png"));
    QCOMPARE(track.author  (), QString("Author"));
    QCOMPARE(track.feed    (), QString("http://a.gg/feed"));
    QCOMPARE(track.duration(), duration);
    QCOMPARE(track.date    (), QDateTime(QDate(2026, 1, 2), QTime(3, 4, 5)));
}

//-------------------------------------------------------------------------------------------------

void TestControllerPlaylistData::playlist()
{
    WControllerPlaylistData data;

    data.applyVbml(vbml("type: playlist\n"
                        "origin: http://b.gg\n"
                        "title: Title\n"
                        "cover: cover.png\n"
                        "tracks:\n"
                        "    track:\n"
                        "        source: http://b.gg/a\n"
                        "        title: a\n"
                        "        cover: /a.png\n"
                        "        author: Author\n"
                        "        feed: /feed\n"
                        "        duration: 1000\n"
                        "        date: 2026-01-02T03:04:05\n"
                        "    live:\n"
                        "        title: b\n"
                        "    hub:\n"
                        "        title: c\n"
                        "    channel:\n"
                        "        title: d\n"
                        "    interactive:\n"
                        "        title: e\n"
                        "    none:\n"
                        "        title: f\n"), "http://a.gg", "http://a.gg");

    QCOMPARE(data.type,   Controller::Playlist);
    QCOMPARE(data.origin, QString("http://b.gg"));
    QCOMPARE(data.title,  QString("Title"));
    QCOMPARE(data.cover,  QString("http://a.gg/cover.png"));

    QCOMPARE(data.tracks.count(), 5);

    const WTrack & track = data.tracks.first();

    QCOMPARE(track.type    (), WTrack::Track);
    QCOMPARE(track.state   (), WTrack::Default);
    QCOMPARE(track.source  (), QString("http://b.gg/a"));
    QCOMPARE(track.title   (), QString("a"));
    QCOMPARE(track.cover   (), QString("http://a.gg/a.png"));
    QCOMPARE(track.author  (), QString("Author"));
    QCOMPARE(track.feed    (), QString("http://a.gg/feed"));
    QCOMPARE(track.duration(), 1000);
    QCOMPARE(track.date    (), QDateTime(QDate(2026, 1, 2), QTime(3, 4, 5)));

    // NOTE: There is nothing to load without a source.
    QCOMPARE(data.tracks.at(1).state(), WTrack::Loaded);

    QCOMPARE(data.tracks.at(1).type(), WTrack::Live);
    QCOMPARE(data.tracks.at(2).type(), WTrack::Hub);
    QCOMPARE(data.tracks.at(3).type(), WTrack::Channel);
    QCOMPARE(data.tracks.at(4).type(), WTrack::Interactive);
}

void TestControllerPlaylistData::playlistList()
{
    WControllerPlaylistData data;

    // NOTE: The playlist is the default type.
    data.applyVbml(vbml("tracks: |\n"
                        "    http://b.gg/a\n"
                        "    b.mp4\n"), "http://a.gg", "http://a.gg");

    QCOMPARE(data.type, Controller::Unknown);

    QCOMPARE(data.tracks.count(), 2);

    QCOMPARE(data.tracks.at(0).source(), QString("http://b.gg/a"));
    QCOMPARE(data.tracks.at(1).source(), QString("http://a.gg/b.mp4"));

    QCOMPARE(data.tracks.at(0).state(), WTrack::Default);

    QVERIFY(data.medias.isEmpty());
}

void TestControllerPlaylistData::playlistNone()
{
    // NOTE: Without a playlist the url itself could be a media.
    WControllerPlaylistData data;

    data.applyVbml("a\nb", "http://a.gg/b.png?c", "http://a.gg/b.png?c");

    QCOMPARE(data.medias.count(), 1);

    QCOMPARE(data.medias.first().url,   QString("http://a.gg/b.png?c"));
    QCOMPARE(data.medias.first().title, QString("b.png"));
    QCOMPARE(data.medias.first().cover, QString("http://a.gg/b.png?c"));

    WControllerPlaylistData dataRun;

    dataRun.applyVbml("a\nb", "vbml:run?a", "vbml:run?a");

    QVERIFY(dataRun.medias.isEmpty());
}

//-------------------------------------------------------------------------------------------------

void TestControllerPlaylistData::redirect_data()
{
    QTest::addColumn<QByteArray>("array");
    QTest::addColumn<QString>("origin");
    QTest::addColumn<QString>("source");

    QTest::newRow("url") << QByteArray("http://b.gg") << "http://b.gg" << "http://b.gg";
    QTest::newRow("uri") << QByteArray("vbml:abc")    << "vbml:abc"    << "vbml:abc";

    QTest::newRow("html") << QByteArray("<html><head><link rel=\"vbml\" href=\"/b.vbml\"/>"
                                        "</head></html>") << "http://a.gg/b.vbml" << "";

    QTest::newRow("hash") << QByteArray("#a b") << "" << "#a b";

    // NOTE: A single line of text is a search.
    QString search = Controller::createSource(QString(), "search", "tracks", "a b");

    QTest::newRow("search") << QByteArray(" a  b ") << search << search;
}

void TestControllerPlaylistData::redirect()
{
    QFETCH(QByteArray, array);
    QFETCH(QString,    origin);
    QFETCH(QString,    source);

    WControllerPlaylistData data;

    data.applyVbml(array, "http://a.gg", "http://a.gg");

    QCOMPARE(data.type,   Controller::Redirect);
    QCOMPARE(data.origin, origin);
    QCOMPARE(data.source, source);
}

void TestControllerPlaylistData::patch()
{
    QTest::ignoreMessage(QtWarningMsg, "WControllerPlaylist_patch: Patching.");

    // NOTE: The old names still work.
    WControllerPlaylistData data;

    data.applyVbml("# VBML 1.0.0\n\ntype: track\n\nsource: http://b.gg\n",
                   "http://a.gg", "http://a.gg");

    QCOMPARE(data.origin, QString("http://b.gg"));

    QTest::ignoreMessage(QtWarningMsg, "WControllerPlaylist_patch: Patching.");

    WControllerPlaylistData dataMedia;

    dataMedia.applyVbml("# VBML 1.0.5\n\ntype: track\n\nmedia: http://b.gg/a.mp4\n",
                        "http://a.gg", "http://a.gg");

    QCOMPARE(dataMedia.origin, QString());
    QCOMPARE(dataMedia.source, QString("http://b.gg/a.mp4"));

    QTest::ignoreMessage(QtWarningMsg, "WControllerPlaylist_patch: Patching.");

    WControllerPlaylistData dataPlaylist;

    dataPlaylist.applyVbml("# VBML 1.0.5\n\ntype: playlist\n\nsource: http://b.gg\n",
                           "http://a.gg", "http://a.gg");

    QCOMPARE(dataPlaylist.origin, QString("http://b.gg"));

    QTest::ignoreMessage(QtWarningMsg,
                         "WControllerPlaylistData::applyVbml: The required API is too high.");

    WControllerPlaylistData dataNew;

    dataNew.applyVbml("# VBML 9.0.0\n\ntype: playlist\n\ntitle: Title\n",
                      "http://a.gg", "http://a.gg");

    QCOMPARE(dataNew.title, QString("Title"));
}

//-------------------------------------------------------------------------------------------------

void TestControllerPlaylistData::related_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<int>("time");
    QTest::addColumn<WControllerPlaylist::Type>("type");
    QTest::addColumn<QString>("origin");
    QTest::addColumn<int>("currentTime");

    QString text = "type: track\nsource: a.mp4\nduration: 10";

    QTest::newRow("single")     << text << 5000
                                << Controller::Source << "http://a.gg/a.mp4" << 5000;
    QTest::newRow("single end") << text << 12000
                                << Controller::Unknown << "" << 2000;

    QTest::newRow("single none") << "type: track\nsource:\nduration: 10"
                                 << 0 << Controller::Unknown << "" << 0;

    QTest::newRow("single related") << text + "\nrelated: /b"
                                    << 0 << Controller::Redirect << "http://a.gg/b" << 0;

    text = "source:\n"
           "    track:\n"
           "        source: a.mp4\n"
           "        duration: 10\n"
           "    live:\n"
           "        source: b.mp4\n"
           "        at: 5\n"
           "        end: 15\n";

    QTest::newRow("first")  << text << 0     << Controller::Source  << "http://a.gg/a.mp4" << 0;
    QTest::newRow("second") << text << 12000 << Controller::Source  << "http://a.gg/b.mp4" << 2000;
    QTest::newRow("end")    << text << 25000 << Controller::Unknown << ""                  << 5000;

    QTest::newRow("at")       << text + "at: 10\n"
                              << 1000 << Controller::Source << "http://a.gg/b.mp4" << 1000;

    QTest::newRow("duration") << text + "duration: 5\n"
                              << 6000 << Controller::Unknown << "" << 1000;

    // NOTE: A hub never ends.
    QTest::newRow("hub") << text + "type: hub\n"
                         << 52000 << Controller::Source << "http://a.gg/b.mp4" << 2000;

    QTest::newRow("nested") << "source:\n"
                               "    track:\n"
                               "        source:\n"
                               "            track:\n"
                               "                source: a.mp4\n"
                               "                duration: 10\n"
                               "            track:\n"
                               "                source: b.mp4\n"
                               "                duration: 10\n"
                               "        duration: 20\n"
                            << 15000 << Controller::Source << "http://a.gg/b.mp4" << 5000;

    QTest::newRow("related") << "source:\n"
                                "    track:\n"
                                "        source: a.mp4\n"
                                "        related: /b\n"
                                "        duration: 10\n"
                             << 0 << Controller::Related << "http://a.gg/b" << 0;

    QTest::newRow("feed") << "source:\n"
                             "    track:\n"
                             "        feed: /b\n"
                             "        duration: 10\n"
                          << 0 << Controller::Related << "http://a.gg/b" << 0;

    text = "templates:\n"
           "    template:\n"
           "        id: a\n"
           "        source: a.mp4\n"
           "    template:\n"
           "        id: 1234567890\n"
           "        source: b.mp4\n"
           "source:\n"
           "    track:\n"
           "        duration: 10\n";

    // NOTE: An id has a maximum length of 10 characters.
    QTest::newRow("template") << text + "        template: 12345678901\n"
                              << 0 << Controller::Source << "http://a.gg/b.mp4" << 0;

    QTest::newRow("template none") << text + "        template: c\n"
                                   << 0 << Controller::Unknown << "" << 0;

    text = "type: interactive\n"
           "context: a,b,b,c,a\n"
           "source:\n"
           "    track:\n"
           "        id: a\n"
           "        source: a.mp4\n"
           "        duration: 10\n"
           "    track:\n"
           "        id: b\n"
           "        source: b.mp4\n"
           "        at: 5\n"
           "        end: 6\n";

    QTest::newRow("interactive")       << text << 10500 << Controller::Source
                                       << "http://a.gg/b.mp4" << 500;
    QTest::newRow("interactive again") << text << 12000 << Controller::Source
                                       << "http://a.gg/a.mp4" << 1000;

    QTest::newRow("interactive none")  << "type: interactive\nsource: a.mp4"
                                       << 1000 << Controller::Unknown << "" << 1000;

    QTest::newRow("no source")   << "type: track\nrelated: /b"
                                 << 1000 << Controller::Related << "http://a.gg/b" << 1000;

    // NOTE: Without a time we return the related of the whole track.
    QTest::newRow("no time")      << "source: a.mp4\nrelated: /b"
                                  << -1 << Controller::Related << "http://a.gg/b" << -1;
    QTest::newRow("no time none") << "source: a.mp4"
                                  << -1 << Controller::Unknown << "" << -1;
}

void TestControllerPlaylistData::related()
{
    QFETCH(QString,                   text);
    QFETCH(int,                       time);
    QFETCH(WControllerPlaylist::Type, type);
    QFETCH(QString,                   origin);
    QFETCH(int,                       currentTime);

    WControllerPlaylistData data;

    data.currentTime = time;

    data.applyRelated(vbml(text), "http://a.gg", "http://a.gg");

    QCOMPARE(data.type,        type);
    QCOMPARE(data.origin,      origin);
    QCOMPARE(data.currentTime, currentTime);
}

void TestControllerPlaylistData::relatedRedirect_data()
{
    QTest::addColumn<QByteArray>("array");
    QTest::addColumn<QString>("url");

    QTest::newRow("url") << QByteArray("http://b.gg") << "http://b.gg";

    QTest::newRow("html") << QByteArray("<html><head><link rel=\"vbml\" href=\"/b.vbml\"/>"
                                        "</head></html>") << "http://a.gg/b.vbml";

    QTest::newRow("origin") << vbml("origin: http://b.gg\nsource: a.mp4") << "http://b.gg";
}

void TestControllerPlaylistData::relatedRedirect()
{
    QFETCH(QByteArray, array);
    QFETCH(QString,    url);

    WControllerPlaylistData data;

    data.currentTime = 5000;

    data.applyRelated(array, "http://a.gg", "http://a.gg");

    QCOMPARE(data.type, Controller::Redirect);

    QCOMPARE(data.origin, Controller::createSource("vbml", "related", "tracks", url, "5"));
}

void TestControllerPlaylistData::relatedPatch()
{
    QTest::ignoreMessage(QtWarningMsg, "WControllerPlaylist_patch: Patching.");

    WControllerPlaylistData data;

    // NOTE: The time can be in the url.
    data.applyRelated("# VBML 1.0.5\n\ntype: track\n\nmedia: b.mp4\n",
                      "http://a.gg", "http://a.gg?t=5");

    QCOMPARE(data.type,        Controller::Source);
    QCOMPARE(data.origin,      QString("http://a.gg/b.mp4"));
    QCOMPARE(data.currentTime, 5000);

    QTest::ignoreMessage(QtWarningMsg,
                         "WControllerPlaylistData::applyRelated: The required API is too high.");

    WControllerPlaylistData dataNew;

    dataNew.applyRelated("# VBML 9.0.0\n\nrelated: /b\n", "http://a.gg", "http://a.gg");

    QCOMPARE(dataNew.origin, QString("http://a.gg/b"));

    // NOTE: The time of a channel depends on the current date.
    WControllerPlaylistData dataChannel;

    dataChannel.currentTime = 0;

    dataChannel.applyRelated(vbml("type: channel\nsource: b.mp4"), "http://a.gg", "http://a.gg");

    QCOMPARE(dataChannel.type,       Controller::Source);
    QCOMPARE(dataChannel.typeSource, WTrack::Channel);
    QCOMPARE(dataChannel.origin,     QString("http://a.gg/b.mp4"));
}

//-------------------------------------------------------------------------------------------------

void TestControllerPlaylistData::html()
{
    WControllerPlaylistData data;

    data.applyHtml("<html><head>\n"
                   "<title>Title</title>\n"
                   "<meta property='og:image' content='/cover.png'>\n"
                   "</head><body>\n"
                   "<a href=\"/b\">b</a>\n"
                   "<a href='c.mp4?d=1&amp;e=2#f'>c</a>\n"
                   "<a href=\"http://www.a.gg/b\">same</a>\n"
                   "<a>none</a>\n"
                   "<video src=http://d.gg/e.mp3></video>\n"
                   "</body></html>", "http://a.gg/a/index.html");

    QCOMPARE(data.title, QString("Title"));
    QCOMPARE(data.cover, QString("http://a.gg/cover.png"));

    QCOMPARE(data.sources.count(), 3);

    QCOMPARE(data.sources.at(0).url,   QString("http://a.gg/b"));
    QCOMPARE(data.sources.at(0).title, QString("b"));
    QCOMPARE(data.sources.at(1).url,   QString("http://a.gg/a/c.mp4?d=1&e=2"));
    QCOMPARE(data.sources.at(2).url,   QString("http://d.gg/e.mp3"));
    QCOMPARE(data.sources.at(2).title, QString("d.gg/e.mp3"));

    // NOTE: The medias are in both lists.
    QCOMPARE(data.medias.count(), 2);

    QCOMPARE(data.medias.at(0).title, QString("c.mp4"));
    QCOMPARE(data.medias.at(1).url,   QString("http://d.gg/e.mp3"));
}

void TestControllerPlaylistData::htmlSlice()
{
    WControllerPlaylistData data;

    data.addSlice("http://");
    data.addSlice("/v/", "/");

    data.applyHtml("<html><body><script>\n"
                   "var a = 'http://b.gg/a';\n"
                   "var b = \"/v/d/\";\n"
                   "</script></body></html>", "http://a.gg");

    QCOMPARE(data.sources.count(), 2);

    QCOMPARE(data.sources.at(0).url, QString("http://b.gg/a"));
    QCOMPARE(data.sources.at(1).url, QString("http://a.gg/v/d/"));

    // NOTE: Without a title we use the url.
    QCOMPARE(data.title, QString("a.gg"));
}

void TestControllerPlaylistData::htmlText()
{
    WControllerPlaylistData data;

    data.applyHtml("a http://b.gg/a, (https://c.gg/b.mp4) HTTP://d.gg vbml:abc. ", "http://a.gg");

    QCOMPARE(data.sources.count(), 4);

    QCOMPARE(data.sources.at(0).url, QString("http://b.gg/a"));
    QCOMPARE(data.sources.at(1).url, QString("https://c.gg/b.mp4"));
    QCOMPARE(data.sources.at(2).url, QString("HTTP://d.gg"));
    QCOMPARE(data.sources.at(3).url, QString("vbml:abc"));

    QCOMPARE(data.medias.count(), 1);

    WControllerPlaylistData dataMedia;

    dataMedia.applyHtml("a", "file:///a/b.png");

    QCOMPARE(dataMedia.sources.count(), 0);
    QCOMPARE(dataMedia.medias .count(), 1);

    QCOMPARE(dataMedia.medias.first().url,   QString("file:///a/b.png"));
    QCOMPARE(dataMedia.medias.first().title, QString("b.png"));
    QCOMPARE(dataMedia.medias.first().cover, QString("file:///a/b.png"));
}

void TestControllerPlaylistData::htmlVbml()
{
    WControllerPlaylistData data;

    data.applyHtml("a", "vbml:abc");

    QCOMPARE(data.type,   Controller::Redirect);
    QCOMPARE(data.origin, QString("vbml:abc"));

    WControllerPlaylistData dataVbml;

    dataVbml.applyHtml(vbml("type: playlist\n\ntitle: Title\n"), "http://a.gg");

    QCOMPARE(dataVbml.type,  Controller::Playlist);
    QCOMPARE(dataVbml.title, QString("Title"));

    WControllerPlaylistData dataLink;

    dataLink.applyHtml("<html><head><link rel='stylesheet' href='/a'/><link rel='vbml'/>"
                       "<link rel='VBML' href='/b.vbml'/></head></html>", "http://a.gg");

    QCOMPARE(dataLink.type,   Controller::Redirect);
    QCOMPARE(dataLink.origin, QString("http://a.gg/b.vbml"));
}

void TestControllerPlaylistData::htmlLink()
{
    QByteArray array = "<html><head><link rel='stylesheet' href='/a'/><link rel='vbml'/>"
                       "<link rel='vbml' href='/b.vbml'/></head></html>";

    QCOMPARE(WControllerPlaylistData::extractHtmlLink(array, "http://a.gg/c"),
             QString("http://a.gg/b.vbml"));

    QCOMPARE(WControllerPlaylistData::extractHtmlLink(array, "file:///a/index.html"),
             QString("file:///b.vbml"));

    QVERIFY(WControllerPlaylistData::extractHtmlLink("a", "http://a.gg").isEmpty());

    QByteArray head = "<head><meta charset=\"iso-8859-1\"></head>";

    QCOMPARE(WControllerPlaylistData::extractHtml(head + "\xe9"),
             head + QString::fromUtf8("é"));

    QCOMPARE(WControllerPlaylistData::extractHtml("\xc3\xa9"), QString::fromUtf8("é"));
}

//-------------------------------------------------------------------------------------------------

void TestControllerPlaylistData::m3u()
{
    WControllerPlaylistData data;

    data.applyM3u("#EXTM3U\n"
                  "#EXTINF:-1 tvg-name=\"a\" tvg-logo=\"http://a.gg/a.png\",A\n"
                  "http://a.gg/a.m3u8\n"
                  "#EXTINF:-1,B\n"
                  "file.mp4\n"
                  "#EXTINF:-1,C\n"
                  "http://a.gg/c.m3u8", "http://a.gg/list.m3u");

    // NOTE: We only support the http urls.
    QCOMPARE(data.tracks.count(), 2);

    QCOMPARE(data.tracks.at(0).source(), QString("http://a.gg/a.m3u8"));
    QCOMPARE(data.tracks.at(0).title (), QString("a"));
    QCOMPARE(data.tracks.at(0).cover (), QString("http://a.gg/a.png"));
    QCOMPARE(data.tracks.at(1).source(), QString("http://a.gg/c.m3u8"));

    QVERIFY(data.sources.isEmpty());
}

void TestControllerPlaylistData::m3uLine()
{
    WControllerPlaylistData data;

    data.applyM3u("#EXTM3U\r\n#EXTINF:-1,A\r\nhttp://a.gg/a.m3u8\r\n", "http://a.gg/list.m3u");

    QCOMPARE(data.tracks.count(), 1);

    // FIXME: With Windows line endings the url keeps the '\r'.
    QEXPECT_FAIL("", "The url keeps the carriage return.", Continue);

    QCOMPARE(data.tracks.first().source(), QString("http://a.gg/a.m3u8"));
}

void TestControllerPlaylistData::m3uNone()
{
    // NOTE: A stream is a media and not a list.
    WControllerPlaylistData data;

    data.applyM3u("#EXTM3U\n#EXT-X-STREAM-INF:BANDWIDTH=1\nhttp://a.gg/b.m3u8\n",
                  "http://a.gg/a.m3u8");

    QCOMPARE(data.tracks .count(), 0);
    QCOMPARE(data.sources.count(), 1);
    QCOMPARE(data.medias .count(), 1);

    QCOMPARE(data.sources.first().url, QString("http://a.gg/a.m3u8"));

    WControllerPlaylistData dataEmpty;

    dataEmpty.applyM3u("", "http://a.gg/a.m3u");

    QCOMPARE(dataEmpty.sources.count(), 1);
}

//-------------------------------------------------------------------------------------------------

void TestControllerPlaylistData::folder()
{
    QTemporaryDir dir;

    QString path = dir.path() + '/';

    foreach (const QString & name, QStringList() << "c.txt" << "B.mp3" << "a.mp4" << "a.vbml"
                                                 << "d.vbml" << "e.exe")
    {
        WControllerFile::writeFile(path + name, "a");
    }

    QVERIFY(WControllerFile::createFolder(path + "f"));

    QString url = WControllerFile::fileUrl(dir.path()) + '/';

    WControllerPlaylistData data;

    data.applyFolder(url);

    QCOMPARE(data.title, QFileInfo(dir.path()).fileName());

    // NOTE: The VBML replaces the media with the same name.
    QCOMPARE(data.medias.count(), 2);

    QCOMPARE(data.medias.at(0).url,   url + "a.vbml");
    QCOMPARE(data.medias.at(0).title, QString("a.mp4"));
    QCOMPARE(data.medias.at(1).url,   url + "B.mp3");

    QCOMPARE(data.files.count(), 2);

    QCOMPARE(data.files.at(0).url, url + "c.txt");
    QCOMPARE(data.files.at(1).url, url + "d.vbml");

    QCOMPARE(data.sources.count(), 2);

    QCOMPARE(data.sources.at(0).url,   url + "e.exe");
    QCOMPARE(data.sources.at(1).url,   url + "f");
    QCOMPARE(data.sources.at(1).title, QString("f"));

    WControllerPlaylistData dataEmpty;

    dataEmpty.applyFolder(url + "f");

    QCOMPARE(dataEmpty.title, QString("f"));

    QVERIFY(dataEmpty.medias.isEmpty());
}

void TestControllerPlaylistData::file()
{
    WControllerPlaylistData data;

    data.applyFile("a http://a.gg/a.\nhttp://a.gg/a\nhttps://www.a.gg/a\nfile:///b.mp4\n",
                   "file:///a/list.txt");

    QCOMPARE(data.title, QString("list.txt"));

    QCOMPARE(data.sources.count(), 2);

    QCOMPARE(data.sources.at(0).url, QString("http://a.gg/a"));
    QCOMPARE(data.sources.at(1).url, QString("file:///b.mp4"));

    QCOMPARE(data.medias.count(), 1);
}

//-------------------------------------------------------------------------------------------------

void TestControllerPlaylistData::generateUrl_data()
{
    QTest::addColumn<QString>("result");

    QTest::newRow("b")                << "http://a.gg/c/b";
    QTest::newRow("/b")               << "http://a.gg/b";
    QTest::newRow("//b.gg")           << "https://b.gg";
    QTest::newRow("http://b.gg#c")    << "http://b.gg";
    QTest::newRow("http:\\/\\/b.gg")  << "http://b.gg";
    QTest::newRow(" http://b.gg/ c ") << "http://b.gg/c";
    QTest::newRow("http%3A//b.gg")    << "http://b.gg";
    QTest::newRow("/b?c=1&amp;d=2")   << "http://a.gg/b?c=1&d=2";
}

void TestControllerPlaylistData::generateUrl()
{
    QFETCH(QString, result);

    QCOMPARE(WControllerPlaylistData::generateUrl(QTest::currentDataTag(),
                                                  "http://a.gg/c", "http://a.gg"), result);

    QCOMPARE(WControllerPlaylistData::generateTitle("http://a.gg/b", "a.gg"), QString("b"));
    QCOMPARE(WControllerPlaylistData::generateTitle("http://a.gg/b", "b.gg"), QString("a.gg/b"));
}

//-------------------------------------------------------------------------------------------------
// Benchmarks
//-------------------------------------------------------------------------------------------------

void TestControllerPlaylistData::benchHtml()
{
    QByteArray array = "<html><head><title>Title</title></head><body>";

    for (int i = 0; i < 100; i++)
    {
        array.append("<p><a href=\"/" + QByteArray::number(i) + "\">a</a></p>\n");
    }

    array.append("</body></html>");

    QBENCHMARK
    {
        WControllerPlaylistData data;

        data.addSlice("http");

        data.applyHtml(array, "http://a.gg");
    }
}

W_TEST(TestControllerPlaylistData)

#include "TestControllerPlaylistData.moc"
