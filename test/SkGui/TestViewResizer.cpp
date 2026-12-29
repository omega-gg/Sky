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
#include <WResizer>
#include <WViewResizer>

// Test includes
#include <Test.h>
#include "TestItem.h"

//-------------------------------------------------------------------------------------------------
// TestViewResizer
//-------------------------------------------------------------------------------------------------

class TestViewResizer : public QObject
{
    Q_OBJECT

private slots:
    void init   ();
    void cleanup();

    void create();
    void size  ();

    void cursor_data();
    void cursor     ();

    void press();

    void resize_data();
    void resize     ();

private: // Functions
    QRect geometry(int index);

private: // Variables
    TestItem * _view;

    WViewResizer * _resizer;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

QRect TestViewResizer::geometry(int index)
{
    QQuickItem * item = _resizer->childItems().at(index);

    return QRectF(item->position(), item->size()).toRect();
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestViewResizer::init()
{
    _view = new TestItem(400, 300);

    _view->setPosition(200, 200);

    _view->setMinimumSize(100, 50);

    _resizer = new WViewResizer;

    _view->add(_resizer, 400, 300);
}

void TestViewResizer::cleanup()
{
    delete _resizer;
    delete _view;
}

//-------------------------------------------------------------------------------------------------

void TestViewResizer::create()
{
    QCOMPARE(_resizer->size(), 4);

    QCOMPARE(_resizer->childItems().count(), 8);

    QCOMPARE(geometry(WResizer::TopLeft),     QRect(  0,   0, 8, 8));
    QCOMPARE(geometry(WResizer::TopRight),    QRect(392,   0, 8, 8));
    QCOMPARE(geometry(WResizer::BottomLeft),  QRect(  0, 292, 8, 8));
    QCOMPARE(geometry(WResizer::BottomRight), QRect(392, 292, 8, 8));

    QCOMPARE(geometry(WResizer::Left),   QRect(  0,   8,   4, 284));
    QCOMPARE(geometry(WResizer::Right),  QRect(396,   8,   4, 284));
    QCOMPARE(geometry(WResizer::Top),    QRect(  8,   0, 384,   4));
    QCOMPARE(geometry(WResizer::Bottom), QRect(  8, 296, 384,   4));
}

void TestViewResizer::size()
{
    QSignalSpy spy(_resizer, SIGNAL(sizeChanged()));

    for (int i = 0; i < 2; i++)
    {
        _resizer->setSize(10);
    }

    QCOMPARE(_resizer->size(), 10);

    QCOMPARE(spy.count(), 1);

    QCOMPARE(geometry(WResizer::BottomRight), QRect(380, 280, 20, 20));

    _resizer->QQuickItem::setSize(QSizeF(200, 100));

    QCOMPARE(geometry(WResizer::BottomRight), QRect(180, 80,  20, 20));
    QCOMPARE(geometry(WResizer::Bottom),      QRect( 20, 90, 160, 10));
}

//-------------------------------------------------------------------------------------------------

void TestViewResizer::cursor_data()
{
    QTest::addColumn<QPoint>("position");
    QTest::addColumn<int>   ("cursor");

    QTest::newRow("topLeft")     << QPoint(202, 202) << int(Qt::SizeFDiagCursor);
    QTest::newRow("topRight")    << QPoint(597, 202) << int(Qt::SizeBDiagCursor);
    QTest::newRow("bottomLeft")  << QPoint(202, 497) << int(Qt::SizeBDiagCursor);
    QTest::newRow("bottomRight") << QPoint(597, 497) << int(Qt::SizeFDiagCursor);
    QTest::newRow("left")        << QPoint(202, 350) << int(Qt::SizeHorCursor);
    QTest::newRow("right")       << QPoint(597, 350) << int(Qt::SizeHorCursor);
    QTest::newRow("top")         << QPoint(400, 202) << int(Qt::SizeVerCursor);
    QTest::newRow("bottom")      << QPoint(400, 497) << int(Qt::SizeVerCursor);
    QTest::newRow("center")      << QPoint(400, 350) << int(Qt::ArrowCursor);
}

void TestViewResizer::cursor()
{
    QFETCH(QPoint, position);
    QFETCH(int,    cursor);

    _view->mouseDrag(position.x(), position.y());

    _view->updateHover();

    QCOMPARE(static_cast<int> (_view->mouseCursor()), cursor);
}

//-------------------------------------------------------------------------------------------------

void TestViewResizer::press()
{
    QSignalSpy spy(_view, SIGNAL(resizingChanged()));

    _view->mouseDrag(202, 350);

    _view->updateHover();

    _view->mousePress();

    QVERIFY(_view->isResizing());

    // NOTE: The cursor stays the same until the end.
    _view->mouseDrag(400, 350);

    _view->clearHover ();
    _view->updateHover();

    QCOMPARE(_view->mouseCursor(), Qt::SizeHorCursor);

    _view->mouseRelease();

    QVERIFY(_view->isResizing() == false);

    QCOMPARE(spy.count(), 2);
}

//-------------------------------------------------------------------------------------------------

void TestViewResizer::resize_data()
{
    QTest::addColumn<QPoint>("position");
    QTest::addColumn<QPoint>("move");
    QTest::addColumn<QRect> ("geometry");

    QPoint topLeft    (202, 202);
    QPoint topRight   (598, 202);
    QPoint bottomLeft (202, 498);
    QPoint bottomRight(598, 498);

    QPoint left  (202, 350);
    QPoint right (598, 350);
    QPoint top   (400, 202);
    QPoint bottom(400, 498);

    QPoint move(10, 20);

    QTest::newRow("none") << left << QPoint(0, 0) << QRect(200, 200, 400, 300);

    QTest::newRow("topLeft")     << topLeft     << move << QRect(210, 220, 390, 280);
    QTest::newRow("topRight")    << topRight    << move << QRect(200, 220, 410, 280);
    QTest::newRow("bottomLeft")  << bottomLeft  << move << QRect(210, 200, 390, 320);
    QTest::newRow("bottomRight") << bottomRight << move << QRect(200, 200, 410, 320);
    QTest::newRow("left")        << left        << move << QRect(210, 200, 390, 300);
    QTest::newRow("right")       << right       << move << QRect(200, 200, 410, 300);
    QTest::newRow("top")         << top         << move << QRect(200, 220, 400, 280);
    QTest::newRow("bottom")      << bottom      << move << QRect(200, 200, 400, 320);

    // NOTE: We keep the minimum size.
    QTest::newRow("leftSmall")   << left   << QPoint( 350, 0) << QRect(500, 200, 100, 300);
    QTest::newRow("rightSmall")  << right  << QPoint(-350, 0) << QRect(200, 200, 100, 300);
    QTest::newRow("topSmall")    << top    << QPoint(0,  280) << QRect(200, 450, 400,  50);
    QTest::newRow("bottomSmall") << bottom << QPoint(0, -280) << QRect(200, 200, 400,  50);

    // NOTE: We stay inside the screen.
    QTest::newRow("leftBig")   << left   << QPoint(-300, 0) << QRect(  0, 200, 600, 300);
    QTest::newRow("rightBig")  << right  << QPoint( 300, 0) << QRect(200, 200, 600, 300);
    QTest::newRow("topBig")    << top    << QPoint(0, -300) << QRect(200,   0, 400, 500);
    QTest::newRow("bottomBig") << bottom << QPoint(0,  400) << QRect(200, 200, 400, 600);
}

void TestViewResizer::resize()
{
#ifdef Q_OS_WIN
    QSKIP("Windows resizes the window");
#endif

    QFETCH(QPoint, position);
    QFETCH(QPoint, move);
    QFETCH(QRect,  geometry);

    _view->mouseDrag(position.x(), position.y());

    _view->mousePress();

    _view->mouseDrag(position.x() + move.x(), position.y() + move.y());

    QCOMPARE(_view->geometry(), geometry);

    _view->mouseRelease();
}

W_TEST(TestViewResizer)

#include "TestViewResizer.moc"
