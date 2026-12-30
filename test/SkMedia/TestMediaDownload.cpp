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
#include <QDir>

// Sk includes
#include <WControllerFile>
#include <WControllerMedia>
#include <WControllerPlaylist>
#include <WFfmpegDownload>
#include <WMediaDownload>

// Test includes
#include <Test.h>
#include <TestBackend.h>
#include <TestServer.h>
#include <TestWave.h>

#ifndef SK_NO_MEDIADOWNLOAD

//-------------------------------------------------------------------------------------------------
// TestDownloadHook
//-------------------------------------------------------------------------------------------------

// NOTE: This hook takes the 'hook:' urls and stores the calls that it gets.
class TestDownloadHook : public WAbstractDownloadHook
{
public: // WAbstractDownloadHook implementation
    /* virtual */ bool check(const QString & url)
    {
        return url.startsWith("hook:");
    }

    /* virtual */ void load(WMediaDownload *, const QString & url)
    {
        calls.append("load:" + url);
    }

    /* virtual */ void clear(WMediaDownload *)
    {
        calls.append("clear");
    }

public: // Variables
    QStringList calls;
};

//-------------------------------------------------------------------------------------------------
// TestMediaDownload
//-------------------------------------------------------------------------------------------------

class TestMediaDownload : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void init   ();
    void cleanup();

    void start();

    void vbml_data();
    void vbml     ();

    void path_data();
    void path     ();

    void pathTaken();

    void error();
    void proxy();

    void abort       ();
    void abortWrite  ();
    void abortDeleted();

    void remove();

    void hook     ();
    void hookError();
    void hookAbort();

private: // Functions
    WMediaDownload * download(const QString & url, const QVariantMap & track);
    WMediaDownload * download(const QString & url, const QString & title = "title");

    bool wait(WMediaDownload * download);

    // NOTE: The folder is also empty before the thread starts, so we wait for its end.
    bool waitThread();

    QStringList files() const;

    QString read(const QString & name) const;

private: // Variables
    TestServer * _server;
    TestLoader * _loader;

    QTemporaryDir * _dir;

    // NOTE: The parent of our replies and downloads.
    QObject * _parent;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

// NOTE: The backend gives this url for its media.
WMediaDownload * TestMediaDownload::download(const QString & url, const QVariantMap & track)
{
    wControllerMedia->clearMedias();

    _server->add("/source/a", "media: " + url.toUtf8());

    WMediaReply * reply = wControllerMedia->getMedia("http://test.gg/source/a", _parent);

    QSignalSpy spy(reply, SIGNAL(loaded(WMediaReply *)));

    if (spy.wait() == false) return NULL;

    _server->requests.clear();

    return wControllerMedia->startDownload(reply, track, WAbstractBackend::QualityDefault, false,
                                           _dir->path(), _parent);
}

WMediaDownload * TestMediaDownload::download(const QString & url, const QString & title)
{
    QVariantMap track;

    track.insert("title", title);

    return download(url, track);
}

bool TestMediaDownload::wait(WMediaDownload * download)
{
    QSignalSpy spy(download, SIGNAL(ended()));

    return (spy.wait() && download->isRunning() == false);
}

bool TestMediaDownload::waitThread()
{
    return QTest::qWaitFor([]()
    {
        return (wControllerMedia->findChild<WFfmpegDownload *>() == NULL);
    });
}

QStringList TestMediaDownload::files() const
{
    return QDir(_dir->path()).entryList(QDir::Files, QDir::Name);
}

QString TestMediaDownload::read(const QString & name) const
{
    return QString::fromUtf8(WControllerFile::readFile(_dir->path() + '/' + name));
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestMediaDownload::initTestCase()
{
    W_TEST_CONTROLLER(WControllerPlaylist);
    W_TEST_CONTROLLER(WControllerMedia);
}

void TestMediaDownload::init()
{
    _server = new TestServer;
    _loader = new TestLoader(_server->url(""));

    _dir = new QTemporaryDir;

    _parent = new QObject;

    _server->add("/a.wav", createWave(1000));
}

void TestMediaDownload::cleanup()
{
    delete _parent;
    delete _dir;
    delete _loader;
    delete _server;
}

//-------------------------------------------------------------------------------------------------

void TestMediaDownload::start()
{
    WMediaDownload * media = download(_server->url("/a.wav"));

    QVERIFY(media->isRunning());

    QVERIFY(media->hasError() == false);

    QCOMPARE(media->source(), QString());

    QCOMPARE(media->progress(),  0);
    QCOMPARE(media->received(),  0);
    QCOMPARE(media->total   (), -1);

    QSignalSpy spy(media, SIGNAL(progressChanged()));

    QVERIFY(wait(media));

    QVERIFY(media->hasError() == false);

    QCOMPARE(media->source(), WControllerFile::fileUrl(_dir->path() + "/title.vbml"));

    QCOMPARE(media->progress(), 100);

    QCOMPARE(media->received(), createWave(1000).size());
    QCOMPARE(media->total   (), media->received());

    QVERIFY(spy.count() > 0);

    QCOMPARE(files(), QStringList() << "title.vbml" << "title.wav");

    // NOTE: A finished download keeps its files.
    media->abort();

    QCOMPARE(files().count(), 2);
}

//-------------------------------------------------------------------------------------------------

void TestMediaDownload::vbml_data()
{
    QTest::addColumn<QString>("key");
    QTest::addColumn<QVariant>("value");
    QTest::addColumn<QString>("result");

    QTest::newRow("fallback") << "source" << QVariant("http://a.gg") << "fallback: http://a.gg\n";

    QTest::newRow("title") << "title" << QVariant("a  b\nc") << "title: a b c\n";
    QTest::newRow("cover") << "cover" << QVariant("http://a.gg/a.png")
                           << "cover: http://a.gg/a.png\n";

    QTest::newRow("author") << "author" << QVariant("a") << "author: a\n";
    QTest::newRow("feed")   << "feed"   << QVariant("b") << "feed: b\n";

    QTest::newRow("hash")  << "author" << QVariant("#a") << "author: |\n    #a\n";
    QTest::newRow("pipe")  << "author" << QVariant("|a") << "author: |\n    |a\n";
    QTest::newRow("arrow") << "author" << QVariant(">a") << "author: |\n    >a\n";

    QTest::newRow("date") << "date" << QVariant(QDateTime(QDate(2026, 12, 30), QTime(0, 0)))
                          << "date: 2026-12-30";

    QTest::newRow("unicode") << "author" << QVariant(QString(QChar(0x3042)))
                             << "author: " + QString(QChar(0x3042)) + '\n';
}

void TestMediaDownload::vbml()
{
    QFETCH(QString,  key);
    QFETCH(QVariant, value);
    QFETCH(QString,  result);

    QVariantMap track;

    track.insert(key, value);

    QVERIFY(wait(download(_server->url("/a.wav"), track)));

    QString name = files().first();

    QString vbml = read(name);

    QVERIFY(vbml.startsWith(WControllerPlaylist::vbml()));

    QVERIFY(vbml.contains("type: track\n"));

    QVERIFY(vbml.contains("source: " + name.section('.', 0, 0) + ".wav\n"));

    QVERIFY2(vbml.contains(result), vbml.toUtf8());

    // NOTE: We should be able to read it.
    WYamlReader reader(vbml.toUtf8());

    if (key != "source" && key != "date")
    {
        QCOMPARE(reader.extractString(key).trimmed(), value.toString().simplified());
    }
}

//-------------------------------------------------------------------------------------------------

void TestMediaDownload::path_data()
{
    QTest::addColumn<QString>("title");
    QTest::addColumn<QString>("name");

    QTest::newRow("empty")     << ""      << "Track";
    QTest::newRow("name")      << "a b"   << "a b";
    QTest::newRow("extension") << "a.mp4" << "a";
    QTest::newRow("dot")       << "a.b"   << "a.b";
}

void TestMediaDownload::path()
{
    QFETCH(QString, title);
    QFETCH(QString, name);

    QVERIFY(wait(download(_server->url("/a.wav"), title)));

    QCOMPARE(files(), QStringList() << name + ".vbml" << name + ".wav");
}

// NOTE: These run at the same time, then the files are there.
void TestMediaDownload::pathTaken()
{
    WMediaDownload * mediaA = download(_server->url("/a.wav"));
    WMediaDownload * mediaB = download(_server->url("/a.wav"));

    QTRY_VERIFY(mediaA->isRunning() == false && mediaB->isRunning() == false);

    QVERIFY(wait(download(_server->url("/a.wav"))));

    QCOMPARE(files(), QStringList() << "title (2).vbml" << "title (2).wav"
                                    << "title (3).vbml" << "title (3).wav"
                                    << "title.vbml"     << "title.wav");
}

//-------------------------------------------------------------------------------------------------

void TestMediaDownload::error()
{
    _server->add("/b.wav", "", "Content-Type: text/plain", "404 Not Found");

    WMediaDownload * media = download(_server->url("/b.wav"));

    QVERIFY(wait(media));

    QVERIFY(media->hasError());

    QCOMPARE(media->source(), QString());

    QCOMPARE(files(), QStringList());
}

void TestMediaDownload::proxy()
{
    wControllerMedia->setDownloadProxy("127.0.0.1", _server->serverPort());

    WMediaDownload * media = download("http://none.invalid/a.wav");

    wControllerMedia->clearDownloadProxy();

    QVERIFY(wait(media));

    QVERIFY(media->hasError() == false);

    QVERIFY(_server->requests.last().startsWith("GET http://none.invalid"));
}

//-------------------------------------------------------------------------------------------------

void TestMediaDownload::abort()
{
    WMediaDownload * media = download(_server->url("/none.wav"));

    QSignalSpy spy(media, SIGNAL(ended()));

    QTRY_COMPARE(_server->requests.count(), 1);

    for (int i = 0; i < 2; i++)
    {
        media->abort();
    }

    QVERIFY(media->isRunning() == false);

    QVERIFY(media->hasError());

    QTRY_COMPARE(files(), QStringList());

    // NOTE: These come too late.
    media->applyProgress(50, 1, 2);
    media->applyFile("a.wav");

    QCOMPARE(media->progress(), 0);

    QCOMPARE(spy.count(), 0);
}

// NOTE: The file is there and we are writing the VBML.
void TestMediaDownload::abortWrite()
{
    WMediaDownload * media = download(_server->url("/a.wav"));

    QSignalSpy spy(media, SIGNAL(ended()));

    connect(media, &WMediaDownload::progressChanged, media, [media]()
    {
        // NOTE: This goes after the end of the thread.
        if (media->progress() == 100) QTimer::singleShot(0, media, SLOT(abort()));
    });

    QTRY_VERIFY(media->isRunning() == false);

    // NOTE: The abort comes after the end when we wrote the VBML already.
    if (spy.count()) QSKIP("The VBML was written too fast.");

    QCOMPARE(media->source(), QString());

    QTRY_COMPARE(files(), QStringList());
}

void TestMediaDownload::abortDeleted()
{
    delete download(_server->url("/none.wav"));

    QVERIFY(waitThread());

    QCOMPARE(files(), QStringList());
}

void TestMediaDownload::remove()
{
    QPointer<WMediaDownload> media = download(_server->url("/none.wav"));

    media->remove();

    QTRY_VERIFY(media == NULL);

    QVERIFY(waitThread());

    QCOMPARE(files(), QStringList());
}

//-------------------------------------------------------------------------------------------------

void TestMediaDownload::hook()
{
    TestDownloadHook hook;

    for (int i = 0; i < 2; i++)
    {
        wControllerMedia->registerDownloadHook(&hook);
    }

    wControllerMedia->registerDownloadHook(NULL);

    WMediaDownload * media = download("hook:a.wav");

    QCOMPARE(hook.calls, QStringList("load:hook:a.wav"));

    media->applyProgress(50, 1, 2);

    QCOMPARE(media->progress(), 50);
    QCOMPARE(media->received(),  1);
    QCOMPARE(media->total   (),  2);

    QVERIFY(WControllerFile::writeFile(_dir->path() + "/a.wav", createWave(10)));

    for (int i = 0; i < 2; i++)
    {
        media->applyFile(WControllerFile::fileUrl(_dir->path() + "/a.wav"));
    }

    QVERIFY(wait(media));

    QVERIFY(media->hasError() == false);

    QCOMPARE(files(), QStringList() << "a.wav" << "title.vbml" << "title.wav");

    QCOMPARE(hook.calls, QStringList() << "load:hook:a.wav" << "clear");

    // NOTE: The other urls don't go to the hook.
    QVERIFY(wait(download(_server->url("/a.wav"), "b")));

    QCOMPARE(hook.calls.count(), 2);

    wControllerMedia->unregisterDownloadHook(&hook);

    delete download("hook:a.wav");

    QCOMPARE(hook.calls.count(), 2);
}

void TestMediaDownload::hookError()
{
    TestDownloadHook hook;

    wControllerMedia->registerDownloadHook(&hook);

    WMediaDownload * media = download("hook:a.wav");

    QSignalSpy spy(media, SIGNAL(ended()));

    media->applyFile(QString());

    QCOMPARE(spy.count(), 1);

    QVERIFY(media->isRunning() == false);

    QVERIFY(media->hasError());

    QCOMPARE(hook.calls.last(), QString("clear"));

    wControllerMedia->unregisterDownloadHooks();
}

void TestMediaDownload::hookAbort()
{
    TestDownloadHook hook;

    wControllerMedia->registerDownloadHook(&hook);

    WMediaDownload * media = download("hook:a.wav");

    media->abort();

    QCOMPARE(hook.calls, QStringList() << "load:hook:a.wav" << "clear");

    delete media;

    QCOMPARE(hook.calls.count(), 2);

    wControllerMedia->unregisterDownloadHooks();
}

W_TEST(TestMediaDownload)

#include "TestMediaDownload.moc"

#endif // SK_NO_MEDIADOWNLOAD
