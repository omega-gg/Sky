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
#include <WDeclarativeScannerHover>

// Test includes
#include <Test.h>
#include <TestItem.h>

//-------------------------------------------------------------------------------------------------
// TestDeclarativeScannerHover
//-------------------------------------------------------------------------------------------------

class TestDeclarativeScannerHover : public QObject
{
    Q_OBJECT

private slots:
    void init   ();
    void cleanup();

    void apply();
    void color();

private: // Functions
    void applyRect(int x, int y, int width, int height);

private: // Variables
    TestItem * _view;

    WDeclarativeScannerHover * _item;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

void TestDeclarativeScannerHover::applyRect(int x, int y, int width, int height)
{
    _item->apply(QPointF(x, y),          QPointF(x + width, y),
                 QPointF(x, y + height), QPointF(x + width, y + height));
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestDeclarativeScannerHover::init()
{
    _view = new TestItem;
    _item = new WDeclarativeScannerHover;

    _view->add(_item);

    _item->setColor(Qt::red);
}

void TestDeclarativeScannerHover::cleanup()
{
    delete _item;
    delete _view;
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeScannerHover::apply()
{
    QSignalSpy spy(_item, SIGNAL(activeChanged()));

    QVERIFY(_item->isActive() == false);

    QCOMPARE(_view->pixel(4, 4), QColor(Qt::white));

    for (int i = 0; i < 2; i++) applyRect(2, 2, 5, 5);

    QVERIFY(_item->isActive());

    QCOMPARE(_view->pixel( 4,  4), QColor(Qt::red));
    QCOMPARE(_view->pixel(12, 12), QColor(Qt::white));

    applyRect(10, 10, 5, 5);

    QCOMPARE(_view->pixel( 4,  4), QColor(Qt::white));
    QCOMPARE(_view->pixel(12, 12), QColor(Qt::red));

    QCOMPARE(spy.count(), 1);

    for (int i = 0; i < 2; i++) _item->clear();

    QVERIFY(_item->isActive() == false);

    QCOMPARE(_view->pixel(12, 12), QColor(Qt::white));

    QCOMPARE(spy.count(), 2);
}

void TestDeclarativeScannerHover::color()
{
    applyRect(2, 2, 5, 5);

    QCOMPARE(_view->pixel(4, 4), QColor(Qt::red));

    QSignalSpy spy(_item, SIGNAL(colorChanged()));

    for (int i = 0; i < 2; i++) _item->setColor(Qt::blue);

    QCOMPARE(_item->color(), QColor(Qt::blue));

    QCOMPARE(_view->pixel(4, 4), QColor(Qt::blue));

    QCOMPARE(spy.count(), 1);
}

W_TEST(TestDeclarativeScannerHover)

#include "TestDeclarativeScannerHover.moc"
