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
#include <WDeclarativeImageSvg>

// Test includes
#include <Test.h>
#include "TestItem.h"
#include <TestServer.h>

//-------------------------------------------------------------------------------------------------
// TestDeclarativeImageSvg
//-------------------------------------------------------------------------------------------------

class TestDeclarativeImageSvg : public QObject
{
    Q_OBJECT

private slots:
    void init   ();
    void cleanup();

    void create();

    void load     ();
    void loadBad  ();
    void data     ();
    void component();

    void loadVisible();

    void http    ();
    void httpStop();

    void ratio();

    void fillMode_data();
    void fillMode     ();

    void resize    ();
    void resizeFast();

private: // Functions
    void createCache();

    QByteArray svg(const QString & color, int width = 8, int height = 8) const;

    QString create(const QString & name, const QByteArray & data);

private: // Variables
    QTemporaryDir * _dir;

    TestItem * _view;

    WDeclarativeImageSvg * _image;

    QString _red;
    QString _blue;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

void TestDeclarativeImageSvg::createCache()
{
    wControllerFile->setCache(new WCache(_dir->filePath("cache"), 1048576));
}

QByteArray TestDeclarativeImageSvg::svg(const QString & color, int width, int height) const
{
    return QString("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%1\" height=\"%2\">"
                   "<rect width=\"%1\" height=\"%2\" fill=\"%3\"/></svg>").arg(width).arg(height)
                                                                          .arg(color).toUtf8();
}

QString TestDeclarativeImageSvg::create(const QString & name, const QByteArray & data)
{
    QString path = _dir->filePath(name);

    WControllerFile::writeFile(path, data);

    return path;
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestDeclarativeImageSvg::init()
{
    _dir = new QTemporaryDir;

    _view = new TestItem;

    _image = new WDeclarativeImageSvg;

    _view->add(_image);

    _red  = create("red.svg",  svg("red"));
    _blue = create("blue.svg", svg("blue"));
}

void TestDeclarativeImageSvg::cleanup()
{
    delete _image;
    delete _view;

    wControllerFile->setCache(NULL);

    delete _dir;
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeImageSvg::create()
{
    QCOMPARE(_image->status(), WDeclarativeImageSvg::Null);

    QVERIFY(_image->isNull());

    QCOMPARE(_image->isLoading(), false);
    QCOMPARE(_image->isReady  (), false);

    QCOMPARE(_image->fillMode(), WDeclarativeImageSvg::Stretch);
    QCOMPARE(_image->loadMode(), WDeclarativeImageSvg::LoadAlways);

    QCOMPARE(_image->progress(), 0.0);

    QCOMPARE(_image->scaleDelay  (), wControllerView->scaleDelay());
    QCOMPARE(_image->scaleDelayed(), true);
    QCOMPARE(_image->scaleLater  (), true);

    QSignalSpy spyDelay(_image, SIGNAL(scaleDelayChanged()));
    QSignalSpy spyLater(_image, SIGNAL(scaleLaterChanged()));

    for (int i = 0; i < 2; i++)
    {
        _image->setScaleDelay(5);
        _image->setScaleLater(false);
    }

    QCOMPARE(_image->scaleDelay(), 5);
    QCOMPARE(_image->scaleLater(), false);

    QCOMPARE(spyDelay.count(), 1);
    QCOMPARE(spyLater.count(), 1);

    QCOMPARE(_view->pixel(8, 8), QColor(Qt::white));
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeImageSvg::load()
{
    QSignalSpy spySource(_image, SIGNAL(sourceChanged()));
    QSignalSpy spyLoaded(_image, SIGNAL(loaded       ()));

    for (int i = 0; i < 2; i++) _image->setSource(_red);

    QCOMPARE(_image->source(), _red);

    QCOMPARE(spySource.count(), 1);
    QCOMPARE(spyLoaded.count(), 1);

    QVERIFY(_image->isReady());

    QCOMPARE(_image->progress(), 1.0);

    QCOMPARE(_image->implicitWidth(), 8.0);

    QCOMPARE(_view->pixel( 1,  1), QColor(Qt::red));
    QCOMPARE(_view->pixel(14, 14), QColor(Qt::red));

    _image->setSource(WControllerFile::fileUrl(_blue));

    QCOMPARE(_view->pixel(8, 8), QColor(Qt::blue));

    create("blue.svg", svg("lime"));

    _image->reload();

    QCOMPARE(_view->pixel(8, 8), QColor(Qt::green));

    _image->setSource(QString());

    QVERIFY(_image->isNull());

    // FIXME: We don't update the item when the source is cleared.
    QEXPECT_FAIL("", "The former image is still there", Continue);

    QCOMPARE(_view->pixel(8, 8), QColor(Qt::white));

    _image->reload();

    QVERIFY(_image->isNull());
}

void TestDeclarativeImageSvg::loadBad()
{
    _image->setSource(_red);

    _image->setSource(_dir->filePath("none.svg"));

    QCOMPARE(_image->status(), WDeclarativeImageSvg::Error);

    QCOMPARE(_image->progress(), 0.0);
}

void TestDeclarativeImageSvg::data()
{
    _image->setSource("image://data:image/svg+xml;base64," + svg("red").toBase64());

    QVERIFY(_image->isReady());

    QCOMPARE(_view->pixel(8, 8), QColor(Qt::red));

    _image->setSource("image://data:image/svg+xml;base64,");

    QCOMPARE(_image->status(), WDeclarativeImageSvg::Error);
}

void TestDeclarativeImageSvg::component()
{
    static_cast<QQmlParserStatus *> (_image)->classBegin();

    _image->setSource(_red);

    _image->reload();

    QVERIFY(_image->isNull());

    _image->componentComplete();

    QVERIFY(_image->isReady());
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeImageSvg::loadVisible()
{
    QSignalSpy spy(_image, SIGNAL(loadModeChanged()));

    for (int i = 0; i < 2; i++) _image->setLoadMode(WDeclarativeImageSvg::LoadVisible);

    QCOMPARE(spy.count(), 1);

    _image->setVisible(false);

    _image->setSource(_red);

    QVERIFY(_image->isNull());

    _image->setVisible(true);

    QVERIFY(_image->isReady());

    _image->setVisible(false);

    _image->setSource(_blue);

    _image->reload();

    _image->setLoadMode(WDeclarativeImageSvg::LoadAlways);

    _image->setVisible(true);

    QCOMPARE(_view->pixel(8, 8), QColor(Qt::blue));
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeImageSvg::http()
{
    createCache();

    TestServer server;

    server.add("/a.svg", svg("red"));

    _image->setSource(server.url("/a.svg"));

    QVERIFY(_image->isLoading());

    QTRY_COMPARE(server.requests.count(), 1);

    QTest::qWait(50);

    // FIXME: The onLoaded and onProgress slots are not declared in the header.
    QEXPECT_FAIL("", "The image is never loaded", Continue);

    QVERIFY(_image->isReady());

    // NOTE: It works once the file is in the cache.
    QTRY_VERIFY((_image->reload(), _image->isReady()));

    QCOMPARE(_view->pixel(8, 8), QColor(Qt::red));
}

void TestDeclarativeImageSvg::httpStop()
{
    createCache();

    TestServer server;

    // NOTE: The source changes while it's loading.
    _image->setSource(server.url("/a.svg"));
    _image->setSource(server.url("/b.svg"));

    QVERIFY(_image->isLoading());

    _image->setSource(QString());

    QVERIFY(_image->isNull());

    // FIXME: We don't clear the file when a data image replaces a source that is loading. The next
    //        source crashes, so we don't test it.
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeImageSvg::ratio()
{
    _image->setSource(_red);

    QSignalSpy spy(_image, SIGNAL(loaded()));

    // NOTE: We load again when the ratio of the view changes.
    emit _view->ratioPixelChanged();

    QCOMPARE(spy.count(), 1);
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeImageSvg::fillMode_data()
{
    QTest::addColumn<int>("mode");
    QTest::addColumn<QColor>("top");
    QTest::addColumn<QColor>("left");

    // NOTE: The image is two times wider than high, with a blue band on the left.
    QTest::newRow("stretch") << (int) WDeclarativeImageSvg::Stretch
                             << QColor(Qt::red) << QColor(Qt::blue);

    QTest::newRow("fit") << (int) WDeclarativeImageSvg::PreserveAspectFit
                         << QColor(Qt::white) << QColor(Qt::blue);

    QTest::newRow("crop") << (int) WDeclarativeImageSvg::PreserveAspectCrop
                          << QColor(Qt::red) << QColor(Qt::red);
}

void TestDeclarativeImageSvg::fillMode()
{
    QFETCH(int, mode);
    QFETCH(QColor, top);
    QFETCH(QColor, left);

    WDeclarativeImageSvg::FillMode fillMode
        = static_cast<WDeclarativeImageSvg::FillMode> (mode);

    QSignalSpy spy(_image, SIGNAL(fillModeChanged()));

    for (int i = 0; i < 2; i++) _image->setFillMode(fillMode);

    QCOMPARE(_image->fillMode(), fillMode);

    if (mode) QCOMPARE(spy.count(), 1);

    QString path = create("fill.svg", "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"16\" "
                                      "height=\"8\"><rect width=\"16\" height=\"8\" "
                                      "fill=\"red\"/><rect width=\"4\" height=\"8\" "
                                      "fill=\"blue\"/></svg>");

    _image->setSource(path);

    QImage image = _view->grabWindow();

    QCOMPARE(image.pixelColor(12, 1), top);
    QCOMPARE(image.pixelColor( 1, 8), left);
    QCOMPARE(image.pixelColor(12, 8), QColor(Qt::red));

    _image->setScaleDelayed(false);

    // NOTE: The image is rendered again for the new size.
    _view->resize(32, 32);

    _image->setSize(QSizeF(32, 32));

    image = _view->grabWindow();

    QCOMPARE(image.pixelColor(24,  2), top);
    QCOMPARE(image.pixelColor( 2, 16), left);
    QCOMPARE(image.pixelColor(24, 16), QColor(Qt::red));
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeImageSvg::resize()
{
    _image->setSource(_red);

    _image->setScaleDelay(5);

    _view->grabWindow();

    _image->setSize(QSizeF(8, 8));

    QImage image = _view->grabWindow();

    QCOMPARE(image.pixelColor( 4,  4), QColor(Qt::red));
    QCOMPARE(image.pixelColor(12, 12), QColor(Qt::white));

    QTest::qWait(30);

    QCOMPARE(_view->grabWindow(), image);

    // NOTE: An empty item has no pixmap.
    _image->setSize(QSizeF());

    QTest::qWait(30);

    QCOMPARE(_view->pixel(4, 4), QColor(Qt::white));
}

void TestDeclarativeImageSvg::resizeFast()
{
    _image->setSource(_red);

    _image->setScaleDelay(1000);

    _view->grabWindow();

    _image->setSize(QSizeF(8, 8));

    QSignalSpy spy(_image, SIGNAL(scaleDelayedChanged()));

    // NOTE: The timer is active so we scale right away.
    for (int i = 0; i < 2; i++) _image->setScaleDelayed(false);

    QCOMPARE(_image->scaleDelayed(), false);

    QCOMPARE(spy.count(), 1);

    QImage image = _view->grabWindow();

    QCOMPARE(image.pixelColor( 4,  4), QColor(Qt::red));
    QCOMPARE(image.pixelColor(12, 12), QColor(Qt::white));
}

W_TEST(TestDeclarativeImageSvg)

#include "TestDeclarativeImageSvg.moc"
