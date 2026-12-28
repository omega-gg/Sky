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
#include <WBackendUniversal>

// Test includes
#include <Test.h>
#include <TestServer.h>

//-------------------------------------------------------------------------------------------------
// Backend
//-------------------------------------------------------------------------------------------------

// NOTE: Sky only creates a backend from an index.
class Backend : public WBackendUniversal
{
public:
    Backend(const QString & source) : WBackendUniversal("test", source) {}
};

//-------------------------------------------------------------------------------------------------
// TestBackendUniversal
//-------------------------------------------------------------------------------------------------

class TestBackendUniversal : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void init   ();
    void cleanup();

    void properties();

    void track   ();
    void playlist();

    void querySource();
    void query      ();
    void createQuery();
    void queryFailed();

    void extractSource  ();
    void extractTrack   ();
    void extractPlaylist();
    void extractFolder  ();
    void extractItem    ();
    void extractAccount ();

    void global();
    void empty ();

    void checkCover_data();
    void checkCover();

    void update     ();
    void updateError();

    void reload();
    void patch ();

private: // Functions
    void load(const QByteArray & data);

private: // Variables
    QTemporaryDir dir;

    QString    fileName;
    QByteArray data;

    TestServer server;

    WBackendUniversal * backend;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

void TestBackendUniversal::load(const QByteArray & data)
{
    delete backend;

    WControllerFile::writeFile(fileName, data);

    WBackendUniversal::clearCache();

    backend = new Backend(WControllerFile::fileUrl(fileName));

    QSignalSpy spy(backend, SIGNAL(loaded()));

    QVERIFY(spy.wait());
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestBackendUniversal::initTestCase()
{
    if (WControllerPlaylist::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER(WControllerPlaylist);
    }

    fileName = dir.path() + "/test.vbml";

    data = WControllerFile::readAll(QFINDTESTDATA("backend.vbml"));

    QVERIFY(data.isEmpty() == false);

    backend = NULL;
}

void TestBackendUniversal::init()
{
    load(data);
}

void TestBackendUniversal::cleanup()
{
    delete backend;

    backend = NULL;
}

//-------------------------------------------------------------------------------------------------

void TestBackendUniversal::properties()
{
    QVERIFY(backend->isLoaded());

    QCOMPARE(backend->id      (), QString("test"));
    QCOMPARE(backend->title   (), QString("Backend"));
    QCOMPARE(backend->getHost (), QString("a.gg"));
    QCOMPARE(backend->getCover(), QString("http://a.gg/cover/backend.png"));
    QCOMPARE(backend->getHub  (), QString("http://a.gg/hub"));
    QCOMPARE(backend->validate(), QString("^a.gg"));

    QVERIFY(backend->hasSearch     ());
    QVERIFY(backend->isSearchEngine());

    QVERIFY(backend->isSearchCover() == false);

    // Items
    QList<WLibraryFolderItem> items = backend->getLibraryItems();

    QCOMPARE(items.count(), 2);

    QCOMPARE(items.at(0).type,  WLibraryItem::PlaylistSearch);
    QCOMPARE(items.at(0).title, QString("Tracks"));
    QCOMPARE(items.at(0).label, QString("tracks"));

    QCOMPARE(items.at(1).type,  WLibraryItem::FolderSearch);
    QCOMPARE(items.at(1).title, QString("channels"));
    QCOMPARE(items.at(1).label, QString("channels"));

    QCOMPARE(backend->getLibraryItem("tracks").title, QString("Tracks"));

    QVERIFY(backend->getLibraryItem("none").title.isEmpty());

    // Account
    QVariantMap account = backend->getAccount();

    QCOMPARE(account.value("url")      .toString    (), QString("http://a.gg/account"));
    QCOMPARE(account.value("feeds")    .toStringList(), QStringList() << "Feed A" << "Feed B");
    QCOMPARE(account.value("playlists").toStringList(), QStringList() << "Playlist A");
    QCOMPARE(account.value("login")    .toBool      (), true);
}

//-------------------------------------------------------------------------------------------------

void TestBackendUniversal::track()
{
    QCOMPARE(backend->getTrackId("http://a.gg?track=b"), QString("b"));

    QVERIFY(backend->getTrackId("http://a.gg").isEmpty());

    QCOMPARE(backend->getUrlTrack("b"), QString("http://a.gg?track=b"));

    QCOMPARE(backend->getTrackOutput("http://a.gg?output=audio"), WAbstractBackend::OutputAudio);
    QCOMPARE(backend->getTrackOutput("http://a.gg?output=video"), WAbstractBackend::OutputVideo);
    QCOMPARE(backend->getTrackOutput("http://a.gg"),              WAbstractBackend::OutputMedia);
}

void TestBackendUniversal::playlist()
{
    WBackendNetPlaylistInfo info = backend->getPlaylistInfo("http://a.gg?list=b");

    QVERIFY(info.isValid());

    QVERIFY(info.isFeed() == false);

    QCOMPARE(info.id, QString("b"));

    QCOMPARE(backend->getUrlPlaylist(info), QString("http://a.gg?type=playlist&list=b"));

    info = backend->getPlaylistInfo("http://a.gg?type=feed&list=b");

    QVERIFY(info.isFeed());

    QCOMPARE(backend->getUrlPlaylist(info), QString("http://a.gg?type=feed&list=b"));

    QVERIFY(backend->getPlaylistInfo("http://a.gg").isValid() == false);
}

//-------------------------------------------------------------------------------------------------

void TestBackendUniversal::querySource()
{
    WBackendNetQuery query = backend->getQuerySource("http://a.gg", WAbstractBackend::SourceSafe);

    QCOMPARE(query.type,       WBackendNetQuery::TypeWeb);
    QCOMPARE(query.backend,    QString("other"));
    QCOMPARE(query.url,        QString("http://a.gg/safe"));
    QCOMPARE(query.id,         1);
    QCOMPARE(query.method,     QString("post"));
    QCOMPARE(query.header,     QString("header"));
    QCOMPARE(query.body,       QString("body"));
    QCOMPARE(query.clearItems, true);
    QCOMPARE(query.cookies,    true);
    QCOMPARE(query.skipError,  true);
    QCOMPARE(query.maxHost,    2);
    QCOMPARE(query.delay,      3);
    QCOMPARE(query.timeout,    4);
}

void TestBackendUniversal::query()
{
    WBackendNetQuery query = backend->getQueryTrack("http://a.gg");

    QCOMPARE(query.url, QString("http://a.gg/track"));

    // NOTE: Without a value in the script we keep the default one.
    WBackendNetQuery other;

    QCOMPARE(query.type,       other.type);
    QCOMPARE(query.backend,    QString("test"));
    QCOMPARE(query.id,         other.id);
    QCOMPARE(query.method,     other.method);
    QCOMPARE(query.header,     other.header);
    QCOMPARE(query.body,       other.body);
    QCOMPARE(query.clearItems, other.clearItems);
    QCOMPARE(query.cookies,    other.cookies);
    QCOMPARE(query.skipError,  other.skipError);
    QCOMPARE(query.maxHost,    other.maxHost);
    QCOMPARE(query.delay,      other.delay);
    QCOMPARE(query.timeout,    other.timeout);

    // NOTE: The script returns false.
    QVERIFY(backend->getQueryTrack("a.gg").isValid() == false);

    QCOMPARE(backend->getQueryPlaylist("http://a.gg").url, QString("http://a.gg/playlist"));
    QCOMPARE(backend->getQueryFolder  ("http://a.gg").url, QString("http://a.gg/folder"));
    QCOMPARE(backend->getQueryItem    ("http://a.gg").url, QString("http://a.gg/item"));
}

void TestBackendUniversal::createQuery()
{
    WBackendNetQuery query = backend->createQuery("a", "b", "c", "d");

    QCOMPARE(query.type, WBackendNetQuery::TypeAccount);
    QCOMPARE(query.url,  QString("http://a.gg/a/b/c/d"));

    QVERIFY(query.data.isNull());

    WBackendNetAccount account;

    account.account = "session";

    backend->applyAccount(account);

    QCOMPARE(backend->createQuery("a", "b", "c").data.toString(), QString("session"));
}

void TestBackendUniversal::queryFailed()
{
    QTest::ignoreMessage(QtDebugMsg, "PRINT [http://a.gg]");

    backend->queryFailed(WBackendNetQuery("http://a.gg"));
}

//-------------------------------------------------------------------------------------------------

void TestBackendUniversal::extractSource()
{
    WBackendNetQuery query("http://a.gg");

    query.cookie = "cookie";
    query.data   = "expiry";

    WBackendNetSource source = backend->extractSource("data", query);

    QVERIFY(source.valid);
    QVERIFY(source.reload);

    QCOMPARE(source.medias.count(), 2);
    QCOMPARE(source.audios.count(), 1);

    QCOMPARE(source.medias.value(WAbstractBackend::Quality720),     QString("data"));
    QCOMPARE(source.medias.value(WAbstractBackend::Quality1080),    QString("http://a.gg"));
    QCOMPARE(source.audios.value(WAbstractBackend::QualityDefault), QString("cookie"));

    QCOMPARE(source.chapters.count(), 1);

    QCOMPARE(source.chapters.first().time (), 62000);
    QCOMPARE(source.chapters.first().title(), QString("chapter"));

    QCOMPARE(source.subtitles.count(), 1);

    QCOMPARE(source.subtitles.first().source(), QString("subtitle.srt"));
    QCOMPARE(source.subtitles.first().title (), QString("chapter"));

    QCOMPARE(source.options, QStringList() << "a" << "b");

    QCOMPARE(source.expiry, QDateTime::fromSecsSinceEpoch(1000));

    QCOMPARE(source.nextQueries.count(), 1);

    query = source.nextQueries.first();

#ifndef SK_NO_TORRENT
    QCOMPARE(query.type, WBackendNetQuery::TypeTorrent);
#endif

    QCOMPARE(query.backend,    QString("other"));
    QCOMPARE(query.url,        QString("http://a.gg/next"));
    QCOMPARE(query.clearItems, true);
    QCOMPARE(query.maxHost,    2);
    QCOMPARE(query.timeout,    4);

    // FIXME: We lose the default expiry when the script doesn't set it.
    QEXPECT_FAIL("", "Default expiry", Continue);

    QVERIFY(backend->extractSource("data", WBackendNetQuery("http://a.gg")).expiry.isValid());
}

void TestBackendUniversal::extractTrack()
{
    WBackendNetTrack reply = backend->extractTrack("data", WBackendNetQuery("http://a.gg"));

    QVERIFY(reply.valid);

    QVERIFY(reply.reload == false);

    QCOMPARE(reply.cache, QByteArray("cache"));

    const WTrack & track = reply.track;

    QCOMPARE(track.type    (), WTrack::Live);
    QCOMPARE(track.state   (), WTrack::LoadCover);
    QCOMPARE(track.source  (), QString("http://a.gg"));
    QCOMPARE(track.title   (), QString("data"));
    QCOMPARE(track.cover   (), QString("cover"));
    QCOMPARE(track.author  (), QString("author"));
    QCOMPARE(track.feed    (), QString("feed"));
    QCOMPARE(track.duration(), 1000);
    QCOMPARE(track.date    (), QDateTime::fromSecsSinceEpoch(1000));

    reply = backend->extractTrack("", WBackendNetQuery("http://a.gg"));

    QVERIFY(reply.valid == false);

    // NOTE: Without a value in the script we keep the default one.
    QCOMPARE(reply.track.state   (), WTrack::Loaded);
    QCOMPARE(reply.track.duration(), WTrack().duration());

    QVERIFY(reply.track.date().isValid() == false);
}

void TestBackendUniversal::extractPlaylist()
{
    WBackendNetPlaylist reply = backend->extractPlaylist("data", WBackendNetQuery("http://a.gg"));

    QVERIFY(reply.valid);

    QCOMPARE(reply.title,          QString("data"));
    QCOMPARE(reply.cover,          QString("cover"));
    QCOMPARE(reply.currentIndex,   1);
    QCOMPARE(reply.clearDuplicate, true);

    QCOMPARE(reply.tracks.count(), 2);

    WTrack track = reply.tracks.at(0);

    QCOMPARE(track.state   (), WTrack::Loaded);
    QCOMPARE(track.source  (), QString("http://a.gg/a"));
    QCOMPARE(track.duration(), WTrack().duration());

    track = reply.tracks.at(1);

    QCOMPARE(track.type    (), WTrack::Live);
    QCOMPARE(track.state   (), WTrack::Default);
    QCOMPARE(track.title   (), QString("title"));
    QCOMPARE(track.cover   (), QString("cover"));
    QCOMPARE(track.author  (), QString("author"));
    QCOMPARE(track.feed    (), QString("feed"));
    QCOMPARE(track.duration(), 1000);
    QCOMPARE(track.date    (), QDateTime::fromSecsSinceEpoch(1000));

    QCOMPARE(reply.nextQueries.count(), 2);

    // NOTE: Without a value in the script we keep the default one.
    WBackendNetQuery query = reply.nextQueries.at(1);
    WBackendNetQuery other;

    QCOMPARE(query.url,        QString("http://a.gg/b"));
    QCOMPARE(query.backend,    QString("test"));
    QCOMPARE(query.clearItems, other.clearItems);
    QCOMPARE(query.maxHost,    other.maxHost);
    QCOMPARE(query.timeout,    other.timeout);
}

void TestBackendUniversal::extractFolder()
{
    WBackendNetFolder reply = backend->extractFolder("data", WBackendNetQuery("http://a.gg"));

    QVERIFY(reply.valid);

    QCOMPARE(reply.title,          QString("data"));
    QCOMPARE(reply.cover,          QString("cover"));
    QCOMPARE(reply.clearDuplicate, true);
    QCOMPARE(reply.scanItems,      true);

    QCOMPARE(reply.items.count(), 5);

    QCOMPARE(reply.items.at(0).type, WLibraryItem::Folder);
    QCOMPARE(reply.items.at(1).type, WLibraryItem::FolderSearch);
    QCOMPARE(reply.items.at(2).type, WLibraryItem::Playlist);
    QCOMPARE(reply.items.at(3).type, WLibraryItem::PlaylistFeed);
    QCOMPARE(reply.items.at(4).type, WLibraryItem::Item);

    const WLibraryFolderItem & item = reply.items.first();

    QCOMPARE(item.stateQuery, WLocalObject::Loaded);
    QCOMPARE(item.source,     QString("http://a.gg"));
    QCOMPARE(item.title,      QString("title"));
    QCOMPARE(item.cover,      QString("cover"));
    QCOMPARE(item.label,      QString("label"));

    QCOMPARE(reply.items.last().stateQuery, WLocalObject::Default);
}

void TestBackendUniversal::extractItem()
{
    WBackendNetItem reply = backend->extractItem("data", WBackendNetQuery("http://a.gg"));

    QVERIFY(reply.valid);

    QCOMPARE(reply.data,      QByteArray("data"));
    QCOMPARE(reply.extension, QString("txt"));
}

void TestBackendUniversal::extractAccount()
{
    WBackendNetAccount reply = backend->extractAccount("data", WBackendNetQuery("http://a.gg"));

    QCOMPARE(reply.account.toString(), QString("data"));

    QCOMPARE(reply.error,  QString("error"));
    QCOMPARE(reply.next,   QString("next"));
    QCOMPARE(reply.expiry, QDateTime::fromSecsSinceEpoch(1000));
}

//-------------------------------------------------------------------------------------------------

void TestBackendUniversal::global()
{
    WBackendNetQuery query("http://a.gg");

    // NOTE: The scripts share the global variable once the reply is applied.
    backend->applySource(query, backend->extractSource("data", query));

    QCOMPARE(backend->getQuerySource("", WAbstractBackend::SourceDefault).data.toString(),
             QString("source"));

    backend->applyTrack(query, backend->extractTrack("data", query));

    QCOMPARE(backend->getQuerySource("", WAbstractBackend::SourceDefault).data.toString(),
             QString("track"));

    backend->applyPlaylist(query, backend->extractPlaylist("data", query));

    QCOMPARE(backend->getQuerySource("", WAbstractBackend::SourceDefault).data.toString(),
             QString("playlist"));

    backend->applyFolder(query, backend->extractFolder("data", query));

    QCOMPARE(backend->getQuerySource("", WAbstractBackend::SourceDefault).data.toString(),
             QString("folder"));

    backend->applyItem(query, backend->extractItem("data", query));

    QCOMPARE(backend->getQuerySource("", WAbstractBackend::SourceDefault).data.toString(),
             QString("item"));
}

void TestBackendUniversal::empty()
{
    load("# VBML 1.0.6\n\nversion: 1.0.0\n");

    WBackendNetQuery query("http://a.gg");

    QVERIFY(backend->getAccount().isEmpty());

    QVERIFY(backend->hasSearch     () == false);
    QVERIFY(backend->isSearchEngine() == false);

    QVERIFY(backend->getTrackId    (query.url)                .isEmpty());
    QVERIFY(backend->getUrlTrack   ("a")                      .isEmpty());
    QVERIFY(backend->getUrlPlaylist(WBackendNetPlaylistInfo()).isEmpty());

    QCOMPARE(backend->getTrackOutput(query.url), WAbstractBackend::OutputMedia);

    QVERIFY(backend->getPlaylistInfo (query.url)    .isValid() == false);
    QVERIFY(backend->getQueryTrack   (query.url)    .isValid() == false);
    QVERIFY(backend->createQuery     ("a", "b", "c").isValid() == false);

    QVERIFY(backend->extractSource  ("data", query).medias.isEmpty());
    QVERIFY(backend->extractTrack   ("data", query).track.source().isEmpty());
    QVERIFY(backend->extractPlaylist("data", query).tracks.isEmpty());
    QVERIFY(backend->extractFolder  ("data", query).items .isEmpty());
    QVERIFY(backend->extractItem    ("data", query).data  .isEmpty());
    QVERIFY(backend->extractAccount ("data", query).account.isNull());

    backend->queryFailed(query);
}

//-------------------------------------------------------------------------------------------------

void TestBackendUniversal::checkCover_data()
{
    QTest::addColumn<QString>("search");
    QTest::addColumn<bool>("audio");
    QTest::addColumn<bool>("video");

    QTest::newRow("tracks") << "tracks"     << false << false;
    QTest::newRow("audio")  << "coverAudio" << true  << false;
    QTest::newRow("video")  << "coverVideo" << false << true;
}

void TestBackendUniversal::checkCover()
{
    QFETCH(QString, search);
    QFETCH(bool,    audio);
    QFETCH(bool,    video);

    load("# VBML 1.0.6\n\nversion: 1.0.0\n\nsearch: " + search.toUtf8() + '\n');

    QCOMPARE(backend->isSearchCover(), audio || video);

    QCOMPARE(backend->checkCover("", "a.mp3"), audio);
    QCOMPARE(backend->checkCover("", "a.mp4"), video);
}

//-------------------------------------------------------------------------------------------------

void TestBackendUniversal::update()
{
    QByteArray text = data;

    text.replace("http://a.gg/backend.vbml", server.url("/test.vbml").toUtf8());

    load(text);

    QSignalSpy spyA(backend, SIGNAL(loaded ()));
    QSignalSpy spyB(backend, SIGNAL(updated()));

    // NOTE: The script is in the cache.
    QCOMPARE(backend->getUrlTrack("b"), QString("http://a.gg?track=b"));

    server.add("/test.vbml", text);

    backend->update();

    QVERIFY(spyA.wait());

    QCOMPARE(spyB.count(), 0);

    text.replace("version: 1.0.0", "version: 1.0.1");
    text.replace("http://a.gg?track=", "http://b.gg?track=");

    server.add("/test.vbml", text);

    backend->update();

    QVERIFY(spyA.wait());

    QCOMPARE(spyB.count(), 1);

    QCOMPARE(backend->getUrlTrack("b"), QString("http://b.gg?track=b"));

    QTRY_COMPARE(WControllerFile::readAll(fileName), text);
}

void TestBackendUniversal::updateError()
{
    QByteArray text = data;

    text.replace("http://a.gg/backend.vbml", server.url("/test.vbml").toUtf8());

    load(text);

    QSignalSpy spy(backend, SIGNAL(loaded()));

    // NOTE: We keep the current backend when the request fails.
    server.add("/test.vbml", "error", "Content-Type: text/plain", "404 Not Found");

    backend->update();

    QVERIFY(spy.wait());

    server.add("/test.vbml", "");

    backend->update();

    QVERIFY(spy.wait());

    QCOMPARE(backend->title(), QString("Backend"));

    QCOMPARE(WControllerFile::readAll(fileName), text);

    // NOTE: A backend needs an origin to be updated.
    load("# VBML 1.0.6\n\nversion: 1.0.0\n");

    QTest::ignoreMessage(QtWarningMsg,
                         "WBackendUniversal::update: 'origin' is empty for [test].");

    backend->update();
}

void TestBackendUniversal::reload()
{
    QCOMPARE(backend->getUrlTrack("b"), QString("http://a.gg?track=b"));

    QByteArray text = data;

    text.replace("http://a.gg?track=", "http://b.gg?track=");

    WControllerFile::writeFile(fileName, text);

    QSignalSpy spy(backend, SIGNAL(loaded()));

    backend->reload();

    // NOTE: The second call replaces the first one.
    backend->reload();

    QVERIFY(spy.wait());

    QCOMPARE(backend->getUrlTrack("b"), QString("http://b.gg?track=b"));

    QVERIFY(QFile::remove(fileName));

    backend->reload();

    QVERIFY(spy.wait());

    QCOMPARE(spy.count(), 2);

    QVERIFY(backend->title().isEmpty());
}

void TestBackendUniversal::patch()
{
    QTest::ignoreMessage(QtWarningMsg, "WControllerPlaylist_patch: Patching.");

    // NOTE: The old names still work.
    load("# VBML 1.0.0\n\ntype: backend\n\nsource: " + server.url("/patch.vbml").toUtf8()
         + "\n\nversion: 1.0.0\n\nTRACK_ID: |\n    RETURN (GET_LIST (LIST url) 0)\n");

    QCOMPARE(backend->getTrackId("a"), QString("a"));

    QTest::ignoreMessage(QtWarningMsg,
                         "WBackendUniversalQuery::extract: The required API is too high.");

    server.add("/patch.vbml", "# VBML 9.0.0\n\nversion: 1.0.0\n\ntitle: Title\n");

    QSignalSpy spy(backend, SIGNAL(loaded()));

    backend->update();

    QVERIFY(spy.wait());

    QCOMPARE(backend->title(), QString("Title"));
}

W_TEST(TestBackendUniversal)

#include "TestBackendUniversal.moc"
