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
#include <WViewDrag>

// Test includes
#include <Test.h>
#include "TestItem.h"

//-------------------------------------------------------------------------------------------------
// TestViewDrag
//-------------------------------------------------------------------------------------------------

class TestViewDrag : public QObject
{
    Q_OBJECT

private slots:
    void init   ();
    void cleanup();

    void dragEnabled();

    void drag        ();
    void dragButton  ();
    void dragDisabled();
    void dragUngrab  ();

    void move_data();
    void move     ();

private: // Variables
    TestItem * _view;

    WViewDrag * _drag;
};

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestViewDrag::init()
{
    _view = new TestItem;

    _view->setPosition(100, 100);

    _drag = new WViewDrag;

    _view->add(_drag);

    _view->mouseDrag(108, 108);
}

void TestViewDrag::cleanup()
{
    delete _drag;
    delete _view;
}

//-------------------------------------------------------------------------------------------------

void TestViewDrag::dragEnabled()
{
    QVERIFY(_drag->dragEnabled());

    QVERIFY(_drag->hoverRetain());

    QSignalSpy spy(_drag, SIGNAL(dragEnabledChanged(bool)));

    for (int i = 0; i < 2; i++)
    {
        _drag->setDragEnabled(false);
    }

    QVERIFY(_drag->dragEnabled() == false);

    QCOMPARE(spy.count(), 1);

    QCOMPARE(spy.at(0).at(0).toBool(), false);
}

//-------------------------------------------------------------------------------------------------

void TestViewDrag::drag()
{
    QSignalSpy spy(_view, SIGNAL(draggedChanged()));

    _view->mousePress();

    QVERIFY(_view->isDragged() == false);

    _view->mouseDrag(109, 108);

    QVERIFY(_view->isDragged());

    _view->mouseRelease();

    QVERIFY(_view->isDragged() == false);

    QCOMPARE(spy.count(), 2);

    // NOTE: The drag is over.
    _view->mouseDrag(110, 108);

    QCOMPARE(spy.count(), 2);
}

void TestViewDrag::dragButton()
{
    _drag->setAcceptedButtons(Qt::RightButton);

    _view->mousePress(Qt::RightButton);

    _view->mouseDrag(109, 108);

    QVERIFY(_view->isDragged() == false);
}

void TestViewDrag::dragDisabled()
{
    _view->mousePress();

    _view->mouseDrag(109, 108);

    QVERIFY(_view->isDragged());

    _drag->setDragEnabled(false);

    QVERIFY(_view->isDragged() == false);

    _view->mouseRelease();
    _view->mousePress  ();

    _view->mouseDrag(110, 108);

    QVERIFY(_view->isDragged() == false);
}

void TestViewDrag::dragUngrab()
{
    _view->mousePress();

    _view->mouseDrag(109, 108);

    // NOTE: This is what a flickable does.
    static_cast<QQuickItem *> (_drag)->ungrabMouse();

    QVERIFY(_view->isDragged() == false);
}

//-------------------------------------------------------------------------------------------------

void TestViewDrag::move_data()
{
    QTest::addColumn<QPoint>("cursor");
    QTest::addColumn<QPoint>("position");

    QTest::newRow("move") << QPoint(118, 128) << QPoint( 110, 120);
    QTest::newRow("left") << QPoint( -10, 108) << QPoint(-18, 100);
    QTest::newRow("top")  << QPoint(108,   3) << QPoint( 100,   0);
}

void TestViewDrag::move()
{
#ifdef Q_OS_WIN
    QSKIP("Windows moves the window");
#endif

    QFETCH(QPoint, cursor);
    QFETCH(QPoint, position);

    _view->mousePress();

    // NOTE: The first move starts the drag.
    _view->mouseDrag(108, 108);

    QCOMPARE(_view->position(), QPoint(100, 100));

    _view->mouseDrag(cursor.x(), cursor.y());

    QCOMPARE(_view->position(), position);
}

W_TEST(TestViewDrag)

#include "TestViewDrag.moc"
