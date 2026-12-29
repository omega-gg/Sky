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
#include <WControllerView>
#include <WDeclarativeImage>
#include <WImageFilterColor>
#include <WPixmapCache>

// Test includes
#include <Test.h>
#include "TestItem.h"
#include <TestServer.h>

//-------------------------------------------------------------------------------------------------
// TestDeclarativeImage
//-------------------------------------------------------------------------------------------------

class TestDeclarativeImage : public QObject
{
    Q_OBJECT

private slots:
    void init   ();
    void cleanup();

    void create();

    void load     ();
    void loadBad  ();
    void loadAsync();
    void loadNow  ();
    void component();

    void pixmap  ();
    void itemShot();

    void sourceDefault();
    void sourceSize   ();
    void defaultSize  ();
    void sourceArea   ();

    void loadVisible();

    void filter();

    void http    ();
    void httpBad ();
    void httpStop();

    void ratio();

    void fillMode_data();
    void fillMode     ();

    void tile_data();
    void tile     ();

    void implicitSize();

    void ratioFromFill();

private: // Functions
    void createCache();

    QString create(const QString & name, const QColor & color, int width  = 8,
                                                               int height = 8);

private: // Variables
    QTemporaryDir * _dir;

    TestItem * _view;

    WDeclarativeImage * _image;

    QString _red;
    QString _blue;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

void TestDeclarativeImage::createCache()
{
    wControllerFile->setCache(new WCache(_dir->filePath("cache"), 1048576));
}

QString TestDeclarativeImage::create(const QString & name, const QColor & color, int width,
                                                                                 int height)
{
    QImage image(width, height, QImage::Format_ARGB32);

    image.fill(color);

    QString path = _dir->filePath(name);

    image.save(path);

    return path;
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestDeclarativeImage::init()
{
    _dir = new QTemporaryDir;

    _view = new TestItem;

    _image = new WDeclarativeImage;

    _view->add(_image);

    _red  = create("red.png",  Qt::red);
    _blue = create("blue.png", Qt::blue);
}

void TestDeclarativeImage::cleanup()
{
    delete _image;
    delete _view;

    wControllerFile->setCache(NULL);

    WPixmapCache::clearCache();

    delete _dir;
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeImage::create()
{
    QCOMPARE(_image->view(), _view);

    QCOMPARE(_image->status(), WDeclarativeImageBase::Null);

    QVERIFY(_image->isNull());

    QCOMPARE(_image->isLoading(), false);
    QCOMPARE(_image->isReady  (), false);

    QVERIFY(_image->isSourceDefault());

    QCOMPARE(_image->isExplicitSize(), false);

    QCOMPARE(_image->loadMode(), WDeclarativeImageBase::LoadAlways);
    QCOMPARE(_image->fillMode(), WDeclarativeImage::Stretch);

    QCOMPARE(_image->asynchronous(), false);
    QCOMPARE(_image->cache       (), true);
    QCOMPARE(_image->mipmap      (), false);

    QCOMPARE(_image->progress(), 0.0);

    QVERIFY(_image->filter() == NULL);

    QCOMPARE(_view->pixel(8, 8), QColor(Qt::white));
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeImage::load()
{
    QSignalSpy spySource(_image, SIGNAL(sourceChanged()));
    QSignalSpy spyLoaded(_image, SIGNAL(loaded       ()));

    for (int i = 0; i < 2; i++) _image->setSource(_red);

    QCOMPARE(_image->source(), _red);

    QCOMPARE(spySource.count(), 1);
    QCOMPARE(spyLoaded.count(), 1);

    QVERIFY(_image->isReady());

    QCOMPARE(_image->progress(), 1.0);

    QCOMPARE(_image->isSourceDefault(), false);

    QCOMPARE(_image->pixmapWidth (), 8);
    QCOMPARE(_image->pixmapHeight(), 8);

    QCOMPARE(_image->toImage().pixelColor(0, 0), QColor(Qt::red));

    QCOMPARE(_view->pixel(1, 14), QColor(Qt::red));

    _image->setSource(WControllerFile::fileUrl(_blue));

    QCOMPARE(_view->pixel(8, 8), QColor(Qt::blue));

    create("blue.png", Qt::green);

    // NOTE: The former image is still in the cache.
    _image->loadSource(_image->source(), true);

    QCOMPARE(_view->pixel(8, 8), QColor(Qt::blue));

    QSignalSpy spyCache(_image, SIGNAL(cacheChanged()));

    for (int i = 0; i < 2; i++) _image->setCache(false);

    QCOMPARE(_image->cache(), false);

    QCOMPARE(spyCache.count(), 1);

    QCOMPARE(_view->pixel(8, 8), QColor(Qt::green));

    _image->loadSource(QString());

    QVERIFY(_image->isNull());

    QCOMPARE(_image->progress(), 0.0);

    QCOMPARE(_view->pixel(8, 8), QColor(Qt::white));
}

void TestDeclarativeImage::loadBad()
{
    _image->setSource(_red);

    _image->setSource(_dir->filePath("none.png"));

    QCOMPARE(_image->status(), WDeclarativeImageBase::Error);

    QCOMPARE(_view->pixel(8, 8), QColor(Qt::white));

    WPixmapCache::registerPixmap("test", QPixmap(_blue));

    _image->setSource("image://test");

    QCOMPARE(_view->pixel(8, 8), QColor(Qt::blue));

    WPixmapCache::unregisterPixmap("test");
}

void TestDeclarativeImage::loadAsync()
{
    QSignalSpy spy(_image, SIGNAL(asynchronousChanged()));

    for (int i = 0; i < 2; i++) _image->setAsynchronous(true);

    QVERIFY(_image->asynchronous());

    QCOMPARE(spy.count(), 1);

    _image->setSource(_red);

    QVERIFY(_image->isLoading());

    QTRY_VERIFY(_image->isReady());

    QCOMPARE(_view->pixel(8, 8), QColor(Qt::red));

    _image->setSource(_blue);

    // NOTE: We keep the former image while the new one is loading.
    QVERIFY(_image->isLoading());

    QCOMPARE(_view->pixel(8, 8), QColor(Qt::red));

    QTRY_VERIFY(_image->isReady());

    QCOMPARE(_view->pixel(8, 8), QColor(Qt::blue));

    _image->setSource(_dir->filePath("none.png"));

    QTRY_COMPARE(_image->status(), WDeclarativeImageBase::Error);
}

void TestDeclarativeImage::loadNow()
{
    _image->setAsynchronous(true);

    _image->loadNow(_red);

    QVERIFY(_image->isReady());
    QVERIFY(_image->asynchronous());

    _image->setSource(_blue);

    QVERIFY(_image->isLoading());

    _image->loadNow();

    // FIXME: The pixmap is already loading the same path so it does nothing.
    QEXPECT_FAIL("", "We wait for the image that is loading", Continue);

    QVERIFY(_image->isReady());

    QTRY_VERIFY(_image->isReady());

    QCOMPARE(_view->pixel(8, 8), QColor(Qt::blue));

    _image->setLoadMode(WDeclarativeImageBase::LoadVisible);

    _image->setVisible(false);

    _image->setSource(_red);

    QCOMPARE(_image->toImage().pixelColor(0, 0), QColor(Qt::blue));

    _image->loadNow();

    QCOMPARE(_image->toImage().pixelColor(0, 0), QColor(Qt::red));

    QCOMPARE(_image->loadMode(), WDeclarativeImageBase::LoadVisible);
}

void TestDeclarativeImage::component()
{
    // NOTE: We load once all the properties are set, like in QML.
    static_cast<QQmlParserStatus *> (_image)->classBegin();

    _image->setSource       (_red);
    _image->setSourceDefault(_blue);
    _image->setSourceSize   (QSize(4, 4));

    _image->reload();

    QVERIFY(_image->isNull());

    _image->componentComplete();

    QVERIFY(_image->isReady());

    QCOMPARE(_image->pixmapWidth(), 4);

    static_cast<QQmlParserStatus *> (_image)->classBegin();

    _image->setSource(QString());

    _image->componentComplete();

    WDeclarativeImage image;

    static_cast<QQmlParserStatus *> (&image)->classBegin();

    image.setSourceDefault(_blue);

    image.componentComplete();

    QCOMPARE(image.implicitWidth(), 8.0);
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeImage::pixmap()
{
    _image->setSource(_red);

    QImage image(4, 4, QImage::Format_ARGB32);

    image.fill(Qt::green);

    _image->applyImage(image);

    QCOMPARE(_image->source(), QString("pixmap"));

    QCOMPARE(_image->pixmap().size(), QSize(4, 4));

    QCOMPARE(_view->pixel(8, 8), QColor(Qt::green));

    _image->clearPixmap();

    QVERIFY(_image->source().isEmpty());

    QVERIFY(_image->isSourceDefault());

    QCOMPARE(_view->pixel(8, 8), QColor(Qt::white));

    _image->setPixmap(QPixmap(_blue));

    QVERIFY(_image->source().isEmpty());

    QCOMPARE(_view->pixel(8, 8), QColor(Qt::blue));
}

void TestDeclarativeImage::itemShot()
{
    QQuickItem item;

    // NOTE: An empty item gives an empty pixmap.
    _image->applyItemShot(&item);

    QVERIFY(_image->pixmap().isNull());
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeImage::sourceDefault()
{
    QSignalSpy spySource (_image, SIGNAL(sourceDefaultChanged()));
    QSignalSpy spyDefault(_image, SIGNAL(defaultChanged      ()));

    for (int i = 0; i < 2; i++) _image->setSourceDefault(_blue);

    QCOMPARE(_image->sourceDefault(), _blue);

    QCOMPARE(spySource.count(), 1);

    QVERIFY(_image->isSourceDefault());

    QCOMPARE(_view->pixel(8, 8), QColor(Qt::blue));

    _image->setSource(_red);

    QCOMPARE(_image->isSourceDefault(), false);

    QCOMPARE(_view->pixel(8, 8), QColor(Qt::red));

    // NOTE: The default image is back when the source fails.
    _image->setSource(_dir->filePath("none.png"));

    QCOMPARE(spyDefault.count(), 2);

    QCOMPARE(_view->pixel(8, 8), QColor(Qt::blue));

    _image->setSource(_red);

    _image->setSourceDefault(create("green.png", Qt::green));

    QCOMPARE(_view->pixel(8, 8), QColor(Qt::red));

    _image->reload();

    _image->setSource(QString());

    QCOMPARE(_view->pixel(8, 8), QColor(Qt::green));

    _image->reload();

    _image->setSourceDefault(QString());

    QCOMPARE(_view->pixel(8, 8), QColor(Qt::white));
}

void TestDeclarativeImage::sourceSize()
{
    _image->setSource(create("large.png", Qt::red, 32, 16));

    QSignalSpy spy(_image, SIGNAL(sourceSizeChanged()));

    for (int i = 0; i < 2; i++) _image->setSourceSize(QSize(8, 8));

    QCOMPARE(_image->sourceSize(), QSize(8, 8));

    QCOMPARE(spy.count(), 1);

    QVERIFY(_image->isExplicitSize());

    QCOMPARE(_image->pixmap().size(), QSize(16, 8));

    // NOTE: We can give a single side.
    _image->setSourceSize(QSize(8, -1));

    QCOMPARE(_image->sourceSize(), QSize(8, 0));

    QCOMPARE(_image->pixmap().size(), QSize(8, 4));

    _image->setSourceSize(QSize(-1, 8));

    QCOMPARE(_image->sourceSize(), QSize(0, 8));

    QCOMPARE(_image->pixmap().size(), QSize(16, 8));

    for (int i = 0; i < 2; i++) _image->resetSourceSize();

    QCOMPARE(_image->sourceSize(), QSize());

    QCOMPARE(_image->isExplicitSize(), false);

    QCOMPARE(_image->pixmap().size(), QSize(32, 16));

    _image->setSourceSize(QSize(0, 0));

    QCOMPARE(_image->isExplicitSize(), false);
}

void TestDeclarativeImage::defaultSize()
{
    _image->setSourceDefault(_blue);

    QCOMPARE(_image->implicitWidth(), 8.0);

    QSignalSpy spy(_image, SIGNAL(defaultSizeChanged()));

    for (int i = 0; i < 2; i++) _image->setDefaultSize(QSize(4, 4));

    QCOMPARE(_image->defaultSize(), QSize(4, 4));

    QCOMPARE(spy.count(), 1);

    QCOMPARE(_image->implicitWidth(), 4.0);

    for (int i = 0; i < 2; i++) _image->resetDefaultSize();

    QCOMPARE(_image->defaultSize(), QSize());

    QCOMPARE(spy.count(), 2);

    QCOMPARE(_image->implicitWidth(), 8.0);
}

void TestDeclarativeImage::sourceArea()
{
    _image->setSourceSize(QSize(8, 8));

    _image->setSource(_red);

    QSignalSpy spy(_image, SIGNAL(sourceAreaChanged()));

    for (int i = 0; i < 2; i++) _image->setSourceArea(QSize(16, 16));

    QCOMPARE(_image->sourceArea(), QSize(16, 16));

    QCOMPARE(spy.count(), 1);

    // NOTE: The image is centered in the area.
    QCOMPARE(_view->pixel(2, 2), QColor(Qt::white));
    QCOMPARE(_view->pixel(8, 8), QColor(Qt::red));

    for (int i = 0; i < 2; i++) _image->resetSourceArea();

    QCOMPARE(spy.count(), 2);

    QCOMPARE(_view->pixel(2, 2), QColor(Qt::red));
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeImage::loadVisible()
{
    QSignalSpy spy(_image, SIGNAL(loadModeChanged()));

    for (int i = 0; i < 2; i++) _image->setLoadMode(WDeclarativeImageBase::LoadVisible);

    QCOMPARE(spy.count(), 1);

    _image->setVisible(false);

    _image->setSource(_red);

    QVERIFY(_image->isNull());

    _image->setVisible(true);

    QVERIFY(_image->isReady());

    _image->setVisible(false);

    _image->setSource(_blue);

    _image->setLoadMode(WDeclarativeImageBase::LoadAlways);

    QCOMPARE(_image->toImage().pixelColor(0, 0), QColor(Qt::blue));

    _image->setLoadMode(WDeclarativeImageBase::LoadVisible);

    _image->setSource(QString());

    _image->setSourceDefault(_red);

    _image->reload();

    _image->setVisible(true);

    QCOMPARE(_view->pixel(8, 8), QColor(Qt::red));
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeImage::filter()
{
    WImageFilterColor * filter = new WImageFilterColor;

    filter->setFilterDelay(-1);

    filter->setColor(Qt::green);

    _image->setSource(_red);

    QSignalSpy spy(_image, SIGNAL(filterChanged()));

    for (int i = 0; i < 2; i++) _image->setFilter(filter);

    QCOMPARE(_image->filter(), filter);

    QCOMPARE(spy.count(), 1);

    QCOMPARE(_view->pixel(8, 8), QColor(Qt::green));

    filter->setColor(Qt::black);

    QCOMPARE(_view->pixel(8, 8), QColor(Qt::black));

    // NOTE: The image in the cache is not filtered.
    QCOMPARE(WPixmapCache::read(_red).toImage().pixelColor(0, 0), QColor(Qt::red));

    _image->setSource(QString());

    _image->setSourceDefault(_blue);

    QCOMPARE(_view->pixel(8, 8), QColor(Qt::black));

    // NOTE: The filter can be deleted first.
    delete filter;

    QVERIFY(_image->filter() == NULL);

    QCOMPARE(_view->pixel(8, 8), QColor(Qt::blue));
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeImage::http()
{
    createCache();

    TestServer server;

    server.add("/a.png", WControllerFile::readAll(_red));

    _image->setSourceDefault(_blue);

    _image->setSource(server.url("/a.png"));

    QVERIFY(_image->isLoading());

    QCOMPARE(_view->pixel(8, 8), QColor(Qt::blue));

    QTRY_VERIFY(_image->isReady());

    QCOMPARE(_view->pixel(8, 8), QColor(Qt::red));

    int count = server.requests.count();

    // NOTE: The file is in the cache.
    _image->loadSource(server.url("/a.png"), true);

    QVERIFY(_image->isReady());

    QCOMPARE(server.requests.count(), count);

    _image->setSource(QString());

    QCOMPARE(_view->pixel(8, 8), QColor(Qt::blue));
}

void TestDeclarativeImage::httpBad()
{
    createCache();

    TestServer server;

    server.add("/none.png", "", "Content-Type: text/plain", "404 Not Found");

    _image->setSource(server.url("/none.png"));

    QTRY_COMPARE(_image->status(), WDeclarativeImageBase::Error);
}

void TestDeclarativeImage::httpStop()
{
    createCache();

    TestServer server;

    server.add("/a.png", WControllerFile::readAll(_red));
    server.add("/b.png", WControllerFile::readAll(_blue));

    // NOTE: The source changes while it's loading.
    _image->setSource(server.url("/a.png"));
    _image->setSource(server.url("/b.png"));

    QTRY_VERIFY(_image->isReady());

    QCOMPARE(_view->pixel(8, 8), QColor(Qt::blue));

    _image->setSource(server.url("/a.png"));
    _image->setSource("image://none");
    _image->setSource(server.url("/a.png?a"));
    _image->setSource(QString());

    QTest::qWait(50);

    QVERIFY(_image->isNull());
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeImage::ratio()
{
    _image->setSource(_red);

    QCOMPARE(_image->ratioPixel(), 1.0);

    QSignalSpy spy(_image, SIGNAL(loaded()));

    // NOTE: We load again when the ratio of the view changes.
    emit _view->ratioPixelChanged();

    QCOMPARE(spy.count(), 1);
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeImage::fillMode_data()
{
    QTest::addColumn<int>("mode");
    QTest::addColumn<QSize>("size");

    // NOTE: The rectangle of the image in a view of 16 by 16.
    QTest::addColumn<QRectF>("rect");

    int fit  = WDeclarativeImage::PreserveAspectFit;
    int crop = WDeclarativeImage::PreserveAspectCrop;

    QTest::newRow("stretch") << (int) WDeclarativeImage::Stretch << QSize(8, 4)
                             << QRectF(0, 0, 16, 16);

    QTest::newRow("same") << fit << QSize(16, 16) << QRectF(0, 0, 16, 16);

    QTest::newRow("fit width")  << fit << QSize(8, 4) << QRectF(0, 4, 16,  8);
    QTest::newRow("fit height") << fit << QSize(4, 8) << QRectF(4, 0,  8, 16);
    QTest::newRow("fit square") << fit << QSize(8, 8) << QRectF(0, 0, 16, 16);

    QTest::newRow("crop width")  << crop << QSize(8, 4) << QRectF(-8,  0, 32, 16);
    QTest::newRow("crop height") << crop << QSize(4, 8) << QRectF( 0, -8, 16, 32);
    QTest::newRow("crop square") << crop << QSize(8, 8) << QRectF( 0,  0, 16, 16);
}

void TestDeclarativeImage::fillMode()
{
    QFETCH(int,    mode);
    QFETCH(QSize,  size);
    QFETCH(QRectF, rect);

    QSignalSpy spy(_image, SIGNAL(fillModeChanged()));

    WDeclarativeImage::FillMode fillMode = static_cast<WDeclarativeImage::FillMode> (mode);

    for (int i = 0; i < 2; i++) _image->setFillMode(fillMode);

    QCOMPARE(_image->fillMode(), fillMode);

    if (mode) QCOMPARE(spy.count(), 1);

    _image->setSource(create("fill.png", Qt::red, size.width(), size.height()));

    QImage image = _view->grabWindow();

    QCOMPARE(_image->getRect(), rect);

    QCOMPARE(_image->paintedWidth (), rect.width ());
    QCOMPARE(_image->paintedHeight(), rect.height());

    QCOMPARE(image.pixelColor(8, 8), QColor(Qt::red));

    if (rect.y() > 0) QCOMPARE(image.pixelColor(8, 1), QColor(Qt::white));
    else              QCOMPARE(image.pixelColor(8, 1), QColor(Qt::red));

    if (rect.x() > 0) QCOMPARE(image.pixelColor(1, 8), QColor(Qt::white));
    else              QCOMPARE(image.pixelColor(1, 8), QColor(Qt::red));
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeImage::tile_data()
{
    QTest::addColumn<int>("mode");

    // NOTE: The number of times that we repeat the image.
    QTest::addColumn<int>("countX");
    QTest::addColumn<int>("countY");

    QTest::newRow("both")       << (int) WDeclarativeImage::Tile             << 4 << 2;
    QTest::newRow("horizontal") << (int) WDeclarativeImage::TileHorizontally << 4 << 1;
    QTest::newRow("vertical")   << (int) WDeclarativeImage::TileVertically   << 1 << 2;
}

void TestDeclarativeImage::tile()
{
    QFETCH(int, mode);
    QFETCH(int, countX);
    QFETCH(int, countY);

    // NOTE: The first pixels of the image are blue.
    QImage image(8, 8, QImage::Format_ARGB32);

    image.fill(Qt::red);

    for (int y = 0; y < 4; y++)
    {
        for (int x = 0; x < 4; x++) image.setPixelColor(x, y, Qt::blue);
    }

    _view->resize(32, 16);

    _image->setSize(QSizeF(32, 16));

    _image->setSmooth(false);

    _image->setFillMode(static_cast<WDeclarativeImage::FillMode> (mode));

    _image->applyImage(image);

    image = _view->grabWindow();

    int width  = 32 / countX;
    int height = 16 / countY;

    if (mode == WDeclarativeImage::TileVertically)
    {
        // FIXME: We divide the width by the height of the image.
        QEXPECT_FAIL("", "The vertical tiles use the width of the item", Abort);
    }

    QCOMPARE(image.pixelColor(width / 4, 16 - height + height / 4), QColor(Qt::blue));

    for (int y = 0; y < countY; y++)
    {
        for (int x = 0; x < countX; x++)
        {
            QCOMPARE(image.pixelColor(x * width + width / 4, y * height + height / 4),
                     QColor(Qt::blue));

            QCOMPARE(image.pixelColor(x * width + width * 3 / 4, y * height + height * 3 / 4),
                     QColor(Qt::red));
        }
    }
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeImage::implicitSize()
{
    WDeclarativeImage image;

    image.setFillMode(WDeclarativeImage::PreserveAspectFit);

    image.setSource(create("size.png", Qt::red, 32, 16));

    QCOMPARE(image.width (), 32.0);
    QCOMPARE(image.height(), 16.0);

    // NOTE: The other side follows the ratio of the image.
    image.setWidth(16);

    QCOMPARE(image.height(), 8.0);

    image.resetWidth();

    image.setHeight(8);

    QCOMPARE(image.width(), 16.0);
}

void TestDeclarativeImage::ratioFromFill()
{
    QCOMPARE(WDeclarativeImage::ratioFromFill(WDeclarativeImage::Stretch),
             Qt::IgnoreAspectRatio);

    QCOMPARE(WDeclarativeImage::ratioFromFill(WDeclarativeImage::PreserveAspectFit),
             Qt::KeepAspectRatio);

    QCOMPARE(WDeclarativeImage::ratioFromFill(WDeclarativeImage::PreserveAspectCrop),
             Qt::KeepAspectRatioByExpanding);
}

W_TEST(TestDeclarativeImage)

#include "TestDeclarativeImage.moc"
