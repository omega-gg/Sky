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
#include <QPainter>

// Sk includes
#include <WDeclarativeApplication>
#include <WDeclarativeBorders>
#include <WDeclarativeItem>
#include <WDeclarativeItemPaint>
#include <WDeclarativeMouseWatcher>

// Test includes
#include <Test.h>
#include "TestItem.h"

//-------------------------------------------------------------------------------------------------
// TestItemPaint
//-------------------------------------------------------------------------------------------------

class TestItemPaint : public WDeclarativeItemPaint
{
public: // QQuickPaintedItem implementation
    /* virtual */ void paint(QPainter * painter)
    {
        painter->fillRect(boundingRect(), Qt::red);
    }
};

//-------------------------------------------------------------------------------------------------
// TestDeclarativeItem
//-------------------------------------------------------------------------------------------------

class TestDeclarativeItem : public QObject
{
    Q_OBJECT

private slots:
    void item     ();
    void itemPaint();

    void application();

    void borders();

    void mouseWatcher();
};

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestDeclarativeItem::item()
{
    TestItem view;

    WDeclarativeItem item;

    QVERIFY(item.view() == NULL);

    QCOMPARE(item.ratioPixel(), 1.0);

    QCOMPARE(item.sizeRatio(2, 4),        QSize(2, 4));
    QCOMPARE(item.sizeRatio(QSize(2, 4)), QSize(2, 4));

    QSignalSpy spy(&item, SIGNAL(viewChanged()));

    view.add(&item);

    QCOMPARE(item.view(), &view);

    QCOMPARE(spy.count(), 1);

    qreal ratio = view.ratioPixel();

    QCOMPARE(item.ratioPixel(), ratio);

    QCOMPARE(item.sizeRatio(2, 4),        QSize(2 * ratio, 4 * ratio));
    QCOMPARE(item.sizeRatio(QSize(2, 4)), QSize(2 * ratio, 4 * ratio));

    emit view.ratioPixelChanged();

    item.setParentItem(NULL);

    QVERIFY(item.view() == NULL);

    QCOMPARE(spy.count(), 2);
}

void TestDeclarativeItem::itemPaint()
{
    TestItem view;

    TestItemPaint item;

    QVERIFY(item.view() == NULL);

    QCOMPARE(item.antialiasing(), false);
    QCOMPARE(item.mipmap      (), false);

    item.setVisible(false);

    view.add(&item, 8, 8);

    QCOMPARE(item.view(), &view);

    QCOMPARE(view.pixel(4, 4), QColor(Qt::white));

    item.setVisible(true);

    QCOMPARE(view.pixel( 4,  4), QColor(Qt::red));
    QCOMPARE(view.pixel(12, 12), QColor(Qt::white));
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeItem::application()
{
    WDeclarativeApplication * application = new WDeclarativeApplication;

    QQmlListProperty<QObject> children = application->children();

    QPointer<QObject> objectA = new QObject;
    QPointer<QObject> objectB = new QObject;

    children.append(&children, objectA);

    QCOMPARE(children.count(&children), 1);

    QCOMPARE(children.at(&children, 0), objectA.data());

    children.clear(&children);

    QCOMPARE(children.count(&children), 0);

    QVERIFY(objectA.isNull());

    // NOTE: The application deletes its children.
    children.append(&children, objectB);

    delete application;

    QVERIFY(objectB.isNull());
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeItem::borders()
{
    TestItem view;

    WDeclarativeBorders borders;

    view.add(&borders);

    QSignalSpy spyLeft  (&borders, SIGNAL(leftChanged  ()));
    QSignalSpy spyRight (&borders, SIGNAL(rightChanged ()));
    QSignalSpy spyTop   (&borders, SIGNAL(topChanged   ()));
    QSignalSpy spyBottom(&borders, SIGNAL(bottomChanged()));
    QSignalSpy spyColor (&borders, SIGNAL(colorChanged ()));

    // NOTE: The software renderer doesn't draw the borders, but we go through each update.
    view.grabWindow();

    for (int i = 0; i < 2; i++) borders.setTop(1);

    view.grabWindow();

    for (int i = 0; i < 2; i++) borders.setBottom(2);

    view.grabWindow();

    for (int i = 0; i < 2; i++) borders.setRight(3);

    view.grabWindow();

    for (int i = 0; i < 2; i++) borders.setLeft(4);

    for (int i = 0; i < 2; i++) borders.setColor(Qt::red);

    view.grabWindow();

    borders.setSize(QSizeF(8, 8));

    view.grabWindow();

    QCOMPARE(borders.top   (), 1.0);
    QCOMPARE(borders.bottom(), 2.0);
    QCOMPARE(borders.right (), 3.0);
    QCOMPARE(borders.left  (), 4.0);

    QCOMPARE(borders.color(), QColor(Qt::red));

    QCOMPARE(spyTop   .count(), 1);
    QCOMPARE(spyBottom.count(), 1);
    QCOMPARE(spyRight .count(), 1);
    QCOMPARE(spyLeft  .count(), 1);
    QCOMPARE(spyColor .count(), 1);
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeItem::mouseWatcher()
{
    TestItem view;

    WDeclarativeMouseWatcher watcher;

    view.add(&watcher);

    QCOMPARE(watcher.acceptedButtons(), Qt::LeftButton);

    QSignalSpy spyButtons (&watcher, SIGNAL(acceptedButtonsChanged()));
    QSignalSpy spyPressed (&watcher, SIGNAL(pressed               ()));
    QSignalSpy spyReleased(&watcher, SIGNAL(released              ()));

    for (int i = 0; i < 2; i++) watcher.setAcceptedButtons(Qt::LeftButton | Qt::RightButton);

    QCOMPARE(spyButtons.count(), 1);

    // NOTE: The view tells us about the release because we ignore the event.
    for (int i = 1; i < 3; i++)
    {
        QTest::mousePress(&view, Qt::LeftButton, Qt::NoModifier, QPoint(4, 4));

        QCOMPARE(spyPressed .count(), i);
        QCOMPARE(spyReleased.count(), i - 1);

        QTest::mouseRelease(&view, Qt::LeftButton, Qt::NoModifier, QPoint(4, 4));

        QCOMPARE(spyReleased.count(), i);
    }
}

W_TEST(TestDeclarativeItem)

#include "TestDeclarativeItem.moc"
