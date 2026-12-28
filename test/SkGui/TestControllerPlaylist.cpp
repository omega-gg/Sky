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
#include <WControllerNetwork>
#include <WControllerPlaylist>
#include <WPlaylist>
#include <WYamlReader>
#include <WZipper>

// Test includes
#include <Test.h>

typedef WControllerPlaylist Controller;

Q_DECLARE_METATYPE(WControllerPlaylist::Type)

class TestControllerPlaylist : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void generateSource_data();
    void generateSource();

    void simpleSource_data();
    void simpleSource();

    void createSource();

    void cleanSource_data();
    void cleanSource();

    void time   ();
    void context();

    void playerTime_data();
    void playerTime();

    void feed     ();
    void languages();
    void filters  ();

    void copyBackends();

    void textIsRedirect_data();
    void textIsRedirect();

    void urls_data();
    void urls();

    void vbmlUrl_data();
    void vbmlUrl();

    void extractTracks();

    void create();

    void vbmlHeader_data();
    void vbmlHeader();

    void vbmlType_data();
    void vbmlType();

    void vbmlSource_data();
    void vbmlSource();

    void vbmlDuration_data();
    void vbmlDuration();

    void vbmlDurationNodes();

    void vbmlDurationInteractive_data();
    void vbmlDurationInteractive();

    void vbmlTrackType ();
    void vbmlApplyTrack();

    void vbmlUri_data();
    void vbmlUri();

    void vbmlUriFromCode_data();
    void vbmlUriFromCode();

    void vbmlHash_data();
    void vbmlHash();

    void vbmlHashFromUrl();

    void vbmlTags     ();
    void vbmlSubtitles();
    void vbmlTemplate ();
    void vbmlSeed     ();

    void timeline();

    void paths();
};

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestControllerPlaylist::initTestCase()
{
    if (Controller::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER(WControllerPlaylist);
    }
}

//-------------------------------------------------------------------------------------------------

void TestControllerPlaylist::generateSource_data()
{
    QTest::addColumn<QString>("result");

    QTest::newRow("http://a.gg/b?c")   << "http://a.gg/b?c";
    QTest::newRow("file:///a/b")       << "file:///a/b";
    QTest::newRow("a.gg/b")            << "https://a.gg/b";
    QTest::newRow("vbml:abc")          << "vbml:abc";
    QTest::newRow("magnet:?xt=a")      << "magnet:?xt=a";

    // NOTE: A vbml website gives a vbml uri.
    QTest::newRow("https://vbml.tv/view/abc") << "vbml:abc";
    QTest::newRow("https://vbml.tv/abc")      << "vbml:abc";

    QTest::newRow("/a/b") << "file:///a/b";

#ifdef Q_OS_WIN
    QTest::newRow("c:\\a\\b") << "file:///c:/a/b";
    QTest::newRow("c:")       << "file:///c:/";
#endif
}

void TestControllerPlaylist::generateSource()
{
    QFETCH(QString, result);

    QCOMPARE(Controller::generateSource(QTest::currentDataTag()), result);
}

//-------------------------------------------------------------------------------------------------

void TestControllerPlaylist::simpleSource_data()
{
    QTest::addColumn<QString>("result");

    QTest::newRow("http://a.gg/b")         << "a.gg/b";
    QTest::newRow("https://www.a.gg/b?c")  << "a.gg/b";
    QTest::newRow("http://a.gg/www.b#c?d") << "a.gg/www.b";
    QTest::newRow("file:///a/b")           << "a/b";
    QTest::newRow("a.gg/b?c")              << "a.gg/b?c";
    QTest::newRow("vbml:abc")              << "vbml:abc";
    QTest::newRow("vbml:a//b")             << "vbml:a//b";
}

void TestControllerPlaylist::simpleSource()
{
    QFETCH(QString, result);

    QCOMPARE(Controller::simpleSource(QTest::currentDataTag()), result);
}

void TestControllerPlaylist::createSource()
{
    QCOMPARE(Controller::createSource("a", "search", "tracks"),
             QString("vbml:run?backend=a&method=search&label=tracks"));

    QString source = Controller::createSource("a", "search", "tracks", "b & c?", "5");

    // NOTE: The query is encoded so we can extract it afterwards.
    QCOMPARE(WControllerNetwork::extractUrlValue(source, "backend"), QString("a"));
    QCOMPARE(WControllerNetwork::extractUrlValue(source, "method"),  QString("search"));
    QCOMPARE(WControllerNetwork::extractUrlValue(source, "label"),   QString("tracks"));
    QCOMPARE(WControllerNetwork::extractUrlValue(source, "t"),       QString("5"));

    QString q = WControllerNetwork::extractUrlValue(source, "q");

    QCOMPARE(WControllerNetwork::decodeUrl(q), QString("b & c?"));

    QCOMPARE(Controller::simpleQuery(" a.b:c  d "), QString("a b c d"));

    QCOMPARE(Controller::queryFromText("youtube a b", "youtube"), QString("a b"));
}

//-------------------------------------------------------------------------------------------------

void TestControllerPlaylist::cleanSource_data()
{
    QTest::addColumn<QString>("result");

    QTest::newRow("http://a.gg")         << "http://a.gg";
    QTest::newRow("http://a.gg#t=1")     << "http://a.gg";
    QTest::newRow("http://a.gg#")        << "http://a.gg";
    QTest::newRow("a.torrent#1")         << "a.torrent#1";
    QTest::newRow("a.torrent#12&t=1")    << "a.torrent#12";
}

void TestControllerPlaylist::cleanSource()
{
    QFETCH(QString, result);

    QString url = QTest::currentDataTag();

    QCOMPARE(Controller::cleanSource(url), result);

    QVERIFY(Controller::cleanMatch(url, result));

    QVERIFY(Controller::cleanMatch(url, "b") == false);
}

//-------------------------------------------------------------------------------------------------

void TestControllerPlaylist::time()
{
    QCOMPARE(Controller::extractTime("http://a.gg"),       0);
    QCOMPARE(Controller::extractTime("http://a.gg", -1),   -1);
    QCOMPARE(Controller::extractTime("http://a.gg#t=5"),   5000);
    QCOMPARE(Controller::extractTime("http://a.gg#1&t=5"), 5000);

    QCOMPARE(Controller::applyTime("http://a.gg", 0),        QString("http://a.gg"));
    QCOMPARE(Controller::applyTime("http://a.gg", 5999),     QString("http://a.gg#t=5"));
    QCOMPARE(Controller::applyTime("http://a.gg#1", 5000),   QString("http://a.gg#1&t=5"));
    QCOMPARE(Controller::applyTime("http://a.gg#t=5", 7000), QString("http://a.gg#t=7"));
}

void TestControllerPlaylist::context()
{
    QCOMPARE(Controller::applyContext("http://a.gg", ""),      QString("http://a.gg"));
    QCOMPARE(Controller::applyContext("http://a.gg", "b"),     QString("http://a.gg#ctx=b"));
    QCOMPARE(Controller::applyContext("http://a.gg#t=1", "b"), QString("http://a.gg#t=1&ctx=b"));
}

//-------------------------------------------------------------------------------------------------

void TestControllerPlaylist::playerTime_data()
{
    QTest::addColumn<int>("msec");
    QTest::addColumn<int>("max");
    QTest::addColumn<QString>("result");

    QTest::newRow("none")    << -1       << -1 << "0:00";
    QTest::newRow("seconds") << 5999     << -1 << "0:05";
    QTest::newRow("minutes") << 754000   << -1 << "12:34";
    QTest::newRow("hours")   << 36610000 << -1 << "10:10:10";
    QTest::newRow("max")     << 36610000 << 5  << "10:10";
}

void TestControllerPlaylist::playerTime()
{
    QFETCH(int,     msec);
    QFETCH(int,     max);
    QFETCH(QString, result);

    QCOMPARE(Controller::getPlayerTime(msec, max), result);
}

//-------------------------------------------------------------------------------------------------

void TestControllerPlaylist::feed()
{
    QCOMPARE(Controller::getFeed("",            "http://a.gg/b"), QString());
    QCOMPARE(Controller::getFeed("/c",          "http://a.gg/b"), QString("http://a.gg/c"));
    QCOMPARE(Controller::getFeed("http://c.gg", "http://a.gg/b"), QString("http://c.gg"));
}

void TestControllerPlaylist::languages()
{
    QStringList languages = Controller::getLanguages();

    QVERIFY(languages.contains("English"));

    QCOMPARE(languages.removeDuplicates(), 0);
}

void TestControllerPlaylist::filters()
{
    // NOTE: We can open each extension of the filter.
    QString filter = Controller::getFilterFile().section(')', 0, 0);

    QStringList list = filter.mid(filter.indexOf('(') + 1).split(' ');

    QCOMPARE(list.count(), 24);

    foreach (const QString & string, list)
    {
        QString extension = string.mid(2);

        QVERIFY2(Controller::extensionIsMedia(extension) || Controller::extensionIsAscii(extension)
                 ||
                 extension == "torrent", qPrintable(extension));
    }

    QCOMPARE(Controller::getFilterSubtitle(), QString("Subtitles (*.srt)"));
}

void TestControllerPlaylist::copyBackends()
{
    QTemporaryDir dir;

    QString path = dir.path() + "/a";
    QString copy = dir.path() + "/b";

    QVERIFY(WControllerFile::createFolder(path));
    QVERIFY(WControllerFile::createFolder(copy));

    WControllerFile::writeFile(path + "/a.vbml", "a");
    WControllerFile::writeFile(path + "/a.txt",  "a");
    WControllerFile::writeFile(copy + "/b.vbml", "b");

    WControllerFileReply * reply = Controller::copyBackends(path, copy, true);

    QSignalSpy spy(reply, SIGNAL(complete(bool)));

    QVERIFY(spy.wait());

    QVERIFY(spy.first().first().toBool());

    QCOMPARE(QDir(copy).entryList(QDir::Files), QStringList("a.vbml"));
}

//-------------------------------------------------------------------------------------------------

void TestControllerPlaylist::textIsRedirect_data()
{
    QTest::addColumn<bool>("result");

    QTest::newRow("vbml:abc")         << true;
    QTest::newRow("http://b.gg")      << true;
    QTest::newRow("https://www.a.gg") << false;
    QTest::newRow("a b")              << false;
    QTest::newRow("")                 << false;
}

void TestControllerPlaylist::textIsRedirect()
{
    QFETCH(bool, result);

    QCOMPARE(Controller::textIsRedirect(QTest::currentDataTag(), "http://a.gg"), result);

    QVERIFY(Controller::textIsRedirect("vbml:abc", "vbml:abc") == false);
}

//-------------------------------------------------------------------------------------------------

void TestControllerPlaylist::urls_data()
{
    QTest::addColumn<QStringList>("types");

    QStringList video = QStringList() << "media" << "video";
    QStringList audio = QStringList() << "media" << "audio";

    QStringList markup = QStringList() << "ascii" << "markup";
    QStringList text   = QStringList() << "ascii" << "text";

    QTest::newRow("mp4")     << video;
    QTest::newRow("mkv")     << video;
    QTest::newRow("m3u8")    << (QStringList(video) << "m3u");
    QTest::newRow("mp3")     << audio;
    QTest::newRow("flac")    << audio;
    QTest::newRow("html")    << markup;
    QTest::newRow("json")    << markup;
    QTest::newRow("vbml")    << (QStringList(markup) << "vbml");
    QTest::newRow("txt")     << text;
    QTest::newRow("md")      << text;
    QTest::newRow("srt")     << QStringList("subtitle");
    QTest::newRow("m3u")     << QStringList("m3u");
    QTest::newRow("torrent") << QStringList("torrent");
    QTest::newRow("mp")      << QStringList();
    QTest::newRow("mp45")    << QStringList();
}

void TestControllerPlaylist::urls()
{
    QFETCH(QStringList, types);

    QString extension = QTest::currentDataTag();

    QCOMPARE(Controller::extensionIsMedia   (extension), types.contains("media"));
    QCOMPARE(Controller::extensionIsVideo   (extension), types.contains("video"));
    QCOMPARE(Controller::extensionIsAudio   (extension), types.contains("audio"));
    QCOMPARE(Controller::extensionIsAscii   (extension), types.contains("ascii"));
    QCOMPARE(Controller::extensionIsMarkup  (extension), types.contains("markup"));
    QCOMPARE(Controller::extensionIsText    (extension), types.contains("text"));
    QCOMPARE(Controller::extensionIsSubtitle(extension), types.contains("subtitle"));
    QCOMPARE(Controller::extensionIsM3u     (extension), types.contains("m3u"));
    QCOMPARE(Controller::extensionIsTorrent (extension), types.contains("torrent"));
    QCOMPARE(Controller::extensionIsVbml    (extension), types.contains("vbml"));

    QString url = "http://a.gg/b." + extension.toUpper() + "?c=d.e#f";

    QCOMPARE(Controller::urlIsMedia   (url), types.contains("media"));
    QCOMPARE(Controller::urlIsVideo   (url), types.contains("video"));
    QCOMPARE(Controller::urlIsAudio   (url), types.contains("audio"));
    QCOMPARE(Controller::urlIsAscii   (url), types.contains("ascii"));
    QCOMPARE(Controller::urlIsMarkup  (url), types.contains("markup"));
    QCOMPARE(Controller::urlIsText    (url), types.contains("text"));
    QCOMPARE(Controller::urlIsSubtitle(url), types.contains("subtitle"));
    QCOMPARE(Controller::urlIsM3u     (url), types.contains("m3u"));
    QCOMPARE(Controller::urlIsTorrent (url), types.contains("torrent"));
    QCOMPARE(Controller::urlIsVbmlFile(url), types.contains("vbml"));
    QCOMPARE(Controller::urlIsVbml    (url), types.contains("vbml"));

    QVERIFY(Controller::urlIsTorrent("magnet:?xt=a"));
}

//-------------------------------------------------------------------------------------------------

void TestControllerPlaylist::vbmlUrl_data()
{
    QTest::addColumn<bool>("vbml");
    QTest::addColumn<bool>("uri");
    QTest::addColumn<bool>("run");
    QTest::addColumn<bool>("connect");

    QTest::newRow("vbml:abc")                      << true  << true  << false << false;
    QTest::newRow("VBML:run?a")                    << true  << true  << true  << false;
    QTest::newRow("vbml:connect/1.2.3.4")          << true  << true  << false << true;
    QTest::newRow("https://vbml.tv/abc")           << true  << false << false << false;
    QTest::newRow("https://vbml.tv/connect/1.2.3") << true  << false << false << true;
    QTest::newRow("https://vbml.tv")               << true  << false << false << false;
    QTest::newRow("https://a.gg/connect")          << false << false << false << false;
}

void TestControllerPlaylist::vbmlUrl()
{
    QFETCH(bool, vbml);
    QFETCH(bool, uri);
    QFETCH(bool, run);
    QFETCH(bool, connect);

    QString url = QTest::currentDataTag();

    QCOMPARE(Controller::urlIsVbml       (url), vbml);
    QCOMPARE(Controller::urlIsVbmlUri    (url), uri);
    QCOMPARE(Controller::urlIsVbmlRun    (url), run);
    QCOMPARE(Controller::urlIsVbmlConnect(url), connect);
}

//-------------------------------------------------------------------------------------------------

void TestControllerPlaylist::extractTracks()
{
    WControllerPlaylistData data;

    data.applyFile("http://a.gg/a.mp4\nhttp://a.gg/b\nhttp://a.gg/c.mp3\n", "file:///a.txt");

    data.medias.append(data.medias.first());

    // NOTE: Without a backend we only have the medias.
    QCOMPARE(Controller::extractTracks(data), QStringList() << "http://a.gg/a.mp4"
                                                          << "http://a.gg/c.mp3");

    QVERIFY(Controller::extractPlaylists(data).isEmpty());
}

void TestControllerPlaylist::create()
{
    WLibraryFolder * folder = Controller::createFolder();

    QCOMPARE(folder->type(), WLibraryItem::Folder);

    folder->tryDelete();

    WPlaylist * playlist = Controller::createPlaylist(WLibraryItem::PlaylistFeed);

    QCOMPARE(playlist->type(), WLibraryItem::PlaylistFeed);

    playlist->tryDelete();
}

//-------------------------------------------------------------------------------------------------

void TestControllerPlaylist::vbmlHeader_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<int>("index");
    QTest::addColumn<QString>("version");

    QTest::newRow("vbml")       << "# vbml 1.0.6\n\n"      << 0  << "1.0.6";
    QTest::newRow("upper")      << "#VBML 1.0.6 a"         << 0  << "1.0.6";
    QTest::newRow("spaces")     << "\n#  vbml   1.0.6"     << 1  << "1.0.6";
    QTest::newRow("no version") << "# vbml\ntype: track\n" << 0  << "";
    QTest::newRow("hash")       << "#abc"                  << -1 << "";
    QTest::newRow("none")       << "vbml 1.0.6"            << -1 << "";
    QTest::newRow("empty")      << ""                      << -1 << "";
}

void TestControllerPlaylist::vbmlHeader()
{
    QFETCH(QString, text);
    QFETCH(int,     index);
    QFETCH(QString, version);

    QCOMPARE(Controller::vbmlHeader (text), index);
    QCOMPARE(Controller::vbmlVersion(text), version);

    QCOMPARE(Controller::textIsVbml(text), index != -1);

    QCOMPARE(Controller::textIsVbmlHash(text), text == "#abc");

    QCOMPARE(Controller::vbmlVersion(Controller::vbml()), Controller::versionApi());

    QVERIFY(Controller::vbml("a").endsWith(Controller::versionApi() + 'a'));
}

//-------------------------------------------------------------------------------------------------

void TestControllerPlaylist::vbmlType_data()
{
    QTest::addColumn<WControllerPlaylist::Type>("type");
    QTest::addColumn<bool>("track");
    QTest::addColumn<bool>("playlist");

    QTest::newRow("track")       << Controller::Track       << true  << false;
    QTest::newRow("live")        << Controller::Live        << true  << false;
    QTest::newRow("hub")         << Controller::Hub         << true  << false;
    QTest::newRow("channel")     << Controller::Channel     << true  << false;
    QTest::newRow("interactive") << Controller::Interactive << true  << false;
    QTest::newRow("playlist")    << Controller::Playlist    << false << true;
    QTest::newRow("feed")        << Controller::Feed        << false << true;
    QTest::newRow("index")       << Controller::Index       << false << false;
    QTest::newRow("backend")     << Controller::Backend     << false << false;
    QTest::newRow("none")        << Controller::Unknown     << false << false;
}

void TestControllerPlaylist::vbmlType()
{
    QFETCH(WControllerPlaylist::Type, type);
    QFETCH(bool, track);
    QFETCH(bool, playlist);

    QString string = QTest::currentDataTag();

    QCOMPARE(Controller::vbmlTypeFromString(string), type);

    QCOMPARE(Controller::vbmlType(Controller::vbml() + "type:  " + string.toUpper() + "\n"), type);

    QCOMPARE(Controller::vbmlTypeTrack   (type), track);
    QCOMPARE(Controller::vbmlTypePlaylist(type), playlist);

    QCOMPARE(Controller::vbmlType("title: a"), Controller::Unknown);
    QCOMPARE(Controller::vbmlType("type"),     Controller::Unknown);
}

//-------------------------------------------------------------------------------------------------

void TestControllerPlaylist::vbmlSource_data()
{
    QTest::addColumn<QString>("baseUrl");
    QTest::addColumn<QString>("result");

    QTest::newRow("/b")          << "http://a.gg" << "http://a.gg/b";
    QTest::newRow("b.mp4")       << "http://a.gg" << "http://a.gg/b.mp4";
    QTest::newRow("b.gg/c.mp4")  << "http://a.gg" << "b.gg/c.mp4";
    QTest::newRow("http://b.gg") << "http://a.gg" << "http://b.gg";
    QTest::newRow("b")           << "http://a.gg" << "b";
    QTest::newRow("c.mp4")       << "vbml:abc"    << "c.mp4";
}

void TestControllerPlaylist::vbmlSource()
{
    QFETCH(QString, baseUrl);
    QFETCH(QString, result);

    QString url = QTest::currentDataTag();

    QCOMPARE(Controller::vbmlSource(url, baseUrl), result);

    QCOMPARE(Controller::vbmlSourceSeed(url, "",  baseUrl), result);
    QCOMPARE(Controller::vbmlSourceSeed(url, "1", baseUrl), result + "#seed=1");
}

//-------------------------------------------------------------------------------------------------

void TestControllerPlaylist::vbmlDuration_data()
{
    QTest::addColumn<QByteArray>("array");
    QTest::addColumn<int>("result");

    QTest::newRow("duration") << QByteArray("duration: 10\nend: 5") << 10000;
    QTest::newRow("end")      << QByteArray("end: 1:00")            << 58000;
    QTest::newRow("none")     << QByteArray("a: b")                 << -1;
}

void TestControllerPlaylist::vbmlDuration()
{
    QFETCH(QByteArray, array);
    QFETCH(int,        result);

    WYamlReader reader(array);

    QCOMPARE(Controller::vbmlDuration(reader.node(), 2000, -1), result);
}

void TestControllerPlaylist::vbmlDurationNodes()
{
    WYamlReader reader("source:\n"
                       "    track:\n"
                       "        duration: 10\n"
                       "    track:\n"
                       "        at: 5\n"
                       "        end: 15\n"
                       "    track:\n"
                       "        source: a\n"
                       "empty: a\n");

    const WYamlNode * node = reader.at("source");

    QCOMPARE(Controller::vbmlDurationSource(*node),       20000);
    QCOMPARE(Controller::vbmlDurationSource(*node, 1000), 19000);

    QCOMPARE(Controller::vbmlDurationNodes(node->children), 20000);

    QCOMPARE(Controller::vbmlDurationNodes(QList<WYamlNode>(), 0, -1), -1);

    QCOMPARE(Controller::vbmlDurationSource(*(reader.at("empty")), 0, -1), -1);
}

//-------------------------------------------------------------------------------------------------

void TestControllerPlaylist::vbmlDurationInteractive_data()
{
    QTest::addColumn<QString>("url");
    QTest::addColumn<int>("result");

    QString text = "http://a.gg#ctx=";

    QTest::newRow("context") << "http://a.gg"                             << 11000;
    QTest::newRow("url")     << text + WZipper::compressBase64("a,b,a,b") << 22000;

    // NOTE: When the context of the url is invalid we use the one of the VBML.
    QTest::newRow("invalid") << text + WZipper::compressBase64("c")       << 11000;
}

void TestControllerPlaylist::vbmlDurationInteractive()
{
    QFETCH(QString, url);
    QFETCH(int,     result);

    WYamlReader reader("context: A,B\n"
                       "source:\n"
                       "    track:\n"
                       "        id: a\n"
                       "        duration: 10\n"
                       "    track:\n"
                       "        id: b\n"
                       "        duration: 1\n");

    QCOMPARE(Controller::vbmlDurationInteractive(reader.node(), url), result);

    WYamlReader readerEmpty("source: a");

    QCOMPARE(Controller::vbmlDurationInteractive(readerEmpty.node(), url), -1);
}

//-------------------------------------------------------------------------------------------------

void TestControllerPlaylist::vbmlTrackType()
{
    WYamlNode node("live");

    QCOMPARE(Controller::vbmlTrackType(node), WTrack::Live);

    WYamlNode child("type");

    child.value = "hub";

    node.append(child);

    QCOMPARE(Controller::vbmlTrackType(node), WTrack::Hub);
}

void TestControllerPlaylist::vbmlApplyTrack()
{
    WTrack track("http://a.gg", WTrack::Default);

    track.setType    (WTrack::Live);
    track.setTitle   ("title");
    track.setCover   ("cover");
    track.setAuthor  ("author");
    track.setFeed    ("feed");
    track.setDuration(1000);
    track.setDate    (QDateTime(QDate(2026, 1, 2), QTime(3, 4, 5)));

    // NOTE: We get the same track from its own VBML.
    WTrack result;

    Controller::vbmlApplyTrack(&result,
                             "vbml:" + WZipper::compressBase64(track.toVbml().toUtf8()));

    QCOMPARE(result.toMap(), track.toMap());

    QByteArray array = Controller::vbml("\n\nsource: http://b.gg").toUtf8();

    Controller::vbmlApplyTrack(&result, "vbml:" + WZipper::compressBase64(array));

    QCOMPARE(result.source(), QString("http://b.gg"));

    QCOMPARE(result.duration(), -1);
}

//-------------------------------------------------------------------------------------------------

void TestControllerPlaylist::vbmlUri_data()
{
    QTest::addColumn<QString>("result");

    QTest::newRow("vbml.tv/abc")            << "vbml:abc";
    QTest::newRow("vbml.tv/view/abc")       << "vbml:abc";
    QTest::newRow("vbml.tv/view/a.gg/b")    << "vbml://a.gg/b";
    QTest::newRow("vbml.tv/connect/abc")    << "vbml:connect/abc";
}

void TestControllerPlaylist::vbmlUri()
{
    QFETCH(QString, result);

    QCOMPARE(Controller::vbmlUriFromUrl(QTest::currentDataTag()), result);
}

//-------------------------------------------------------------------------------------------------

void TestControllerPlaylist::vbmlUriFromCode_data()
{
    QTest::addColumn<QString>("result");

    QTest::newRow("292268101110")    << "vbml:connect/192.168.1.10";
    QTest::newRow("292 268 101 110") << "vbml:connect/192.168.1.10";
    QTest::newRow("29226810111")     << "";
}

void TestControllerPlaylist::vbmlUriFromCode()
{
    QFETCH(QString, result);

    // FIXME: A code of 12 characters or more with less than 12 digits can read past the end.
    QCOMPARE(Controller::vbmlUriFromCode(QTest::currentDataTag()), result);
}

//-------------------------------------------------------------------------------------------------

void TestControllerPlaylist::vbmlHash_data()
{
    QTest::addColumn<QString>("result");

    QTest::newRow("#Abc")          << "abc";
    QTest::newRow(" # A-b c.d,1 ") << "abc.d,1";
    QTest::newRow("abc")           << "";
    QTest::newRow("")              << "";
}

void TestControllerPlaylist::vbmlHash()
{
    QFETCH(QString, result);

    QCOMPARE(Controller::vbmlHash(QTest::currentDataTag()), result);
}

void TestControllerPlaylist::vbmlHashFromUrl()
{
    QString uri = "vbml:" + WZipper::compressBase64("#Abc");

    QCOMPARE(Controller::vbmlHashFromUrl(uri), QString("abc"));

    QCOMPARE(Controller::vbmlHashFromUrl("https://vbml.tv/view/" + uri.mid(5)), QString("abc"));

    QCOMPARE(Controller::vbmlHashFromUrl("http://a.gg"), QString());

    uri = "vbml:" + WZipper::compressBase64(Controller::vbml().toUtf8());

    QCOMPARE(Controller::vbmlHashFromUrl(uri), QString());
}

//-------------------------------------------------------------------------------------------------

void TestControllerPlaylist::vbmlTags()
{
    WYamlReader reader("tags: |\n    a\n    12345678901\n    a\n");

    // NOTE: A tag has a maximum length of 10 characters.
    QCOMPARE(Controller::vbmlTags(reader.node()), QStringList() << "a" << "1234567890");
}

void TestControllerPlaylist::vbmlSubtitles()
{
    WYamlReader readerList("subtitles: |\n    a.srt\n    http://b.gg/b.srt\n");

    QList<WSubtitle> list = Controller::vbmlSubtitles(readerList.node(), "http://a.gg");

    QCOMPARE(list.count(), 2);

    QCOMPARE(list.at(0).source(), QString("http://a.gg/a.srt"));
    QCOMPARE(list.at(1).source(), QString("http://b.gg/b.srt"));

    WYamlReader readerNode("subtitles:\n"
                           "    subtitle:\n"
                           "        source: /a.srt\n"
                           "        title: English\n");

    list = Controller::vbmlSubtitles(readerNode.node(), "http://a.gg");

    QCOMPARE(list.count(), 1);

    QCOMPARE(list.first().source(), QString("http://a.gg/a.srt"));
    QCOMPARE(list.first().title (), QString("English"));

    WYamlReader readerEmpty("a: b");

    QVERIFY(Controller::vbmlSubtitles(readerEmpty.node(), "http://a.gg").isEmpty());
}

void TestControllerPlaylist::vbmlTemplate()
{
    WYamlReader reader("templates:\n"
                       "    template:\n"
                       "        id: a\n"
                       "    template:\n"
                       "        id: b\n"
                       "        title: Title\n"
                       "track:\n"
                       "    template: b\n"
                       "none:\n"
                       "    template: c\n");

    const WYamlNodeBase & node = reader.node();

    const WYamlNode * result = Controller::vbmlTemplate(node, *(reader.at("track")));

    QVERIFY(result);

    QCOMPARE(result->extractString("title"), QString("Title"));

    QVERIFY(Controller::vbmlTemplate(node, *(reader.at("none"))) == NULL);
    QVERIFY(Controller::vbmlTemplate(node, node)                 == NULL);
}

void TestControllerPlaylist::vbmlSeed()
{
    QByteArray array = "source:\n    a: 1\n    b: 2\n    c: 3\n    d: 4\n    e: 5\n";

    WYamlReader reader(array);

    const WYamlNode * node = reader.at("source");

    QList<WYamlNode> list = Controller::vbmlSeed(reader.node(), *node);

    QCOMPARE(list.count(), 5);

    QCOMPARE(list.first().key, QString("a"));

    WYamlReader readerSeed(array + "seed: 1\n");

    list = Controller::vbmlSeed(readerSeed.node(), *node);

    QCOMPARE(list.count(), 5);

    // NOTE: The same seed gives the same order.
    QList<WYamlNode> shuffled = node->shuffled(1);

    for (int i = 0; i < 5; i++)
    {
        QCOMPARE(list.at(i).key, shuffled.at(i).key);
    }
}

//-------------------------------------------------------------------------------------------------

void TestControllerPlaylist::timeline()
{
    WYamlReader reader("source:\n"
                       "    track:\n"
                       "        id: a\n"
                       "        duration: 10\n"
                       "    track:\n"
                       "        id: b\n"
                       "        at: 5\n"
                       "        end: 6\n"
                       "    track:\n"
                       "        id: 12345678901\n");

    QList<WControllerMediaSource> sources = WControllerMediaSource::extractSources(reader.node());

    QCOMPARE(sources.count(), 3);

    // NOTE: An id has a maximum length of 10 characters.
    QCOMPARE(sources.at(2).id, QString("1234567890"));

    QHash<QString, WControllerMediaSource *> hash = WControllerMediaSource::generateHash(sources);

    QStringList context = WControllerMediaSource::getContextList("A,a,none,b,tag,1234567890");

    QList<WControllerMediaObject> timeline
        = WControllerMediaSource::generateTimeline(hash, context, QStringList("tag"));

    // NOTE: We skip the same source twice in a row and the unknown tags.
    QCOMPARE(timeline.count(), 4);

    QCOMPARE(WControllerMediaSource::applyDurations(&timeline), 11000);

    QCOMPARE(timeline.at(0).id,       QString("a"));
    QCOMPARE(timeline.at(0).duration, 10000);
    QCOMPARE(timeline.at(1).at,       5000);
    QCOMPARE(timeline.at(1).duration, 1000);
    QCOMPARE(timeline.at(2).id,       QString("tag"));
    QCOMPARE(timeline.at(3).duration, 0);

    QVERIFY(timeline.at(2).media == NULL);

    timeline.clear();

    QCOMPARE(WControllerMediaSource::applyDurations(&timeline), -1);
}

//-------------------------------------------------------------------------------------------------

void TestControllerPlaylist::paths()
{
    QString path = wControllerFile->pathStorage();

    QCOMPARE(wControllerPlaylist->pathStorage    (), path + "/playlists");
    QCOMPARE(wControllerPlaylist->pathStorageTabs(), path + "/tabs");

    QVERIFY(wControllerPlaylist->thread());
}

W_TEST(TestControllerPlaylist)

#include "TestControllerPlaylist.moc"
