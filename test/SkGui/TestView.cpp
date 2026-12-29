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
#include <QMetaProperty>
#include <QScreen>

// Sk includes
#include <WControllerView>
#include <WControllerApplication>
#include <WDeclarativeMouseArea>

// Test includes
#include <Test.h>
#include "TestItem.h"

//-------------------------------------------------------------------------------------------------
// TestView
//-------------------------------------------------------------------------------------------------

// NOTE: The offscreen platform has a single screen of 800x800.
class TestView : public QObject
{
    Q_OBJECT

private slots:
    void init   ();
    void cleanup();

    void create();

    void property_data();
    void property     ();

    void flags();

    void item       ();
    void itemReplace();

    void minimumSize();
    void maximumSize();

    void defaultGeometry_data();
    void defaultGeometry     ();

    void checkPosition_data();
    void checkPosition     ();

    void center      ();
    void screen      ();
    void screenChange();

    void resizeSignal();

    void orientation_data();
    void orientation     ();

    void maximized ();
    void fullScreen();
    void minimized ();
    void modes     ();

    void minimizedMaximized();

    void fade        ();
    void fadeDisabled();

    void close     ();
    void closeEvent();

    void idle();

    void takeShot       ();
    void takeShotDefault();
    void saveShot       ();
    void writeShot      ();
    void takeItemShot   ();
    void compressShot   ();

    void registerCursor   ();
    void registerCursorUrl();
    void cursorVisible    ();

#ifdef QT_6
    void graphicsApi();
#endif
};

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestView::init()
{
    // NOTE: The tests have to continue after the last view.
    QGuiApplication::setQuitOnLastWindowClosed(false);

    wControllerView->setFade(false);
}

void TestView::cleanup()
{
    QGuiApplication::setQuitOnLastWindowClosed(true);

    wControllerView->setFade(true);
}

//-------------------------------------------------------------------------------------------------

void TestView::create()
{
    WView view;

    QVERIFY(view.item() == NULL);

    QCOMPARE(view.itemWidth (), 0.0);
    QCOMPARE(view.itemHeight(), 0.0);

    QCOMPARE(view.originX(), 0.0);
    QCOMPARE(view.originY(), 0.0);

    QCOMPARE(view.geometry(), view.geometryNormal());

    QCOMPARE(view.ratio     (), WControllerView::screenRatio     (view.screen()));
    QCOMPARE(view.ratioPixel(), WControllerView::screenRatioPixel(view.screen()));

    QCOMPARE(view.minimumWidth (), static_cast<int> (320 * view.ratio()));
    QCOMPARE(view.minimumHeight(), static_cast<int> (200 * view.ratio()));

    QCOMPARE(view.maximumWidth (), -1);
    QCOMPARE(view.maximumHeight(), -1);

    QCOMPARE(view.zoom(), 1.0);

    QCOMPARE(view.orientation(), 0);

    QVERIFY(view.isActive  () == false);
    QVERIFY(view.isEntered () == false);
    QVERIFY(view.isPressed () == false);
    QVERIFY(view.isDragging() == false);
    QVERIFY(view.isDragged () == false);
    QVERIFY(view.isResizing() == false);
    QVERIFY(view.isTouching() == false);

    QCOMPARE(view.opengl(), wControllerView->opengl());

    QCOMPARE(view.mouseCursor(), Qt::ArrowCursor);
}

//-------------------------------------------------------------------------------------------------

void TestView::property_data()
{
    QTest::addColumn<QByteArray>("name");
    QTest::addColumn<QVariant>  ("value");

    QTest::newRow("x")      << QByteArray("x")      << QVariant(10);
    QTest::newRow("y")      << QByteArray("y")      << QVariant(10);
    QTest::newRow("width")  << QByteArray("width")  << QVariant(32);
    QTest::newRow("height") << QByteArray("height") << QVariant(32);

    QTest::newRow("minimumWidth")  << QByteArray("minimumWidth")  << QVariant(8);
    QTest::newRow("minimumHeight") << QByteArray("minimumHeight") << QVariant(8);
    QTest::newRow("maximumWidth")  << QByteArray("maximumWidth")  << QVariant(64);
    QTest::newRow("maximumHeight") << QByteArray("maximumHeight") << QVariant(64);

    QTest::newRow("locked")       << QByteArray("locked")       << QVariant(true);
    QTest::newRow("scaling")      << QByteArray("scaling")      << QVariant(false);
    QTest::newRow("antialias")    << QByteArray("antialias")    << QVariant(true);
    QTest::newRow("vsync")        << QByteArray("vsync")        << QVariant(false);
    QTest::newRow("hoverEnabled") << QByteArray("hoverEnabled") << QVariant(false);
    QTest::newRow("fadeEnabled")  << QByteArray("fadeEnabled")  << QVariant(true);

    QTest::newRow("idleCheck") << QByteArray("idleCheck") << QVariant(true);
    QTest::newRow("idle")      << QByteArray("idle")      << QVariant(true);
    QTest::newRow("idleDelay") << QByteArray("idleDelay") << QVariant(100);
}

void TestView::property()
{
    QFETCH(QByteArray, name);
    QFETCH(QVariant,   value);

    TestItem view;

    view.setPosition(0, 0);

    const QMetaObject * meta = view.metaObject();

    QMetaProperty property = meta->property(meta->indexOfProperty(name));

    QVariant former = property.read(&view);

    QVERIFY(former != value);

    QSignalSpy spy(&view, property.notifySignal());

    for (int i = 0; i < 2; i++)
    {
        QVERIFY(property.write(&view, value));
    }

    QCOMPARE(property.read(&view), value);

    QCOMPARE(spy.count(), 1);

    QVERIFY(property.write(&view, former));

    QCOMPARE(property.read(&view), former);

    QCOMPARE(spy.count(), 2);
}

void TestView::flags()
{
    WView view(static_cast<QWindow *> (NULL), Qt::FramelessWindowHint);

    QCOMPARE(view.flags(), Qt::WindowFlags(Qt::FramelessWindowHint));

    QSignalSpy spy(&view, SIGNAL(flagsChanged()));

    for (int i = 0; i < 2; i++)
    {
        view.setFlags(Qt::Tool);
    }

    QCOMPARE(view.flags(), Qt::WindowFlags(Qt::Tool));

    QCOMPARE(spy.count(), 1);

#ifndef Q_OS_WIN
    // NOTE: The view is on top while it's locked.
    view.setLocked(true);

    QVERIFY(view.QWindow::flags() & Qt::WindowStaysOnTopHint);

    QCOMPARE(view.flags(), Qt::WindowFlags(Qt::Tool));

    view.setLocked(false);

    QCOMPARE(view.QWindow::flags(), Qt::WindowFlags(Qt::Tool));
#endif
}

//-------------------------------------------------------------------------------------------------

void TestView::item()
{
    QQuickItem * item = new QQuickItem;

    WView view(item);

    QVERIFY(view.item() == item);

    QVERIFY(item->parentItem() == view.contentItem());

    QSignalSpy width (&view, SIGNAL(itemWidthChanged ()));
    QSignalSpy height(&view, SIGNAL(itemHeightChanged()));
    QSignalSpy x     (&view, SIGNAL(originXChanged   ()));
    QSignalSpy y     (&view, SIGNAL(originYChanged   ()));

    view.setZoom(0.5);

    QCOMPARE(view.zoom(), 0.5);

    QCOMPARE(view.itemWidth (), view.width () * 0.5);
    QCOMPARE(view.itemHeight(), view.height() * 0.5);

    QCOMPARE(width .count(), 1);
    QCOMPARE(height.count(), 1);

    view.show();

    view.resize(500, 400);

    QTRY_COMPARE(item->size(), QSizeF(250, 200));

    view.originTo(10, 20);

    QCOMPARE(item->position(), QPointF(-10, -20));

    QCOMPARE(view.originX(), 10.0);
    QCOMPARE(view.originY(), 20.0);

    QCOMPARE(x.count(), 1);
    QCOMPARE(y.count(), 1);

    view.setOriginX(30);
    view.setOriginY(40);

    QCOMPARE(item->position(), QPointF(-30, -40));

    delete item;
}

void TestView::itemReplace()
{
    WView view;

    QSignalSpy spy(&view, SIGNAL(itemChanged()));

    QQuickItem * item = new QQuickItem;

    view.setItem(item);

    QVERIFY(view.item() == item);

    QCOMPARE(view.itemWidth(), static_cast<qreal> (view.width()));

    QCOMPARE(spy.count(), 1);

    // FIXME: Setting another item deletes the former one but we keep its pointer. We can't call
    //        setItem twice without a crash.
    delete item;
}

//-------------------------------------------------------------------------------------------------

void TestView::minimumSize()
{
    WView view;

    QSignalSpy width (&view, SIGNAL(minimumWidthChanged ()));
    QSignalSpy height(&view, SIGNAL(minimumHeightChanged()));

    view.setMinimumSize(100, view.minimumHeight());

    QCOMPARE(width .count(), 1);
    QCOMPARE(height.count(), 0);

    view.setMinimumSize(100, 50);

    QCOMPARE(width .count(), 1);
    QCOMPARE(height.count(), 1);

    QCOMPARE(view.QWindow::minimumSize(), QSize(100, 50));
}

void TestView::maximumSize()
{
    WView view;

    QSize size = view.QWindow::maximumSize();

    QSignalSpy width (&view, SIGNAL(maximumWidthChanged ()));
    QSignalSpy height(&view, SIGNAL(maximumHeightChanged()));

    // NOTE: '-1' means no maximum.
    view.setMaximumSize(600, -1);

    QCOMPARE(view.QWindow::maximumSize(), QSize(600, size.height()));

    view.setMaximumSize(-1, 500);

    QCOMPARE(view.QWindow::maximumSize(), QSize(size.width(), 500));

    QCOMPARE(width .count(), 2);
    QCOMPARE(height.count(), 1);

    view.setMaximumSize(600, 500);

    // FIXME: We only apply the maximum when one of them is '-1'.
    QEXPECT_FAIL("", "The maximum is not applied", Continue);

    QCOMPARE(view.QWindow::maximumSize(), QSize(600, 500));

    view.setMaximumSize(-1, -1);

    QCOMPARE(view.QWindow::maximumSize(), size);

    QCOMPARE(view.maximumWidth (), -1);
    QCOMPARE(view.maximumHeight(), -1);
}

//-------------------------------------------------------------------------------------------------

void TestView::defaultGeometry_data()
{
    QTest::addColumn<int>  ("width");
    QTest::addColumn<int>  ("height");
    QTest::addColumn<QRect>("geometry");

    QTest::newRow("margins") <<  -1 <<  -1 << QRect(100, 100, 600, 600);
    QTest::newRow("size")    << 400 << 300 << QRect(200, 250, 400, 300);
    QTest::newRow("width")   << 400 <<  -1 << QRect(200, 100, 400, 600);
    QTest::newRow("height")  <<  -1 << 300 << QRect(100, 250, 600, 300);
    QTest::newRow("screen")  << 800 << 800 << QRect(  0,   0, 800, 800);
    QTest::newRow("big")     << 900 << 300 << QRect(100, 100, 600, 600);
}

void TestView::defaultGeometry()
{
    QFETCH(int,   width);
    QFETCH(int,   height);
    QFETCH(QRect, geometry);

    int defaultWidth  = sk->defaultWidth ();
    int defaultHeight = sk->defaultHeight();

    sk->setDefaultWidth (width);
    sk->setDefaultHeight(height);

    WView view;

    view.setDefaultGeometry();

    QRect geometryA = view.geometry          ();
    QRect geometryB = view.getDefaultGeometry();

    sk->setDefaultWidth (defaultWidth);
    sk->setDefaultHeight(defaultHeight);

    QCOMPARE(geometryA, geometry);
    QCOMPARE(geometryB, geometry);
}

//-------------------------------------------------------------------------------------------------

void TestView::checkPosition_data()
{
    QTest::addColumn<QRect> ("geometry");
    QTest::addColumn<QPoint>("position");

    QTest::newRow("inside") << QRect(  50,  60,  100,  100) << QPoint( 50,  60);
    QTest::newRow("before") << QRect( -10, -10,  100,  100) << QPoint(  0,   0);
    QTest::newRow("after")  << QRect( 750, 760,  100,  100) << QPoint(700, 700);
    QTest::newRow("big")    << QRect(  50,  60, 1000, 1000) << QPoint(  0,   0);
}

void TestView::checkPosition()
{
    QFETCH(QRect,  geometry);
    QFETCH(QPoint, position);

    TestItem view;

    view.setGeometry(geometry);

    view.checkPosition();

    QCOMPARE(view.position(), position);

    QCOMPARE(view.size(), geometry.size());
}

void TestView::center()
{
    TestItem view(100, 200);

    view.setPosition(0, 0);

    QCOMPARE(view.centerX(), 350);
    QCOMPARE(view.centerY(), 300);

    view.centerWindow();

    QCOMPARE(view.position(), QPoint(350, 300));

    QSignalSpy spy(&view, SIGNAL(geometryNormalChanged()));

    for (int i = 0; i < 2; i++)
    {
        view.saveGeometry();
    }

    QCOMPARE(view.geometryNormal(), QRect(350, 300, 100, 200));

    QCOMPARE(spy.count(), 1);
}

void TestView::screen()
{
    TestItem view(100, 100);

    view.setPosition(0, 0);

    QCOMPARE(view.screenCount (), 1);
    QCOMPARE(view.screenNumber(), 0);

    QCOMPARE(view.availableGeometry(), QRect(0, 0, 800, 800));
    QCOMPARE(view.screenGeometry   (), QRect(0, 0, 800, 800));

    view.setPosition(2000, 2000);

    QCOMPARE(view.screenNumber(), -1);

    // NOTE: This screen doesn't exist.
    view.moveToScreen(1);

    QCOMPARE(view.position(), QPoint(2000, 2000));

    view.setMaximized(true);

    view.moveToScreen(0);

    QCOMPARE(view.screenNumber(), 0);

    QVERIFY(view.isMaximized());
}

void TestView::screenChange()
{
    TestItem view(100, 100);

    view.setPosition(750, 0);

    QSignalSpy spy(&view, SIGNAL(availableGeometryChanged()));

    // NOTE: The view goes back inside the screen.
    emit view.QWindow::screen()->availableGeometryChanged(QRect());

    QCOMPARE(spy.count(), 1);

    QCOMPARE(view.position(), QPoint(700, 0));

    view.setMaximized(true);

    emit view.QWindow::screen()->availableGeometryChanged(QRect());

    QCOMPARE(view.geometryNormal(), view.getDefaultGeometry());

    // NOTE: The normal geometry changes and the view stays maximized.
    view.saveGeometry();

    view.setDefaultGeometry();

    QCOMPARE(view.geometryNormal(), view.getDefaultGeometry());

    QVERIFY(view.isMaximized());
}

// NOTE: The user resizes the window.
void TestView::resizeSignal()
{
    TestItem view(100, 100);

    view.setPosition(0, 0);

    view.show();

    QSignalSpy width(&view, SIGNAL(widthChanged()));
    QSignalSpy x    (&view, SIGNAL(xChanged    ()));

    view.setGeometry(10, 0, 200, 100);

    QCoreApplication::processEvents();

    // FIXME: These are only sent by setX and setWidth.
    QEXPECT_FAIL("", "The size changes without a signal", Continue);

    QCOMPARE(width.count(), 1);

    QEXPECT_FAIL("", "The position changes without a signal", Continue);

    QCOMPARE(x.count(), 1);
}

//-------------------------------------------------------------------------------------------------

void TestView::orientation_data()
{
    QTest::addColumn<int>("screen");
    QTest::addColumn<int>("orientation");
    QTest::addColumn<int>("count");

    QTest::newRow("portrait")  << int(Qt::PortraitOrientation)          <<   0 << 0;
    QTest::newRow("landscape") << int(Qt::LandscapeOrientation)         <<  90 << 1;
    QTest::newRow("portraitB") << int(Qt::InvertedPortraitOrientation)  << 180 << 1;
    QTest::newRow("landscapeB")<< int(Qt::InvertedLandscapeOrientation) << 270 << 1;
}

void TestView::orientation()
{
    QFETCH(int, screen);
    QFETCH(int, orientation);
    QFETCH(int, count);

    WView view;

    QSignalSpy spy(&view, SIGNAL(orientationChanged()));

    for (int i = 0; i < 2; i++)
    {
        emit view.QWindow::screen()->orientationChanged(static_cast<Qt::ScreenOrientation>
                                                        (screen));
    }

    QCOMPARE(view.orientation(), orientation);

    QCOMPARE(spy.count(), count);
}

//-------------------------------------------------------------------------------------------------

void TestView::maximized()
{
    TestItem view(400, 300);

    view.setPosition(0, 0);

    QSignalSpy spy(&view, SIGNAL(maximizedChanged()));

    for (int i = 0; i < 2; i++)
    {
        view.setMaximized(true);
    }

    QVERIFY(view.isMaximized());

    QCOMPARE(view.visibility(), QWindow::Maximized);

    // NOTE: We can't move or resize the view while it's maximized.
    QRect geometry = view.geometry();

    view.setX     (10);
    view.setY     (10);
    view.setWidth (10);
    view.setHeight(10);

    QCOMPARE(view.geometry(), geometry);

    for (int i = 0; i < 2; i++)
    {
        view.setMaximized(false);
    }

    QVERIFY(view.isMaximized() == false);

    QCOMPARE(view.visibility(), QWindow::Windowed);

    QCOMPARE(spy.count(), 2);
}

void TestView::fullScreen()
{
    TestItem view(400, 300);

    view.setPosition(0, 0);

    view.setMaximized(true);

    QSignalSpy spy(&view, SIGNAL(fullScreenChanged()));

    for (int i = 0; i < 2; i++)
    {
        view.setFullScreen(true);
    }

    QVERIFY(view.isFullScreen());

    QCOMPARE(view.visibility(), QWindow::FullScreen);

    // NOTE: The view was maximized before.
    view.setFullScreen(false);

    QVERIFY(view.isMaximized());

    QCOMPARE(view.visibility(), QWindow::Maximized);

    view.setMaximized(false);

    view.setFullScreen(true);
    view.setFullScreen(false);

    QCOMPARE(view.visibility(), QWindow::Windowed);

    QCOMPARE(spy.count(), 4);
}

void TestView::minimized()
{
    TestItem view(400, 300);

    view.show();

    QSignalSpy spy(&view, SIGNAL(minimizedChanged()));

    for (int i = 0; i < 2; i++)
    {
        view.setMinimized(true);
    }

    QVERIFY(view.isMinimized());

    QCOMPARE(view.visibility(), QWindow::Minimized);

    // NOTE: This restores the view.
    view.activate();

    QVERIFY(view.isMinimized() == false);

    QCOMPARE(view.visibility(), QWindow::Windowed);

    QCOMPARE(spy.count(), 2);

    // NOTE: A locked view stays where it is.
    view.setLocked(true);

    view.raise();
}

// NOTE: The view starts with the default mode of the application.
void TestView::modes()
{
    WControllerApplication::Mode mode = sk->defaultMode();

    QList<WControllerApplication::Mode> modes;

    modes << WControllerApplication::Normal     << WControllerApplication::Maximized
          << WControllerApplication::FullScreen << WControllerApplication::FullScreenMaximized;

    QStringList list;

    foreach (WControllerApplication::Mode mode, modes)
    {
        sk->setDefaultMode(mode);

        WView view;

        list.append(QString("%1%2").arg(view.isMaximized()).arg(view.isFullScreen()));
    }

    sk->setDefaultMode(WControllerApplication::Maximized);

    TestItem view(400, 300);

    view.show();

    sk->setDefaultMode(mode);

    QCOMPARE(list.join(' '), QString("00 10 01 11"));

    QCOMPARE(view.visibility(), QWindow::Maximized);
}

void TestView::minimizedMaximized()
{
    TestItem view(400, 300);

    view.setPosition(0, 0);

    view.setMaximized(true);

    view.setMinimized(true);
    view.setMinimized(false);

    // FIXME: The view goes back to its normal size.
    QEXPECT_FAIL("", "The view is not maximized anymore", Continue);

    QCOMPARE(view.visibility(), QWindow::Maximized);
}

//-------------------------------------------------------------------------------------------------

void TestView::fade()
{
    int fadeIn  = wControllerView->fadeIn ();
    int fadeOut = wControllerView->fadeOut();

    wControllerView->setFadeIn (40);
    wControllerView->setFadeOut(40);

    TestItem view;

    view.setFadeEnabled(true);

    QSignalSpy spyIn    (&view, SIGNAL(fadeIn     ()));
    QSignalSpy spyOut   (&view, SIGNAL(fadeOut    ()));
    QSignalSpy spyBefore(&view, SIGNAL(beforeClose()));

    view.show();

    QCOMPARE(view.opacity(), 0.4);

    QTRY_COMPARE(spyIn.count(), 1);

    QCOMPARE(view.opacity(), 1.0);

    for (int i = 0; i < 2; i++)
    {
        QVERIFY(view.close());
    }

    QCOMPARE(view.opacity(), 0.6);

    QVERIFY(view.isVisible());

    QTRY_COMPARE(spyOut.count(), 1);

    QCOMPARE(view.opacity(), 0.0);

    QVERIFY(view.isVisible() == false);

    QCOMPARE(spyBefore.count(), 1);

    wControllerView->setFadeIn (fadeIn);
    wControllerView->setFadeOut(fadeOut);
}

// NOTE: This ends the current fade.
void TestView::fadeDisabled()
{
    TestItem view;

    view.setFadeEnabled(true);

    QSignalSpy spyIn (&view, SIGNAL(fadeIn ()));
    QSignalSpy spyOut(&view, SIGNAL(fadeOut()));

    view.show();

    view.setFadeEnabled(false);

    QCOMPARE(spyIn.count(), 1);

    QCOMPARE(view.opacity(), 1.0);

    view.setFadeEnabled(true);

    view.close();

    view.setFadeEnabled(false);

    QCOMPARE(spyOut.count(), 1);

    QVERIFY(view.isVisible() == false);
}

//-------------------------------------------------------------------------------------------------

void TestView::close()
{
    TestItem view;

    view.show();

    QSignalSpy spy(&view, SIGNAL(beforeClose()));

    for (int i = 0; i < 2; i++)
    {
        QVERIFY(view.close());
    }

    QVERIFY(view.isVisible() == false);

    QCOMPARE(spy.count(), 1);
}

// NOTE: The user closes the window.
void TestView::closeEvent()
{
    TestItem view;

    QQuickItem * item = new QQuickItem;

    view.setItem(item);

    view.show();

    QSignalSpy spy(&view, SIGNAL(beforeClose()));

    view.QWindow::close();

    QCOMPARE(spy.count(), 1);

    QVERIFY(item->hasFocus());

    // FIXME: Without a fade, we close the view inside its close event and Qt ignores it.
    QEXPECT_FAIL("", "The view stays open", Continue);

    QVERIFY(view.isVisible() == false);

    delete item;
}

//-------------------------------------------------------------------------------------------------

void TestView::idle()
{
    TestItem view;

    view.setIdleDelay(1);
    view.setIdleCheck(true);

    QTRY_VERIFY(view.idle());

    // NOTE: We don't want the timer to interfere.
    view.setIdleDelay(10000);

    view.mouseMove(8, 8);

    QVERIFY(view.idle() == false);

    view.setIdle(true);

    view.mousePress  ();
    view.mouseRelease();

    QVERIFY(view.idle() == false);

    view.setIdle(true);

    view.setIdleCheck(false);

    QVERIFY(view.idle() == false);
}

//-------------------------------------------------------------------------------------------------

void TestView::takeShot()
{
    TestItem view(32, 16);

    view.setColor(Qt::red);

    QImage image = view.takeShot(0, 0, 32, 16);

    QCOMPARE(image.size(), QSize(32, 16));

    QCOMPARE(image.pixelColor(8, 8), QColor(Qt::red));

    QCOMPARE(view.takeShot(16, 0, 8, 4).size(), QSize(8, 4));
}

void TestView::takeShotDefault()
{
    TestItem view(32, 16);

#ifndef Q_OS_WIN
    // FIXME: The '-1' sizes only work on Windows.
    QEXPECT_FAIL("", "The shot is empty", Continue);
#endif

    QCOMPARE(view.takeShot().size(), QSize(32, 16));
}

void TestView::saveShot()
{
    QTemporaryDir dir;

    TestItem view(32, 16);

    QString fileName = dir.filePath("a.png");

    QVERIFY(view.saveShot(fileName, 0, 0, 16, 16));

    QCOMPARE(QImage(fileName).size(), QSize(16, 16));

    QVERIFY(view.saveShot(dir.filePath("none/a.png"), 0, 0, 16, 16) == false);
}

void TestView::writeShot()
{
    QTemporaryDir dir;

    QString path = dir.filePath("shots");

    TestItem view(32, 16);

    view.writeShot(path, "png");

    QTRY_COMPARE(QDir(path).entryList(QStringList("*.png"), QDir::Files).count(), 1);
}

void TestView::takeItemShot()
{
    QTemporaryDir dir;

    TestItem view;

    QQuickItem item;

    view.add(&item, 8, 4);

    view.show();

    QImage image = WView::takeItemShot(&item, Qt::red).toImage();

    QCOMPARE(image.size(), QSize(8, 4));

    QCOMPARE(image.pixelColor(2, 2), QColor(Qt::red));

    QString fileName = dir.filePath("a.png");

    QVERIFY(WView::saveItemShot(fileName, &item));

    QCOMPARE(QImage(fileName).size(), QSize(8, 4));
}

void TestView::compressShot()
{
    QTemporaryDir dir;

    QString fileName = dir.filePath("a.png");

    QImage(8, 8, QImage::Format_RGB32).save(fileName);

    QVERIFY(WView::compressShot (fileName));
    QVERIFY(WView::compressShots(dir.path()));

    QCOMPARE(QImage(fileName).size(), QSize(8, 8));
}

//-------------------------------------------------------------------------------------------------

void TestView::registerCursor()
{
    TestItem view;

    QPixmap pixmap(8, 8);

    pixmap.fill(Qt::red);

    QSignalSpy spy(&view, SIGNAL(mouseCursorChanged()));

    // NOTE: The view already has this cursor.
    view.registerCursor(Qt::ArrowCursor, QCursor(pixmap));

    QCOMPARE(spy.count(), 1);

    QVERIFY(QGuiApplication::overrideCursor());

    QCOMPARE(QGuiApplication::overrideCursor()->shape(), Qt::BitmapCursor);

    view.registerCursor(Qt::CrossCursor, QCursor(pixmap));

    QCOMPARE(spy.count(), 1);

    view.unregisterCursor(Qt::ArrowCursor);

    QCOMPARE(spy.count(), 2);

    QVERIFY(QGuiApplication::overrideCursor() == NULL);

    view.unregisterCursors();

    QCOMPARE(view.mouseCursor(), Qt::ArrowCursor);
}

void TestView::registerCursorUrl()
{
    QTemporaryDir dir;

    QImage image(8, 8, QImage::Format_ARGB32);

    image.fill(Qt::red);

    QString fileName = dir.filePath("a.png");

    QVERIFY(image.save(fileName));

    QString data = "image://data:image/png;base64,"
                   +
                   WControllerView::imageData(image, "png").toBase64();

    TestItem view;

    foreach (const QString & url, QStringList() << WControllerFile::fileUrl(fileName) << data)
    {
        view.registerCursorUrl(Qt::ArrowCursor, url);

        QVERIFY(QGuiApplication::overrideCursor());

        QCOMPARE(QGuiApplication::overrideCursor()->pixmap().size(), QSize(8, 8));

        view.registerCursorUrl(Qt::ArrowCursor, url, QSize(16, 16));

        QCOMPARE(QGuiApplication::overrideCursor()->pixmap().size(), QSize(16, 16));

        view.unregisterCursor(static_cast<int> (Qt::ArrowCursor));

        QVERIFY(QGuiApplication::overrideCursor() == NULL);
    }
}

void TestView::cursorVisible()
{
    TestItem view;

    WDeclarativeMouseArea area;

    area.setHoverEnabled(true);

    area.setCursor(Qt::CrossCursor);

    view.add(&area);

    view.mouseMove  (8, 8);
    view.updateHover();

    QCOMPARE(view.mouseCursor(), Qt::CrossCursor);

    sk->setCursorVisible(false);

    Qt::CursorShape cursor = view.mouseCursor();

    int count = view.hoverCount();

    sk->setCursorVisible(true);

    QCOMPARE(cursor, Qt::BlankCursor);

    QCOMPARE(count, 0);

    QCOMPARE(view.mouseCursor(), Qt::CrossCursor);

    view.clearHover();

    QCOMPARE(view.mouseCursor(), Qt::ArrowCursor);
}

//-------------------------------------------------------------------------------------------------

#ifdef QT_6

void TestView::graphicsApi()
{
    QVERIFY(WView::graphicsApiName().isEmpty() == false);
}

#endif

W_TEST(TestView)

#include "TestView.moc"
