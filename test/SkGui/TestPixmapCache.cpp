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

// Sk includes
#include <WAbstractThreadAction>
#include <WCache>
#include <WControllerFile>
#include <WPixmapCache>

// Test includes
#include <Test.h>

//-------------------------------------------------------------------------------------------------
// TestPixmapCache
//-------------------------------------------------------------------------------------------------

class TestPixmapCache : public QObject
{
    Q_OBJECT

private slots:
    void init   ();
    void cleanup();

    void create ();
    void load   ();
    void loadBad();
    void cache  ();

    void loadAsync   ();
    void loadAsyncBad();
    void loadBoth    ();
    void loadBothBad ();
    void loadDelete  ();
    void disconnect  ();

    void read     ();
    void readAsync();

    void loadImage();

    void sizeMax   ();
    void sizeRemove();
    void removePath();
    void clearCache();
    void fileCache ();

    void setPixmap();

    void registered();
    void dataImage ();

    void imageIsLocal();

    void getSize_data();
    void getSize     ();

    void getArea_data();
    void getArea     ();

    void area ();
    void scale();

public slots:
    void onLoaded();

    void onImage(const QImage & image);

private: // Functions
    QString create(const QString & name, const QColor & color, int width  = 4,
                                                               int height = 4);

    void ignore(const QString & function, const QString & path);

    void ignoreRead(const QString & path);

private: // Variables
    QTemporaryDir * _dir;

    int _count;

    QImage _image;
};

//-------------------------------------------------------------------------------------------------
// Slots
//-------------------------------------------------------------------------------------------------

void TestPixmapCache::onLoaded()
{
    _count++;
}

void TestPixmapCache::onImage(const QImage & image)
{
    _count++;

    _image = image;
}

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

QString TestPixmapCache::create(const QString & name, const QColor & color, int width, int height)
{
    QImage image(width, height, QImage::Format_ARGB32);

    image.fill(color);

    QString path = _dir->filePath(name);

    image.save(path);

    return path;
}

void TestPixmapCache::ignore(const QString & function, const QString & path)
{
    QTest::ignoreMessage(QtWarningMsg, (function + ' ' + path + '.').toUtf8().constData());
}

void TestPixmapCache::ignoreRead(const QString & path)
{
    ignore("WPixmapCache::scaleImage: Failed to open file", path);
    ignore("WPixmapCacheRead::run: Failed to read file",    path);
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestPixmapCache::init()
{
    _dir = new QTemporaryDir;

    _count = 0;

    _image = QImage();
}

void TestPixmapCache::cleanup()
{
    WPixmapCache::clearCache();

    delete _dir;
}

//-------------------------------------------------------------------------------------------------

void TestPixmapCache::create()
{
    WPixmapCache pixmap;

    QVERIFY(pixmap.isNull  ());
    QVERIFY(pixmap.isLoaded());

    QCOMPARE(pixmap.isLoading(), false);

    QVERIFY(pixmap.pixmap().isNull ());
    QVERIFY(pixmap.path  ().isEmpty());

    QCOMPARE(pixmap.size(), QSize());
    QCOMPARE(pixmap.rect(), QRect());

    QCOMPARE(pixmap.width (), -1);
    QCOMPARE(pixmap.height(), -1);

    // NOTE: These do nothing without a pixmap.
    pixmap.changePixmap(QPixmap(2, 2));
    pixmap.disconnect  (this);
    pixmap.clear       ();

    QVERIFY(pixmap.isNull());
}

void TestPixmapCache::load()
{
    QString path = create("a.png", Qt::red, 8, 4);

    WPixmapCache pixmap;

    pixmap.load(path);

    QCOMPARE(pixmap.isNull   (), false);
    QCOMPARE(pixmap.isLoading(), false);

    QCOMPARE(pixmap.path(), path);
    QCOMPARE(pixmap.size(), QSize());
    QCOMPARE(pixmap.rect(), QRect(0, 0, 8, 4));

    QCOMPARE(pixmap.width (), 8);
    QCOMPARE(pixmap.height(), 4);

    QCOMPARE(pixmap.pixmap().toImage().pixelColor(0, 0), QColor(Qt::red));

    // NOTE: The size covers the area we asked and keeps the ratio.
    pixmap.load(path, QSize(8, 8));

    QCOMPARE(pixmap.size(), QSize(8, 8));

    QCOMPARE(pixmap.rect(), QRect(0, 0, 16, 8));

    pixmap.load(path, QSize(2, 2), QSize(), false, false);

    QCOMPARE(pixmap.rect(), QRect(0, 0, 4, 2));

    pixmap.clear();

    QVERIFY(pixmap.isNull());
}

void TestPixmapCache::loadBad()
{
    QString path = _dir->filePath("none.png");

    WPixmapCache pixmap;

    pixmap.load(create("a.png", Qt::red));

    for (int i = 0; i < 2; i++)
    {
        ignore("WPixmapCache::scalePixmap: Failed to open file",      path);
        ignore("WPixmapCachePrivate::readData: Failed to read file", path);

        pixmap.load(path, QSize(), QSize(), false, i);

        QVERIFY(pixmap.isNull());
        QVERIFY(pixmap.path().isEmpty());
    }
}

void TestPixmapCache::cache()
{
    QString path = create("a.png", Qt::red);

    WPixmapCache pixmapA;
    WPixmapCache pixmapB;

    pixmapA.load(path);
    pixmapA.load(path);

    create("a.png", Qt::blue);

    // NOTE: This one comes from the cache.
    pixmapB.load(path);

    QCOMPARE(pixmapB.pixmap().cacheKey(), pixmapA.pixmap().cacheKey());

    // NOTE: These have another size or skip the cache.
    pixmapB.load(path, QSize(2, 2));

    QCOMPARE(pixmapB.pixmap().toImage().pixelColor(0, 0), QColor(Qt::blue));

    pixmapB.load(path, QSize(), QSize(), false, false);

    QCOMPARE(pixmapB.pixmap().toImage().pixelColor(0, 0), QColor(Qt::blue));

    pixmapA.clear();

    // NOTE: The image stays in the cache when nobody uses it.
    pixmapA.load(path);

    QCOMPARE(pixmapA.pixmap().toImage().pixelColor(0, 0), QColor(Qt::red));
}

//-------------------------------------------------------------------------------------------------

void TestPixmapCache::loadAsync()
{
    QString path = create("a.png", Qt::red);

    WPixmapCache pixmapA;
    WPixmapCache pixmapB;

    pixmapA.load(path, QSize(), QSize(), true, true, this, SLOT(onLoaded()));
    pixmapB.load(path, QSize(), QSize(), true, true, this, SLOT(onLoaded()));

    QVERIFY(pixmapA.isLoading());
    QVERIFY(pixmapB.isLoading());

    QVERIFY(pixmapA.isNull());

    QCOMPARE(pixmapA.path(), path);

    QTRY_COMPARE(_count, 2);

    QVERIFY(pixmapA.isLoaded());

    QCOMPARE(pixmapA.pixmap().toImage().pixelColor(0, 0), QColor(Qt::red));

    QCOMPARE(pixmapB.pixmap().cacheKey(), pixmapA.pixmap().cacheKey());

    WPixmapCache pixmapC;

    // NOTE: The image is in the cache so we get it right away.
    pixmapC.load(path, QSize(), QSize(), true, true, this, SLOT(onLoaded()));

    QVERIFY(pixmapC.isLoaded());

    pixmapC.load(path, QSize(), QSize(), true, false, this, SLOT(onLoaded()));

    QVERIFY(pixmapC.isLoading());

    QTRY_COMPARE(_count, 3);

    QCOMPARE(pixmapC.width(), 4);
}

void TestPixmapCache::loadAsyncBad()
{
    QString path = _dir->filePath("none.png");

    WPixmapCache pixmapA;
    WPixmapCache pixmapB;

    ignoreRead(path);

    pixmapA.load(path, QSize(), QSize(), true, true, this, SLOT(onLoaded()));
    pixmapB.load(path, QSize(), QSize(), true, true, this, SLOT(onLoaded()));

    QTRY_COMPARE(_count, 2);

    QVERIFY(pixmapA.path().isEmpty());
    QVERIFY(pixmapB.path().isEmpty());

    ignoreRead(path);

    pixmapA.load(path, QSize(), QSize(), true, false, this, SLOT(onLoaded()));

    QTRY_COMPARE(_count, 3);

    QVERIFY(pixmapA.path().isEmpty());
}

void TestPixmapCache::loadBoth()
{
    QString path = create("a.png", Qt::red);

    WPixmapCache pixmapA;
    WPixmapCache pixmapB;

    pixmapA.load(path, QSize(), QSize(), true, true, this, SLOT(onLoaded()));

    // NOTE: The second one doesn't wait, this loads the first one too.
    pixmapB.load(path);

    QCOMPARE(_count, 1);

    QVERIFY(pixmapA.isLoaded());

    QCOMPARE(pixmapA.width(), 4);
    QCOMPARE(pixmapB.width(), 4);

    QTest::qWait(20);

    QCOMPARE(_count, 1);
}

void TestPixmapCache::loadBothBad()
{
    QString path = _dir->filePath("none.png");

    WPixmapCache pixmapA;
    WPixmapCache pixmapB;

    pixmapA.load(path, QSize(), QSize(), true, true, this, SLOT(onLoaded()));

    ignore("WPixmapCache::scalePixmap: Failed to open file", path);
    ignore("WPixmapCache::load: Failed to read file",        path);

    pixmapB.load(path);

    QCOMPARE(_count, 1);

    QVERIFY(pixmapA.path().isEmpty());
    QVERIFY(pixmapB.path().isEmpty());

    QTest::qWait(20);
}

void TestPixmapCache::loadDelete()
{
    QString path = create("a.png", Qt::red);

    // NOTE: The pixmap is deleted or changed while it loads.
    for (int i = 0; i < 2; i++)
    {
        WPixmapCache * pixmap = new WPixmapCache;

        pixmap->load(path, QSize(), QSize(), true, i, this, SLOT(onLoaded()));

        delete pixmap;

        WPixmapCache pixmapB;

        pixmapB.load(path, QSize(), QSize(), true, i, this, SLOT(onLoaded()));

        pixmapB.load(create("b.png", Qt::blue), QSize(), QSize(), false, i, this);

        QTest::qWait(20);

        QCOMPARE(_count, 0);

        QCOMPARE(pixmapB.pixmap().toImage().pixelColor(0, 0), QColor(Qt::blue));
    }
}

void TestPixmapCache::disconnect()
{
    QString path = create("a.png", Qt::red);

    WPixmapCache pixmapA;
    WPixmapCache pixmapB;

    pixmapA.load(path, QSize(), QSize(), true, true, this, SLOT(onLoaded()));
    pixmapB.load(path, QSize(), QSize(), true, true);

    pixmapA.disconnect(this);

    QTRY_VERIFY(pixmapA.isLoaded());

    QCOMPARE(pixmapA.width(), 4);

    QCOMPARE(_count, 0);

    path = create("b.png", Qt::red);

    pixmapA.load(path, QSize(), QSize(), true, true, this, SLOT(onLoaded()));
    pixmapB.load(path, QSize(), QSize(), true, true);

    // NOTE: The other one still loads.
    pixmapA.clear(this);

    QTRY_VERIFY(pixmapB.isLoaded());

    QCOMPARE(pixmapB.width(), 4);

    QCOMPARE(_count, 0);

    QVERIFY(pixmapA.isNull());
}

//-------------------------------------------------------------------------------------------------

void TestPixmapCache::read()
{
    QString path = create("a.png", Qt::red);

    QPixmap pixmap = WPixmapCache::read(path);

    QCOMPARE(pixmap.toImage().pixelColor(0, 0), QColor(Qt::red));

    create("a.png", Qt::blue);

    QCOMPARE(WPixmapCache::read(path).cacheKey(), pixmap.cacheKey());

    pixmap = WPixmapCache::read(path, QSize(), QSize(), false);

    QCOMPARE(pixmap.toImage().pixelColor(0, 0), QColor(Qt::blue));

    path = _dir->filePath("none.png");

    ignore("WPixmapCache::scalePixmap: Failed to open file",      path);
    ignore("WPixmapCachePrivate::readData: Failed to read file", path);

    QVERIFY(WPixmapCache::read(path).isNull());

    ignore("WPixmapCache::read: Failed to load image", "image://none");

    QVERIFY(WPixmapCache::read("image://none").isNull());
}

void TestPixmapCache::readAsync()
{
    QString path = create("a.png", Qt::red);

    WPixmapCache pixmap;

    pixmap.load(path, QSize(), QSize(), true, true, this, SLOT(onLoaded()));

    // NOTE: This doesn't wait for the image that is loading.
    QCOMPARE(WPixmapCache::read(path).width(), 4);

    QCOMPARE(_count, 1);

    QCOMPARE(pixmap.width(), 4);

    path = _dir->filePath("none.png");

    pixmap.load(path, QSize(), QSize(), true, true, this, SLOT(onLoaded()));

    ignore("WPixmapCache::scalePixmap: Failed to open file", path);
    ignore("WPixmapCache::read: Failed to read file",        path);

    QVERIFY(WPixmapCache::read(path).isNull());

    QCOMPARE(_count, 2);

    QVERIFY(pixmap.path().isEmpty());

    QTest::qWait(20);
}

//-------------------------------------------------------------------------------------------------

void TestPixmapCache::loadImage()
{
    QString path = create("a.png", Qt::red, 8, 8);

    WPixmapCache::loadImage(path, this, SLOT(onImage(const QImage &)));

    QTRY_COMPARE(_count, 1);

    QCOMPARE(_image.size(), QSize(8, 8));

    WPixmapCache::loadImage(path, QSize(4, 4), this, SLOT(onImage(const QImage &)));

    QTRY_COMPARE(_count, 2);

    QCOMPARE(_image.size(), QSize(4, 4));

    WPixmapCache::loadImage(path, QSize(4, 4), QSize(6, 6), this, SLOT(onImage(const QImage &)));

    QTRY_COMPARE(_count, 3);

    QCOMPARE(_image.size(), QSize(6, 6));

    path = _dir->filePath("none.png");

    ignore("WPixmapCache::scaleImage: Failed to open file",    path);
    ignore("WPixmapCacheImageRead::run: Failed to read file", path);

    WPixmapCache::loadImage(path, this, SLOT(onImage(const QImage &)));

    QTRY_COMPARE(_count, 4);

    QVERIFY(_image.isNull());

    WAbstractThreadAction * action
        = WPixmapCache::loadImage(create("b.png", Qt::red), this, SLOT(onImage(const QImage &)));

    action->abortAndDelete();

    QTest::qWait(20);

    QCOMPARE(_count, 4);
}

//-------------------------------------------------------------------------------------------------

void TestPixmapCache::sizeMax()
{
    qint64 sizeMax = WPixmapCache::sizeMax();

    // NOTE: This is enough for a single image.
    WPixmapCache::setSizeMax(100);

    QCOMPARE(WPixmapCache::sizeMax(), 100);

    QString pathA = create("a.png", Qt::red);
    QString pathB = create("b.png", Qt::red);

    qint64 keyA = WPixmapCache::read(pathA).cacheKey();

    QCOMPARE(WPixmapCache::read(pathA).cacheKey(), keyA);

    qint64 keyB = WPixmapCache::read(pathB).cacheKey();

    QCOMPARE(WPixmapCache::read(pathB).cacheKey(), keyB);

    QVERIFY(WPixmapCache::read(pathA).cacheKey() != keyA);

    // NOTE: An image that is too large still loads, without the cache.
    QString path = create("large.png", Qt::red, 8, 8);

    WPixmapCache pixmap;

    for (int i = 0; i < 2; i++)
    {
        ignore("WPixmapCacheStore::addSize: Image is too large for cache", path);

        if (i) pixmap.load(path, QSize(), QSize(), true, true, this, SLOT(onLoaded()));
        else   pixmap.load(path);

        QTRY_COMPARE(pixmap.width(), 8);

        pixmap.clear();
    }

    ignore("WPixmapCacheStore::addSize: Image is too large for cache", path);

    QCOMPARE(WPixmapCache::read(path).width(), 8);

    WPixmapCache::setSizeMax(sizeMax);
}

void TestPixmapCache::sizeRemove()
{
    qint64 sizeMax = WPixmapCache::sizeMax();

    // NOTE: This is enough for a single image.
    WPixmapCache::setSizeMax(100);

    QString pathA = create("a.png", Qt::red);
    QString pathB = create("b.png", Qt::red);

    WPixmapCache pixmap;

    pixmap.load(pathA);

    // NOTE: The first image leaves the cache, then we remove its path.
    qint64 key = WPixmapCache::read(pathB).cacheKey();

    WPixmapCache::removePath(pathA);

    WPixmapCache::read(create("c.png", Qt::red));

    // FIXME: The size of the first image is removed twice.
    QEXPECT_FAIL("", "The cache goes past its maximum", Continue);

    QVERIFY(WPixmapCache::read(pathB).cacheKey() != key);

    WPixmapCache::setSizeMax(sizeMax);
}

void TestPixmapCache::removePath()
{
    QString path = create("a.png", Qt::red);

    WPixmapCache pixmapA;
    WPixmapCache pixmapB;

    pixmapA.load(path);

    WPixmapCache::read(path, QSize(2, 2));

    create("a.png", Qt::blue);

    WPixmapCache::removePath(path);

    pixmapB.load(path);

    // NOTE: The first one keeps the former image.
    QCOMPARE(pixmapA.pixmap().toImage().pixelColor(0, 0), QColor(Qt::red));
    QCOMPARE(pixmapB.pixmap().toImage().pixelColor(0, 0), QColor(Qt::blue));

    QCOMPARE(WPixmapCache::read(path, QSize(2, 2)).toImage().pixelColor(0, 0), QColor(Qt::blue));
}

void TestPixmapCache::clearCache()
{
    QString path = create("a.png", Qt::red);

    WPixmapCache pixmapA;
    WPixmapCache pixmapB;

    pixmapA.load(path);

    create("a.png", Qt::blue);

    WPixmapCache::clearCache();

    pixmapB.load(path);

    QCOMPARE(pixmapA.pixmap().toImage().pixelColor(0, 0), QColor(Qt::red));
    QCOMPARE(pixmapB.pixmap().toImage().pixelColor(0, 0), QColor(Qt::blue));
}

void TestPixmapCache::fileCache()
{
    QString path = create("a.png", Qt::red);

    WCache * former = wControllerFile->cache();

    WCache * cache = new WCache(_dir->path(), 1000);

    wControllerFile->setCache(cache);

    qint64 key = WPixmapCache::read(path).cacheKey();

    emit cache->filesRemoved(QStringList(), QStringList() << "b.png");

    QCOMPARE(WPixmapCache::read(path).cacheKey(), key);

    emit cache->filesRemoved(QStringList(), QStringList() << path);

    qint64 keyB = WPixmapCache::read(path).cacheKey();

    QVERIFY(keyB != key);

    emit cache->filesCleared();

    QVERIFY(WPixmapCache::read(path).cacheKey() != keyB);

    wControllerFile->setCache(former);
}

//-------------------------------------------------------------------------------------------------

void TestPixmapCache::setPixmap()
{
    QPixmap pixmapA(2, 2);
    QPixmap pixmapB(4, 4);

    WPixmapCache pixmap;

    pixmap.setPixmap(pixmapA);

    QCOMPARE(pixmap.pixmap().cacheKey(), pixmapA.cacheKey());

    QVERIFY(pixmap.path().isEmpty());

    pixmap.applyPixmap(pixmapB, "path");

    QCOMPARE(pixmap.pixmap().cacheKey(), pixmapB.cacheKey());

    QCOMPARE(pixmap.path(), QString("path"));

    // NOTE: This one keeps the path.
    pixmap.changePixmap(pixmapA);

    QCOMPARE(pixmap.pixmap().cacheKey(), pixmapA.cacheKey());

    QCOMPARE(pixmap.path(), QString("path"));
}

//-------------------------------------------------------------------------------------------------

void TestPixmapCache::registered()
{
    QPixmap pixmapA(8, 8);

    WPixmapCache::registerPixmap("a", pixmapA);
    WPixmapCache::registerPixmap("b", pixmapA);

    WPixmapCache pixmap;

    // NOTE: A registered pixmap is always loaded right away.
    pixmap.load("image://a", QSize(), QSize(), true, true, this, SLOT(onLoaded()));

    QVERIFY(pixmap.isLoaded());

    QCOMPARE(pixmap.pixmap().cacheKey(), pixmapA.cacheKey());

    pixmap.load("image://a", QSize(4, 4), QSize(), false, false);

    QCOMPARE(pixmap.width(), 4);

    QCOMPARE(WPixmapCache::read("image://a", QSize(2, 2)).width(), 2);

    WPixmapCache::unregisterPixmap("a");

    ignore("WPixmapCachePrivate::loadImage: Failed to load image", "image://a");

    pixmap.load("image://a");

    QVERIFY(pixmap.isNull());

    QCOMPARE(WPixmapCache::read("image://b").cacheKey(), pixmapA.cacheKey());

    WPixmapCache::unregisterPixmaps();

    ignore("WPixmapCache::read: Failed to load image", "image://b");

    QVERIFY(WPixmapCache::read("image://b").isNull());
}

void TestPixmapCache::dataImage()
{
    QImage image(4, 4, QImage::Format_ARGB32);

    image.fill(Qt::red);

    QByteArray bytes;

    QBuffer buffer(&bytes);

    image.save(&buffer, "PNG");

    QString path = "image://data:image/png;base64," + bytes.toBase64();

    QPixmap pixmap = WPixmapCache::read(path);

    QCOMPARE(pixmap.size(), QSize(4, 4));

    QCOMPARE(pixmap.toImage().pixelColor(0, 0), QColor(Qt::red));

    QCOMPARE(WPixmapCache::read(path, QSize(2, 2)).size(), QSize(2, 2));

    path = "image://data:image/png;base64,";

    ignore("WPixmapCache::read: Failed to load image", path);

    QVERIFY(WPixmapCache::read(path).isNull());
}

//-------------------------------------------------------------------------------------------------

void TestPixmapCache::imageIsLocal()
{
    QVERIFY(WPixmapCache::imageIsLocal("a.png"));

    QCOMPARE(WPixmapCache::imageIsLocal(""),          false);
    QCOMPARE(WPixmapCache::imageIsLocal("image://a"), false);
}

//-------------------------------------------------------------------------------------------------

void TestPixmapCache::getSize_data()
{
    QTest::addColumn<QSize>("sizeA");
    QTest::addColumn<QSize>("sizeB");

    QTest::addColumn<QSize>("result");

    QTest::newRow("cover")  << QSize(8, 4) << QSize( 4,  4) << QSize( 8, 4);
    QTest::newRow("width")  << QSize(8, 4) << QSize(16, -1) << QSize(16, 8);
    QTest::newRow("height") << QSize(8, 4) << QSize(-1,  8) << QSize(16, 8);
    QTest::newRow("none")   << QSize(8, 4) << QSize()       << QSize();
    QTest::newRow("zero")   << QSize(8, 4) << QSize( 0,  0) << QSize();
}

void TestPixmapCache::getSize()
{
    QFETCH(QSize, sizeA);
    QFETCH(QSize, sizeB);

    QFETCH(QSize, result);

    QCOMPARE(WPixmapCache::getSize(sizeA, sizeB), result);
}

//-------------------------------------------------------------------------------------------------

void TestPixmapCache::getArea_data()
{
    QTest::addColumn<QSize>("area");
    QTest::addColumn<QSize>("result");

    QTest::newRow("both")   << QSize( 8, 16) << QSize(8, 16);
    QTest::newRow("width")  << QSize( 8,  0) << QSize(8,  4);
    QTest::newRow("height") << QSize(-1, 16) << QSize(2, 16);
}

void TestPixmapCache::getArea()
{
    QFETCH(QSize, area);
    QFETCH(QSize, result);

    QCOMPARE(WPixmapCache::getArea(QSize(2, 4), area), result);
}

//-------------------------------------------------------------------------------------------------

void TestPixmapCache::area()
{
    QString path = create("a.png", Qt::red, 8, 8);

    QSize size(4, 4);
    QSize area(8, 8);

    QImage  image;
    QPixmap pixmap;

    QVERIFY(WPixmapCache::readImage (&image,  path, size, area));
    QVERIFY(WPixmapCache::readPixmap(&pixmap, path, size, area));

    QList<QImage> images;

    images << image << pixmap.toImage()
           << WPixmapCache::getPixmapArea(QPixmap(path), size, area).toImage();

    // NOTE: The image is centered in a transparent area.
    foreach (const QImage & image, images)
    {
        QCOMPARE(image.size(), area);

        QCOMPARE(image.pixelColor(1, 1).alpha(), 0);
        QCOMPARE(image.pixelColor(6, 6).alpha(), 0);

        QCOMPARE(image.pixelColor(2, 2), QColor(Qt::red));
        QCOMPARE(image.pixelColor(5, 5), QColor(Qt::red));
    }

    // NOTE: The area is ignored when the image fills it.
    QVERIFY(WPixmapCache::readImage(&image, path, size, size));

    QCOMPARE(image.size(), size);

    path = _dir->filePath("none.png");

    ignore("WPixmapCache::scaleImage: Failed to open file",  path);
    ignore("WPixmapCache::scalePixmap: Failed to open file", path);

    QCOMPARE(WPixmapCache::readImage (&image,  path, size, area), false);
    QCOMPARE(WPixmapCache::readPixmap(&pixmap, path, size, area), false);
}

void TestPixmapCache::scale()
{
    QString path = _dir->filePath("a.svg");

    WControllerFile::writeFile(path, "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"4\" "
                                     "height=\"4\"><rect width=\"4\" height=\"4\" fill=\"red\"/>"
                                     "</svg>");

    QImage  image;
    QPixmap pixmap;

    QVERIFY(WPixmapCache::scaleImage (&image,  path, QSize(16, 16)));
    QVERIFY(WPixmapCache::scalePixmap(&pixmap, path, QSize(16, 16)));

    QCOMPARE(image .size(), QSize(16, 16));
    QCOMPARE(pixmap.size(), QSize(16, 16));

    // NOTE: A vector image stays sharp.
    QCOMPARE(image.pixelColor(0, 0), QColor(Qt::red));

    QCOMPARE(WPixmapCache::getPixmapScaled(pixmap, QSize(4, 4)).size(), QSize(4, 4));

    QCOMPARE(WPixmapCache::getPixmapScaled(pixmap, QSize()).cacheKey(), pixmap.cacheKey());
}

W_TEST(TestPixmapCache)

#include "TestPixmapCache.moc"
