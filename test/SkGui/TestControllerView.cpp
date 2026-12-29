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
#include <QScreen>

// Sk includes
#include <WControllerView>

// Test includes
#include <Test.h>
#include "TestItem.h"

//-------------------------------------------------------------------------------------------------
// TestControllerView
//-------------------------------------------------------------------------------------------------

// NOTE: The offscreen platform has a single screen of 800x800.
class TestControllerView : public QObject
{
    Q_OBJECT

private slots:
    void init();

    void screen     ();
    void screenRatio();

    void imageSize();
    void imageData();

    void desaturate();

    void benchDesaturate();

    void takeItemShot      ();
    void takeItemShotEmpty ();
    void saveItemShot      ();

    void compressShot ();
    void compressShots();

    void startWriteImage      ();
    void startWriteImagePath  ();
    void startWriteImageFailed();
    void startWriteImageEmpty ();

    void properties();

private: // Functions
    QString write(const QString & name, const QColor & color);

private: // Variables
    QTemporaryDir _dir;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

QString TestControllerView::write(const QString & name, const QColor & color)
{
    QImage image(8, 4, QImage::Format_ARGB32);

    image.fill(color);

    QString fileName = _dir.filePath(name);

    image.save(fileName);

    return fileName;
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestControllerView::init()
{
    QVERIFY(_dir.isValid());
}

//-------------------------------------------------------------------------------------------------

void TestControllerView::screen()
{
    QRect rect(0, 0, 800, 800);

    QPoint inside ( 10, 10);
    QPoint outside(-10, 10);

    QCOMPARE(WControllerView::screenCount(), 1);

    QCOMPARE(WControllerView::screenNumber(inside),   0);
    QCOMPARE(WControllerView::screenNumber(outside), -1);

    QCOMPARE(WControllerView::availableGeometry(), rect);
    QCOMPARE(WControllerView::screenGeometry   (), rect);

    QCOMPARE(WControllerView::availableGeometry(inside), rect);
    QCOMPARE(WControllerView::screenGeometry   (inside), rect);

    QCOMPARE(WControllerView::availableGeometry(outside), QRect());
    QCOMPARE(WControllerView::screenGeometry   (outside), QRect());

    foreach (int index, QList<int>() << -1 << 1)
    {
        QCOMPARE(WControllerView::availableGeometry(index), QRect());
        QCOMPARE(WControllerView::screenGeometry   (index), QRect());
    }
}

void TestControllerView::screenRatio()
{
    QScreen * screen = QGuiApplication::primaryScreen();

    QVERIFY(WControllerView::screenRatio(screen) > 0.0);

    QCOMPARE(WControllerView::screenRatioPixel(screen), 1.0);
}

//-------------------------------------------------------------------------------------------------

void TestControllerView::imageSize()
{
    QCOMPARE(WControllerView::imageSize(write("size.png", Qt::red)), QSize(8, 4));

    QVERIFY(WControllerView::imageSize(_dir.filePath("none.png")).isEmpty());
}

void TestControllerView::imageData()
{
    QImage image(8, 4, QImage::Format_ARGB32);

    image.fill(Qt::red);

    QByteArray data = WControllerView::imageData(image, "png");

    QVERIFY(data.startsWith("\x89PNG"));

    QCOMPARE(QImage::fromData(data), image);

    QVERIFY(WControllerView::imageData(QImage(), "png").isEmpty());
}

//-------------------------------------------------------------------------------------------------

void TestControllerView::desaturate()
{
    QImage image(8, 4, QImage::Format_ARGB32);

    image.fill(QColor(30, 60, 90, 128));

    image.setPixelColor(7, 3, Qt::white);

    QImage result = WControllerView::desaturate(image);

    QCOMPARE(result.size(), image.size());

    QCOMPARE(result.pixelColor(0, 0), QColor(60, 60, 60, 128));
    QCOMPARE(result.pixelColor(7, 3), QColor(Qt::white));

    QVERIFY(WControllerView::desaturate(QImage()).isNull());
}

void TestControllerView::benchDesaturate()
{
    QImage image(64, 64, QImage::Format_RGB32);

    image.fill(Qt::red);

    QBENCHMARK
    {
        WControllerView::desaturate(image);
    }
}

//-------------------------------------------------------------------------------------------------

void TestControllerView::takeItemShot()
{
    TestItem view;

    QQuickItem item;

    view.add(&item, 8, 4);

    view.setFadeEnabled(false);

    view.show();

    QImage image = WControllerView::takeItemShot(&item).toImage();

    QCOMPARE(image.size(), QSize(8, 4));

    QCOMPARE(image.pixelColor(2, 2).alpha(), 0);
}

void TestControllerView::takeItemShotEmpty()
{
    QQuickItem item;

    QVERIFY(WControllerView::takeItemShot(&item).isNull());

    // NOTE: This item is not in a view.
    item.setSize(QSizeF(8, 4));

    QTest::ignoreMessage(QtWarningMsg, QRegularExpression("grabToImage"));

    QImage image = WControllerView::takeItemShot(&item, Qt::red).toImage();

    QCOMPARE(image.pixelColor(2, 2), QColor(Qt::red));
}

void TestControllerView::saveItemShot()
{
    TestItem view;

    QQuickItem item;

    view.add(&item, 8, 4);

    view.setFadeEnabled(false);

    view.show();

    QString fileName = _dir.filePath("item.png");

    QVERIFY(WControllerView::saveItemShot(fileName, &item, "png", -1, Qt::red));

    QCOMPARE(QImage(fileName).pixelColor(2, 2), QColor(Qt::red));

    QVERIFY(WControllerView::saveItemShot(_dir.filePath("none/item.png"), &item) == false);
}

//-------------------------------------------------------------------------------------------------

void TestControllerView::compressShot()
{
    QString fileName = write("compress.PNG", Qt::red);

    QVERIFY(WControllerView::compressShot(fileName));

    QCOMPARE(QImage(fileName).pixelColor(2, 2), QColor(Qt::red));

    // NOTE: We only compress a PNG.
    QVERIFY(WControllerView::compressShot(write("compress.bmp", Qt::red)) == false);

    QVERIFY(WControllerView::compressShot(_dir.filePath("none.png")) == false);
}

void TestControllerView::compressShots()
{
    QVERIFY(QDir(_dir.path()).mkdir("compress"));

    QString fileNameA = write("compress/a.png", Qt::red);
    QString fileNameB = write("compress/b.bmp", Qt::blue);

    QVERIFY(WControllerView::compressShots(_dir.filePath("compress")));

    QCOMPARE(QImage(fileNameA).pixelColor(2, 2), QColor(Qt::red));
    QCOMPARE(QImage(fileNameB).pixelColor(2, 2), QColor(Qt::blue));

    QVERIFY(WControllerView::compressShots(_dir.filePath("none")) == false);
}

//-------------------------------------------------------------------------------------------------

void TestControllerView::startWriteImage()
{
    QImage image(8, 4, QImage::Format_ARGB32);

    image.fill(Qt::red);

    QString fileName = _dir.filePath("write.png");

    WControllerFileReply * reply = wControllerView->startWriteImage(fileName, image);

    QVERIFY(reply);

    QSignalSpy spy(reply, SIGNAL(complete(bool)));

    QTRY_COMPARE(spy.count(), 1);

    QCOMPARE(QImage(fileName).pixelColor(2, 2), QColor(Qt::red));
}

void TestControllerView::startWriteImagePath()
{
    QString path = write("source.png", Qt::red);

    QString fileName = _dir.filePath("copy.bmp");

    WControllerFileReply * reply = wControllerView->startWriteImage(fileName, path, "bmp");

    QVERIFY(reply);

    QSignalSpy spy(reply, SIGNAL(complete(bool)));

    QTRY_COMPARE(spy.count(), 1);

    QCOMPARE(QImage(fileName).pixelColor(2, 2), QColor(Qt::red));
}

void TestControllerView::startWriteImageFailed()
{
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression("Failed to save image"));
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression("Failed to save image"));

    QString fileName = _dir.filePath("failed.png");

    WControllerFileReply * replyA = wControllerView->startWriteImage(fileName, QImage());

    WControllerFileReply * replyB
        = wControllerView->startWriteImage(fileName, _dir.filePath("none.png"));

    QSignalSpy spyA(replyA, SIGNAL(complete(bool)));
    QSignalSpy spyB(replyB, SIGNAL(complete(bool)));

    QTRY_COMPARE(spyA.count(), 1);
    QTRY_COMPARE(spyB.count(), 1);

    QVERIFY(QFile::exists(fileName) == false);
}

void TestControllerView::startWriteImageEmpty()
{
    QVERIFY(wControllerView->startWriteImages(QStringList(), QStringList   ()) == NULL);
    QVERIFY(wControllerView->startWriteImages(QStringList(), QList<QImage> ()) == NULL);

    // NOTE: We need as many images as names.
    QVERIFY(wControllerView->startWriteImages(QStringList("a.png"), QStringList  ()) == NULL);
    QVERIFY(wControllerView->startWriteImages(QStringList("a.png"), QList<QImage>()) == NULL);
}

//-------------------------------------------------------------------------------------------------

void TestControllerView::properties()
{
    QVERIFY(wControllerView->opengl());

    bool fade = wControllerView->fade();

    int fadeIn  = wControllerView->fadeIn ();
    int fadeOut = wControllerView->fadeOut();

    WControllerView::LoadMode loadMode = wControllerView->loadMode();

    int scaleDelay  = wControllerView->scaleDelay ();
    int filterDelay = wControllerView->filterDelay();

    QCOMPARE(loadMode, WControllerView::LoadAlways);

    QSignalSpy spyFade   (wControllerView, SIGNAL(fadeChanged       ()));
    QSignalSpy spyFadeIn (wControllerView, SIGNAL(fadeInChanged     ()));
    QSignalSpy spyFadeOut(wControllerView, SIGNAL(fadeOutChanged    ()));
    QSignalSpy spyMode   (wControllerView, SIGNAL(loadModeChanged   ()));
    QSignalSpy spyScale  (wControllerView, SIGNAL(scaleDelayChanged ()));
    QSignalSpy spyFilter (wControllerView, SIGNAL(filterDelayChanged()));

    for (int i = 0; i < 2; i++)
    {
        wControllerView->setFade       (!fade);
        wControllerView->setFadeIn     (1);
        wControllerView->setFadeOut    (2);
        wControllerView->setLoadMode   (WControllerView::LoadVisible);
        wControllerView->setScaleDelay (3);
        wControllerView->setFilterDelay(4);
    }

    bool result = (wControllerView->fade       () == !fade
                   &&
                   wControllerView->fadeIn     () == 1
                   &&
                   wControllerView->fadeOut    () == 2
                   &&
                   wControllerView->loadMode   () == WControllerView::LoadVisible
                   &&
                   wControllerView->scaleDelay () == 3
                   &&
                   wControllerView->filterDelay() == 4);

    wControllerView->setFade       (fade);
    wControllerView->setFadeIn     (fadeIn);
    wControllerView->setFadeOut    (fadeOut);
    wControllerView->setLoadMode   (loadMode);
    wControllerView->setScaleDelay (scaleDelay);
    wControllerView->setFilterDelay(filterDelay);

    QVERIFY(result);

    QCOMPARE(spyFade   .count(), 2);
    QCOMPARE(spyFadeIn .count(), 2);
    QCOMPARE(spyFadeOut.count(), 2);
    QCOMPARE(spyMode   .count(), 2);
    QCOMPARE(spyScale  .count(), 2);
    QCOMPARE(spyFilter .count(), 2);
}

W_TEST(TestControllerView)

#include "TestControllerView.moc"
