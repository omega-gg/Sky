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
#include <QBuffer>
#include <QTimer>

// Sk includes
#include <WControllerApplication>
#include <WControllerPlaylist>

// Test includes
#include <Test.h>
#include "TestBackend.h"

//-------------------------------------------------------------------------------------------------
// EmptyBackend
//-------------------------------------------------------------------------------------------------

class EmptyBackend : public WBackendNet
{
public:
    EmptyBackend() : WBackendNet(new WBackendNetPrivate(this)) {}

public: // WBackendNet implementation
    /* virtual */ QString getId   () const { return "empty"; }
    /* virtual */ QString getTitle() const { return "Empty"; }
};

//-------------------------------------------------------------------------------------------------
// TestBackendNet
//-------------------------------------------------------------------------------------------------

class TestBackendNet : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void query  ();
    void replies();
    void empty  ();

    void checkQuery_data();
    void checkQuery();

    void time();

    void extractQuery();

    void typeFromQuery_data();
    void typeFromQuery();

    void sources();

    void load();

    void lock  ();
    void loaded();

    // Loader

    void loader      ();
    void loaderBase  ();
    void loaderLate  ();
    void loaderCache ();
    void loaderReload();

    // Controller

    void controller       ();
    void controllerUrls   ();
    void controllerRelated();
    void controllerQueries();

private: // Functions
    QIODevice * createDevice(const QByteArray & data);

private slots:
    void onSource  (QIODevice * device, const WBackendNetSource   & source);
    void onTrack   (QIODevice * device, const WBackendNetTrack    & track);
    void onPlaylist(QIODevice * device, const WBackendNetPlaylist & playlist);
    void onFolder  (QIODevice * device, const WBackendNetFolder   & folder);
    void onItem    (QIODevice * device, const WBackendNetItem     & item);

private: // Variables
    QList<QIODevice *> _devices;

    WBackendNetSource   _source;
    WBackendNetTrack    _track;
    WBackendNetPlaylist _playlist;
    WBackendNetFolder   _folder;
    WBackendNetItem     _item;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

QIODevice * TestBackendNet::createDevice(const QByteArray & data)
{
    QBuffer * buffer = new QBuffer(this);

    buffer->setData(data);

    buffer->open(QIODevice::ReadOnly);

    return buffer;
}

void TestBackendNet::onSource(QIODevice * device, const WBackendNetSource & source)
{
    _devices.append(device);

    _source = source;
}

void TestBackendNet::onTrack(QIODevice * device, const WBackendNetTrack & track)
{
    _devices.append(device);

    _track = track;
}

void TestBackendNet::onPlaylist(QIODevice * device, const WBackendNetPlaylist & playlist)
{
    _devices.append(device);

    _playlist = playlist;
}

void TestBackendNet::onFolder(QIODevice * device, const WBackendNetFolder & folder)
{
    _devices.append(device);

    _folder = folder;
}

void TestBackendNet::onItem(QIODevice * device, const WBackendNetItem & item)
{
    _devices.append(device);

    _item = item;
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestBackendNet::initTestCase()
{
    if (WControllerPlaylist::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER(WControllerPlaylist);
    }
}

//-------------------------------------------------------------------------------------------------

void TestBackendNet::query()
{
    WBackendNetQuery query;

    QVERIFY(query.isValid() == false);

    QCOMPARE(query.type,        WBackendNetQuery::TypeDefault);
    QCOMPARE(query.target,      WBackendNetQuery::TargetDefault);
    QCOMPARE(query.scope,       WAbstractLoader::ScopeDefault);
    QCOMPARE(query.priority,    QNetworkRequest::NormalPriority);
    QCOMPARE(query.mode,        WAbstractBackend::SourceDefault);
    QCOMPARE(query.currentTime, -1);
    QCOMPARE(query.maxHost,     3);
    QCOMPARE(query.timeout,     -1);

    query = WBackendNetQuery("url", 2);

    QVERIFY(query.isValid());

    QCOMPARE(query.url,       QString("url"));
    QCOMPARE(query.indexNext, 2);

    query = WBackendNetQuery("url", "base", 3);

    QCOMPARE(query.urlBase,   QString("base"));
    QCOMPARE(query.indexNext, 3);

    query = WBackendNetQuery(WBackendNetQuery::TypeWeb, "url", 4);

    QCOMPARE(query.type,      WBackendNetQuery::TypeWeb);
    QCOMPARE(query.indexNext, 4);

    query = WBackendNetQuery(WBackendNetQuery::TypeVbml, "url", "base", 5);

    query.target      = WBackendNetQuery::TargetM3u;
    query.scope       = WAbstractLoader::ScopeText;
    query.backend     = "backend";
    query.urlRedirect = "redirect";
    query.typeSource  = WTrack::Live;
    query.currentTime = 6;
    query.id          = 7;
    query.indexReload = 8;
    query.priority    = QNetworkRequest::HighPriority;
    query.mode        = WAbstractBackend::SourceSafe;
    query.data        = "data";
    query.method      = "method";
    query.header      = "header";
    query.body        = "body";
    query.cookie      = "cookie";
    query.clearItems  = true;
    query.cookies     = true;
    query.skipError   = true;
    query.maxHost     = 9;
    query.delay       = 10;
    query.timeout     = 11;

    WBackendNetQuery copy(query);

    QCOMPARE(copy.type,        WBackendNetQuery::TypeVbml);
    QCOMPARE(copy.target,      WBackendNetQuery::TargetM3u);
    QCOMPARE(copy.scope,       WAbstractLoader::ScopeText);
    QCOMPARE(copy.backend,     QString("backend"));
    QCOMPARE(copy.url,         QString("url"));
    QCOMPARE(copy.urlBase,     QString("base"));
    QCOMPARE(copy.urlRedirect, QString("redirect"));
    QCOMPARE(copy.typeSource,  WTrack::Live);
    QCOMPARE(copy.currentTime, 6);
    QCOMPARE(copy.id,          7);
    QCOMPARE(copy.indexNext,   5);
    QCOMPARE(copy.indexReload, 8);
    QCOMPARE(copy.priority,    QNetworkRequest::HighPriority);
    QCOMPARE(copy.mode,        WAbstractBackend::SourceSafe);
    QCOMPARE(copy.data,        QVariant("data"));
    QCOMPARE(copy.method,      QString("method"));
    QCOMPARE(copy.header,      QString("header"));
    QCOMPARE(copy.body,        QString("body"));
    QCOMPARE(copy.cookie,      QString("cookie"));
    QCOMPARE(copy.clearItems,  true);
    QCOMPARE(copy.cookies,     true);
    QCOMPARE(copy.skipError,   true);
    QCOMPARE(copy.maxHost,     9);
    QCOMPARE(copy.delay,       10);
    QCOMPARE(copy.timeout,     11);
}

void TestBackendNet::replies()
{
    WBackendNetSource source;

    QVERIFY(source.valid);

    QVERIFY(source.reload == false);

    // NOTE: A source expires after 8 hours.
    qint64 seconds = QDateTime::currentDateTime().secsTo(source.expiry);

    QVERIFY(seconds > 3600 * 8 - 10 && seconds <= 3600 * 8);

    QCOMPARE(WBackendNetPlaylist().currentIndex, -1);
    QCOMPARE(WBackendNetFolder  ().currentIndex, -1);

    WBackendNetPlaylistInfo info;

    QCOMPARE(info.type, WLibraryItem::Playlist);

    QVERIFY(info.isValid() == false);
    QVERIFY(info.isFeed () == false);

    info = WBackendNetPlaylistInfo(WLibraryItem::PlaylistFeed, "id");

    QVERIFY(info.isValid());
    QVERIFY(info.isFeed ());
}

void TestBackendNet::empty()
{
    EmptyBackend backend;

    QStringList functions;

    functions << "getUrlTrack" << "getUrlPlaylist" << "extractSource" << "extractTrack"
              << "extractPlaylist" << "extractFolder" << "extractItem" << "extractAccount";

    foreach (const QString & function, functions)
    {
        QTest::ignoreMessage(QtWarningMsg,
                             qPrintable("WBackendNet::" + function + ": Not supported."));
    }

    QCOMPARE(backend.id   (), QString("empty"));
    QCOMPARE(backend.title(), QString("Empty"));

    QVERIFY(backend.isLoaded());

    QVERIFY(backend.hasSearch     () == false);
    QVERIFY(backend.isSearchEngine() == false);
    QVERIFY(backend.isSearchCover () == false);

    QVERIFY(backend.checkCover("", "") == false);

    QVERIFY(backend.validate       ().isEmpty());
    QVERIFY(backend.getHost        ().isEmpty());
    QVERIFY(backend.getCover       ().isEmpty());
    QVERIFY(backend.getHub         ().isEmpty());
    QVERIFY(backend.getLibraryItems().isEmpty());
    QVERIFY(backend.getAccount     ().isEmpty());

    QVERIFY(backend.getLibraryItem("").isValid() == false);

    QVERIFY(backend.getTrackId ("url").isEmpty());
    QVERIFY(backend.getUrlTrack("id") .isEmpty());

    QVERIFY(backend.getUrlPlaylist(WBackendNetPlaylistInfo()).isEmpty());

    QCOMPARE(backend.getTrackOutput("url"), WAbstractBackend::OutputMedia);

    QVERIFY(backend.getPlaylistInfo("url").isValid() == false);

    QVERIFY(backend.getQuerySource("url", WAbstractBackend::SourceDefault).isValid() == false);

    QVERIFY(backend.getQueryTrack   ("url").isValid() == false);
    QVERIFY(backend.getQueryPlaylist("url").isValid() == false);
    QVERIFY(backend.getQueryFolder  ("url").isValid() == false);
    QVERIFY(backend.getQueryItem    ("url").isValid() == false);

    QVERIFY(backend.createQuery("search", "tracks", "q").isValid() == false);

    WBackendNetQuery query;

    QVERIFY(backend.extractSource  ("", query).medias.isEmpty());
    QVERIFY(backend.extractTrack   ("", query).track .source().isEmpty());
    QVERIFY(backend.extractPlaylist("", query).tracks.isEmpty());
    QVERIFY(backend.extractFolder  ("", query).items .isEmpty());
    QVERIFY(backend.extractItem    ("", query).data  .isEmpty());
    QVERIFY(backend.extractAccount ("", query).error .isEmpty());

    backend.reload();

    backend.queryFailed  (query);
    backend.applySource  (query, WBackendNetSource  ());
    backend.applyTrack   (query, WBackendNetTrack   ());
    backend.applyPlaylist(query, WBackendNetPlaylist());
    backend.applyFolder  (query, WBackendNetFolder  ());
    backend.applyItem    (query, WBackendNetItem    ());
    backend.applyAccount (WBackendNetAccount());
}

//-------------------------------------------------------------------------------------------------

void TestBackendNet::checkQuery_data()
{
    QTest::addColumn<QString>("url");
    QTest::addColumn<bool>("result");

    QTest::newRow("empty") << ""                                              << false;
    QTest::newRow("url")   << "http://test.gg?backend=test"                   << false;
    QTest::newRow("run")   << "vbml:run?backend=test&method=view&label=label" << true;
    QTest::newRow("uri")   << "vbml:text"                                     << false;
}

void TestBackendNet::checkQuery()
{
    // NOTE: Every url matches an empty application url.
    sk->setApplicationUrl("http://app.gg");

    QFETCH(QString, url);
    QFETCH(bool,    result);

    QCOMPARE(WBackendNet::checkQuery(url), result);

    QVERIFY(WBackendNet::checkQuery("http://app.gg?backend=test"));
}

void TestBackendNet::time()
{
    QCOMPARE(WBackendNet::timeToString(-1),    QString());
    QCOMPARE(WBackendNet::timeToString(0),     QString("0"));
    QCOMPARE(WBackendNet::timeToString(61500), QString("61"));

    QCOMPARE(WBackendNet::stringToTime(""),   -1);
    QCOMPARE(WBackendNet::stringToTime("61"), 61000);
    QCOMPARE(WBackendNet::stringToTime("a"),  0);
}

void TestBackendNet::extractQuery()
{
    TestBackend backend("test");

    QString url = WControllerPlaylist::createSource("test", "search", "tracks", "a & b?", "9");

    WBackendNetQuery query = backend.extractQuery(url);

    QCOMPARE(query.url,     QString("/search/tracks/a & b?9"));
    QCOMPARE(query.backend, QString("test"));
}

void TestBackendNet::typeFromQuery_data()
{
    QTest::addColumn<QString>("method");
    QTest::addColumn<QString>("label");
    QTest::addColumn<int>("result");

    int item     = WLibraryItem::Item;
    int folder   = WLibraryItem::Folder;
    int playlist = WLibraryItem::Playlist;

    QTest::newRow("view")           << "view"      << ""          << playlist;
    QTest::newRow("related")        << "related"   << "tracks"    << playlist;
    QTest::newRow("subtitles")      << "subtitles" << ""          << folder;
    QTest::newRow("tracks")         << "search"    << "tracks"    << playlist;
    QTest::newRow("playlists")      << "search"    << "playlists" << folder;
    QTest::newRow("urls")           << "search"    << "urls"      << folder;
    QTest::newRow("site")           << "search"    << "site"      << folder;
    QTest::newRow("search unknown") << "search"    << "unknown"   << item;
    QTest::newRow("unknown")        << "unknown"   << "tracks"    << item;
}

void TestBackendNet::typeFromQuery()
{
    QFETCH(QString, method);
    QFETCH(QString, label);
    QFETCH(int,     result);

    TestBackend backend("test");

    QString url = WControllerPlaylist::createSource("test", method, label, "q");

    QCOMPARE(static_cast<int> (backend.typeFromQuery(url)), result);
}

void TestBackendNet::sources()
{
    TestBackend backend("test");

    QString track    = "http://test.gg/track/a";
    QString playlist = "http://test.gg/feed/b";

    QCOMPARE(backend.getPlaylistType(playlist), WLibraryItem::PlaylistFeed);
    QCOMPARE(backend.getPlaylistId  (playlist), QString("b"));

    QCOMPARE(backend.getSourceTrack   (track + "#1"),    track);
    QCOMPARE(backend.getSourcePlaylist(playlist + "#1"), playlist);

    QCOMPARE(backend.getSourceTrack   (playlist), QString());
    QCOMPARE(backend.getSourcePlaylist(track),    QString());
}

//-------------------------------------------------------------------------------------------------

void TestBackendNet::load()
{
    TestBackend backend("test");

    WBackendNetQuery query("url");

    QList<QIODevice *> devices;

    devices.append(createDevice("media: a"));
    devices.append(createDevice("title: b"));
    devices.append(createDevice("title: c\ntrack: d"));
    devices.append(createDevice("title: e\nplaylist: f"));
    devices.append(createDevice("data: g"));

    // NOTE: The data is extracted in the thread of the controller.
    backend.loadSource(devices.at(0), query, this,
                       SLOT(onSource(QIODevice *, WBackendNetSource)));

    backend.loadTrack(devices.at(1), query, this,
                      SLOT(onTrack(QIODevice *, WBackendNetTrack)));

    backend.loadPlaylist(devices.at(2), query, this,
                         SLOT(onPlaylist(QIODevice *, WBackendNetPlaylist)));

    backend.loadFolder(devices.at(3), query, this,
                       SLOT(onFolder(QIODevice *, WBackendNetFolder)));

    backend.loadItem(devices.at(4), query, this,
                     SLOT(onItem(QIODevice *, WBackendNetItem)));

    QTRY_COMPARE(_devices, devices);

    QCOMPARE(_source.medias.value(WAbstractBackend::QualityDefault), QString("a"));

    QCOMPARE(_track.track.title(), QString("b"));

    QCOMPARE(_playlist.title,                 QString("c"));
    QCOMPARE(_playlist.tracks.first().source(), QString("d"));

    QCOMPARE(_folder.title,                QString("e"));
    QCOMPARE(_folder.items.first().source, QString("f"));

    QCOMPARE(_item.data, QByteArray("g"));

    WNetReplyTrack reply(devices.at(1), query);

    QCOMPARE(reply.device(), devices.at(1));

    QCOMPARE(reply.query().url, QString("url"));

    qDeleteAll(devices);
}

//-------------------------------------------------------------------------------------------------

void TestBackendNet::lock()
{
    QPointer<WBackendNet> backend = new TestBackend("test");

    // NOTE: Without a loader the backend is deleted right away.
    QVERIFY(backend->tryDelete());

    QTRY_VERIFY(backend == NULL);
}

void TestBackendNet::loaded()
{
    TestBackend backend("test");

    QSignalSpy spy(&backend, SIGNAL(loadedChanged()));

    backend.setLoaded(false);

    QVERIFY(backend.isLoaded() == false);

    backend.setLoaded(true);

    QVERIFY(backend.isLoaded());

    QCOMPARE(spy.count(), 1);
}

//-------------------------------------------------------------------------------------------------
// Loader
//-------------------------------------------------------------------------------------------------

void TestBackendNet::loader()
{
    TestLoader loader;

    WBackendNet * backend = loader.create("test");

    QCOMPARE(backend->id    (), QString("test"));
    QCOMPARE(backend->parent(), &loader);

    // NOTE: We always get the same backend.
    QCOMPARE(loader.create("test"),               backend);
    QCOMPARE(loader.match ("http://www.Test.gg"), backend);
    QCOMPARE(loader.matchCover("cover", ""),      loader.backendSearch());

    QVERIFY(loader.create("none")        == NULL);
    QVERIFY(loader.match ("http://a.gg") == NULL);

    QVERIFY(loader.matchCover("none", "") == NULL);

    QCOMPARE(loader.idFromUrl   ("http://test.gg/a"), QString("test"));
    QCOMPARE(loader.coverFromUrl("http://test.gg/a"), QString("cover"));
    QCOMPARE(loader.hubFromUrl  ("http://test.gg/a"), QString("hub"));

    QCOMPARE(loader.coverFromUrl("http://a.gg"), QString());
    QCOMPARE(loader.hubFromUrl  ("http://a.gg"), QString());

    for (int i = 0; i < 3; i++) backend->tryDelete();

    backend = loader.backendSearch();

    for (int i = 0; i < 3; i++) backend->tryDelete();
}

void TestBackendNet::loaderBase()
{
    WBackendLoader loader;

    WLibraryFolder folder;

    loader.createFolderItems(&folder, WLibraryItem::PlaylistSearch);

    QVERIFY(folder.isEmpty());

    QVERIFY(loader.checkId("test") == false);

    QVERIFY(loader.create       ("test")           == NULL);
    QVERIFY(loader.match        ("http://test.gg") == NULL);
    QVERIFY(loader.matchCover   ("cover", "")      == NULL);
    QVERIFY(loader.backendSearch()                 == NULL);

    QVERIFY(loader.coverFromId("test").isEmpty());
    QVERIFY(loader.hubFromId  ("test").isEmpty());
}

void TestBackendNet::loaderLate()
{
    TestLoader loader;

    // NOTE: This waits for the backend.
    WBackendNet * backend = loader.create("late");

    QVERIFY(backend->isLoaded());

    backend->tryDelete();
}

void TestBackendNet::loaderCache()
{
    QCOMPARE(WBackendLoader::getMaxCache(), 50);

    WBackendLoader::setMaxCache(2);

    TestLoader loader;

    // NOTE: A backend stays in the cache until we need the place.
    QPointer<WBackendNet> backend = loader.get("test");

    QCOMPARE(loader.create("test"), backend.data());

    QPointer<WBackendNet> search = loader.get("search");

    QCoreApplication::sendPostedEvents(NULL, QEvent::DeferredDelete);

    QVERIFY(search == NULL);

    // NOTE: A backend in use is never deleted.
    loader.clearCache();

    QCoreApplication::sendPostedEvents(NULL, QEvent::DeferredDelete);

    QVERIFY(backend);

    backend->tryDelete();

    loader.clearCache();

    QCoreApplication::sendPostedEvents(NULL, QEvent::DeferredDelete);

    QVERIFY(backend == NULL);

    WBackendLoader::setMaxCache(50);

    QCOMPARE(WBackendLoader::getMaxCache(), 50);
}

void TestBackendNet::loaderReload()
{
    TestLoader loader;

    TestBackend * backend = loader.get("test");

    loader.reloadBackends();

    QCOMPARE(backend->calls, QStringList() << "reload");
}

//-------------------------------------------------------------------------------------------------
// Controller
//-------------------------------------------------------------------------------------------------

void TestBackendNet::controller()
{
    QVERIFY(wControllerPlaylist->backendFromId("test") == NULL);
    QVERIFY(wControllerPlaylist->backendSearch()       == NULL);

    TestLoader loader;

    WBackendNet * test   = loader.get("test");
    WBackendNet * search = loader.get("search");

    QString track    = "http://test.gg/track/a";
    QString playlist = "http://test.gg/playlist/a";

    QCOMPARE(wControllerPlaylist->backendFromId      ("test"),   test);
    QCOMPARE(wControllerPlaylist->backendFromUrl     (track),    test);
    QCOMPARE(wControllerPlaylist->backendFromSource  (track),    test);
    QCOMPARE(wControllerPlaylist->backendFromTrack   (track),    test);
    QCOMPARE(wControllerPlaylist->backendFromPlaylist(playlist), test);

    QCOMPARE(wControllerPlaylist->backendSearch(), search);

    QCOMPARE(wControllerPlaylist->backendForCover("cover", ""), search);

    QString url = WControllerPlaylist::createSource("test", "search", "tracks", "q");

    QCOMPARE(wControllerPlaylist->backendFromUrl(url), test);

    for (int i = 0; i < 6; i++) test  ->tryDelete();
    for (int i = 0; i < 2; i++) search->tryDelete();

    QVERIFY(wControllerPlaylist->backendFromId      ("none")        == NULL);
    QVERIFY(wControllerPlaylist->backendFromUrl     ("http://a.gg") == NULL);
    QVERIFY(wControllerPlaylist->backendFromTrack   ("http://a.gg") == NULL);
    QVERIFY(wControllerPlaylist->backendFromPlaylist("http://a.gg") == NULL);
    QVERIFY(wControllerPlaylist->backendFromTrack   (playlist)      == NULL);
    QVERIFY(wControllerPlaylist->backendFromPlaylist(track)         == NULL);
    QVERIFY(wControllerPlaylist->backendForCover    ("none", "")    == NULL);

    QCOMPARE(wControllerPlaylist->backendIdFromSource(track),         QString("test"));
    QCOMPARE(wControllerPlaylist->backendIdFromSource("http://a.gg"), QString());

    QCOMPARE(wControllerPlaylist->backendIdFromText("Test query"), QString("test"));
    QCOMPARE(wControllerPlaylist->backendIdFromText("none query"), QString());

    QCOMPARE(wControllerPlaylist->backendSearchId(), QString("search"));

    QCOMPARE(wControllerPlaylist->backendCoverFromId ("test"), QString("cover"));
    QCOMPARE(wControllerPlaylist->backendCoverFromUrl(track),  QString("cover"));
    QCOMPARE(wControllerPlaylist->backendHubFromId   ("test"), QString("hub"));
    QCOMPARE(wControllerPlaylist->backendHubFromUrl  (track),  QString("hub"));

    QCOMPARE(wControllerPlaylist->backendCoverFromId ("none"),        QString());
    QCOMPARE(wControllerPlaylist->backendCoverFromUrl("http://a.gg"), QString());
    QCOMPARE(wControllerPlaylist->backendHubFromId   ("none"),        QString());
    QCOMPARE(wControllerPlaylist->backendHubFromUrl  ("http://a.gg"), QString());
}

void TestBackendNet::controllerUrls()
{
    TestLoader loader;

    QString track    = "http://test.gg/track/a";
    QString playlist = "http://test.gg/feed/a";

    QCOMPARE(wControllerPlaylist->urlType(playlist),      WLibraryItem::PlaylistFeed);
    QCOMPARE(wControllerPlaylist->urlType(track),         WLibraryItem::Item);
    QCOMPARE(wControllerPlaylist->urlType("http://a.gg"), WLibraryItem::Item);

    QVERIFY(wControllerPlaylist->urlIsTrack    (track));
    QVERIFY(wControllerPlaylist->urlIsTrackOnly(track));
    QVERIFY(wControllerPlaylist->urlIsPlaylist (playlist));

    QVERIFY(wControllerPlaylist->urlIsTrack("http://a.gg/a.mp4"));

    QVERIFY(wControllerPlaylist->urlIsTrack    (playlist)         == false);
    QVERIFY(wControllerPlaylist->urlIsTrackOnly(playlist)         == false);
    QVERIFY(wControllerPlaylist->urlIsTrackOnly("http://test.gg") == false);
    QVERIFY(wControllerPlaylist->urlIsTrackOnly("http://a.gg")    == false);
    QVERIFY(wControllerPlaylist->urlIsPlaylist (track)            == false);

    QVERIFY(wControllerPlaylist->sourceIsAudio("http://a.gg/a.mp3"));
    QVERIFY(wControllerPlaylist->sourceIsAudio("http://test.gg/track/audio"));

    QVERIFY(wControllerPlaylist->sourceIsVideo(track));
    QVERIFY(wControllerPlaylist->sourceIsVideo("http://a.gg"));

    QVERIFY(wControllerPlaylist->sourceIsVideo("http://a.gg/a.mp3") == false);
}

void TestBackendNet::controllerRelated()
{
    TestLoader loader;

    QString track = "http://test.gg/track/a";

    QCOMPARE(wControllerPlaylist->sourceRelatedTracks(track, "title", 5000),
             WControllerPlaylist::createSource("test", "related", "tracks", "a", "5"));

    QCOMPARE(wControllerPlaylist->sourceRelatedTracks("http://test.gg", "title"),
             WControllerPlaylist::createSource("test", "related", "tracks", "http://test.gg"));

    // NOTE: Without a backend we use the VBML of the url.
    QCOMPARE(wControllerPlaylist->sourceRelatedTracks("http://a.gg", "title"),
             WControllerPlaylist::createSource("vbml", "related", "tracks", "http://a.gg"));

    QCOMPARE(wControllerPlaylist->sourceRelatedTracks("http://a.gg#ctx=b", "title"),
             WControllerPlaylist::createSource("vbml", "related", "tracks",
                                               "http://a.gg#ctx=b") + "#ctx=b");

    QCOMPARE(wControllerPlaylist->sourceRelatedTracks("", "title"), QString());
}

void TestBackendNet::controllerQueries()
{
    TestLoader loader("http://server");

    WBackendNetQuery query = wControllerPlaylist->queryPlaylist("http://test.gg/playlist/a");

    QCOMPARE(query.url,    QString("http://server/playlist/a"));
    QCOMPARE(query.target, WBackendNetQuery::TargetDefault);

    query = wControllerPlaylist->queryPlaylist("http://a.gg");

    QCOMPARE(query.url,    QString("http://a.gg"));
    QCOMPARE(query.target, WBackendNetQuery::TargetHtml);

    QVERIFY(wControllerPlaylist->queryPlaylist("").isValid() == false);

    query = wControllerPlaylist->queryRelatedTracks("http://test.gg/track/a", "title");

    QCOMPARE(query.url, QString("http://server/related/tracks/a"));

    QStringList urls;

    urls << "http://a.gg" << "vbml:text" << "http://a.gg/a.vbml" << "http://a.gg/a.png";

    foreach (const QString & url, urls)
    {
        query = wControllerPlaylist->queryRelatedTracks(url, "title");

        QCOMPARE(query.url,     url);
        QCOMPARE(query.backend, QString("vbml"));
        QCOMPARE(query.target,  WBackendNetQuery::TargetRelated);
    }

    // NOTE: The related tracks of a file are in the same folder.
    query = wControllerPlaylist->queryRelatedTracks("file:///a/b.mp4", "title");

    QCOMPARE(query.target, WBackendNetQuery::TargetFolder);

    QVERIFY(query.url.endsWith("/a"));

    QVERIFY(wControllerPlaylist->queryRelatedTracks("", "title").isValid() == false);
}

W_TEST(TestBackendNet)

#include "TestBackendNet.moc"
