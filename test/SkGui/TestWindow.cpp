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

// Sk includes
#include <WControllerApplication>
#include <WControllerView>
#include <WWindow>

// Test includes
#include <Test.h>

//-------------------------------------------------------------------------------------------------
// TestWindow
//-------------------------------------------------------------------------------------------------

class TestWindow : public QObject
{
    Q_OBJECT

private slots:
    void init   ();
    void cleanup();

    void create();
    void cli   ();

    void children();

    void property_data();
    void property     ();

    void icon  ();
    void locked();

    void click    ();
    void mouse    ();
    void dragEvent();

    void focus();

    void keys();

private slots: // Functions
    void onKey(WDeclarativeKeyEvent * event);

private: // Variables
    WWindow * _window;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

void TestWindow::onKey(WDeclarativeKeyEvent * event)
{
    event->setAccepted(true);
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestWindow::init()
{
    // NOTE: The tests have to continue after the last window.
    QGuiApplication::setQuitOnLastWindowClosed(false);

    wControllerView->setFade(false);

    _window = new WWindow;

    // NOTE: The viewport gets its size with the first event.
    QTRY_COMPARE(_window->viewport()->size(), QSizeF(_window->size()));
}

void TestWindow::cleanup()
{
    delete _window;

    wControllerView->setFade(true);

    QGuiApplication::setQuitOnLastWindowClosed(true);
}

//-------------------------------------------------------------------------------------------------

void TestWindow::create()
{
    QVERIFY(_window->isVisible());

    QVERIFY(_window->WView::isVisible());

    QCOMPARE(_window->title(), sk->name());
    QCOMPARE(_window->icon (), sk->icon());

    QVERIFY(_window->viewport() == _window->item());

    QVERIFY(_window->drag() == _window->viewport()->drag());

    QVERIFY(_window->hovered     () == false);
    QVERIFY(_window->hoverActive () == false);
    QVERIFY(_window->pressed     () == false);
    QVERIFY(_window->dragAccepted() == false);
}

// NOTE: The window is minimized with the command line.
void TestWindow::cli()
{
    sk->setCli(true);

    WWindow window;

    sk->setCli(false);

    QVERIFY(window.isVisible  ());
    QVERIFY(window.isMinimized());
}

//-------------------------------------------------------------------------------------------------

void TestWindow::children()
{
    QPointer<QObject>    object = new QObject;
    QPointer<QQuickItem> item   = new QQuickItem;

    QQmlListProperty<QObject> list = _window->children();

    list.append(&list, object);
    list.append(&list, item);

    QCOMPARE(static_cast<int> (list.count(&list)), 2);

    QVERIFY(list.at(&list, 0) == object);
    QVERIFY(list.at(&list, 1) == item);

    QVERIFY(item->parentItem() == _window->viewport());

    list.clear(&list);

    QCOMPARE(static_cast<int> (list.count(&list)), 0);

    QVERIFY(object.isNull());
    QVERIFY(item  .isNull());

    item = new QQuickItem;

    list.append(&list, item);

    delete _window;

    _window = NULL;

    QVERIFY(item.isNull());
}

//-------------------------------------------------------------------------------------------------

void TestWindow::property_data()
{
    QTest::addColumn<QByteArray>("name");
    QTest::addColumn<QVariant>  ("value");

    QTest::newRow("visible") << QByteArray("visible") << QVariant(false);
    QTest::newRow("opacity") << QByteArray("opacity") << QVariant(0.5);
    QTest::newRow("scale")   << QByteArray("scale")   << QVariant(0.5);
    QTest::newRow("enabled") << QByteArray("enabled") << QVariant(false);

    QTest::newRow("hoverRetain")     << QByteArray("hoverRetain")     << QVariant(true);
    QTest::newRow("wheelEnabled")    << QByteArray("wheelEnabled")    << QVariant(true);
    QTest::newRow("dropEnabled")     << QByteArray("dropEnabled")     << QVariant(true);
    QTest::newRow("preventStealing") << QByteArray("preventStealing") << QVariant(true);

    QTest::newRow("acceptedButtons")
        << QByteArray("acceptedButtons")
        << QVariant::fromValue(Qt::MouseButtons(Qt::LeftButton | Qt::RightButton));

    QTest::newRow("cursor")     << QByteArray("cursor")
                                << QVariant::fromValue(Qt::CrossCursor);
    QTest::newRow("cursorDrop") << QByteArray("cursorDrop")
                                << QVariant::fromValue(Qt::CrossCursor);
}

void TestWindow::property()
{
    QFETCH(QByteArray, name);
    QFETCH(QVariant,   value);

    const QMetaObject * meta = _window->metaObject();

    QMetaProperty property = meta->property(meta->indexOfProperty(name));

    QVERIFY(property.read(_window) != value);

    QSignalSpy spy(_window, property.notifySignal());

    for (int i = 0; i < 2; i++)
    {
        QVERIFY(property.write(_window, value));
    }

    QCOMPARE(property.read(_window), value);

    QCOMPARE(spy.count(), 1);
}

void TestWindow::icon()
{
    QTemporaryDir dir;

    QPixmap pixmap(8, 8);

    pixmap.fill(Qt::red);

    QString fileName = dir.filePath("a.png");

    QVERIFY(pixmap.save(fileName));

    QSignalSpy spy(_window, SIGNAL(iconChanged()));

    for (int i = 0; i < 2; i++)
    {
        _window->setIcon(fileName);
    }

    QCOMPARE(_window->icon(), fileName);

    QCOMPARE(spy.count(), 1);

    QVERIFY(_window->WView::icon().isNull() == false);

    // NOTE: A new window gets the icon of the application.
    QString icon = sk->icon();

    sk->setIcon(fileName);

    WWindow window;

    sk->setIcon(icon);

    QCOMPARE(window.icon(), fileName);
}

void TestWindow::locked()
{
    QSignalSpy spy(_window, SIGNAL(visibleChanged()));

    _window->setLocked(true);

    QVERIFY(_window->isLocked());

    QCOMPARE(_window->isVisible(), _window->WView::isVisible());

    // NOTE: This is what happens when the flags hide the window.
    _window->WView::setVisible(false);

    _window->setLocked(false);

    QVERIFY(_window->isVisible() == false);

    QCOMPARE(spy.count(), 1);
}

//-------------------------------------------------------------------------------------------------

void TestWindow::click()
{
    QSignalSpy pressed (_window, SIGNAL(pressed (QQuickMouseEvent *)));
    QSignalSpy released(_window, SIGNAL(released(QQuickMouseEvent *)));
    QSignalSpy clicked (_window, SIGNAL(clicked (QQuickMouseEvent *)));

    int button = Qt::LeftButton;

    _window->click();
    _window->click(button);

    _window->press();

    QVERIFY(_window->pressed());

    QCOMPARE(_window->pressedButtons(), Qt::MouseButtons(Qt::LeftButton));

    _window->release();

    QVERIFY(_window->pressed() == false);

    _window->press  (button);
    _window->release(button);

    QCOMPARE(pressed .count(), 4);
    QCOMPARE(released.count(), 4);
    QCOMPARE(clicked .count(), 4);
}

// NOTE: The window gets the events of its viewport.
void TestWindow::mouse()
{
    _window->viewport()->setHoverEnabled(true);

    _window->setWheelEnabled(true);

    QSignalSpy entered      (_window, SIGNAL(entered      ()));
    QSignalSpy exited       (_window, SIGNAL(exited       ()));
    QSignalSpy hoverEntered (_window, SIGNAL(hoverEntered ()));
    QSignalSpy hoverExited  (_window, SIGNAL(hoverExited  ()));
    QSignalSpy position     (_window, SIGNAL(positionChanged(QQuickMouseEvent *)));
    QSignalSpy doubleClicked(_window, SIGNAL(doubleClicked  (QQuickMouseEvent *)));
    QSignalSpy wheeled      (_window, SIGNAL(wheeled(qreal)));

    _window->mouseMove(8, 8);
    _window->mouseMove(9, 8);

    _window->updateHover();

    QVERIFY(_window->hovered    ());
    QVERIFY(_window->hoverActive());

    _window->wheelUp();

    QTest::mouseDClick(_window, Qt::LeftButton, Qt::NoModifier, QPoint(8, 8));

    _window->clearHover();

    QVERIFY(_window->hoverActive() == false);

    QCOMPARE(entered     .count(), 1);
    QCOMPARE(hoverEntered.count(), 1);
    QCOMPARE(hoverExited .count(), 1);

    QVERIFY(position.count());

    QCOMPARE(doubleClicked.count(), 1);
    QCOMPARE(wheeled      .count(), 1);
}

void TestWindow::dragEvent()
{
    _window->setPosition(0, 0);

    _window->setDropEnabled(true);

    QSignalSpy entered(_window, SIGNAL(dragEntered(WDeclarativeDropEvent *)));
    QSignalSpy exited (_window, SIGNAL(dragExited (WDeclarativeDropEvent *)));

    QCursor::setPos(8, 8);

    _window->mouseMove(8, 8);

    _window->startDrag("a");

    _window->updateHover();

    QCOMPARE(entered.count(), 1);

    _window->keyPress(Qt::Key_Escape);

    QVERIFY(_window->dragAccepted() == false);
}

//-------------------------------------------------------------------------------------------------

void TestWindow::focus()
{
    _window->requestActivate();

    QTRY_VERIFY(_window->QWindow::isActive());

    QQuickItem parent;
    QQuickItem item;

    parent.setParentItem(_window->viewport());
    item  .setParentItem(&parent);

    item.setFocus(true);

    QVERIFY(_window->getFocus());

    QVERIFY(_window->activeFocusItem() == &item);

    // NOTE: The focus is in the item that we clear.
    _window->clearFocusItem(&parent);

    QVERIFY(_window->activeFocusItem() == _window->viewport());

    item.setFocus(true);

    QQuickItem other;

    _window->clearFocusItem(&other);

    QVERIFY(_window->activeFocusItem() == &item);

    _window->clearFocus();

    QVERIFY(_window->viewport()->hasFocus());

    _window->setFocus(false);

    QVERIFY(_window->viewport()->hasFocus() == false);
}

void TestWindow::keys()
{
    _window->requestActivate();

    QTRY_VERIFY(_window->QWindow::isActive());

    _window->setFocus(true);

    QSignalSpy pressed (_window, SIGNAL(viewportKeyPressed (WDeclarativeKeyEvent *)));
    QSignalSpy released(_window, SIGNAL(viewportKeyReleased(WDeclarativeKeyEvent *)));

    _window->keyClick(Qt::Key_A, Qt::NoModifier, 0);

    QCOMPARE(pressed .count(), 1);
    QCOMPARE(released.count(), 1);

    // NOTE: The viewport doesn't get a key that we accept.
    connect(_window, SIGNAL(keyPressed(WDeclarativeKeyEvent *)),
            this,    SLOT(onKey(WDeclarativeKeyEvent *)));

    _window->keyClick(Qt::Key_A, Qt::NoModifier, 0);

    QCOMPARE(pressed.count(), 1);
}

W_TEST(TestWindow)

#include "TestWindow.moc"
