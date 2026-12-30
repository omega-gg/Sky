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
#include <WControllerPlaylist>
#include <WFfmpegDownload>

// Test includes
#include <Test.h>
#include <TestServer.h>
#include <TestWave.h>

#ifndef SK_NO_FFMPEGDOWNLOAD

//-------------------------------------------------------------------------------------------------
// TestFfmpegDownload
//-------------------------------------------------------------------------------------------------

class TestFfmpegDownload : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void init   ();
    void cleanup();

    void copy     ();
    void copyFile ();
    void copyTaken();

    void mux        ();
    void muxMultiple();
    void muxInvalid ();

    void error_data();
    void error     ();

    void options();
    void proxy  ();

    void abort        ();
    void deleteLoading();

private: // Functions
    QString path(const QString & name = QString()) const;

    QString download(const QStringList & urls, const QStringList & options = QStringList());

    QStringList files() const;

    QByteArray read(const QString & name) const;

private: // Variables
    TestServer * _server;

    QTemporaryDir * _dir;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

QString TestFfmpegDownload::path(const QString & name) const
{
    return _dir->path() + "/file" + name;
}

// NOTE: This returns the name of the file.
QString TestFfmpegDownload::download(const QStringList & urls, const QStringList & options)
{
    WFfmpegDownload thread(urls, path(), options);

    QSignalSpy spy(&thread, SIGNAL(finished()));

    thread.start();

    if (spy.wait() == false) return "timeout";

    return thread.fileName().section('/', -1);
}

QStringList TestFfmpegDownload::files() const
{
    return QDir(_dir->path()).entryList(QDir::Files, QDir::Name);
}

QByteArray TestFfmpegDownload::read(const QString & name) const
{
    return WControllerFile::readFile(_dir->path() + '/' + name);
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestFfmpegDownload::initTestCase()
{
    if (WControllerPlaylist::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER(WControllerPlaylist);
    }
}

void TestFfmpegDownload::init()
{
    _server = new TestServer;

    _dir = new QTemporaryDir;
}

void TestFfmpegDownload::cleanup()
{
    delete _dir;
    delete _server;
}

//-------------------------------------------------------------------------------------------------

// NOTE: A file that we can identify stays the same.
void TestFfmpegDownload::copy()
{
    QByteArray data = createWave(100000);

    _server->add("/a.wav", data);

    WFfmpegDownload thread(QStringList(_server->url("/a.wav")), path());

    QSignalSpy spy        (&thread, SIGNAL(finished()));
    QSignalSpy spyProgress(&thread, SIGNAL(progress(int, qint64, qint64)));

    thread.start();

    QVERIFY(spy.wait());

    QCOMPARE(thread.fileName(), path(".wav"));

    QCOMPARE(files(), QStringList("file.wav"));

    QVERIFY(read("file.wav") == data);

    int progress = 0;

    for (int i = 0; i < spyProgress.count(); i++)
    {
        const QList<QVariant> & values = spyProgress.at(i);

        QVERIFY(values.at(0).toInt() >= progress);

        progress = values.at(0).toInt();

        QCOMPARE(values.at(2).toInt(), data.size());
    }

    QCOMPARE(progress, 100);

    QCOMPARE(spyProgress.last().at(1).toInt(), data.size());
}

void TestFfmpegDownload::copyFile()
{
    QByteArray data = createWave(10);

    QVERIFY(WControllerFile::writeFile(_dir->path() + "/a.wav", data));

    QCOMPARE(download(QStringList(WControllerFile::fileUrl(_dir->path() + "/a.wav"))),
             QString("file.wav"));

    QVERIFY(read("file.wav") == data);
}

void TestFfmpegDownload::copyTaken()
{
    _server->add("/a.wav", createWave(10));

    QStringList urls(_server->url("/a.wav"));

    QCOMPARE(download(urls), QString("file.wav"));
    QCOMPARE(download(urls), QString("file (2).wav"));
    QCOMPARE(download(urls), QString("file (3).wav"));

    QCOMPARE(files().count(), 3);
}

//-------------------------------------------------------------------------------------------------

void TestFfmpegDownload::mux()
{
    _server->add("/a", createWave(1000));

    QString fileName = download(QStringList(_server->url("/a")));

    QVERIFY(fileName == "file.m4a" || fileName == "file.mka");

    QCOMPARE(files(), QStringList(fileName));

    QVERIFY(read(fileName).size() > 16000);
}

// NOTE: The audio comes from the last one.
void TestFfmpegDownload::muxMultiple()
{
    QByteArray dataA = createWave(1000);
    QByteArray dataB = createWave(4000);

    _server->add("/a.wav", dataA);
    _server->add("/b.wav", dataB);

    WFfmpegDownload thread(QStringList() << _server->url("/a.wav") << _server->url("/b.wav"),
                           path());

    QSignalSpy spy        (&thread, SIGNAL(finished()));
    QSignalSpy spyProgress(&thread, SIGNAL(progress(int, qint64, qint64)));

    thread.start();

    QVERIFY(spy.wait());

    QCOMPARE(files().count(), 1);

    int size = read(files().first()).size();

    QVERIFY(size > 64000 && size < 80000);

    QCOMPARE(spyProgress.first().at(2).toInt(), dataA.size() + dataB.size());

    QCOMPARE(spyProgress.last().at(0).toInt(), 100);
}

void TestFfmpegDownload::muxInvalid()
{
    _server->add("/a", "text");

    QCOMPARE(download(QStringList(_server->url("/a"))), QString());

    _server->add("/b.wav", createWave(10));

    QCOMPARE(download(QStringList() << _server->url("/b.wav") << _server->url("/a")), QString());

    QCOMPARE(files(), QStringList());
}

//-------------------------------------------------------------------------------------------------

void TestFfmpegDownload::error_data()
{
    QTest::addColumn<QStringList>("paths");

    QTest::newRow("missing")  << QStringList("/none.wav");
    QTest::newRow("playlist") << QStringList("/none.m3u8");
    QTest::newRow("cut")      << QStringList("/cut.wav");
    QTest::newRow("last")     << (QStringList() << "/a.wav" << "/none.wav");
}

void TestFfmpegDownload::error()
{
    QFETCH(QStringList, paths);

    _server->add("/none.wav",  "", "Content-Type: text/plain", "404 Not Found");
    _server->add("/none.m3u8", "", "Content-Type: text/plain", "404 Not Found");

    _server->add("/a.wav", createWave(10));

    // NOTE: The connection closes before the end.
    _server->replies.insert("/cut.wav", "HTTP/1.1 200 OK\r\nConnection: close\r\n"
                                        "Content-Length: 10000\r\n\r\n" + createWave(10));

    QStringList urls;

    foreach (const QString & path, paths)
    {
        urls.append(_server->url(path));
    }

    QCOMPARE(download(urls), QString());

    QCOMPARE(files(), QStringList());
}

//-------------------------------------------------------------------------------------------------

void TestFfmpegDownload::options()
{
    _server->add("/a.wav", createWave(10));

    QCOMPARE(download(QStringList(_server->url("/a.wav")),
                      QStringList() << "header=X-A: 1" << "none=2" << "header=X-B: 3"),
             QString("file.wav"));

    const QByteArray & request = _server->requests.first();

    QVERIFY(request.contains("X-A: 1\r\n"));
    QVERIFY(request.contains("X-B: 3\r\n"));

    QVERIFY(request.contains("none") == false);
}

void TestFfmpegDownload::proxy()
{
    _server->add("/a.wav", createWave(10));

    WFfmpegDownload thread(QStringList("http://none.invalid/a.wav"), path());

    thread.setProxy(_server->url("").section('/', -1), "password");

    QSignalSpy spy(&thread, SIGNAL(finished()));

    thread.start();

    QVERIFY(spy.wait());

    QCOMPARE(thread.fileName(), path(".wav"));

    QVERIFY(_server->requests.first().startsWith("GET http://none.invalid"));
}

//-------------------------------------------------------------------------------------------------

void TestFfmpegDownload::abort()
{
    // NOTE: This one never replies.
    WFfmpegDownload thread(QStringList(_server->url("/a.wav")), path());

    QSignalSpy spy(&thread, SIGNAL(finished()));

    thread.start();

    QTRY_COMPARE(_server->requests.count(), 1);

    QCOMPARE(files(), QStringList("file.0.part"));

    thread.abort();

    QVERIFY(spy.wait());

    QCOMPARE(thread.fileName(), QString());

    QCOMPARE(files(), QStringList());
}

void TestFfmpegDownload::deleteLoading()
{
    WFfmpegDownload * thread = new WFfmpegDownload(QStringList(_server->url("/a.wav")), path());

    thread->start();

    QTRY_COMPARE(_server->requests.count(), 1);

    delete thread;

    QCOMPARE(files(), QStringList());
}

W_TEST(TestFfmpegDownload)

#include "TestFfmpegDownload.moc"

#endif // SK_NO_FFMPEGDOWNLOAD
