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
#include <WAbstractLoader>
#include <WControllerDownload>
#include <WControllerFile>
#include <WControllerMedia>
#include <WControllerPlaylist>
#include <WControllerTorrent>
#include <WDownloadHookTorrent>
#include <WMediaDownload>

// Test includes
#include <Test.h>

// Static variables

// NOTE: An http url could be a VBML, so the media controller would load it.
static const QString URL = "ftp://a.gg/a.torrent";

//-------------------------------------------------------------------------------------------------
// LoaderNone
//-------------------------------------------------------------------------------------------------

// NOTE: This loader never replies.
class LoaderNone : public WAbstractLoader
{
protected: // WAbstractLoader implementation
    /* virtual */ QIODevice * load(WRemoteData *) { return new QBuffer; }
};

//-------------------------------------------------------------------------------------------------
// TestDownloadHookTorrent
//-------------------------------------------------------------------------------------------------

// NOTE: The torrent file never loads, we send the events of the engine ourselves.
class TestDownloadHookTorrent : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase   ();
    void cleanupTestCase();

    void init   ();
    void cleanup();

    void check();

    void load     ();
    void loadFirst();
    void loadNone ();
    void loadError();
    void loadClear();

    void abort();
    void quit ();

private: // Functions
    WMediaDownload * download(const QString & url);

    WTorrent * torrent();

    void send(QEvent * event);

private: // Variables
    QTemporaryDir _dir;

    LoaderNone _loader;

    WDownloadHookTorrent * _hook;

    // NOTE: The parent of our downloads.
    QObject * _parent;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

WMediaDownload * TestDownloadHookTorrent::download(const QString & url)
{
    WMediaReply * reply = wControllerMedia->getMedia(url, _parent);

    QVariantMap track;

    track.insert("source", url);
    track.insert("title",  "title");

    return wControllerMedia->startDownload(reply, track, WAbstractBackend::QualityDefault, false,
                                           _dir.path(), _parent);
}

WTorrent * TestDownloadHookTorrent::torrent()
{
    QList<WTorrentReply *> replies = _hook->findChildren<WTorrentReply *>();

    // NOTE: The former replies are waiting for their deleteLater.
    if (replies.isEmpty()) return NULL;
    else                   return replies.last()->torrent();
}

void TestDownloadHookTorrent::send(QEvent * event)
{
    QCoreApplication::sendEvent(torrent(), event);
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestDownloadHookTorrent::initTestCase()
{
    if (WControllerPlaylist::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER(WControllerPlaylist);
    }

    if (WControllerMedia::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER(WControllerMedia);
    }

    if (WControllerTorrent::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER_1(WControllerTorrent, wControllerFile->pathStorage() + "/torrents");
    }

    wControllerTorrent->registerLoader(WBackendNetQuery::TypeDefault, &_loader);
}

void TestDownloadHookTorrent::cleanupTestCase()
{
    wControllerTorrent->unregisterLoaders();
}

void TestDownloadHookTorrent::init()
{
    _hook   = new WDownloadHookTorrent;
    _parent = new QObject;

    wControllerMedia->registerDownloadHook(_hook);
}

void TestDownloadHookTorrent::cleanup()
{
    wControllerMedia->unregisterDownloadHook(_hook);

    delete _parent;
    delete _hook;
}

//-------------------------------------------------------------------------------------------------

void TestDownloadHookTorrent::check()
{
    QVERIFY(_hook->check("http://a.gg/a.torrent"));
    QVERIFY(_hook->check("http://a.gg/a.torrent#1.mkv"));
    QVERIFY(_hook->check("magnet:?a"));

    QVERIFY(_hook->check("http://a.gg/a.mkv") == false);
}

//-------------------------------------------------------------------------------------------------

void TestDownloadHookTorrent::load()
{
    WMediaDownload * download = this->download(URL + "#2.mkv");

    QVERIFY(download->isRunning());

    QCOMPARE(torrent()->url  (), URL);
    QCOMPARE(torrent()->index(), 1);

    QVERIFY(torrent()->isDefault());

    QSignalSpy spyProgress(download, SIGNAL(progressChanged()));
    QSignalSpy spyEnded   (download, SIGNAL(ended          ()));

    // NOTE: This is before we have the size.
    WTorrentEventBuffer eventA(1048576, 1048576);

    send(&eventA);

    QCOMPARE(spyProgress.count(), 0);

    WTorrentEventAdd eventAdd(QStringList(_dir.filePath("none.mkv")), 1048576 * 4);

    send(&eventAdd);

    // NOTE: We get the progress for each megabyte.
    WTorrentEventBuffer eventB(1000, 1000);

    send(&eventB);

    QCOMPARE(spyProgress.count(), 0);

    WTorrentEventBuffer eventC(1048576 * 2, 1048576 * 2);

    send(&eventC);

    QCOMPARE(spyProgress.count(), 1);

    QCOMPARE(download->progress(), 49);

    QCOMPARE(download->received(), 1048576 * 2);
    QCOMPARE(download->total   (), 1048576 * 4);

    // NOTE: The file is not there, so we can't copy it.
    WTorrentEvent event(WTorrent::EventFinished);

    send(&event);

    QVERIFY(download->isRunning());

    QTRY_COMPARE(spyEnded.count(), 1);

    QVERIFY(download->hasError());

    // NOTE: The hook releases the torrent.
    QTRY_VERIFY(torrent() == NULL);
}

// NOTE: Without an index we get the first media of the torrent.
void TestDownloadHookTorrent::loadFirst()
{
    WMediaDownload * download = this->download(URL);

    QCOMPARE(torrent()->index(), -1);

    WTorrentEventAdd event(QStringList() << "/1.txt" << "/2.mkv" << "/3.mkv", 100);

    send(&event);

    QCOMPARE(torrent()->index(), 1);

    QVERIFY(download->isRunning());

    QTRY_COMPARE(_hook->findChildren<WTorrentReply *>().count(), 1);
}

void TestDownloadHookTorrent::loadNone()
{
    WMediaDownload * download = this->download(URL);

    QSignalSpy spy(download, SIGNAL(ended()));

    // NOTE: This torrent has no media.
    WTorrentEventAdd event(QStringList("/1.txt"), 100);

    send(&event);

    QCOMPARE(torrent()->index(), -1);

    QCOMPARE(spy.count(), 0);
}

void TestDownloadHookTorrent::loadError()
{
    WMediaDownload * download = this->download(URL);

    QSignalSpy spy(download, SIGNAL(ended()));

    WTorrentEventValue event(WTorrent::EventError, "failed");

    send(&event);

    QCOMPARE(spy.count(), 1);

    QVERIFY(download->hasError());

    QVERIFY(download->isRunning() == false);
}

// NOTE: The controller deletes the torrent that we are waiting for.
void TestDownloadHookTorrent::loadClear()
{
    WMediaDownload * download = this->download(URL);

    QSignalSpy spy(download, SIGNAL(ended()));

    wControllerTorrent->clearTorrents();

    QCOMPARE(spy.count(), 1);

    QVERIFY(download->hasError());
}

//-------------------------------------------------------------------------------------------------

void TestDownloadHookTorrent::abort()
{
    WMediaDownload * download = this->download(URL);

    QSignalSpy spy(download, SIGNAL(ended()));

    download->abort();

    QTRY_VERIFY(torrent() == NULL);

    QVERIFY(download->isRunning() == false);

    QCOMPARE(spy.count(), 0);
}

// NOTE: The torrents have to go before the controller.
void TestDownloadHookTorrent::quit()
{
    QVERIFY(download(URL));

    QVERIFY(torrent());

    QVERIFY(QMetaObject::invokeMethod(_hook, "onAboutToQuit"));

    QVERIFY(torrent() == NULL);
}

W_TEST(TestDownloadHookTorrent)

#include "TestDownloadHookTorrent.moc"
