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
#include <WControllerNetwork>
#include <WControllerPlaylist>
#include <WLoaderDownloads>
#include <WLoaderRecent>
#include <WLoaderSuggest>
#include <WLoaderTracks>
#include <WPlaylist>

// Test includes
#include <Test.h>
#include <TestServer.h>
#include "TestBackend.h"

//-------------------------------------------------------------------------------------------------
// TestLoaderPlaylist
//-------------------------------------------------------------------------------------------------

class TestLoaderPlaylist : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void init   ();
    void cleanup();

    void running();

    void suggest         ();
    void suggestHistory  ();
    void suggestUpdates  ();
    void suggestLoading  ();
    void suggestRemove   ();
    void suggestStop     ();
    void suggestCancel   ();
    void suggestDestroyed();

    void recent         ();
    void recentFeeds    ();
    void recentDestroyed();

    void tracks    ();
    void tracksUrls();

    void downloads();

private: // Functions
    QString text() const;

    void addRelated(const QString & name, const QByteArray & sources);

private: // Variables
    TestServer * _server;
    TestLoader * _loader;

    WLibraryFolder * _folder;

    WPlaylist * _playlist;
    WPlaylist * _history;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

QString TestLoaderPlaylist::text() const
{
    QString string;

    foreach (const WTrack * track, _playlist->trackPointers())
    {
        string.append(WControllerNetwork::extractUrlFileName(track->source()).section('.', 0, 0));

        string.append(' ');
    }

    return string.trimmed();
}

void TestLoaderPlaylist::addRelated(const QString & name, const QByteArray & sources)
{
    QByteArray data;

    foreach (const QByteArray & source, sources.split(' '))
    {
        // NOTE: A media has nothing to load.
        data.append("track: http://a.gg/" + source + ".mp4\n");
    }

    _server->add(name, data);
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestLoaderPlaylist::initTestCase()
{
    if (WControllerPlaylist::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER(WControllerPlaylist);
    }

    // NOTE: Every url is a query when this is empty.
    sk->setApplicationUrl("http://app.gg");
}

void TestLoaderPlaylist::init()
{
    _server = new TestServer;
    _loader = new TestLoader(_server->url(""));

    _folder = new WLibraryFolder;

    _folder->addNewItem(WLibraryItem::Playlist);
    _folder->addNewItem(WLibraryItem::Playlist);

    _folder->setCurrentIndex(0);

    // NOTE: This keeps the playlist when it's not the current one.
    _playlist = _folder->createLibraryItemAt(0)->toPlaylist();

    _history = new WPlaylist;
}

void TestLoaderPlaylist::cleanup()
{
    // NOTE: The folder deletes its loaders.
    delete _folder;
    delete _history;

    delete _loader;
    delete _server;
}

//-------------------------------------------------------------------------------------------------

void TestLoaderPlaylist::running()
{
    WLoaderSuggest * loader = new WLoaderSuggest(_folder, _folder->idAt(0));

    QCOMPARE(loader->folder(), _folder);
    QCOMPARE(loader->id    (), _folder->idAt(0));

    QSignalSpy spy(loader, SIGNAL(runningChanged()));

    loader->start();
    loader->start();

    QVERIFY(loader->isRunning());

    loader->stop();

    QVERIFY(loader->isRunning() == false);

    QCOMPARE(spy.count(), 2);

    // NOTE: This does nothing when the loader is stopped.
    loader->reload();
}

//-------------------------------------------------------------------------------------------------
// Suggest
//-------------------------------------------------------------------------------------------------

void TestLoaderPlaylist::suggest()
{
    _server->add("/related/tracks/a", "track: http://a.gg/a1.mp4\n"
                                      "track: http://test.gg/track/b\n"
                                      "track: http://a.gg/a3.mp4\n"
                                      "track: http://a.gg/a3.mp4\n"
                                      "track: http://a.gg/a4.mp4\n"
                                      "track: http://a.gg/a5.mp4\n");

    addRelated("/related/tracks/b", "b1 a1 b2 b3 b4");

    _history->addSource("http://test.gg/track/a#t=5");
    _history->addSource("http://test.gg/track/b");
    _history->addSource("http://test.gg/track/a");
    _history->addSource("file:///a.mp4");

    WLoaderSuggest * loader = new WLoaderSuggest(_folder, _folder->idAt(0));

    loader->setHistory(_history);

    QCOMPARE(loader->history(), _history);

    loader->start();

    QVERIFY(_playlist->queryIsLoading());

    // NOTE: We take 3 tracks for each source, then the next ones. We skip the history.
    QTRY_COMPARE(text(), QString("a1 a3 a4 b1 b2 a5 b3 b4"));

    loader->stop();
}

void TestLoaderPlaylist::suggestHistory()
{
    addRelated("/related/tracks/a", "a1 a2");
    addRelated("/related/tracks/b", "b1 b2");
    addRelated("/related/tracks/c", "c1 c2");

    _history->addSources("http://test.gg/track/a\nhttp://test.gg/track/b");

    WLoaderSuggest * loader = new WLoaderSuggest(_folder, _folder->idAt(0));

    loader->setHistory(_history);

    loader->start();

    QTRY_COMPARE(text(), QString("a1 a2 b1 b2"));

    QTRY_VERIFY(_playlist->queryIsLoaded());

    // NOTE: We only load the new source.
    _history->insertSource(0, "http://test.gg/track/c");

    QTRY_COMPARE(text(), QString("c1 c2 a1 a2 b1 b2"));

    QTRY_VERIFY(_playlist->queryIsLoaded());

    // FIXME: The last source is loaded again.
    QEXPECT_FAIL("", "Last source", Continue);

    QCOMPARE(_server->requests.count(), 3);

    _history->moveTrack(2, 0);

    QTRY_COMPARE(text(), QString("b1 b2 c1 c2 a1 a2"));

    QTRY_VERIFY(_playlist->queryIsLoaded());

    _history->removeTrack(1);

    QTRY_COMPARE(text(), QString("b1 b2 a1 a2"));

    QTRY_VERIFY(_playlist->queryIsLoaded());

    // NOTE: The loader stops when the playlist is not the current one.
    _folder->setCurrentIndex(1);

    _history->clearTracks();

    QCOMPARE(text(), QString("b1 b2 a1 a2"));

    _folder->setCurrentIndex(0);

    QTRY_VERIFY(_playlist->queryIsLoaded());

    QCOMPARE(text(), QString());

    _history->addSource("http://test.gg/track/a");

    QTRY_COMPARE(text(), QString("a1 a2"));

    QTRY_VERIFY(_playlist->queryIsLoaded());

    loader->reload();

    QVERIFY(_playlist->isEmpty());

    QTRY_COMPARE(text(), QString("a1 a2"));

    QTRY_VERIFY(_playlist->queryIsLoaded());
}

void TestLoaderPlaylist::suggestUpdates()
{
    addRelated("/related/tracks/a", "a1");
    addRelated("/related/tracks/b", "b1");
    addRelated("/related/tracks/c", "c1");

    // NOTE: The reply doesn't have to wait for the backend.
    _loader->get("test");

    _history->addSource("http://test.gg/track/a");

    WLoaderSuggest * loader = new WLoaderSuggest(_folder, _folder->idAt(0));

    loader->setHistory(_history);

    loader->start();

    // NOTE: The history changes when the previous reply is done, but not handled yet.
    QTest::qSleep(20);

    _history->addSource("http://test.gg/track/b");

    QTest::qSleep(20);

    _history->addSource("http://test.gg/track/c");

    QTRY_COMPARE(text(), QString("a1 b1 c1"));

    QTRY_VERIFY(_playlist->queryIsLoaded());

    QCOMPARE(_server->requests.count(), 3);
}

void TestLoaderPlaylist::suggestLoading()
{
    addRelated("/related/tracks/b", "b1");
    addRelated("/related/tracks/c", "c1");

    _history->addSources("http://test.gg/track/a\nhttp://test.gg/track/b");

    WLoaderSuggest * loader = new WLoaderSuggest(_folder, _folder->idAt(0));

    loader->setHistory(_history);

    loader->start();

    QTRY_COMPARE(text(), QString("b1"));

    // NOTE: The history changes while we are loading its first track.
    _history->insertSource(0, "http://test.gg/track/c");

    QTRY_COMPARE(text(), QString("c1 b1"));

    // NOTE: We wait for the last source, it's loaded twice.
    QTRY_COMPARE(_server->requests.count(), 4);

    addRelated("/related/tracks/a", "a1");

    QTRY_VERIFY(_playlist->queryIsLoaded());

    QCOMPARE(text(), QString("c1 a1 b1"));
}

void TestLoaderPlaylist::suggestRemove()
{
    addRelated("/related/tracks/b", "b1");

    _history->addSources("http://test.gg/track/a\nhttp://test.gg/track/b");

    WLoaderSuggest * loader = new WLoaderSuggest(_folder, _folder->idAt(0));

    loader->setHistory(_history);

    loader->start();

    QTRY_COMPARE(text(), QString("b1"));

    QVERIFY(_playlist->queryIsLoading());

    // NOTE: We remove the first track while we are loading it.
    _history->removeTrack(0);

    QTRY_VERIFY(_playlist->queryIsLoaded());

    addRelated("/related/tracks/a", "a1");

    QTest::qWait(20);

    QCOMPARE(text(), QString("b1"));
}

void TestLoaderPlaylist::suggestStop()
{
    for (int i = 0; i < 10; i++)
    {
        QString name = QString::number(i);

        addRelated("/related/tracks/" + name, "a1");

        _history->addSource("http://late.gg/track/" + name);
    }

    WLoaderSuggest * loader = new WLoaderSuggest(_folder, _folder->idAt(0));

    loader->setHistory(_history);

    loader->start();

    // NOTE: The loader stops while its reply waits for the backend.
    QTest::qSleep(20);

    loader->stop();

    QVERIFY(_playlist->queryIsLoaded());

    QTest::qWait(20);

    QCOMPARE(_server->requests.count(), 0);

    loader->start();

    QTRY_COMPARE(text(), QString("a1"));

    QTRY_VERIFY(_playlist->queryIsLoaded());
}

void TestLoaderPlaylist::suggestCancel()
{
    addRelated("/related/tracks/a", "a1");

    _history->addSources("http://test.gg/track/a\nhttp://test.gg/track/b");

    WLoaderSuggest * loader = new WLoaderSuggest(_folder, _folder->idAt(0));

    loader->setHistory(_history);

    loader->start();

    QTRY_COMPARE(text(), QString("a1"));

    QTRY_COMPARE(_server->requests.count(), 2);

    // NOTE: We leave the playlist while we are loading the last track.
    _folder->setCurrentIndex(1);

    addRelated("/related/tracks/b", "b1");

    QTest::qWait(20);

    QCOMPARE(text(), QString("a1"));

    _folder->setCurrentIndex(0);

    QTRY_VERIFY(_playlist->queryIsLoaded());

    // FIXME: The cancelled source is not loaded again.
    QEXPECT_FAIL("", "Cancelled source", Continue);

    QCOMPARE(_server->requests.count(), 3);
}

void TestLoaderPlaylist::suggestDestroyed()
{
    WLoaderSuggest * loader = new WLoaderSuggest(_folder, _folder->idAt(0));

    loader->start();

    WPlaylist * playlist = new WPlaylist;

    playlist->addSource("http://test.gg/track/b");

    loader->setHistory(playlist);

    QTRY_COMPARE(_server->requests.count(), 1);

    delete playlist;

    QVERIFY(loader->history() == NULL);

    QVERIFY(_playlist->queryIsLoaded());

    _history->addSource("http://test.gg/track/a");

    loader->setHistory(_history);

    QTRY_COMPARE(_server->requests.count(), 2);

    // NOTE: The playlist is deleted while we are loading it.
    delete _playlist;

    QCOMPARE(_folder->currentIndex(), -1);
}

//-------------------------------------------------------------------------------------------------
// Recent
//-------------------------------------------------------------------------------------------------

void TestLoaderPlaylist::recent()
{
    addRelated("/feed/a", "a1 a2 a3 a4 a5 a6");
    addRelated("/feed/b", "b1");

    WLibraryFolder feeds;

    feeds.addNewItem(WLibraryItem::PlaylistFeed, "http://test.gg/feed/a");
    feeds.addNewItem(WLibraryItem::Playlist,     "http://test.gg/playlist/a");
    feeds.addNewItem(WLibraryItem::PlaylistFeed, "http://test.gg/feed/b");
    feeds.addNewItem(WLibraryItem::PlaylistFeed, "http://test.gg/feed/b");
    feeds.addNewItem(WLibraryItem::PlaylistFeed, "");

    WLoaderRecent * loader = new WLoaderRecent(_folder, _folder->idAt(0));

    loader->setFeeds(&feeds);

    QCOMPARE(loader->feeds(), &feeds);

    loader->start();

    // NOTE: We take the first 5 tracks of each feed.
    QTRY_COMPARE(text(), QString("a1 a2 a3 a4 a5 b1"));

    QVERIFY(_playlist->trackIsLoaded(0));

    QTRY_VERIFY(_playlist->queryIsLoaded());

    QCOMPARE(_server->requests.count(), 2);

    loader->setFeeds(NULL);
}

void TestLoaderPlaylist::recentFeeds()
{
    WLibraryFolder feeds;

    // NOTE: We load 3 feeds at the same time.
    for (int i = 0; i < 5; i++)
    {
        QString name = QString::number(i);

        feeds.addNewItem(WLibraryItem::PlaylistFeed, "http://test.gg/feed/" + name);
    }

    WLoaderRecent * loader = new WLoaderRecent(_folder, _folder->idAt(0));

    loader->setFeeds(&feeds);

    loader->start();

    QTRY_COMPARE(_server->requests.count(), 3);

    for (int i = 0; i < 5; i++)
    {
        QByteArray name = QByteArray::number(i);

        addRelated("/feed/" + name, name);
    }

    QTRY_VERIFY(_playlist->queryIsLoaded());

    QCOMPARE(text(), QString("0 1 2 3 4"));

    feeds.removeAt(1);

    QTRY_COMPARE(text(), QString("0 2 3 4"));

    QTRY_VERIFY(_playlist->queryIsLoaded());

    loader->stop();
}

void TestLoaderPlaylist::recentDestroyed()
{
    WLibraryFolder * feeds = new WLibraryFolder;

    feeds->addNewItem(WLibraryItem::PlaylistFeed, "http://test.gg/feed/a");

    WLoaderRecent * loader = new WLoaderRecent(_folder, _folder->idAt(0));

    loader->setFeeds(feeds);

    loader->start();

    QTRY_COMPARE(_server->requests.count(), 1);

    delete feeds;

    QVERIFY(loader->feeds() == NULL);

    QVERIFY(_playlist->queryIsLoaded());
}

//-------------------------------------------------------------------------------------------------
// Tracks
//-------------------------------------------------------------------------------------------------

void TestLoaderPlaylist::tracks()
{
    WTrack track("http://a.gg/a.mp4");

    track.setTitle("title");

    _history->addTrack(track);

    track.setType  (WTrack::Interactive);
    track.setSource("http://a.gg/b.mp4#t=5");

    _history->addTrack(track);

    track.setType  (WTrack::Channel);
    track.setSource("http://a.gg/c.mp4");

    _history->addTrack(track);

    WLoaderTracks * loader = new WLoaderTracks(_folder, _folder->idAt(0));

    loader->addType(WTrack::Interactive);
    loader->addType(WTrack::Interactive);

    loader->setHistory(_history);

    QCOMPARE(loader->history(), _history);

    loader->start();

    QTRY_COMPARE(text(), QString("b"));

    QTRY_VERIFY(_playlist->queryIsLoaded());

    QCOMPARE(_playlist->trackTitle(0), QString("title"));

    loader->addType(WTrack::Channel);

    QTRY_COMPARE(text(), QString("b c"));

    QTRY_VERIFY(_playlist->queryIsLoaded());

    loader->removeType(WTrack::Interactive);
    loader->removeType(WTrack::Interactive);

    QTRY_COMPARE(text(), QString("c"));

    QTRY_VERIFY(_playlist->queryIsLoaded());

    loader->clearTypes();
    loader->clearTypes();

    QTRY_COMPARE(text(), QString());

    QTRY_VERIFY(_playlist->queryIsLoaded());

    loader->setHistory(NULL);

    QVERIFY(loader->history() == NULL);
}

void TestLoaderPlaylist::tracksUrls()
{
    WLoaderTracks * loader = new WLoaderTracks(_folder, _folder->idAt(0));

    WTrack track("http://a.gg/a.mp4#t=5");

    track.setType(WTrack::Interactive);

    _history->addTrack(track);

    loader->addType(WTrack::Interactive);

    loader->setHistory(_history);

    // NOTE: The history comes first, then the base urls.
    QStringList urls = QStringList() << "http://a.gg/b.mp4" << "http://a.gg/a.mp4";

    loader->setBaseUrls(urls);
    loader->setBaseUrls(urls);

    QCOMPARE(loader->baseUrls(), urls);

    loader->start();

    QTRY_COMPARE(text(), QString("a b"));

    QTRY_VERIFY(_playlist->queryIsLoaded());

    loader->setBaseUrls(QStringList());

    QTRY_COMPARE(text(), QString("a"));

    QTRY_VERIFY(_playlist->queryIsLoaded());
}

//-------------------------------------------------------------------------------------------------
// Downloads
//-------------------------------------------------------------------------------------------------

void TestLoaderPlaylist::downloads()
{
    QTemporaryDir dir;

    QByteArray data = WControllerPlaylist::vbml().toUtf8()
                      + "type: track\n\ntitle: title\n\nsource: http://a.gg/a.mp4\n";

    WControllerFile::writeFile(dir.path() + "/a.vbml", data);
    WControllerFile::writeFile(dir.path() + "/b.mp4", "b");

    WLoaderDownloads * loader = new WLoaderDownloads(_folder, _folder->idAt(0));

    QCOMPARE(loader->path(), WControllerFile::pathDownloads());

    loader->setPath(dir.path());
    loader->setPath(dir.path());

    QCOMPARE(loader->path(), dir.path());

    loader->start();

    QTRY_COMPARE(text(), QString("a"));

    QTRY_COMPARE(_playlist->trackTitle(0), QString("title"));

    // NOTE: The path changes when the previous reply is done, but not handled yet.
    loader->setPath("none");

    QTest::qSleep(20);

    loader->setPath(dir.path());

    QTest::qWait(20);

    QCOMPARE(text(), QString("a"));

    loader->setPath("");

    QTRY_COMPARE(text(), QString());

    loader->stop();
}

W_TEST(TestLoaderPlaylist)

#include "TestLoaderPlaylist.moc"
