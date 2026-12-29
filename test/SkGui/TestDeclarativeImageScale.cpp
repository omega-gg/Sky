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
#include <WControllerView>
#include <WDeclarativeBorderImage>
#include <WDeclarativeImage>
#include <WImageFilterColor>
#include <WPixmapCache>

// Test includes
#include <Test.h>
#include "TestItem.h"

//-------------------------------------------------------------------------------------------------
// TestDeclarativeImageScale
//-------------------------------------------------------------------------------------------------

class TestDeclarativeImageScale : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase   ();
    void cleanupTestCase();

    void init   ();
    void cleanup();

    void create_data();
    void create     ();

    void apply_data();
    void apply     ();

    void applyFill_data();
    void applyFill     ();

    void delayed_data();
    void delayed     ();

    void direct_data();
    void direct     ();

    void stopDelay_data();
    void stopDelay     ();

    void resize_data();
    void resize     ();

    void scaling_data();
    void scaling     ();

    void sourceSize_data();
    void sourceSize     ();

    void filter_data();
    void filter     ();

    void borderMargins();

private: // Functions
    void addRows();

    void createImage();

    void applyScale();

    // NOTE: The image has black and white pixels, it only gets gray with a smooth scale.
    bool isScaled();

private: // Variables
    QTemporaryDir * _dir;

    TestItem * _view;

    WDeclarativeImageBase * _image;

    QString _path;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

void TestDeclarativeImageScale::addRows()
{
    QTest::addColumn<bool>("border");

    QTest::newRow("image")  << false;
    QTest::newRow("border") << true;
}

void TestDeclarativeImageScale::createImage()
{
    QFETCH(bool, border);

    if (border) _image = new WDeclarativeBorderImageScale;
    else        _image = new WDeclarativeImageScale;

    _image->setSmooth(false);

    _view->add(_image);
}

void TestDeclarativeImageScale::applyScale()
{
    QMetaObject::invokeMethod(_image, "applyScale");
}

bool TestDeclarativeImageScale::isScaled()
{
    int value = _view->pixel(8, 8).red();

    return (value > 64 && value < 192);
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestDeclarativeImageScale::initTestCase()
{
    _dir = new QTemporaryDir;

    QImage image(64, 64, QImage::Format_RGB32);

    for (int y = 0; y < 64; y++)
    {
        for (int x = 0; x < 64; x++)
        {
            if ((x + y) % 2) image.setPixelColor(x, y, Qt::black);
            else             image.setPixelColor(x, y, Qt::white);
        }
    }

    _path = _dir->filePath("scale.png");

    image.save(_path);
}

void TestDeclarativeImageScale::cleanupTestCase()
{
    delete _dir;
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeImageScale::init()
{
    _view = new TestItem;

    _image = NULL;
}

void TestDeclarativeImageScale::cleanup()
{
    delete _image;
    delete _view;

    WPixmapCache::clearCache();
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeImageScale::create_data()
{
    addRows();
}

void TestDeclarativeImageScale::create()
{
    createImage();

    QCOMPARE(_image->property("scaling")     .toBool(), true);
    QCOMPARE(_image->property("scaleDelayed").toBool(), true);

    QCOMPARE(_image->property("scaleDelay").toInt(), wControllerView->scaleDelay());

    QSignalSpy spyScaling(_image, SIGNAL(scalingChanged     ()));
    QSignalSpy spyDelayed(_image, SIGNAL(scaleDelayedChanged()));
    QSignalSpy spyDelay  (_image, SIGNAL(scaleDelayChanged  ()));

    for (int i = 0; i < 2; i++)
    {
        _image->setProperty("scaling",      false);
        _image->setProperty("scaleDelayed", false);
        _image->setProperty("scaleDelay",   5);
    }

    QCOMPARE(_image->property("scaling")     .toBool(), false);
    QCOMPARE(_image->property("scaleDelayed").toBool(), false);
    QCOMPARE(_image->property("scaleDelay")  .toInt (), 5);

    QCOMPARE(spyScaling.count(), 1);
    QCOMPARE(spyDelayed.count(), 1);
    QCOMPARE(spyDelay  .count(), 1);
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeImageScale::apply_data()
{
    addRows();
}

void TestDeclarativeImageScale::apply()
{
    createImage();

    // NOTE: There's nothing to scale.
    applyScale();

    _image->setSource(_path);

    QCOMPARE(isScaled(), false);

    for (int i = 0; i < 2; i++) applyScale();

    QTRY_VERIFY(isScaled());

    applyScale();

    // NOTE: A new image is not scaled yet.
    _image->loadSource(_path, true);

    QCOMPARE(isScaled(), false);

    _image->setSource(QString());

    _image->setSourceDefault(_path);

    QCOMPARE(isScaled(), false);

    applyScale();

    QTRY_VERIFY(isScaled());

    WPixmapCache::registerPixmap("scale", QPixmap(_path));

    // NOTE: A pixmap is scaled right away.
    _image->setSource("image://scale");

    QCOMPARE(isScaled(), false);

    applyScale();

    QVERIFY(isScaled());

    WPixmapCache::unregisterPixmap("scale");
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeImageScale::applyFill_data()
{
    QTest::addColumn<bool>("border");
    QTest::addColumn<int> ("mode");

    QTest::newRow("fit")  << false << (int) WDeclarativeImage::PreserveAspectFit;
    QTest::newRow("crop") << false << (int) WDeclarativeImage::PreserveAspectCrop;
}

void TestDeclarativeImageScale::applyFill()
{
    QFETCH(int, mode);

    createImage();

    _image->setProperty("fillMode", mode);

    _image->setSource(_path);

    applyScale();

    QTRY_VERIFY(isScaled());

    _image->setSource(QString());

    _image->setSourceDefault(_path);

    applyScale();

    QTRY_VERIFY(isScaled());

    _image->applyImage(QImage(_path));

    // NOTE: This pixmap has no path but we can still scale it.
    WPixmapCache::registerPixmap("scale", QPixmap(_path));

    _image->setSource("image://scale");

    applyScale();

    QVERIFY(isScaled());

    WPixmapCache::unregisterPixmap("scale");
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeImageScale::delayed_data()
{
    addRows();
}

void TestDeclarativeImageScale::delayed()
{
    createImage();

    _image->setProperty("scaleDelay", 5);

    _image->setSource(_path);

    _view->setScaling(false);

    _view->grabWindow();

    QTest::qWait(30);

    // NOTE: The view doesn't want to scale.
    QCOMPARE(isScaled(), false);

    _view->setScaling(true);

    _image->update();

    QCOMPARE(isScaled(), false);

    QTRY_VERIFY(isScaled());
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeImageScale::direct_data()
{
    addRows();
}

void TestDeclarativeImageScale::direct()
{
    createImage();

    _image->setProperty("scaleDelayed", false);

    _image->setSource(_path);

    QTRY_VERIFY(isScaled());
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeImageScale::stopDelay_data()
{
    addRows();
}

void TestDeclarativeImageScale::stopDelay()
{
    createImage();

    _view->setScaling(true);

    _image->setProperty("scaleDelay", 1000);

    _image->setSource(_path);

    _view->grabWindow();

    QCoreApplication::processEvents();

    // NOTE: The timer is active so we scale right away.
    _image->setProperty("scaleDelayed", false);

    QTest::qWait(50);

    // FIXME: We clear the scalable state before we scale.
    QEXPECT_FAIL("", "The image is never scaled", Continue);

    QVERIFY(isScaled());
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeImageScale::resize_data()
{
    addRows();
}

void TestDeclarativeImageScale::resize()
{
    createImage();

    _image->setSource(_path);

    applyScale();

    QTRY_VERIFY(isScaled());

    _image->setSize(QSizeF(12, 12));

    QCOMPARE(isScaled(), false);

    applyScale();

    QTRY_VERIFY(isScaled());

    applyScale();

    // NOTE: The size changes while we scale.
    _image->setSize(QSizeF(16, 16));

    applyScale();

    _image->setSize(QSizeF(14, 14));

    QTest::qWait(30);

    QCOMPARE(isScaled(), false);
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeImageScale::scaling_data()
{
    addRows();
}

void TestDeclarativeImageScale::scaling()
{
    createImage();

    _image->setSource(_path);

    applyScale();

    QTRY_VERIFY(isScaled());

    _image->setProperty("scaling", false);

    QCOMPARE(isScaled(), false);

    applyScale();

    _image->loadSource(_path, true);

    _image->setSize(QSizeF(14, 14));

    applyScale();

    QTest::qWait(30);

    QCOMPARE(isScaled(), false);

    _image->setProperty("scaling", true);

    applyScale();

    QTRY_VERIFY(isScaled());
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeImageScale::sourceSize_data()
{
    addRows();
}

void TestDeclarativeImageScale::sourceSize()
{
    createImage();

    _image->setProperty("scaleDelayed", false);

    _image->setSourceSize(QSize(64, 64));

    _image->setSource(_path);

    applyScale();

    _view->grabWindow();

    QTest::qWait(30);

    // NOTE: We never scale when the source has a size.
    QCOMPARE(isScaled(), false);

    _image->setProperty("scaling", false);

    _image->reload();

    QCOMPARE(isScaled(), false);

    _image->setSource(QString());

    QCOMPARE(_view->pixel(8, 8), QColor(Qt::white));
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeImageScale::filter_data()
{
    addRows();
}

void TestDeclarativeImageScale::filter()
{
    createImage();

    WImageFilterColor filter;

    filter.setColor(Qt::red);

    _image->setFilter(&filter);

    _image->setProperty("scaleDelayed", false);

    _image->setSource(_path);

    // NOTE: The scaled image is filtered too.
    for (int i = 0; i < 5; i++)
    {
        QCOMPARE(_view->pixel(8, 8), QColor(Qt::red));

        QTest::qWait(10);
    }

    _image->setFilter(NULL);
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeImageScale::borderMargins()
{
    WDeclarativeBorderImageScale * border = new WDeclarativeBorderImageScale;

    _image = border;

    _view->add(border);

    // NOTE: A red image with a blue border of 16 pixels.
    QImage image(64, 64, QImage::Format_RGB32);

    image.fill(Qt::blue);

    for (int y = 16; y < 48; y++)
    {
        for (int x = 16; x < 48; x++) image.setPixelColor(x, y, Qt::red);
    }

    QString path = _dir->filePath("border.png");

    image.save(path);

    border->border()->setLeft  (16);
    border->border()->setRight (16);
    border->border()->setTop   (16);
    border->border()->setBottom(16);

    border->setSource(path);

    QCOMPARE(border->implicitWidth(), 64.0);

    applyScale();

    // NOTE: The border is scaled with the image. The software renderer needs the scaled image to
    //       get it right.
    QTRY_COMPARE(_view->pixel(5, 10), QColor(Qt::red));

    QImage shot = _view->grabWindow();

    QCOMPARE(shot.pixelColor( 1,  1), QColor(Qt::blue));
    QCOMPARE(shot.pixelColor( 2,  8), QColor(Qt::blue));
    QCOMPARE(shot.pixelColor(13,  8), QColor(Qt::blue));
    QCOMPARE(shot.pixelColor(10,  8), QColor(Qt::red));

    // NOTE: With a source size we keep the border.
    border->setSourceSize(QSize(64, 64));

    border->border()->setLeft(4);

    QCOMPARE(_view->pixel(2, 8), QColor(Qt::blue));
}

W_TEST(TestDeclarativeImageScale)

#include "TestDeclarativeImageScale.moc"
