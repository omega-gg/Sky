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
// Qt includes
#include <QTimer>

// Sk includes
#include <WControllerApplication>
#include <WControllerFile>
#include <WControllerPlaylist>
#include <WPlaylist>

// Test includes
#include <Test.h>
#include <TestServer.h>
#include "TestBackend.h"

//-------------------------------------------------------------------------------------------------
// TestControllerPlaylistLoad
//-------------------------------------------------------------------------------------------------

class TestControllerPlaylistLoad : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void init   ();
    void cleanup();

    void track       ();
    void trackMany   ();
    void trackNext   ();
    void trackReload ();
    void trackDefault_data();
    void trackDefault();
    void trackMedia  ();
    void trackVbml   ();
    void trackQuery  ();
    void trackAbort  ();
    void trackRemoved();

    void playlist         ();
    void playlistNext     ();
    void playlistLoop     ();
    void playlistReload   ();
    void playlistDefault_data();
    void playlistDefault  ();
    void playlistTrack    ();
    void playlistSearch   ();
    void playlistQuery    ();
    void playlistVbml     ();
    void playlistRedirect ();
    void playlistM3u      ();
    void playlistHtml     ();
    void playlistMedia    ();
    void playlistFiles    ();
    void playlistAbort    ();
    void playlistDestroyed();

    void folder       ();
    void folderNext   ();
    void folderDefault_data();
    void folderDefault();
    void folderBackend();
    void folderSearch ();
    void folderQuery  ();
    void folderUrls   ();
    void folderVbml   ();
    void folderHtml   ();
    void folderMedia  ();
    void folderFiles  ();
    void folderItems  ();
    void folderAbort  ();

    void item       ();
    void itemNext   ();
    void itemDefault_data();
    void itemDefault();
    void itemQuery  ();
    void itemUrl    ();
    void itemFile   ();
    void itemAbort  ();
    void itemSource ();
    void itemTypes  ();

    void abortQueries();

private: // Functions
    bool wait(WLibraryItem * item) const;

    bool waitTrack(WPlaylist * playlist) const;

    void addVbml(const QString & path, const QString & data);

    QStringList requests() const;

private: // Variables
    TestServer * _server;
    TestLoader * _loader;

    TestBackend * _backend;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

bool TestControllerPlaylistLoad::wait(WLibraryItem * item) const
{
    QSignalSpy spy(item, SIGNAL(queryCompleted()));

    return (item->queryIsLoading() == false || spy.wait());
}

bool TestControllerPlaylistLoad::waitTrack(WPlaylist * playlist) const
{
    QSignalSpy spy(playlist, SIGNAL(trackQueryCompleted()));

    return spy.wait();
}

void TestControllerPlaylistLoad::addVbml(const QString & path, const QString & data)
{
    _server->add(path, (WControllerPlaylist::vbml() + data).toUtf8());
}

QStringList TestControllerPlaylistLoad::requests() const
{
    QStringList list;

    foreach (const QByteArray & request, _server->requests)
    {
        list.append(QUrl(request.split(' ').at(1)).path());
    }

    return list;
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestControllerPlaylistLoad::initTestCase()
{
    if (WControllerPlaylist::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER(WControllerPlaylist);
    }

    // NOTE: Every url is a query when this is empty.
    sk->setApplicationUrl("http://app.gg");
}

void TestControllerPlaylistLoad::init()
{
    _server = new TestServer;
    _loader = new TestLoader(_server->url(""));

    _backend = _loader->get("test");
}

void TestControllerPlaylistLoad::cleanup()
{
    delete _loader;
    delete _server;
}

//-------------------------------------------------------------------------------------------------
// Tracks
//-------------------------------------------------------------------------------------------------

void TestControllerPlaylistLoad::track()
{
    _server->add("/track/a", "title: title\ncover: cover");

    WPlaylist playlist;

    playlist.addSource("http://test.gg/track/a");

    QSignalSpy spy(&playlist, SIGNAL(trackQueryEnded()));

    playlist.loadTrack(0);

    QVERIFY(playlist.trackIsLoading(0));

    QVERIFY(waitTrack(&playlist));

    QVERIFY(playlist.trackIsLoaded(0));

    QCOMPARE(playlist.trackTitle (0), QString("title"));
    QCOMPARE(playlist.trackCover (0), QString("cover"));
    QCOMPARE(playlist.trackSource(0), QString("http://test.gg/track/a"));

    QCOMPARE(spy.count(), 1);

    QCOMPARE(_backend->calls, QStringList() << "track /track/a");

    // NOTE: A loaded track is only loaded again with a reload.
    playlist.loadTrack(0);

    QVERIFY(playlist.trackIsLoaded(0));

    // NOTE: The last update is too recent.
    playlist.reloadTrack(0, 60000);

    QVERIFY(playlist.trackIsLoaded(0));

    _server->add("/track/a", "title: new");

    playlist.reloadTrack(0);

    QVERIFY(waitTrack(&playlist));

    QCOMPARE(playlist.trackTitle(0), QString("new"));

    QCOMPARE(requests().count(), 2);
}

void TestControllerPlaylistLoad::trackMany()
{
    WPlaylist playlist;

    for (int i = 0; i < 5; i++)
    {
        QString name = QString::number(i);

        _server->add("/track/" + name, "title: " + name.toUtf8());

        playlist.addSource("http://test.gg/track/" + name);
    }

    playlist.loadTracks(-1, 1);
    playlist.loadTracks(3, 0);

    playlist.loadTracks       (3, 9);
    playlist.loadTracksBetween(0, 2);

    QTRY_COMPARE(requests().count(), 4);

    QTRY_COMPARE(_backend->calls.count(), 4);

    QTRY_VERIFY(playlist.trackIsLoaded(4));

    QVERIFY(playlist.trackIsDefault(2));

    _server->requests.clear();

    playlist.reloadTracks(-1, 1);

    playlist.reloadTracks       (0, 1);
    playlist.reloadTracksBetween(3, 2);

    QTRY_COMPARE(requests().count(), 3);

    playlist.abortTracks();
}

void TestControllerPlaylistLoad::trackNext()
{
    _server->add("/track/a", "title: title\nnext: track/b");
    _server->add("/track/b", "cover: cover");

    WPlaylist playlist;

    playlist.addSource("http://test.gg/track/a", true);

    QVERIFY(waitTrack(&playlist));

    // NOTE: Each query completes the track.
    QCOMPARE(playlist.trackTitle(0), QString("title"));
    QCOMPARE(playlist.trackCover(0), QString("cover"));

    QCOMPARE(_backend->calls, QStringList() << "track /track/a" << "track /track/b");
}

void TestControllerPlaylistLoad::trackReload()
{
    _server->add("/track/a", "title: title\nreload");

    WPlaylist playlist;

    playlist.addSource("http://test.gg/track/a", true);

    QVERIFY(waitTrack(&playlist));

    QCOMPARE(playlist.trackTitle(0), QString("title"));

    // NOTE: We stop after 10 times.
    QCOMPARE(requests().count(), 11);
}

void TestControllerPlaylistLoad::trackDefault_data()
{
    QTest::addColumn<QByteArray>("status");
    QTest::addColumn<QString>("call");

    QTest::newRow("error")   << QByteArray("404 Not Found") << "failed /track/a";
    QTest::newRow("invalid") << QByteArray("200 OK")        << "track /track/a";
}

void TestControllerPlaylistLoad::trackDefault()
{
    QFETCH(QByteArray, status);
    QFETCH(QString,    call);

    _server->add("/track/a", "title: title\ninvalid", "Content-Type: text/plain", status);

    WPlaylist playlist;

    playlist.addSource("http://test.gg/track/a", true);

    QVERIFY(waitTrack(&playlist));

    QVERIFY(playlist.trackIsDefault(0));

    QCOMPARE(playlist.trackTitle(0), QString());

    QCOMPARE(_backend->calls, QStringList() << call);
}

void TestControllerPlaylistLoad::trackMedia()
{
    WPlaylist playlist;

    WTrack track("http://a.gg/b.mp4");

    track.setTitle("title");

    playlist.addSource("http://a.gg/a.mp4");
    playlist.addTrack (track);

    playlist.loadTracks(0, 2);

    // NOTE: A media has nothing to load.
    QVERIFY(playlist.trackIsLoaded(0));
    QVERIFY(playlist.trackIsLoaded(1));

    QCOMPARE(playlist.trackTitle(0), QString("a.mp4"));
    QCOMPARE(playlist.trackTitle(1), QString("title"));

    QVERIFY(requests().isEmpty());
}

void TestControllerPlaylistLoad::trackVbml()
{
    _server->add("/track/a", "cover: cover");

    addVbml("/a.vbml", "type: track\n\ntitle: title\n\nsource: http://a.gg/a.mp4\n");
    addVbml("/b.vbml", "type: track\n\ntitle: title\n\norigin: http://test.gg/track/a\n");

    WPlaylist playlist;

    playlist.addSource(_server->url("/a.vbml"), true);

    QVERIFY(waitTrack(&playlist));

    QVERIFY(playlist.trackIsLoaded(0));

    QCOMPARE(playlist.trackTitle(0), QString("title"));

    // NOTE: The origin completes the track.
    playlist.addSource(_server->url("/b.vbml"), true);

    QVERIFY(waitTrack(&playlist));

    QCOMPARE(playlist.trackCover(1), QString("cover"));

    // NOTE: This is not a track.
    _server->add("/a.html", "text");

    playlist.addSource(_server->url("/a.html"), true);

    QVERIFY(waitTrack(&playlist));

    QVERIFY(playlist.trackIsDefault(2));
}

void TestControllerPlaylistLoad::trackQuery()
{
    _server->add("/view/tracks/a", "title: title");

    WPlaylist playlist;

    // FIXME: A track does not support the 'vbml:run' queries, unlike a playlist or a folder.
    playlist.addSource("http://app.gg?backend=test&method=view&label=tracks&q=a", true);

    QVERIFY(waitTrack(&playlist));

    QCOMPARE(playlist.trackTitle(0), QString("title"));

    // NOTE: The search engine replaces a backend that does not support the query.
    _server->add("/view/none/test a", "title: search");

    playlist.addSource("http://app.gg?backend=test&method=view&label=none&q=a", true);

    QVERIFY(waitTrack(&playlist));

    QCOMPARE(playlist.trackTitle(1), QString("search"));
}

void TestControllerPlaylistLoad::trackAbort()
{
    WPlaylist playlist;

    playlist.addSource("http://test.gg/track/a", true);
    playlist.addSource("http://test.gg/track/b", true);

    QTRY_COMPARE(requests().count(), 2);

    playlist.abortTracks();

    QVERIFY(playlist.trackIsDefault(0));
    QVERIFY(playlist.trackIsDefault(1));

    // NOTE: We can load the track right after.
    _server->add("/track/a", "title: title");

    playlist.loadTrack(0);

    QVERIFY(waitTrack(&playlist));

    QCOMPARE(playlist.trackTitle(0), QString("title"));

    QCOMPARE(_backend->calls.count(), 1);
}

void TestControllerPlaylistLoad::trackRemoved()
{
    _server->add("/track/a", "title: a");
    _server->add("/track/b", "title: b");

    WPlaylist playlist;

    playlist.addSource("http://test.gg/track/a", true);
    playlist.addSource("http://test.gg/track/b", true);

    playlist.removeTrack(0);

    QTRY_VERIFY(playlist.trackIsLoaded(0));

    QCOMPARE(playlist.trackTitle(0), QString("b"));

    playlist.reloadTrack(0);

    playlist.clearTracks();

    QTRY_COMPARE(_backend->calls.filter("/track/b").count(), 1);

    QVERIFY(playlist.isEmpty());
}

//-------------------------------------------------------------------------------------------------
// Playlists
//-------------------------------------------------------------------------------------------------

void TestControllerPlaylistLoad::playlist()
{
    _server->add("/playlist/a", "title: title\ncover: cover\ntrack: a\ntrack: b\ncurrent: 1");

    WPlaylist playlist;

    QSignalSpy spyStarted  (&playlist, SIGNAL(queryStarted  ()));
    QSignalSpy spyEnded    (&playlist, SIGNAL(queryEnded    ()));
    QSignalSpy spyCompleted(&playlist, SIGNAL(queryCompleted()));

    QVERIFY(playlist.loadSource("http://test.gg/playlist/a"));

    QVERIFY(playlist.queryIsLoading());

    QVERIFY(wait(&playlist));

    QVERIFY(playlist.queryIsLoaded());

    QCOMPARE(playlist.title       (), QString("title"));
    QCOMPARE(playlist.cover       (), QString("cover"));
    QCOMPARE(playlist.count       (), 2);
    QCOMPARE(playlist.currentIndex(), 1);

    QCOMPARE(spyStarted  .count(), 1);
    QCOMPARE(spyEnded    .count(), 1);
    QCOMPARE(spyCompleted.count(), 1);

    QCOMPARE(_backend->calls, QStringList() << "playlist /playlist/a");

    // NOTE: The same source does nothing, a reload replaces the tracks.
    QVERIFY(playlist.loadSource("http://test.gg/playlist/a") == false);

    _server->add("/playlist/a", "track: c");

    QVERIFY(playlist.reloadQuery());

    QVERIFY(playlist.isEmpty());

    QVERIFY(wait(&playlist));

    QCOMPARE(playlist.count(), 1);

    // NOTE: A search keeps its title.
    WPlaylistSearch search;

    _server->add("/playlist/a", "title: title\ncover: cover");

    search.setTitle("search");

    search.loadSource("http://test.gg/playlist/a");

    QVERIFY(wait(&search));

    QCOMPARE(search.title(), QString("search"));
    QCOMPARE(search.cover(), QString());
}

void TestControllerPlaylistLoad::playlistNext()
{
    _server->add("/feed/a", "track: a\ntrack: b\nnext: feed/b\nnext: feed/c");
    _server->add("/feed/b", "track: b\ntrack: c\nduplicate");
    _server->add("/feed/c", "invalid");

    WPlaylist playlist;

    QSignalSpy spy(&playlist, SIGNAL(queryCompleted()));

    playlist.loadSource("http://test.gg/feed/a");

    QVERIFY(wait(&playlist));

    QCOMPARE(playlist.count(), 3);

    QCOMPARE(playlist.trackSource(2), QString("c"));

    QCOMPARE(_backend->calls.count(), 3);

    // NOTE: The query completes after the last one.
    QCOMPARE(spy.count(), 1);
}

void TestControllerPlaylistLoad::playlistLoop()
{
    _server->add("/playlist/a", "next: playlist/a");

    WPlaylist playlist;

    QTest::ignoreMessage(QtWarningMsg, "WControllerPlaylistPrivate::getNextPlaylists: "
                                       "Maximum queries reached.");

    playlist.loadSource("http://test.gg/playlist/a");

    QVERIFY(wait(&playlist));

    QVERIFY(playlist.queryIsLoaded());

    // NOTE: We stop after 100 queries.
    QCOMPARE(requests().count(), 101);
}

void TestControllerPlaylistLoad::playlistReload()
{
    _server->add("/playlist/a", "track: a\nreload");

    WPlaylist playlist;

    playlist.loadSource("http://test.gg/playlist/a");

    QVERIFY(wait(&playlist));

    QCOMPARE(playlist.count(), 1);

    QCOMPARE(requests().count(), 11);
}

void TestControllerPlaylistLoad::playlistDefault_data()
{
    QTest::addColumn<QByteArray>("status");
    QTest::addColumn<QString>("call");
    QTest::addColumn<bool>("loaded");

    QTest::newRow("error")   << QByteArray("404 Not Found") << "failed /playlist/a"   << false;
    QTest::newRow("invalid") << QByteArray("200 OK")        << "playlist /playlist/a" << true;
}

void TestControllerPlaylistLoad::playlistDefault()
{
    QFETCH(QByteArray, status);
    QFETCH(QString,    call);
    QFETCH(bool,       loaded);

    _server->add("/playlist/a", "track: a\ninvalid", "Content-Type: text/plain", status);

    WPlaylist playlist;

    playlist.loadSource("http://test.gg/playlist/a");

    QVERIFY(wait(&playlist));

    QCOMPARE(playlist.queryIsLoaded(), loaded);

    QVERIFY(playlist.isEmpty());

    QCOMPARE(_backend->calls, QStringList() << call);

    // NOTE: We can try again after an error.
    QCOMPARE(playlist.loadQuery(), loaded == false);
}

void TestControllerPlaylistLoad::playlistTrack()
{
    _server->add("/track/a",          "title: title");
    _server->add("/related/tracks/a", "track: b\ntrack: c");

    WPlaylist playlist;

    playlist.loadSource("http://test.gg/track/a#t=5");

    QVERIFY(wait(&playlist));

    // NOTE: The track comes first, then the related ones.
    QCOMPARE(playlist.trackSource(0), QString("http://test.gg/track/a#t=5"));
    QCOMPARE(playlist.trackSource(2), QString("c"));

    QTRY_COMPARE(playlist.trackTitle(0), QString("title"));

    QCOMPARE(playlist.title(), QString("title"));
}

void TestControllerPlaylistLoad::playlistSearch()
{
    _server->add("/search/tracks/a",    "track: a");
    _server->add("/search/none/test a", "track: b");

    WPlaylistSearch playlist;

    playlist.loadSource(WControllerPlaylist::createSource("test", "search", "tracks", "a"));

    QVERIFY(wait(&playlist));

    QCOMPARE(playlist.trackSource(0), QString("a"));

    playlist.loadSource(WControllerPlaylist::createSource("test", "search", "none", "a"));

    QVERIFY(wait(&playlist));

    QCOMPARE(playlist.trackSource(0), QString("b"));

    // NOTE: Without a backend there is nothing to load.
    QString source = WControllerPlaylist::createSource("none", "search", "tracks", "a");

    QTest::ignoreMessage(QtWarningMsg, qPrintable("WLibraryItem::loadSource: "
                                                  "Failed to apply source " + source + '.'));

    QVERIFY(playlist.loadSource(source) == false);

    QVERIFY(playlist.isEmpty());
}

void TestControllerPlaylistLoad::playlistQuery()
{
    _server->add("/playlist/a", "track: a");

    WPlaylist playlist;

    playlist.addSource("b");

    QVERIFY(playlist.applyQuery(_backend->getQueryPlaylist("http://test.gg/playlist/a")));

    QVERIFY(wait(&playlist));

    QCOMPARE(playlist.count(), 1);

    QCOMPARE(playlist.trackSource(0), QString("a"));

    QVERIFY(playlist.applyQuery(WBackendNetQuery()) == false);
}

void TestControllerPlaylistLoad::playlistVbml()
{
    addVbml("/a.vbml", "type: feed\n\ntitle: title\n\ncover: cover\n\n"
                       "tracks: |\n    http://a.gg\n    http://b.gg\n");

    WPlaylist playlist;

    playlist.loadSource(_server->url("/a.vbml"));

    QVERIFY(wait(&playlist));

    QCOMPARE(playlist.type (), WLibraryItem::PlaylistFeed);
    QCOMPARE(playlist.title(), QString("title"));
    QCOMPARE(playlist.cover(), QString("cover"));

    QCOMPARE(playlist.count(), 2);

    QCOMPARE(playlist.trackSource(1), QString("http://b.gg"));

    // NOTE: The origin replaces the source.
    _server->add("/playlist/a", "track: a");

    addVbml("/b.vbml", "type: playlist\n\norigin: http://test.gg/playlist/a\n");

    playlist.loadSource(_server->url("/b.vbml"));

    QVERIFY(wait(&playlist));

    QCOMPARE(playlist.type  (), WLibraryItem::Playlist);
    QCOMPARE(playlist.source(), QString("http://test.gg/playlist/a"));

    QCOMPARE(playlist.trackSource(0), QString("a"));
}

void TestControllerPlaylistLoad::playlistRedirect()
{
    addVbml("/b.vbml", "type: playlist\n\ntracks: |\n    http://a.gg\n    http://b.gg\n");

    _server->add("/a.vbml", _server->url("/b.vbml").toUtf8());

    WPlaylist playlist;

    playlist.loadSource(_server->url("/a.vbml"));

    QVERIFY(wait(&playlist));

    QCOMPARE(requests(), QStringList() << "/a.vbml" << "/b.vbml");

    QCOMPARE(playlist.count(), 2);
}

void TestControllerPlaylistLoad::playlistM3u()
{
    _server->add("/a.m3u8", "#EXTM3U\r\n"
                            "#EXTINF:-1 tvg-name=\"A\",A\r\nhttp://a.gg/a.mp4\r\n"
                            "#EXTINF:-1 tvg-name=\"B\",B\r\nhttp://a.gg/b.mp4\r\n");

    WPlaylist playlist;

    playlist.loadSource(_server->url("/a.m3u8"));

    QVERIFY(wait(&playlist));

    QCOMPARE(playlist.count(), 2);

    QCOMPARE(playlist.trackSource(1), QString("http://a.gg/b.mp4"));
    QCOMPARE(playlist.trackTitle (1), QString("B"));
}

void TestControllerPlaylistLoad::playlistHtml()
{
    _server->add("/a", "<html><head><title>title</title></head><body>"
                       "<a href=\"http://test.gg/track/a\">a</a>"
                       "<a href=\"http://test.gg/track/a#1\">a</a>"
                       "<a href=\"http://test.gg/feed/a\">b</a>"
                       "<a href=\"http://a.gg/a.vbml\">c</a>"
                       "<a href=\"http://a.gg/a.mp4\">d</a>"
                       "<a href=\"http://a.gg\">e</a>"
                       "</body></html>", "Content-Type: text/html");

    WPlaylist playlist;

    playlist.loadSource(_server->url("/a"));

    QVERIFY(wait(&playlist));

    QStringList sources;

    for (int i = 0; i < playlist.count(); i++) sources.append(playlist.trackSource(i));

    sources.sort();

    // NOTE: We only keep the tracks, once.
    QCOMPARE(sources, QStringList() << "http://a.gg/a.mp4"
                                    << "http://a.gg/a.vbml"
                                    << "http://test.gg/track/a");
}

void TestControllerPlaylistLoad::playlistMedia()
{
    WPlaylist playlist;

    playlist.loadSource("http://a.gg/b/c.mp4");

    QVERIFY(playlist.queryIsLoaded());

    QCOMPARE(playlist.title(), QString("a.gg/b"));

    QCOMPARE(playlist.trackSource(0), QString("http://a.gg/b/c.mp4"));
    QCOMPARE(playlist.trackFeed  (0), QString("http://a.gg/b/c.mp4"));
}

void TestControllerPlaylistLoad::playlistFiles()
{
    QTemporaryDir dir;

    QString path = QFileInfo(dir.path()).canonicalFilePath();

    WControllerFile::writeFile(path + "/a.mp4", "a");
    WControllerFile::writeFile(path + "/b.mp4", "b");
    WControllerFile::writeFile(path + "/c.txt", "http://a.gg/a.mp4\nhttp://a.gg/b.mp4");

    WPlaylist playlist;

    playlist.loadSource(WControllerFile::fileUrl(path));

    QVERIFY(wait(&playlist));

    QCOMPARE(playlist.count(), 2);

    QCOMPARE(playlist.trackSource(0), WControllerFile::fileUrl(path + "/a.mp4"));

    QCOMPARE(playlist.currentIndex(), -1);

    // NOTE: A media loads its folder and becomes the current track.
    playlist.loadSource(WControllerFile::fileUrl(path + "/b.mp4"));

    QVERIFY(wait(&playlist));

    QCOMPARE(playlist.count       (), 2);
    QCOMPARE(playlist.currentIndex(), 1);

    // NOTE: A text file can have some medias.
    playlist.loadSource(WControllerFile::fileUrl(path + "/c.txt"));

    QVERIFY(wait(&playlist));

    QCOMPARE(playlist.count(), 2);

    QCOMPARE(playlist.trackSource(0), QString("http://a.gg/a.mp4"));

    QString source = WControllerFile::fileUrl(path + "/none");

    QTest::ignoreMessage(QtWarningMsg, qPrintable("WLibraryItem::loadSource: "
                                                  "Failed to apply source " + source + '.'));

    QVERIFY(playlist.loadSource(source) == false);
}

void TestControllerPlaylistLoad::playlistAbort()
{
    WPlaylist playlist;

    QSignalSpy spy(&playlist, SIGNAL(queryCompleted()));

    playlist.loadSource("http://test.gg/playlist/a");

    QTRY_COMPARE(requests().count(), 1);

    QVERIFY(playlist.abortQuery());

    QVERIFY(playlist.queryIsDefault());

    QVERIFY(playlist.abortQuery() == false);

    QCOMPARE(spy.count(), 1);

    // NOTE: The source stays, so we can load it later.
    _server->add("/playlist/a", "track: a");

    QVERIFY(playlist.loadQuery());

    QVERIFY(wait(&playlist));

    QCOMPARE(playlist.count(), 1);

    // NOTE: Changing the source stops the previous query.
    _server->add("/playlist/b", "track: b");

    playlist.loadSource("http://test.gg/playlist/a#1");
    playlist.loadSource("http://test.gg/playlist/b");

    QVERIFY(wait(&playlist));

    QCOMPARE(playlist.count(), 1);

    QCOMPARE(playlist.trackSource(0), QString("b"));
}

void TestControllerPlaylistLoad::playlistDestroyed()
{
    WPlaylist * playlist = new WPlaylist;

    playlist->loadSource("http://test.gg/playlist/a");

    delete playlist;

    playlist = new WPlaylist;

    playlist->loadSource("http://test.gg/playlist/b");

    QTRY_COMPARE(requests().count(), 1);

    delete playlist;

    // NOTE: The reply comes after the playlist.
    _server->add("/playlist/b", "track: a");

    QTest::qWait(20);

    QCOMPARE(requests(), QStringList() << "/playlist/b");

    QVERIFY(_backend->calls.isEmpty());
}

//-------------------------------------------------------------------------------------------------
// Folders
//-------------------------------------------------------------------------------------------------

void TestControllerPlaylistLoad::folder()
{
    _server->add("/folder/a", "title: title\ncover: cover\ncurrent: 1\nscan\n"
                              "playlist: http://test.gg/playlist/a\n"
                              "playlist: http://test.gg/feed/a");

    WLibraryFolder folder;

    folder.loadSource("http://test.gg/folder/a");

    QVERIFY(folder.queryIsLoading());

    QVERIFY(wait(&folder));

    QVERIFY(folder.queryIsLoaded());

    QCOMPARE(folder.title       (), QString("title"));
    QCOMPARE(folder.cover       (), QString("cover"));
    QCOMPARE(folder.count       (), 2);
    QCOMPARE(folder.currentIndex(), 1);

    // NOTE: The scan finds the type of each item.
    QCOMPARE(folder.itemType(0), WLibraryItem::Playlist);
    QCOMPARE(folder.itemType(1), WLibraryItem::PlaylistFeed);

    QCOMPARE(folder.itemStateQuery(0), WLocalObject::Default);

    QCOMPARE(_backend->calls, QStringList() << "folder /folder/a");

    // NOTE: A search keeps its title.
    WLibraryFolderSearch search;

    search.setTitle("search");

    search.loadSource("http://test.gg/folder/a");

    QVERIFY(wait(&search));

    QCOMPARE(search.title(), QString("search"));
    QCOMPARE(search.cover(), QString());
}

void TestControllerPlaylistLoad::folderNext()
{
    _server->add("/folder/a", "playlist: a\nnext: folder/b\nnext: folder/c");
    _server->add("/folder/b", "playlist: a\nplaylist: b\nduplicate\nscan");
    _server->add("/folder/c", "invalid");

    WLibraryFolder folder;

    folder.loadSource("http://test.gg/folder/a");

    QVERIFY(wait(&folder));

    QCOMPARE(folder.count(), 2);

    QCOMPARE(folder.itemSource(1), QString("b"));

    _server->add("/folder/d", "playlist: d\nreload");

    _server->requests.clear();

    folder.loadSource("http://test.gg/folder/d");

    QVERIFY(wait(&folder));

    QCOMPARE(folder.count(), 1);

    QCOMPARE(requests().count(), 11);
}

void TestControllerPlaylistLoad::folderDefault_data()
{
    QTest::addColumn<QByteArray>("status");
    QTest::addColumn<QString>("call");
    QTest::addColumn<bool>("loaded");

    QTest::newRow("error")   << QByteArray("404 Not Found") << "failed /folder/a" << false;
    QTest::newRow("invalid") << QByteArray("200 OK")        << "folder /folder/a" << true;
}

void TestControllerPlaylistLoad::folderDefault()
{
    QFETCH(QByteArray, status);
    QFETCH(QString,    call);
    QFETCH(bool,       loaded);

    _server->add("/folder/a", "playlist: a\ninvalid", "Content-Type: text/plain", status);

    WLibraryFolder folder;

    folder.loadSource("http://test.gg/folder/a");

    QVERIFY(wait(&folder));

    QCOMPARE(folder.queryIsLoaded(), loaded);

    QVERIFY(folder.isEmpty());

    QCOMPARE(_backend->calls, QStringList() << call);
}

void TestControllerPlaylistLoad::folderBackend()
{
    WLibraryFolder folder;

    // NOTE: Without a method we get the items of the backend.
    folder.loadSource("vbml:run?backend=test");

    QVERIFY(folder.queryIsLoaded());

    QCOMPARE(folder.count       (), 2);
    QCOMPARE(folder.currentIndex(), 0);

    QCOMPARE(folder.itemTitle(0), QString("tracks"));
    QCOMPARE(folder.itemType (1), WLibraryItem::FolderSearch);

    // NOTE: These methods are for a playlist.
    QString source = WControllerPlaylist::createSource("test", "related", "tracks", "a");

    folder.loadSource(source);

    QCOMPARE(folder.count(), 1);

    QCOMPARE(folder.itemSource(0), source);
}

void TestControllerPlaylistLoad::folderSearch()
{
    _server->add("/search/playlists/a", "playlist: a");
    _server->add("/search/none/test a", "playlist: b");

    WLibraryFolderSearch folder;

    folder.loadSource(WControllerPlaylist::createSource("test", "search", "playlists", "a"));

    QVERIFY(wait(&folder));

    QCOMPARE(folder.itemSource(0), QString("a"));

    folder.loadSource(WControllerPlaylist::createSource("test", "search", "none", "a"));

    QVERIFY(wait(&folder));

    QCOMPARE(folder.itemSource(0), QString("b"));
}

void TestControllerPlaylistLoad::folderQuery()
{
    _server->add("/folder/a", "playlist: a");

    WLibraryFolder folder;

    QVERIFY(folder.applyQuery(_backend->getQueryFolder("http://test.gg/folder/a")));

    QVERIFY(wait(&folder));

    QCOMPARE(folder.itemSource(0), QString("a"));

    QVERIFY(folder.applyQuery(WBackendNetQuery()) == false);
}

void TestControllerPlaylistLoad::folderUrls()
{
    WLibraryFolder folder;

    folder.loadSource("http://test.gg/track/a");

    QVERIFY(folder.queryIsLoaded());

    QCOMPARE(folder.count(), 1);

    QCOMPARE(folder.itemType(0), WLibraryItem::Playlist);

    folder.loadSource("http://test.gg/feed/a");

    QCOMPARE(folder.count(), 1);

    QCOMPARE(folder.itemType  (0), WLibraryItem::PlaylistFeed);
    QCOMPARE(folder.itemSource(0), QString("http://test.gg/feed/a"));
}

void TestControllerPlaylistLoad::folderVbml()
{
    addVbml("/a.vbml", "type: feed\n\ntitle: title\n\n"
                       "tracks: |\n    http://a.gg\n    http://b.gg\n");

    WLibraryFolder folder;

    folder.loadSource(_server->url("/a.vbml"));

    QCOMPARE(folder.count(), 1);

    QCOMPARE(folder.itemStateQuery(0), WLocalObject::Loading);

    QVERIFY(wait(&folder));

    // NOTE: The tracks are in the first playlist.
    QCOMPARE(folder.count(), 1);

    QCOMPARE(folder.itemType (0), WLibraryItem::PlaylistFeed);
    QCOMPARE(folder.itemTitle(0), QString("title"));

    QCOMPARE(folder.itemStateQuery(0), WLocalObject::Loaded);

    QCOMPARE(folder.getLibraryItemAt(0)->toPlaylist()->count(), 2);

    // NOTE: The origin replaces the first playlist.
    _server->add("/folder/a", "playlist: a\nplaylist: b");

    addVbml("/b.vbml", "type: playlist\n\norigin: http://test.gg/folder/a\n");

    folder.loadSource(_server->url("/b.vbml"));

    QVERIFY(wait(&folder));

    QCOMPARE(folder.count (), 2);
    QCOMPARE(folder.source(), QString("http://test.gg/folder/a"));

    // NOTE: An error also applies to the first playlist.
    _server->add("/c.vbml", "", "Content-Type: text/plain", "404 Not Found");

    folder.loadSource(_server->url("/c.vbml"));

    QVERIFY(wait(&folder));

    QVERIFY(folder.queryIsDefault());

    QCOMPARE(folder.itemStateQuery(0), WLocalObject::Default);
}

void TestControllerPlaylistLoad::folderHtml()
{
    _server->add("/a", "<html><head><title>title</title></head><body>"
                       "<a href=\"http://test.gg/track/a\">a</a>"
                       "<a href=\"http://test.gg/track/b\">b</a>"
                       "<a href=\"http://test.gg/feed/c\">c</a>"
                       "<a href=\"http://test.gg/feed/c#1\">c</a>"
                       "<a href=\"http://a.gg/d.vbml\">d</a>"
                       "</body></html>", "Content-Type: text/html");

    WLibraryFolder folder;

    folder.loadSource(_server->url("/a"));

    QVERIFY(wait(&folder));

    // NOTE: The first playlist has the tracks, then we have the other playlists.
    QCOMPARE(folder.itemTitle(0), QString("title"));

    QCOMPARE(folder.getLibraryItemAt(0)->toPlaylist()->count(), 3);

    QCOMPARE(folder.count(), 3);

    int index = folder.indexFromSource("http://test.gg/feed/c");

    QCOMPARE(folder.itemType (index), WLibraryItem::PlaylistFeed);
    QCOMPARE(folder.itemTitle(index), QString("TEST - c"));

    QVERIFY(folder.containsSource("http://a.gg/d.vbml"));

    // NOTE: The first playlist is removed when it's empty.
    _server->add("/b", "<html><body><a href=\"http://test.gg/feed/c\">c</a></body></html>",
                 "Content-Type: text/html");

    folder.loadSource(_server->url("/b"));

    QVERIFY(wait(&folder));

    QCOMPARE(folder.count       (), 1);
    QCOMPARE(folder.currentIndex(), 0);

    QCOMPARE(folder.itemSource(0), QString("http://test.gg/feed/c"));
}

void TestControllerPlaylistLoad::folderMedia()
{
    WLibraryFolder folder;

    folder.loadSource("http://a.gg/a.mp4");

    QVERIFY(folder.queryIsLoaded());

    QCOMPARE(folder.itemSource(0), QString("http://a.gg/a.mp4"));

    _server->add("/a.m3u", "#EXTM3U\n#EXTINF:-1,A\nhttp://a.gg/a.mp4\n"
                                    "#EXTINF:-1,B\nhttp://a.gg/b.mp4\n");

    folder.loadSource(_server->url("/a.m3u"));

    QVERIFY(wait(&folder));

    QCOMPARE(folder.count(), 1);

    QCOMPARE(folder.getLibraryItemAt(0)->toPlaylist()->count(), 2);
}

void TestControllerPlaylistLoad::folderFiles()
{
    QTemporaryDir dir;

    QString path = QFileInfo(dir.path()).canonicalFilePath();

    WControllerFile::writeFile(path + "/a.mp4", "a");
    WControllerFile::writeFile(path + "/b.mp4", "b");
    WControllerFile::writeFile(path + "/c.txt", "c");

    WLibraryFolder folder;

    folder.loadSource(WControllerFile::fileUrl(path));

    QVERIFY(wait(&folder));

    // NOTE: The first playlist has the medias, then we have the text files.
    QCOMPARE(folder.count(), 2);

    QCOMPARE(folder.getLibraryItemAt(0)->toPlaylist()->count(), 2);

    QCOMPARE(folder.itemSource(1), WControllerFile::fileUrl(path + "/c.txt"));

    folder.loadSource(WControllerFile::fileUrl(path + "/b.mp4"));

    QVERIFY(wait(&folder));

    QCOMPARE(folder.getLibraryItemAt(0)->toPlaylist()->currentIndex(), 1);
}

void TestControllerPlaylistLoad::folderItems()
{
    WLibraryFolder folder;

    for (int i = 0; i < 5; i++)
    {
        QString name = QString::number(i);

        _server->add("/playlist/" + name, "title: " + name.toUtf8() + "\ntrack: a");

        WLibraryFolderItem item(WLibraryItem::Playlist, WLocalObject::Default);

        item.source = "http://test.gg/playlist/" + name;

        folder.addItem(item);
    }

    // NOTE: This loads the items around the index.
    folder.loadItems(5, 2);
    folder.loadItems(3, 2);

    QCOMPARE(folder.itemStateQuery(1), WLocalObject::Default);
    QCOMPARE(folder.itemStateQuery(2), WLocalObject::Loading);
    QCOMPARE(folder.itemStateQuery(3), WLocalObject::Loading);
    QCOMPARE(folder.itemStateQuery(4), WLocalObject::Default);

    QTRY_COMPARE(folder.itemStateQuery(2), WLocalObject::Loaded);
    QTRY_COMPARE(folder.itemStateQuery(3), WLocalObject::Loaded);

    QCOMPARE(folder.itemTitle(3), QString("3"));

    folder.loadItem(0);
    folder.loadItem(5);

    QCOMPARE(folder.itemStateQuery(0), WLocalObject::Default);

    folder.loadItems(0, 1);

    QCOMPARE(folder.itemStateQuery(0), WLocalObject::Loading);

    folder.abortItems();

    QCOMPARE(folder.itemStateQuery(0), WLocalObject::Default);

    folder.loadItems(0, 1);

    wControllerPlaylist->abortFolderItems();

    QCOMPARE(folder.itemStateQuery(0), WLocalObject::Default);
}

void TestControllerPlaylistLoad::folderAbort()
{
    WLibraryFolder folder;

    folder.loadSource("http://test.gg/folder/a");

    QTRY_COMPARE(requests().count(), 1);

    QVERIFY(folder.abortQuery());

    QVERIFY(folder.queryIsDefault());

    // NOTE: Clearing the items stops the query too.
    QVERIFY(folder.loadQuery());

    folder.clearItems();

    QVERIFY(folder.queryIsDefault());
}

//-------------------------------------------------------------------------------------------------
// Items
//-------------------------------------------------------------------------------------------------

void TestControllerPlaylistLoad::item()
{
    _server->add("/item/a", "data: a");

    WLibraryItem item;

    QSignalSpy spy(&item, SIGNAL(queryData(const QByteArray &, const QString &)));

    item.loadSource("http://test.gg/item/a");

    QVERIFY(item.queryIsLoading());

    QVERIFY(wait(&item));

    QVERIFY(item.queryIsLoaded());

    QCOMPARE(spy.takeFirst(), QVariantList() << QByteArray("a") << QString("txt"));

    QCOMPARE(_backend->calls, QStringList() << "item /item/a");
}

void TestControllerPlaylistLoad::itemNext()
{
    _server->add("/item/a", "data: a\nnext: item/b");
    _server->add("/item/b", "data: b");

    WLibraryItem item;

    QSignalSpy spy(&item, SIGNAL(queryData(const QByteArray &, const QString &)));

    item.loadSource("http://test.gg/item/a");

    QVERIFY(wait(&item));

    QCOMPARE(spy.count(), 2);

    QCOMPARE(spy.at(1).first().toByteArray(), QByteArray("b"));
}

void TestControllerPlaylistLoad::itemDefault_data()
{
    QTest::addColumn<QByteArray>("status");
    QTest::addColumn<QString>("call");
    QTest::addColumn<bool>("loaded");

    QTest::newRow("error")   << QByteArray("404 Not Found") << "failed /item/a" << false;
    QTest::newRow("invalid") << QByteArray("200 OK")        << "item /item/a"   << true;
}

void TestControllerPlaylistLoad::itemDefault()
{
    QFETCH(QByteArray, status);
    QFETCH(QString,    call);
    QFETCH(bool,       loaded);

    _server->add("/item/a", "data: a\ninvalid", "Content-Type: text/plain", status);

    WLibraryItem item;

    QSignalSpy spy(&item, SIGNAL(queryData(const QByteArray &, const QString &)));

    item.loadSource("http://test.gg/item/a");

    QVERIFY(wait(&item));

    QCOMPARE(item.queryIsLoaded(), loaded);

    QCOMPARE(spy.count(), 0);

    QCOMPARE(_backend->calls, QStringList() << call);
}

void TestControllerPlaylistLoad::itemQuery()
{
    _server->add("/item/a",          "data: a");
    _server->add("/view/subtitle/b", "data: b");

    WLibraryItem item;

    QSignalSpy spy(&item, SIGNAL(queryData(const QByteArray &, const QString &)));

    QVERIFY(item.applyQuery(_backend->getQueryItem("http://test.gg/item/a")));

    QVERIFY(wait(&item));

    QCOMPARE(spy.takeFirst().first().toByteArray(), QByteArray("a"));

    item.loadSource(WControllerPlaylist::createSource("test", "view", "subtitle", "b"));

    QVERIFY(wait(&item));

    QCOMPARE(spy.takeFirst().first().toByteArray(), QByteArray("b"));

    QVERIFY(item.applyQuery(WBackendNetQuery()) == false);
}

void TestControllerPlaylistLoad::itemUrl()
{
    _server->add("/a.srt", "text");

    WLibraryItem item;

    QSignalSpy spy(&item, SIGNAL(queryData(const QByteArray &, const QString &)));

    item.loadSource(_server->url("/a.srt"));

    QVERIFY(wait(&item));

    QCOMPARE(spy.takeFirst(), QVariantList() << QByteArray("text") << QString("srt"));
}

void TestControllerPlaylistLoad::itemFile()
{
    QTemporaryDir dir;

    WControllerFile::writeFile(dir.path() + "/a.srt", "text");

    WLibraryItem item;

    QSignalSpy spy(&item, SIGNAL(queryData(const QByteArray &, const QString &)));

    item.loadSource(WControllerFile::fileUrl(dir.path() + "/a.srt"));

    QVERIFY(wait(&item));

    QCOMPARE(spy.takeFirst().first().toByteArray(), QByteArray("text"));

    QString source = WControllerFile::fileUrl(dir.path() + "/none.srt");

    QTest::ignoreMessage(QtWarningMsg, qPrintable("WLibraryItem::loadSource: "
                                                  "Failed to apply source " + source + '.'));

    QVERIFY(item.loadSource(source) == false);

    // NOTE: The source stays, so the next loading fails too.
    QTest::ignoreMessage(QtWarningMsg, qPrintable("WLibraryItem::reloadQuery: "
                                                  "Failed to reload source " + source + '.'));

    QVERIFY(item.reloadQuery() == false);
}

void TestControllerPlaylistLoad::itemAbort()
{
    WLibraryItem item;

    item.loadSource("http://test.gg/item/a");

    QTRY_COMPARE(requests().count(), 1);

    QVERIFY(item.abortQueries());

    QVERIFY(item.queryIsDefault());

    QVERIFY(item.abortQueries() == false);
}

void TestControllerPlaylistLoad::itemSource()
{
    WLibraryItem item;

    QSignalSpy spy(&item, SIGNAL(sourceChanged()));

    QVERIFY(item.isLocal());

    // NOTE: This only changes the source.
    QVERIFY(item.applySource("a"));

    QVERIFY(item.applySource("a") == false);

    QVERIFY(item.isOnline());

    QVERIFY(item.queryIsLoaded());

    // NOTE: There is nothing to load.
    QVERIFY(item.loadQuery() == false);

    item.clearSource();

    QCOMPARE(item.source(), QString());

    QVERIFY(item.reloadQuery() == false);

    QVERIFY(item.reloadSource(""));

    QCOMPARE(spy.count(), 2);

    _server->add("/item/a", "data: a");

    QVERIFY(item.reloadSource("http://test.gg/item/a"));

    QVERIFY(wait(&item));

    QVERIFY(item.reloadSource("http://test.gg/item/a"));

    QVERIFY(wait(&item));

    QCOMPARE(spy.count(), 3);

    QCOMPARE(requests().count(), 2);
}

void TestControllerPlaylistLoad::itemTypes()
{
    QCOMPARE(WLibraryItem::typeToString(WLibraryItem::Item),          QString("item"));
    QCOMPARE(WLibraryItem::typeToString(WLibraryItem::FolderRelated), QString("folder"));
    QCOMPARE(WLibraryItem::typeToString(WLibraryItem::PlaylistFeed),  QString("playlist"));

    WLibraryItem item;

    QVERIFY(item.toFolder  () == NULL);
    QVERIFY(item.toPlaylist() == NULL);

    // NOTE: The spaces are simplified.
    item.setTitle(" a  b ");

    QCOMPARE(item.title(), QString("a b"));

    QTest::ignoreMessage(QtWarningMsg, "WLibraryItem::toVbml: Not supported.");

    QCOMPARE(item.toVbml(), QString());

    QTest::ignoreMessage(QtWarningMsg, "WLibraryItem::onApplyCurrentIds: Not supported.");

    item.setCurrentIds(QList<int>() << 1);
}

//-------------------------------------------------------------------------------------------------

void TestControllerPlaylistLoad::abortQueries()
{
    WPlaylist      playlist;
    WLibraryFolder folder;

    playlist.loadSource("http://test.gg/playlist/a");
    folder  .loadSource("http://test.gg/folder/a");

    wControllerPlaylist->abortQueries();

    QVERIFY(playlist.queryIsDefault());
    QVERIFY(folder  .queryIsDefault());
}

W_TEST(TestControllerPlaylistLoad)

#include "TestControllerPlaylistLoad.moc"
