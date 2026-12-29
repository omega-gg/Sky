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

// Test includes
#include <Test.h>
#include "TestItem.h"

//-------------------------------------------------------------------------------------------------
// TestViewInput
//-------------------------------------------------------------------------------------------------

class TestViewInput : public QObject
{
    Q_OBJECT

private slots:
    void init   ();
    void cleanup();

    void keyEvent ();
    void dropEvent();

    void keys         ();
    void keysModifiers();
    void keysFocus    ();

    void press        ();
    void pressAccepted();
    void pressQml     ();

    void doubleClick        ();
    void doubleClickAccepted();

    void enter       ();
    void enterCovered();

    void hoverDisabled();
    void hoverChildren();
    void hoverCursor  ();

    void active();

    void testDrag();

    void startDrag_data();
    void startDrag     ();

    void dragPress ();
    void dragCancel();

    void dragText_data();
    void dragText     ();

private: // Functions
    void send(QEvent::Type type);

private slots: // Functions
    void onKey  (WDeclarativeKeyEvent  * event);
    void onMouse(QQuickMouseEvent      * event);
    void onDrop (WDeclarativeDropEvent * event);

private: // Variables
    TestItem * _view;

    WDeclarativeMouseArea * _area;

    QStringList _events;

    bool _accept;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

void TestViewInput::send(QEvent::Type type)
{
    QEvent event(type);

    QCoreApplication::sendEvent(_view, &event);
}

void TestViewInput::onKey(WDeclarativeKeyEvent * event)
{
    _events.append(QString::number(event->key()));

    event->setAccepted(_accept);
}

void TestViewInput::onMouse(QQuickMouseEvent * event)
{
    _events.append(QString("%1,%2 %3").arg(event->x()).arg(event->y()).arg(event->button()));

    event->setAccepted(_accept);
}

void TestViewInput::onDrop(WDeclarativeDropEvent * event)
{
    int actions = event->actions();
    int action  = event->action ();

    _events.append(QString("%1 %2 %3").arg(event->text()).arg(actions).arg(action));
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestViewInput::init()
{
    _view = new TestItem(32, 16);

    _view->setPosition(0, 0);

    _area = new WDeclarativeMouseArea;

    _area->setHoverEnabled(true);

    _view->add(_area);

    _events.clear();

    _accept = true;
}

void TestViewInput::cleanup()
{
    delete _area;
    delete _view;
}

//-------------------------------------------------------------------------------------------------

void TestViewInput::keyEvent()
{
    WDeclarativeKeyEvent eventA(QEvent::KeyPress, Qt::Key_A, Qt::ShiftModifier, "A", true, 2);

    QKeyEvent event(QEvent::KeyPress, Qt::Key_A, Qt::ShiftModifier, "A", true, 2);

    WDeclarativeKeyEvent eventB(event);

    foreach (WDeclarativeKeyEvent * event, QList<WDeclarativeKeyEvent *>() << &eventA << &eventB)
    {
        QVERIFY(event->isAccepted() == false);

        QCOMPARE(event->key(), static_cast<int> (Qt::Key_A));

        QCOMPARE(event->modifiers(), static_cast<int> (Qt::ShiftModifier));

        QCOMPARE(event->text(), QString("A"));

        QVERIFY(event->isAutoRepeat());

        QCOMPARE(event->count(), 2);

        event->setAccepted(true);

        QVERIFY(event->isAccepted());
    }
}

void TestViewInput::dropEvent()
{
    WDeclarativeDropEvent event(1, 2, "a", Qt::CopyAction | Qt::MoveAction, Qt::CopyAction);

    QVERIFY(event.isAccepted() == false);

    QCOMPARE(event.x(), 1.0);
    QCOMPARE(event.y(), 2.0);

    QCOMPARE(event.text(), QString("a"));

    QCOMPARE(event.actions(), Qt::CopyAction | Qt::MoveAction);
    QCOMPARE(event.action (), Qt::CopyAction);

    event.setAccepted(true);
    event.setText    ("b");
    event.setAction  (Qt::MoveAction);

    QVERIFY(event.isAccepted());

    QCOMPARE(event.text  (), QString("b"));
    QCOMPARE(event.action(), Qt::MoveAction);
}

//-------------------------------------------------------------------------------------------------

void TestViewInput::keys()
{
    connect(_view, SIGNAL(keyPressed(WDeclarativeKeyEvent *)),
            this,  SLOT(onKey(WDeclarativeKeyEvent *)));

    QSignalSpy released(_view, SIGNAL(keyReleased(WDeclarativeKeyEvent *)));

    _view->keyClick(Qt::Key_A, Qt::NoModifier, 0);

    // NOTE: This one is for QML.
    _view->keyClick(Qt::Key_B, static_cast<int> (Qt::NoModifier), 0);

    QCOMPARE(_events.join(' '), QString("65 66"));

    QCOMPARE(released.count(), 2);
}

void TestViewInput::keysModifiers()
{
    QSignalSpy shift  (_view, SIGNAL(keyShiftPressedChanged  ()));
    QSignalSpy control(_view, SIGNAL(keyControlPressedChanged()));
    QSignalSpy alt    (_view, SIGNAL(keyAltPressedChanged    ()));

    for (int i = 0; i < 2; i++)
    {
        _view->keyPress(Qt::Key_Shift);
        _view->keyPress(Qt::Key_Control);
        _view->keyPress(Qt::Key_Alt);
    }

    QVERIFY(_view->keyShiftPressed  ());
    QVERIFY(_view->keyControlPressed());
    QVERIFY(_view->keyAltPressed    ());

    _view->keyRelease(Qt::Key_Shift);
    _view->keyRelease(Qt::Key_Control);
    _view->keyRelease(Qt::Key_Alt);

    QVERIFY(_view->keyShiftPressed  () == false);
    QVERIFY(_view->keyControlPressed() == false);
    QVERIFY(_view->keyAltPressed    () == false);

    QCOMPARE(shift  .count(), 2);
    QCOMPARE(control.count(), 2);
    QCOMPARE(alt    .count(), 2);
}

// NOTE: We don't get the release of a key when the window loses the focus.
void TestViewInput::keysFocus()
{
    connect(_view, SIGNAL(keyPressed(WDeclarativeKeyEvent *)),
            this,  SLOT(onKey(WDeclarativeKeyEvent *)));

    QSignalSpy released(_view, SIGNAL(keyReleased(WDeclarativeKeyEvent *)));

    _view->keyPress(Qt::Key_Shift);

    QFocusEvent event(QEvent::FocusOut);

    QCoreApplication::sendEvent(_view, &event);

    QVERIFY(_view->keyShiftPressed() == false);

    QCOMPARE(released.count(), 1);
}

//-------------------------------------------------------------------------------------------------

void TestViewInput::press()
{
    _accept = false;

    connect(_view, SIGNAL(mousePressed(QQuickMouseEvent *)),
            this,  SLOT(onMouse(QQuickMouseEvent *)));

    QSignalSpy pressed (_view, SIGNAL(pressedChanged()));
    QSignalSpy released(_view, SIGNAL(mouseReleased(QQuickMouseEvent *)));

    _view->mouseMove(8, 4);

    QCOMPARE(_view->mousePos(), QPoint(8, 4));

    QCOMPARE(_view->mouseX(), 8);
    QCOMPARE(_view->mouseY(), 4);

    _view->mousePress();

    QVERIFY(_view->isPressed());

    QVERIFY(_area->isPressed());

    QCOMPARE(_events.join(' '), QString("8,4 1"));

    _view->mouseRelease();

    QVERIFY(_view->isPressed() == false);

    QCOMPARE(pressed.count(), 2);

    // NOTE: We only get this one when we accept the press.
    QCOMPARE(released.count(), 0);
}

// NOTE: The items don't get a press that we accept.
void TestViewInput::pressAccepted()
{
    connect(_view, SIGNAL(mousePressed(QQuickMouseEvent *)),
            this,  SLOT(onMouse(QQuickMouseEvent *)));

    connect(_view, SIGNAL(mouseReleased(QQuickMouseEvent *)),
            this,  SLOT(onMouse(QQuickMouseEvent *)));

    _view->mouseMove(8, 4);

    _view->mousePress(Qt::RightButton);

    QVERIFY(_view->isPressed());

    QVERIFY(_area->isPressed() == false);

    _view->mouseRelease(Qt::RightButton);

    QCOMPARE(_events.join(' '), QString("8,4 2 8,4 2"));
}

void TestViewInput::pressQml()
{
    QSignalSpy clicked(_area, SIGNAL(clicked(QQuickMouseEvent *)));
    QSignalSpy wheeled(_area, SIGNAL(wheeled(qreal)));

    _area->setWheelEnabled(true);

    int button = Qt::LeftButton;

    _view->mouseMove(8, 4, static_cast<int> (Qt::NoButton));

    _view->mousePress  (button);
    _view->mouseRelease(button);

    _view->mouseClick(button,         0);
    _view->mouseClick(Qt::LeftButton, 0);

    QCOMPARE(clicked.count(), 3);

    _view->wheel(static_cast<int> (Qt::Vertical), 120);

    QCOMPARE(wheeled.count(), 1);

    // NOTE: We only use the vertical wheel.
    _view->wheel(static_cast<int> (Qt::Horizontal), 120);
}

//-------------------------------------------------------------------------------------------------

void TestViewInput::doubleClick()
{
    _accept = false;

    connect(_view, SIGNAL(mouseDoubleClicked(QQuickMouseEvent *)),
            this,  SLOT(onMouse(QQuickMouseEvent *)));

    QSignalSpy spy(_area, SIGNAL(doubleClicked(QQuickMouseEvent *)));

    QTest::mouseDClick(_view, Qt::LeftButton, Qt::NoModifier, QPoint(8, 4));

    QCOMPARE(_events.join(' '), QString("8,4 1"));

    QCOMPARE(spy.count(), 1);
}

void TestViewInput::doubleClickAccepted()
{
    connect(_view, SIGNAL(mouseDoubleClicked(QQuickMouseEvent *)),
            this,  SLOT(onMouse(QQuickMouseEvent *)));

    QSignalSpy spy(_area, SIGNAL(doubleClicked(QQuickMouseEvent *)));

    QTest::mouseDClick(_view, Qt::LeftButton, Qt::NoModifier, QPoint(8, 4));

    QCOMPARE(_events.join(' '), QString("8,4 1"));

    QCOMPARE(spy.count(), 0);
}

//-------------------------------------------------------------------------------------------------

void TestViewInput::enter()
{
    QSignalSpy spy(_view, SIGNAL(enteredChanged()));

    send(QEvent::Enter);

    QVERIFY(_view->isEntered());

    _view->mouseMove  (8, 4);
    _view->updateHover();

    QCOMPARE(_view->hoverCount(), 1);

    QCursor::setPos(100, 100);

    send(QEvent::Leave);

    QVERIFY(_view->isEntered() == false);

    QCOMPARE(_view->hoverCount(), 0);

    QCOMPARE(_view->mousePos(), QPoint(-1, -1));

    QCOMPARE(spy.count(), 2);
}

// NOTE: We leave the view with the cursor on it when a popup covers it.
void TestViewInput::enterCovered()
{
    QFocusEvent event(QEvent::FocusIn);

    QCoreApplication::sendEvent(_view, &event);

    send(QEvent::Enter);

    _view->mouseMove  (8, 4);
    _view->updateHover();

    QCursor::setPos(8, 4);

    send(QEvent::Leave);

    QVERIFY(_view->isEntered());

    QCOMPARE(_view->hoverCount(), 1);

    send(QEvent::Enter);

    QCOMPARE(_view->hoverCount(), 1);
}

//-------------------------------------------------------------------------------------------------

void TestViewInput::hoverDisabled()
{
    _view->setHoverEnabled(false);

    _view->mouseMove  (8, 4);
    _view->updateHover();

    QCOMPARE(_view->hoverCount(), 0);

    _view->setHoverEnabled(true);

    _view->updateHover();

    QCOMPARE(_view->hoverCount(), 1);

    // NOTE: The hover doesn't change during a click.
    _view->mousePress();

    _view->mouseMove  (24, 4);
    _view->updateHover();

    QCOMPARE(_view->hoverCount(), 1);

    _view->mouseRelease();

    QCOMPARE(_view->hoverCount(), 0);
}

void TestViewInput::hoverChildren()
{
    WDeclarativeMouseArea * child = new WDeclarativeMouseArea(_area);

    child->setSize(QSizeF(16, 16));

    child->setX(16);

    child->setHoverEnabled(true);

    // NOTE: A view does this when we show it.
    _view->contentItem()->setSize(QSizeF(32, 16));

    // NOTE: The child goes beyond its parent, both are hovered.
    _view->mouseMove  (24, 4);
    _view->updateHover();

    QCOMPARE(_view->hoverCount(), 2);

    _area->setClip(true);

    _view->clearHover ();
    _view->updateHover();

    QCOMPARE(_view->hoverCount(), 0);

    _area->setClip(false);

    child->setVisible(false);

    _view->clearHover ();
    _view->updateHover();

    QVERIFY(child->hoverActive() == false);
}

// NOTE: A blank cursor lets the area behind it choose.
void TestViewInput::hoverCursor()
{
    WDeclarativeMouseArea area;

    area.setHoverEnabled(true);

    _view->add(&area);

    // NOTE: This one goes under the other.
    area.setZ(-1);

    area.setCursor(Qt::CrossCursor);

    _area->setCursor(Qt::BlankCursor);

    _view->mouseMove  (8, 4);
    _view->updateHover();

    QCOMPARE(_view->hoverCount(), 2);

    QCOMPARE(_view->mouseCursor(), Qt::CrossCursor);

    area.setCursor(Qt::BlankCursor);

    _view->clearHover ();
    _view->updateHover();

    QCOMPARE(_view->mouseCursor(), Qt::ArrowCursor);
}

//-------------------------------------------------------------------------------------------------

void TestViewInput::active()
{
    QSignalSpy spy(_view, SIGNAL(activeChanged()));

    QFocusEvent eventIn(QEvent::FocusIn);

    QCoreApplication::sendEvent(_view, &eventIn);

    QVERIFY(_view->isActive());

    QFocusEvent eventOut(QEvent::FocusOut);

    QCoreApplication::sendEvent(_view, &eventOut);

    QVERIFY(_view->isActive() == false);

    // NOTE: The application goes to the front, then to the background.
    emit qApp->applicationStateChanged(Qt::ApplicationActive);

    QVERIFY(_view->isActive());

    emit qApp->applicationStateChanged(Qt::ApplicationSuspended);

    QVERIFY(_view->isActive() == false);

    QCOMPARE(spy.count(), 4);
}

//-------------------------------------------------------------------------------------------------

void TestViewInput::testDrag()
{
    QVERIFY(_view->testDrag(QPointF(0, 0), QPointF(3, 3), 6));

    QVERIFY(_view->testDrag(QPointF(0, 0), QPointF(3, 2), 6) == false);
}

void TestViewInput::startDrag_data()
{
    QTest::addColumn<int>("actions");
    QTest::addColumn<int>("action");

    int copy = Qt::CopyAction;
    int move = Qt::MoveAction;
    int link = Qt::LinkAction;

    QTest::newRow("copy")     << copy          << copy;
    QTest::newRow("move")     << move          << move;
    QTest::newRow("link")     << link          << link;
    QTest::newRow("copyMove") << (copy | move) << move;
    QTest::newRow("copyLink") << (copy | link) << copy;
    QTest::newRow("none")     << 0             << 0;
}

void TestViewInput::startDrag()
{
    QFETCH(int, actions);
    QFETCH(int, action);

    connect(_area, SIGNAL(dragEntered(WDeclarativeDropEvent *)),
            this,  SLOT(onDrop(WDeclarativeDropEvent *)));

    _area->setDropEnabled(true);

    QSignalSpy spy(_view, SIGNAL(draggingChanged()));

    QCursor::setPos(8, 4);

    _view->mouseMove(8, 4);

    // NOTE: The second one is ignored.
    _view->startDrag("a", actions);
    _view->startDrag("b", actions);

    QVERIFY(_view->isDragging());

    QCOMPARE(spy.count(), 1);

    _view->updateHover();

    QCOMPARE(_events.join(' '), QString("a %1 %2").arg(actions).arg(action));
}

// NOTE: The area releases the mouse for the drag.
void TestViewInput::dragPress()
{
    QSignalSpy clicked(_area, SIGNAL(clicked(QQuickMouseEvent *)));

    QCursor::setPos(8, 4);

    _view->mouseMove(8, 4);

    _view->mousePress();

    QVERIFY(_area->isPressed());

    _view->startDrag("a");

    QVERIFY(_area->isPressed() == false);

    // NOTE: A press does nothing during a drag.
    QSignalSpy pressed      (_view, SIGNAL(mousePressed      (QQuickMouseEvent *)));
    QSignalSpy doubleClicked(_view, SIGNAL(mouseDoubleClicked(QQuickMouseEvent *)));

    _view->mousePress();

    QTest::mouseDClick(_view, Qt::MiddleButton, Qt::NoModifier, QPoint(8, 4));

    QVERIFY(_view->isDragging());

    QCOMPARE(pressed      .count(), 0);
    QCOMPARE(doubleClicked.count(), 0);

    QSignalSpy spy(_view, SIGNAL(dragEnded()));

    _view->mouseRelease();

    QCOMPARE(spy.count(), 1);

    QVERIFY(_view->isDragging() == false);

    QCOMPARE(clicked.count(), 0);
}

void TestViewInput::dragCancel()
{
    QSignalSpy spy(_view, SIGNAL(dragEnded()));

    QCursor::setPos(8, 4);

    _view->mouseMove(8, 4);

    _view->startDrag("a");

    _view->mousePress(Qt::RightButton);

    QVERIFY(_view->isDragging() == false);

    _view->startDrag("a");

    _view->keyPress(Qt::Key_Escape);

    QVERIFY(_view->isDragging() == false);

    _view->startDrag("a");

    QFocusEvent event(QEvent::FocusOut);

    QCoreApplication::sendEvent(_view, &event);

    QVERIFY(_view->isDragging() == false);

    QCOMPARE(spy.count(), 3);
}

//-------------------------------------------------------------------------------------------------

void TestViewInput::dragText_data()
{
    QTest::addColumn<QString>("html");
    QTest::addColumn<QString>("url");
    QTest::addColumn<QString>("text");
    QTest::addColumn<QString>("result");

    QString url = "http://omega.gg/a";

    QTest::newRow("empty") << QString() << QString() << QString() << QString();
    QTest::newRow("text")  << QString() << QString() << "a"       << "a";
    QTest::newRow("url")   << QString() << url       << "a"       << url;

    // NOTE: The image has the priority.
    QTest::newRow("image") << "<a href=\"b\"><img src=\"http://omega.gg/a.png\"></a>"
                           << url << "a" << "image:http://omega.gg/a.png";

    QTest::newRow("source") << "<img alt=\"a\">"  << url       << "a" << url;
    QTest::newRow("html")   << "<b>a</b>"         << QString() << "a" << "a";
}

void TestViewInput::dragText()
{
    QFETCH(QString, html);
    QFETCH(QString, url);
    QFETCH(QString, text);
    QFETCH(QString, result);

    connect(_area, SIGNAL(dragEntered(WDeclarativeDropEvent *)),
            this,  SLOT(onDrop(WDeclarativeDropEvent *)));

    _area->setDropEnabled(true);

    QMimeData mime;

    if (html.isEmpty() == false) mime.setHtml(html);
    if (url .isEmpty() == false) mime.setUrls(QList<QUrl>() << QUrl(url));
    if (text.isEmpty() == false) mime.setText(text);

    QCursor::setPos(8, 4);

    QDragEnterEvent enter(QPoint(8, 4), Qt::CopyAction, &mime, Qt::LeftButton, Qt::NoModifier);

    QCoreApplication::sendEvent(_view, &enter);

    _view->updateHover();

    QCOMPARE(_events.join(' '), result + " 1 1");
}

W_TEST(TestViewInput)

#include "TestViewInput.moc"
