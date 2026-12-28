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
#include <WBackendIndex>
#include <WBackendNet>
#include <WLibraryFolder>

// Test includes
#include <Test.h>
#include <TestServer.h>

class TestBackendIndex : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void init   ();
    void cleanup();

    void properties();
    void folder    ();

    void create    ();
    void matchCover();
    void playlists ();

    void update       ();
    void updateBackend();
    void updateError  ();
    void updateNone   ();

    void reload();
    void none  ();
    void patch ();

private: // Functions
    void load();

    // NOTE: The version is the one of the index and the backend 'b'.
    QByteArray getIndex  (const QString & version) const;
    QByteArray getBackend(const QString & id, const QString & version) const;

    QByteArray readFile(const QString & name) const;

private: // Variables
    QTemporaryDir * dir;

    TestServer server;

    WBackendIndex * index;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

void TestBackendIndex::load()
{
    index = new WBackendIndex(WControllerFile::fileUrl(dir->path() + "/index.vbml"));

    QVERIFY(index->isLoaded() == false);

    QSignalSpy spy(index, SIGNAL(loaded()));

    QVERIFY(spy.wait());

    QVERIFY(index->isLoaded());
}

QByteArray TestBackendIndex::getIndex(const QString & version) const
{
    QString text = "# VBML 1.0.6\n"
                   "\n"
                   "type: index\n"
                   "\n"
                   "origin: " + server.url("/index.vbml") + "\n"
                   "\n"
                   "version: " + version + "\n"
                   "\n"
                   "backends_search: b\n"
                   "\n"
                   "backends_track: |\n"
                   "    a\n"
                   "    b\n"
                   "\n"
                   "backends_cover: |\n"
                   "    a\n"
                   "    b\n"
                   "\n"
                   "backends_account: a\n"
                   "\n"
                   "backends: |\n"
                   "    a TitleA 1.0.0 ^a.gg\n"
                   "    b TitleB " + version + " ^b.gg|^c.gg\n"
                   "    invalid\n"
                   "\n"
                   "covers: |\n"
                   "    a cover/a.png\n"
                   "    b http://b.gg/b.png\n"
                   "    c cover/c.png\n"
                   "    invalid\n"
                   "\n"
                   "hubs: |\n"
                   "    a http://a.gg/hub\n"
                   "    c http://c.gg/hub\n"
                   "    invalid\n";

    return text.toUtf8();
}

QByteArray TestBackendIndex::getBackend(const QString & id, const QString & version) const
{
    QString text = "# VBML 1.0.6\n"
                   "\n"
                   "type: backend\n"
                   "\n"
                   "origin: " + server.url('/' + id + ".vbml") + "\n"
                   "\n"
                   "version: " + version + "\n"
                   "\n"
                   "title: " + id + "\n"
                   "\n"
                   "search: coverVideo\n"
                   "\n"
                   "TRACK_ID: |\n"
                   "    RETURN (URL_VALUE url 'track')\n"
                   "\n"
                   "URL_TRACK: |\n"
                   "    RETURN (APPEND 'http://" + id + ".gg?track=' id)\n"
                   "\n"
                   "PLAYLIST_INFO: |\n"
                   "    SET type 'feed'\n"
                   "    SET id (URL_VALUE url 'list')\n"
                   "    RETURN true\n"
                   "\n"
                   "URL_PLAYLIST: |\n"
                   "    RETURN (APPEND 'http://" + id + ".gg?list=' id)\n";

    return text.toUtf8();
}

QByteArray TestBackendIndex::readFile(const QString & name) const
{
    return WControllerFile::readAll(dir->path() + '/' + name);
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestBackendIndex::initTestCase()
{
    if (WControllerPlaylist::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER(WControllerPlaylist);
    }
}

void TestBackendIndex::init()
{
    dir = new QTemporaryDir;

    WControllerFile::writeFile(dir->path() + "/index.vbml", getIndex("1.0.0"));

    WControllerFile::writeFile(dir->path() + "/a.vbml", getBackend("a", "1.0.0"));
    WControllerFile::writeFile(dir->path() + "/b.vbml", getBackend("b", "1.0.0"));

    server.replies .clear();
    server.requests.clear();

    load();
}

void TestBackendIndex::cleanup()
{
    // NOTE: The backends are shared so we remove them before deleting the index.
    index->clearCache();

    delete index;
    delete dir;
}

//-------------------------------------------------------------------------------------------------

void TestBackendIndex::properties()
{
    QCOMPARE(index->getAccountIds(), QStringList() << "a");

    QCOMPARE(index->searchId(), QString("b"));

    QVERIFY(index->checkId("a"));

    QVERIFY(index->checkId("c")       == false);
    QVERIFY(index->checkId("invalid") == false);

    QCOMPARE(index->idFromUrl("http://www.a.gg/b"), QString("a"));
    QCOMPARE(index->idFromUrl("https://C.gg"),      QString("b"));

    QVERIFY(index->idFromUrl("http://d.gg").isEmpty());

    // NOTE: A cover is relative to the origin.
    QCOMPARE(index->coverFromId("a"), server.url("/cover/a.png"));
    QCOMPARE(index->coverFromId("b"), QString("http://b.gg/b.png"));

    QVERIFY(index->coverFromId("c").isEmpty());

    QCOMPARE(index->coverFromUrl("http://b.gg"), QString("http://b.gg/b.png"));

    QVERIFY(index->coverFromUrl("http://d.gg").isEmpty());

    QCOMPARE(index->hubFromId ("a"),           QString("http://a.gg/hub"));
    QCOMPARE(index->hubFromUrl("http://a.gg"), QString("http://a.gg/hub"));

    QVERIFY(index->hubFromId ("c")          .isEmpty());
    QVERIFY(index->hubFromUrl("http://d.gg").isEmpty());
}

void TestBackendIndex::folder()
{
    WLibraryFolder folder;

    index->createFolderItems(&folder, WLibraryItem::PlaylistSearch);

    QCOMPARE(folder.count(), 2);

    const WLibraryFolderItem * item = folder.itemAt(1);

    QCOMPARE(item->type,   WLibraryItem::PlaylistSearch);
    QCOMPARE(item->source, QString("vbml:run?backend=b"));
    QCOMPARE(item->title,  QString("TitleB"));
    QCOMPARE(item->cover,  server.url("/cover/b.png"));
    QCOMPARE(item->label,  QString("b"));
}

//-------------------------------------------------------------------------------------------------

void TestBackendIndex::create()
{
    WBackendNet * backend = index->create("a");

    QVERIFY(backend);

    QCOMPARE(backend->id   (), QString("a"));
    QCOMPARE(backend->title(), QString("a"));

    // NOTE: We always get the same backend.
    QCOMPARE(index->create("a"),           backend);
    QCOMPARE(index->match ("http://a.gg"), backend);

    QCOMPARE(wControllerPlaylist->backendFromUrl("http://a.gg"), backend);

    // NOTE: We don't remove a backend that is still in use.
    QPointer<WBackendNet> pointer = backend;

    for (int i = 0; i < 3; i++)
    {
        backend->tryDelete();
    }

    index->clearCache();

    QCoreApplication::sendPostedEvents(NULL, QEvent::DeferredDelete);

    QVERIFY(pointer);

    backend->tryDelete();

    index->clearCache();

    QCoreApplication::sendPostedEvents(NULL, QEvent::DeferredDelete);

    QVERIFY(pointer == NULL);

    // Search
    backend = index->backendSearch();

    QCOMPARE(backend->id(), QString("b"));

    backend->tryDelete();

    QVERIFY(index->create("c")          == NULL);
    QVERIFY(index->match("http://d.gg") == NULL);
}

void TestBackendIndex::matchCover()
{
    WBackendNet * backend = index->matchCover("", "a.mp4");

    QCOMPARE(backend->id(), QString("a"));

    backend->tryDelete();

    QVERIFY(index->matchCover("", "a.mp3") == NULL);
}

void TestBackendIndex::playlists()
{
    WControllerPlaylistData data;

    data.applyHtml("<a href=\"http://a.gg?list=1&track=1\">a</a>"
                   "<a href=\"http://b.gg?track=2\">b</a><a href=\"http://d.gg\">d</a>",
                   "http://omega.gg");

    QCOMPARE(WControllerPlaylist::extractTracks(data),
             QStringList() << "http://a.gg?track=1" << "http://b.gg?track=2");

    QList<WControllerPlaylistUrl> urls = WControllerPlaylist::extractPlaylists(data);

    QCOMPARE(urls.count(), 1);

    QCOMPARE(urls.first().type, WLibraryItem::PlaylistFeed);
    QCOMPARE(urls.first().url,  QString("http://a.gg?list=1"));
}

//-------------------------------------------------------------------------------------------------

void TestBackendIndex::update()
{
    QSignalSpy spyA(index, SIGNAL(loaded        ()));
    QSignalSpy spyB(index, SIGNAL(updated       ()));
    QSignalSpy spyC(index, SIGNAL(backendUpdated(QString)));

    server.add("/index.vbml", getIndex("1.0.0"));

    index->update();

    QVERIFY(spyA.wait());

    QCOMPARE(spyB.count(), 0);

    server.add("/index.vbml", getIndex("1.0.1") + "\n# End\n");

    server.add("/b.vbml", getBackend("b", "1.0.1"));

    index->update();

    QVERIFY(spyA.wait());

    QCOMPARE(spyB.count(), 1);

    // NOTE: We only download the backends with a new version.
    QVERIFY(spyC.wait());

    QCOMPARE(spyC.count(), 1);

    QCOMPARE(spyC.first().first().toString(), QString("b"));

    QCOMPARE(readFile("b.vbml"), getBackend("b", "1.0.1"));

    QTRY_COMPARE(readFile("index.vbml"), getIndex("1.0.1") + "\n# End\n");

    QCOMPARE(server.requests.count(), 3);
}

void TestBackendIndex::updateBackend()
{
    WBackendNet * backend = index->create("b");

    QSignalSpy spyA(backend, SIGNAL(updated()));

    QSignalSpy spyB(index, SIGNAL(backendUpdated(QString)));

    server.add("/index.vbml", getIndex("1.0.1"));

    server.add("/b.vbml", getBackend("b", "1.0.1"));

    index->update();

    QVERIFY(spyA.wait());

    QTRY_COMPARE(readFile("b.vbml"), getBackend("b", "1.0.1"));

    // FIXME: The loader disconnects the backend from the index once it's loaded.
    QEXPECT_FAIL("", "Backend signal", Continue);

    QCOMPARE(spyB.count(), 1);

    // NOTE: The update locks the backend too.
    backend->tryDelete();
    backend->tryDelete();
}

void TestBackendIndex::updateError()
{
    QSignalSpy spy(index, SIGNAL(loaded()));

    server.add("/index.vbml", "error", "Content-Type: text/plain", "404 Not Found");

    index->update();

    QVERIFY(spy.wait());

    server.add("/index.vbml", "");

    index->update();

    QVERIFY(spy.wait());

    QCOMPARE(index->searchId(), QString("b"));

    QCOMPARE(readFile("index.vbml"), getIndex("1.0.0"));

    // NOTE: The index is updated but not the backend.
    server.add("/index.vbml", getIndex("1.0.1"));

    server.add("/b.vbml", "error", "Content-Type: text/plain", "429 Too Many Requests");

    index->update();

    QVERIFY(spy.wait());

    QTRY_COMPARE(server.requests.count(), 4);

    QTRY_COMPARE(readFile("index.vbml"), getIndex("1.0.1"));

    QTest::qWait(100);

    QCOMPARE(readFile("b.vbml"), getBackend("b", "1.0.0"));

    // NOTE: The backend is updated the next time we use it.
    server.add("/b.vbml", getBackend("b", "1.0.1"));

    WBackendNet * backend = index->create("b");

    QTRY_COMPARE(readFile("b.vbml"), getBackend("b", "1.0.1"));

    backend->tryDelete();
}

void TestBackendIndex::updateNone()
{
    delete index;

    WControllerFile::writeFile(dir->path() + "/index.vbml", "# VBML 1.0.6\n\nversion: 1.0.0\n");

    load();

    QTest::ignoreMessage(QtWarningMsg, "WBackendIndex::update: 'origin' is empty.");

    index->update();
}

//-------------------------------------------------------------------------------------------------

void TestBackendIndex::reload()
{
    WBackendNet * backend = index->create("a");

    QByteArray text = getIndex("1.0.0");

    text.replace("backends_search: b", "backends_search: a");

    WControllerFile::writeFile(dir->path() + "/index.vbml", text);

    text = getBackend("a", "1.0.0");

    text.replace("title: a", "title: b");

    WControllerFile::writeFile(dir->path() + "/a.vbml", text);

    QSignalSpy spyA(index,   SIGNAL(loaded()));
    QSignalSpy spyB(backend, SIGNAL(loaded()));

    index->reload();

    // NOTE: The second call replaces the first one.
    index->reload();

    QVERIFY(spyA.wait());

    QCOMPARE(index->searchId(), QString("a"));

    index->reloadBackends();

    QVERIFY(spyB.wait());

    QCOMPARE(backend->title(), QString("b"));

    backend->tryDelete();
}

void TestBackendIndex::none()
{
    QVERIFY(QFile::remove(dir->path() + "/index.vbml"));

    QSignalSpy spy(index, SIGNAL(loaded()));

    index->reload();

    QVERIFY(spy.wait());

    QVERIFY(index->searchId().isEmpty());

    QVERIFY(index->create("a")     == NULL);
    QVERIFY(index->backendSearch() == NULL);
}

void TestBackendIndex::patch()
{
    QTest::ignoreMessage(QtWarningMsg, "WControllerPlaylist_patch: Patching.");

    // NOTE: The old names still work.
    WControllerFile::writeFile(dir->path() + "/index.vbml",
                               "# VBML 1.0.0\n\ntype: index\n\nsource: "
                               + server.url("/index.vbml").toUtf8()
                               + "\n\nversion: 1.0.0\n\nbackend_search: c\n");

    QSignalSpy spy(index, SIGNAL(loaded()));

    index->reload();

    QVERIFY(spy.wait());

    QCOMPARE(index->searchId(), QString("c"));

    QTest::ignoreMessage(QtWarningMsg,
                         "WBackendIndexQuery::extract: The required API is too high.");

    server.add("/index.vbml", "# VBML 9.0.0\n\nversion: 1.0.0\n\nbackends_search: d\n");

    index->update();

    QVERIFY(spy.wait());

    QCOMPARE(index->searchId(), QString("d"));
}

W_TEST(TestBackendIndex)

#include "TestBackendIndex.moc"
