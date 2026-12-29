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
#include <QMimeData>

// Sk includes
#include <WDeclarativeMouseArea>

// Test includes
#include <Test.h>
#include "TestItem.h"

//-------------------------------------------------------------------------------------------------
// TestDeclarativeMouseArea
//-------------------------------------------------------------------------------------------------

class TestDeclarativeMouseArea : public QObject
{
    Q_OBJECT

private slots:
    void init   ();
    void cleanup();

    void create();

    void click       ();
    void clickHidden ();
    void clickDisabled();

    void hover       ();
    void hoverRetain ();
    void hoverDeleted();

    void cursor();
    void wheel ();

    void drag       ();
    void dragRefused();
    void dragOutside();
    void dragDeleted();

    void touch      ();
    void touchDouble();
    void touchUngrab();

private: // Functions
    void moveTo(int x, int y);

    QString text();

private slots: // Functions
    void onEntered(WDeclarativeDropEvent * event);
    void onExited (WDeclarativeDropEvent *);
    void onMove   (WDeclarativeDropEvent * event);
    void onDrop   (WDeclarativeDropEvent * event);

private: // Variables
    TestItem * _view;

    WDeclarativeMouseArea * _areaA;
    WDeclarativeMouseArea * _areaB;

    QStringList _events;

    bool _accept;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

// NOTE: The drag gets the position of the cursor, it's a virtual one with the offscreen platform.
void TestDeclarativeMouseArea::moveTo(int x, int y)
{
    QCursor::setPos(_view->mapToGlobal(QPoint(x, y)));

    _view->mouseMove  (x, y);
    _view->updateHover();
}

// NOTE: This returns the events since the last time.
QString TestDeclarativeMouseArea::text()
{
    QString string = _events.join(' ');

    _events.clear();

    return string;
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeMouseArea::onEntered(WDeclarativeDropEvent * event)
{
    _events.append("enter:" + event->text());

    event->setAccepted(_accept);
}

void TestDeclarativeMouseArea::onExited(WDeclarativeDropEvent *)
{
    _events.append("exit");
}

void TestDeclarativeMouseArea::onMove(WDeclarativeDropEvent * event)
{
    _events.append(QString("move:%1").arg(event->x()));
}

void TestDeclarativeMouseArea::onDrop(WDeclarativeDropEvent * event)
{
    _events.append("drop:" + event->text());
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestDeclarativeMouseArea::init()
{
    _view = new TestItem(32, 16);

    // FIXME: A touch gives its position on the screen instead of the view.
    _view->setPosition(0, 0);

    _areaA = new WDeclarativeMouseArea;
    _areaB = new WDeclarativeMouseArea;

    _view->add(_areaA);
    _view->add(_areaB);

    _areaB->setX(16);

    _areaA->setHoverEnabled(true);
    _areaB->setHoverEnabled(true);

    connect(_areaA, SIGNAL(dragEntered(WDeclarativeDropEvent *)),
            this,   SLOT(onEntered(WDeclarativeDropEvent *)));

    connect(_areaA, SIGNAL(dragExited(WDeclarativeDropEvent *)),
            this,   SLOT(onExited(WDeclarativeDropEvent *)));

    connect(_areaA, SIGNAL(dragMove(WDeclarativeDropEvent *)),
            this,   SLOT(onMove(WDeclarativeDropEvent *)));

    connect(_areaA, SIGNAL(drop(WDeclarativeDropEvent *)),
            this,   SLOT(onDrop(WDeclarativeDropEvent *)));

    _events.clear();

    _accept = true;
}

void TestDeclarativeMouseArea::cleanup()
{
    delete _areaA;
    delete _areaB;
    delete _view;
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeMouseArea::create()
{
    WDeclarativeMouseArea area;

    QVERIFY(area.view() == NULL);

    QVERIFY(area.hoverActive () == false);
    QVERIFY(area.hoverRetain () == false);
    QVERIFY(area.wheelEnabled() == false);
    QVERIFY(area.dropEnabled () == false);
    QVERIFY(area.dragAccepted() == false);

    QCOMPARE(area.cursor    (), Qt::ArrowCursor);
    QCOMPARE(area.cursorDrop(), Qt::ArrowCursor);

    QSignalSpy view  (&area, SIGNAL(viewChanged        ()));
    QSignalSpy retain(&area, SIGNAL(hoverRetainChanged ()));
    QSignalSpy wheel (&area, SIGNAL(wheelEnabledChanged()));
    QSignalSpy drop  (&area, SIGNAL(dropEnabledChanged ()));
    QSignalSpy cursor(&area, SIGNAL(cursorChanged      ()));
    QSignalSpy shape (&area, SIGNAL(cursorDropChanged  ()));

    for (int i = 0; i < 2; i++)
    {
        area.setHoverRetain (true);
        area.setWheelEnabled(true);
        area.setDropEnabled (true);
        area.setCursor      (Qt::CrossCursor);
        area.setCursorDrop  (Qt::DragCopyCursor);
    }

    QCOMPARE(retain.count(), 1);
    QCOMPARE(wheel .count(), 1);
    QCOMPARE(drop  .count(), 1);
    QCOMPARE(cursor.count(), 1);
    QCOMPARE(shape .count(), 1);

    QVERIFY(area.hoverRetain ());
    QVERIFY(area.wheelEnabled());
    QVERIFY(area.dropEnabled ());

    QCOMPARE(area.cursor    (), Qt::CrossCursor);
    QCOMPARE(area.cursorDrop(), Qt::DragCopyCursor);

    _view->add(&area);

    QVERIFY(area.view() == _view);

    area.setParentItem(NULL);

    QVERIFY(area.view() == NULL);

    QCOMPARE(view.count(), 2);
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeMouseArea::click()
{
    QSignalSpy pressed (_areaA, SIGNAL(pressed (QQuickMouseEvent *)));
    QSignalSpy released(_areaA, SIGNAL(released(QQuickMouseEvent *)));
    QSignalSpy clicked (_areaA, SIGNAL(clicked (QQuickMouseEvent *)));

    moveTo(8, 8);

    _areaA->press();

    QVERIFY(_areaA->isPressed());

    QCOMPARE(pressed .count(), 1);
    QCOMPARE(released.count(), 0);

    _areaA->release();

    QVERIFY(_areaA->isPressed() == false);

    QCOMPARE(released.count(), 1);
    QCOMPARE(clicked .count(), 1);

    // NOTE: These are for QML.
    _areaA->click  (static_cast<int> (Qt::LeftButton));
    _areaA->press  (static_cast<int> (Qt::LeftButton));
    _areaA->release(static_cast<int> (Qt::LeftButton));

    QCOMPARE(clicked.count(), 3);

    // NOTE: The area only accepts the left button.
    _areaA->click(Qt::RightButton);

    QCOMPARE(clicked.count(), 3);

    // NOTE: A mouse click on the view.
    _view->mousePress  (Qt::LeftButton);
    _view->mouseRelease(Qt::LeftButton);

    QCOMPARE(clicked.count(), 4);
}

void TestDeclarativeMouseArea::clickHidden()
{
    QSignalSpy pressed (_areaA, SIGNAL(pressed (QQuickMouseEvent *)));
    QSignalSpy released(_areaA, SIGNAL(released(QQuickMouseEvent *)));
    QSignalSpy clicked (_areaA, SIGNAL(clicked (QQuickMouseEvent *)));

    _areaA->setVisible(false);

    _areaA->click();

    QCOMPARE(pressed .count(), 1);
    QCOMPARE(released.count(), 1);
    QCOMPARE(clicked .count(), 1);
}

void TestDeclarativeMouseArea::clickDisabled()
{
    QSignalSpy pressed (_areaA, SIGNAL(pressed (QQuickMouseEvent *)));
    QSignalSpy released(_areaA, SIGNAL(released(QQuickMouseEvent *)));

    _areaA->setEnabled(false);

    _areaA->click();

    QCOMPARE(pressed .count(), 0);
    QCOMPARE(released.count(), 0);
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeMouseArea::hover()
{
    QSignalSpy entered(_areaA, SIGNAL(hoverEntered()));
    QSignalSpy exited (_areaA, SIGNAL(hoverExited ()));

    moveTo(8, 8);

    QVERIFY(_areaA->hoverActive());
    QVERIFY(_areaB->hoverActive() == false);

    QCOMPARE(entered.count(), 1);
    QCOMPARE(exited .count(), 0);

    moveTo(24, 8);

    QVERIFY(_areaA->hoverActive() == false);
    QVERIFY(_areaB->hoverActive());

    QCOMPARE(entered.count(), 1);
    QCOMPARE(exited .count(), 1);

    _areaB->setHoverEnabled(false);

    QVERIFY(_areaB->hoverActive() == false);

    _view->updateHover();

    QCOMPARE(_view->hoverCount(), 0);

    moveTo(8, 8);

    QVERIFY(_areaA->hoverActive());

    // NOTE: The area is not hovered when it leaves the view.
    _areaA->setParentItem(NULL);

    QVERIFY(_areaA->hoverActive() == false);

    QCOMPARE(exited.count(), 2);

    QCOMPARE(_view->hoverCount(), 0);
}

void TestDeclarativeMouseArea::hoverRetain()
{
    _areaB->setX(0);

    moveTo(8, 8);

    // NOTE: The two areas are at the same place.
    QVERIFY(_areaA->hoverActive());
    QVERIFY(_areaB->hoverActive());

    // NOTE: This one keeps the hover for itself.
    _areaB->setHoverRetain(true);

    _view->updateHover();

    QVERIFY(_areaA->hoverActive() == false);
    QVERIFY(_areaB->hoverActive());
}

void TestDeclarativeMouseArea::hoverDeleted()
{
    moveTo(8, 8);

    QCOMPARE(_view->hoverCount(), 1);

    delete _areaA;

    _areaA = NULL;

    QCOMPARE(_view->hoverCount(), 0);

    _view->updateHover();
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeMouseArea::cursor()
{
    _areaA->setCursor(Qt::PointingHandCursor);

    moveTo(8, 8);

    QCOMPARE(_view->mouseCursor(), Qt::PointingHandCursor);

    // NOTE: The cursor changes right away when the area is hovered.
    _areaA->setCursor(Qt::CrossCursor);

    QCOMPARE(_view->mouseCursor(), Qt::CrossCursor);

    moveTo(24, 8);

    QCOMPARE(_view->mouseCursor(), Qt::ArrowCursor);
}

void TestDeclarativeMouseArea::wheel()
{
    QSignalSpy wheeled(_areaA, SIGNAL(wheeled(qreal)));

    moveTo(8, 8);

    _view->wheelUp(120);

    QCOMPARE(wheeled.count(), 0);

    _areaA->setWheelEnabled(true);

    _view->wheelUp  ( 240);
    _view->wheelDown(-120);

    QCOMPARE(wheeled.count(), 2);

    QCOMPARE(wheeled.at(0).at(0).toReal(),  2.0);
    QCOMPARE(wheeled.at(1).at(0).toReal(), -1.0);
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeMouseArea::drag()
{
    _areaA->setDropEnabled(true);

    _areaA->setCursorDrop(Qt::DragMoveCursor);

    moveTo(24, 8);

    _view->startDrag("a", Qt::MoveAction);

    _view->updateHover();

    QCOMPARE(text(), QString());

    moveTo(8, 8);

    QVERIFY(_areaA->dragAccepted());

    QCOMPARE(_view->mouseCursor(), Qt::DragMoveCursor);

    QCOMPARE(text(), QString("enter:a move:8"));

    moveTo(10, 8);

    QCOMPARE(text(), QString("move:10"));

    moveTo(24, 8);

    QVERIFY(_areaA->dragAccepted() == false);

    QCOMPARE(text(), QString("exit"));

    moveTo(8, 8);

    text();

    _view->mouseRelease(Qt::LeftButton);

    QCOMPARE(text(), QString("drop:a"));

    QVERIFY(_areaA->dragAccepted() == false);

    QVERIFY(_view->isDragging() == false);
}

void TestDeclarativeMouseArea::dragRefused()
{
    _areaA->setDropEnabled(true);

    _accept = false;

    moveTo(24, 8);

    _view->startDrag("a", Qt::CopyAction);

    moveTo(8, 8);

    QCOMPARE(text(), QString("enter:a"));

    QVERIFY(_areaA->dragAccepted() == false);

    _view->mouseRelease(Qt::LeftButton);

    QCOMPARE(text(), QString());
}

// NOTE: The drag comes from another application.
void TestDeclarativeMouseArea::dragOutside()
{
    _areaA->setDropEnabled(true);

    QMimeData mime;

    mime.setText("a");

    moveTo(8, 8);

    QPoint position(8, 8);

    QDragEnterEvent enter(position, Qt::CopyAction, &mime, Qt::LeftButton, Qt::NoModifier);

    QCoreApplication::sendEvent(_view, &enter);

    QVERIFY(enter.isAccepted());

    QDragMoveEvent move(position, Qt::CopyAction, &mime, Qt::LeftButton, Qt::NoModifier);

    QCoreApplication::sendEvent(_view, &move);

    QCOMPARE(text(), QString("enter:a move:8"));

    QDragLeaveEvent leave;

    QCoreApplication::sendEvent(_view, &leave);

    QCOMPARE(text(), QString("exit"));

    QCoreApplication::sendEvent(_view, &enter);
    QCoreApplication::sendEvent(_view, &move);

    text();

    QDropEvent drop(position, Qt::CopyAction, &mime, Qt::LeftButton, Qt::NoModifier);

    QCoreApplication::sendEvent(_view, &drop);

    QCOMPARE(text(), QString("drop:a"));

    QVERIFY(_view->isDragging() == false);
}

void TestDeclarativeMouseArea::dragDeleted()
{
    _areaA->setDropEnabled(true);

    moveTo(24, 8);

    _view->startDrag("a", Qt::MoveAction);

    moveTo(8, 8);

    text();

    delete _areaA;

    _areaA = NULL;

    // NOTE: The area is not there anymore.
    _view->mouseRelease(Qt::LeftButton);

    QCOMPARE(text(), QString());

    QVERIFY(_view->isDragging() == false);
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeMouseArea::touch()
{
    QSignalSpy clicked(_areaA, SIGNAL(clicked(QQuickMouseEvent *)));

    auto device = QTest::createTouchDevice();

    QTest::touchEvent(_view, device).press(1, QPoint(8, 8));

    QVERIFY(_view->isTouching());

    QVERIFY(_areaA->isPressed  ());
    QVERIFY(_areaA->hoverActive());

    QCOMPARE(_view->mousePos(), QPoint(8, 8));

    QSignalSpy spy(_view, SIGNAL(mousePosChanged()));

    // NOTE: Qt sends the move with the next event.
    QTest::touchEvent(_view, device).move   (1, QPoint(10, 8));
    QTest::touchEvent(_view, device).release(1, QPoint(10, 8));

    QCOMPARE(spy.count(), 2);

    QCOMPARE(_areaA->mouseX(), 10.0);

    QVERIFY(_view->isTouching() == false);

    QVERIFY(_areaA->isPressed  () == false);
    QVERIFY(_areaA->hoverActive() == false);

    QCOMPARE(clicked.count(), 1);
}

void TestDeclarativeMouseArea::touchDouble()
{
    QSignalSpy clicked      (_areaA, SIGNAL(clicked      (QQuickMouseEvent *)));
    QSignalSpy doubleClicked(_areaA, SIGNAL(doubleClicked(QQuickMouseEvent *)));

    auto device = QTest::createTouchDevice();

    for (int i = 0; i < 2; i++)
    {
        QTest::touchEvent(_view, device).press  (1, QPoint(8, 8));
        QTest::touchEvent(_view, device).release(1, QPoint(8, 8));
    }

    QCOMPARE(doubleClicked.count(), 1);

    QVERIFY(clicked.count());

    QVERIFY(_view->isTouching() == false);
}

void TestDeclarativeMouseArea::touchUngrab()
{
    QSignalSpy canceled(_areaA, SIGNAL(canceled()));

    auto device = QTest::createTouchDevice();

    QTest::touchEvent(_view, device).press(1, QPoint(8, 8));

    QVERIFY(_view->isTouching());

    // NOTE: This is what a flickable does.
    _areaA->ungrabTouchPoints();

    QVERIFY(_view->isTouching() == false);

    QVERIFY(_areaA->hoverActive() == false);

    QTest::touchEvent(_view, device).release(1, QPoint(8, 8));
}

W_TEST(TestDeclarativeMouseArea)

#include "TestDeclarativeMouseArea.moc"
