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
#include <WCache>
#include <WControllerFile>

// Test includes
#include <Test.h>
#include <TestServer.h>

class TestCache : public QObject
{
    Q_OBJECT

private slots:
    void init();

    void cleanup();

    void writeFile ();
    void addFile   ();
    void getFile   ();
    void getError  ();
    void reloadFile();

    void removeFile ();
    void removeFiles();

    void load     ();
    void abortLoad();

    void clearFiles();
    void clearAll  ();

    void sizeMax();
    void maxJobs();

    void index    ();
    void indexSave();

    void proxy();

    void controller();

private: // Functions
    WCache * create(const QString & path, qint64 sizeMax = 100);

    QString write(const QString & name, const QByteArray & data);

private: // Variables
    QTemporaryDir * dir;

    WCache * cache;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

WCache * TestCache::create(const QString & path, qint64 sizeMax)
{
    WCache * cache = new WCache(path, sizeMax);

    QSignalSpy spy(cache, SIGNAL(filesCleared()));

    // NOTE: The cache answers once its index is loaded.
    cache->clearFiles();

    if (spy.wait()) return cache;

    delete cache;

    return NULL;
}

// NOTE: The cache loads local files too, so we don't need a server.
QString TestCache::write(const QString & name, const QByteArray & data)
{
    QString fileName = dir->path() + '/' + name;

    WControllerFile::writeFile(fileName, data);

    return WControllerFile::fileUrl(fileName);
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestCache::init()
{
    dir = new QTemporaryDir;

    cache = create(dir->path() + "/cache");

    QVERIFY(cache);
}

void TestCache::cleanup()
{
    delete cache;
    delete dir;
}

//-------------------------------------------------------------------------------------------------

void TestCache::writeFile()
{
    QCOMPARE(cache->path(), dir->path() + "/cache");

    QVERIFY(cache->isEmpty());

    QObject parent;

    WCacheFile * file = cache->writeFile("http://a.gg/a.txt", "text", QString(), &parent);

    QVERIFY(file->isLoading());

    QCOMPARE(file->parent(), &parent);

    QSignalSpy spy(file, SIGNAL(loaded(WCacheFile *)));

    QVERIFY(spy.wait());

    QVERIFY(file->isLoaded());

    QVERIFY(file ->hasError() == false);
    QVERIFY(cache->isEmpty () == false);

    QCOMPARE(file->url(), QString("http://a.gg/a.txt"));

    QVERIFY(file->urlCache().endsWith(".txt"));

    QCOMPARE(WControllerFile::readAll(file->urlCache()), QByteArray("text"));

    // NOTE: The file is already in the cache.
    WCacheFile * fileB = cache->writeFile("http://a.gg/a.txt", "none", QString(), &parent);

    QVERIFY(fileB->isLoaded());

    QCOMPARE(fileB->urlCache(), file->urlCache());

    QVERIFY(cache->writeFile(QString(), "text") == NULL);
}

void TestCache::addFile()
{
    QSignalSpy spy(cache, SIGNAL(emptyChanged()));

    cache->addFile("a", "text", "png");

    QVERIFY(spy.wait());

    QString path = cache->getFileUrl("a");

    QVERIFY(path.endsWith(".png"));

    QCOMPARE(WControllerFile::readAll(path), QByteArray("text"));

    QVERIFY(cache->getFileUrl("b").isEmpty());
}

void TestCache::getFile()
{
    QString url = write("a.txt", "text");

    // NOTE: Both files share the same request.
    WCacheFile * fileA = cache->getFile(url);
    WCacheFile * fileB = cache->getFile(url, NULL, 2);

    QCOMPARE(fileB->maxHost(), 2);

    QSignalSpy spyA(fileA, SIGNAL(loaded(WCacheFile *)));
    QSignalSpy spyB(fileB, SIGNAL(loaded(WCacheFile *)));

    QVERIFY(spyA.wait());

    QCOMPARE(spyB.count(), 1);

    QCOMPARE(fileB->urlCache(), fileA->urlCache());

    QCOMPARE(WControllerFile::readAll(fileA->urlCache()), QByteArray("text"));

    QVERIFY(cache->getFile(url)->isLoaded());

    QVERIFY(cache->getFile(QString()) == NULL);
}

void TestCache::getError()
{
    WCacheFile * file = cache->getFile(WControllerFile::fileUrl(dir->path() + "/none"));

    QSignalSpy spy(file, SIGNAL(loaded(WCacheFile *)));

    QVERIFY(spy.wait());

    QVERIFY(file->isLoaded());
    QVERIFY(file->hasError());

    QVERIFY(file->error   ().isEmpty() == false);
    QVERIFY(file->urlCache().isEmpty());

    // NOTE: This file is larger than the cache.
    file = cache->getFile(write("a.txt", QByteArray(100, 'a')));

    QSignalSpy spyLarge(file, SIGNAL(loaded(WCacheFile *)));

    QVERIFY(spyLarge.wait());

    QVERIFY(file->hasError());

    QVERIFY(cache->isEmpty());
}

void TestCache::reloadFile()
{
    QString url = write("a.txt", "a");

    WCacheFile * file = cache->getFile(url);

    QSignalSpy spy(file, SIGNAL(loaded(WCacheFile *)));

    QVERIFY(spy.wait());

    write("a.txt", "b");

    // NOTE: The file was loaded less than a minute ago.
    cache->reloadFile(url, 60);

    QVERIFY(cache->getFileUrl(url).isEmpty() == false);

    cache->reloadFile(url);

    QVERIFY(cache->getFileUrl(url).isEmpty());

    QVERIFY(spy.wait());

    QCOMPARE(WControllerFile::readAll(file->urlCache()), QByteArray("b"));
}

//-------------------------------------------------------------------------------------------------

void TestCache::removeFile()
{
    QSignalSpy spyEmpty  (cache, SIGNAL(emptyChanged()));
    QSignalSpy spyRemoved(cache, SIGNAL(filesRemoved(const QStringList &, const QStringList &)));

    cache->addFile("a", "text");

    QVERIFY(spyEmpty.wait());

    QString path = cache->getFileUrl("a");

    cache->removeFile("none");
    cache->removeFile("a");

    QVERIFY(cache->getFileUrl("a").isEmpty());

    QVERIFY(spyRemoved.wait());

    QCOMPARE(spyRemoved.count(), 1);

    QCOMPARE(spyRemoved.first().at(0).toStringList(), QStringList() << "a");
    QCOMPARE(spyRemoved.first().at(1).toStringList(), QStringList() << path);

    QVERIFY(cache->isEmpty());

    QTRY_VERIFY(QFile::exists(path) == false);
}

void TestCache::removeFiles()
{
    WCacheFile * file = cache->writeFile("b", "text");

    cache->addFile("a", "text");
    cache->addFile("c", "text");

    QSignalSpy spyLoaded (file,  SIGNAL(loaded(WCacheFile *)));
    QSignalSpy spyRemoved(cache, SIGNAL(filesRemoved(const QStringList &, const QStringList &)));

    QVERIFY(spyLoaded.wait());

    QTRY_VERIFY(cache->getFileUrl("c").isEmpty() == false);

    cache->removeFiles(QStringList() << "a" << "b" << "none");

    QVERIFY(spyRemoved.wait());

    QCOMPARE(spyRemoved.first().at(0).toStringList(), QStringList() << "a" << "b");

    QVERIFY(cache->isEmpty() == false);
}

//-------------------------------------------------------------------------------------------------

void TestCache::load()
{
    QString urlA = write("a.txt", "a");
    QString urlB = write("b.txt", "b");

    cache->load(QStringList() << urlA << QString() << urlB);

    QTRY_VERIFY(cache->getFileUrl(urlA).isEmpty() == false);
    QTRY_VERIFY(cache->getFileUrl(urlB).isEmpty() == false);
}

void TestCache::abortLoad()
{
    QString url = write("a.txt", "a");

    cache->load(QStringList() << url);

    cache->abortLoad();

    // NOTE: The files load in order, so an aborted file would be there before this one.
    WCacheFile * file = cache->getFile(write("b.txt", "b"));

    QSignalSpy spy(file, SIGNAL(loaded(WCacheFile *)));

    QVERIFY(spy.wait());

    QVERIFY(cache->getFileUrl(url).isEmpty());
}

//-------------------------------------------------------------------------------------------------

void TestCache::clearFiles()
{
    QSignalSpy spyEmpty  (cache, SIGNAL(emptyChanged()));
    QSignalSpy spyCleared(cache, SIGNAL(filesCleared()));

    cache->addFile("a", "text");

    QVERIFY(spyEmpty.wait());

    QString path = cache->getFileUrl("a");

    cache->clearFiles();

    QVERIFY(cache->isEmpty());

    QVERIFY(cache->getFileUrl("a").isEmpty());

    QVERIFY(spyCleared.wait());

    QVERIFY(QFile::exists(path) == false);
}

void TestCache::clearAll()
{
    WCacheFile * file = cache->getFile("http://a.gg");

    QSignalSpy spyLoaded (file,  SIGNAL(loaded(WCacheFile *)));
    QSignalSpy spyCleared(cache, SIGNAL(filesCleared()));

    cache->clearAll();

    QCOMPARE(spyLoaded.count(), 1);

    QVERIFY(file->isLoaded());
    QVERIFY(file->hasError());

    QVERIFY(spyCleared.wait());
}

//-------------------------------------------------------------------------------------------------

void TestCache::sizeMax()
{
    QSignalSpy spyRemoved(cache, SIGNAL(filesRemoved(const QStringList &, const QStringList &)));
    QSignalSpy spyMax    (cache, SIGNAL(sizeMaxChanged()));

    cache->addFile("a", QByteArray(60, 'a'));
    cache->addFile("b", QByteArray(60, 'b'));

    // NOTE: The oldest file is removed.
    QVERIFY(spyRemoved.wait());

    QCOMPARE(spyRemoved.first().at(0).toStringList(), QStringList() << "a");

    cache->setSizeMax(50);
    cache->setSizeMax(50);

    QCOMPARE(cache->sizeMax(), qint64(50));

    QCOMPARE(spyMax.count(), 1);

    QVERIFY(spyRemoved.wait());

    QCOMPARE(spyRemoved.last().at(0).toStringList(), QStringList() << "b");
}

void TestCache::maxJobs()
{
    QSignalSpy spy(cache, SIGNAL(maxJobsChanged()));

    cache->setMaxJobs(1);
    cache->setMaxJobs(1);

    QCOMPARE(cache->maxJobs(), 1);

    QCOMPARE(spy.count(), 1);

    // NOTE: The second file has to wait for the first one.
    WCacheFile * fileA = cache->getFile(write("a.txt", "a"));
    WCacheFile * fileB = cache->getFile(write("b.txt", "b"));

    QSignalSpy spyB(fileB, SIGNAL(loaded(WCacheFile *)));

    QVERIFY(spyB.wait());

    QVERIFY(fileA->isLoaded());
}

//-------------------------------------------------------------------------------------------------

void TestCache::index()
{
    QString path = dir->path() + "/index";

    QVERIFY(WControllerFile::createFolder(path));

    // NOTE: We write the index because the cache waits a second before saving it.
    QByteArray data;

    QDataStream stream(&data, QIODevice::WriteOnly);

    stream << 2 << 1 << QString("a") << QString("txt") << qint64(4)
                << 3 << QString("b") << QString()      << qint64(4);

    QVERIFY(WControllerFile::writeFile(path + "/index", data));

    WCache cache(path);

    WCacheFile * file = cache.getFile("a");

    QVERIFY(file->isLoading());

    QSignalSpy spy(file, SIGNAL(loaded(WCacheFile *)));

    QVERIFY(spy.wait());

    QVERIFY(cache.isEmpty() == false);

    QCOMPARE(file->urlCache(), path + "/1.txt");

    QCOMPARE(cache.getFileUrl("b"), path + "/3");
}

// NOTE: Deleting the cache saves the index without waiting for the timer.
void TestCache::indexSave()
{
    QSignalSpy spyEmpty(cache, SIGNAL(emptyChanged()));

    cache->addFile("a", "text");

    QVERIFY(spyEmpty.wait());

    QString path = cache->getFileUrl("a");

    delete cache;

    cache = new WCache(dir->path() + "/cache");

    WCacheFile * file = cache->getFile("a");

    QSignalSpy spy(file, SIGNAL(loaded(WCacheFile *)));

    QVERIFY(spy.wait());

    QCOMPARE(file->urlCache(), path);
}

void TestCache::proxy()
{
    TestServer server;

    server.add("/a.txt", "text");
    server.add("/b.txt", "text");

    cache->setProxy("127.0.0.1", server.serverPort());

    WCacheFile * file = cache->getFile("http://omega.invalid/a.txt");

    QSignalSpy spy(file, SIGNAL(loaded(WCacheFile *)));

    QVERIFY(spy.wait());

    QCOMPARE(WControllerFile::readAll(file->urlCache()), QByteArray("text"));

    QVERIFY(server.requests.first().startsWith("GET http://omega.invalid/a.txt "));

    cache->clearProxy();

    file = cache->getFile(server.url("/b.txt"));

    QSignalSpy spyB(file, SIGNAL(loaded(WCacheFile *)));

    QVERIFY(spyB.wait());

    QVERIFY(server.requests.last().startsWith("GET /b.txt "));
}

//-------------------------------------------------------------------------------------------------

void TestCache::controller()
{
    QSignalSpy spy(wControllerFile, SIGNAL(cacheChanged()));

    QVERIFY(wControllerFile->getFile   ("a")         == NULL);
    QVERIFY(wControllerFile->getHttp   ("http://a")  == NULL);
    QVERIFY(wControllerFile->writeCache("a", "text") == NULL);

    QVERIFY(wControllerFile->getFileUrl("a").isEmpty());

    WCache * cache = create(dir->path() + "/controller");

    wControllerFile->setCache(cache);
    wControllerFile->setCache(cache);

    QCOMPARE(wControllerFile->cache(), cache);

    QCOMPARE(spy.count(), 1);

    WCacheFile * file = wControllerFile->writeCache("a", "text");

    QSignalSpy spyLoaded(file, SIGNAL(loaded(WCacheFile *)));

    wControllerFile->addCache("http://b", "text");

    QVERIFY(spyLoaded.wait());

    QCOMPARE(wControllerFile->getFileUrl("a"), file->urlCache());

    QTRY_VERIFY(wControllerFile->getFileUrl("http://b").isEmpty() == false);

    QVERIFY(wControllerFile->getFile("a")->isLoaded());

    QVERIFY(wControllerFile->getHttp("http://b")->isLoaded());

    QVERIFY(wControllerFile->getHttp("a") == NULL);

    // NOTE: The file was loaded less than five minutes ago.
    wControllerFile->reloadFile("a");

    QVERIFY(wControllerFile->getFileUrl("a").isEmpty() == false);

    wControllerFile->removeCache ("a");
    wControllerFile->removeCaches(QStringList() << "http://b");

    QVERIFY(wControllerFile->getFileUrl("a")       .isEmpty());
    QVERIFY(wControllerFile->getFileUrl("http://b").isEmpty());

    // NOTE: This deletes the cache.
    wControllerFile->setCache(NULL);

    QVERIFY(wControllerFile->cache() == NULL);
}

W_TEST(TestCache)

#include "TestCache.moc"
