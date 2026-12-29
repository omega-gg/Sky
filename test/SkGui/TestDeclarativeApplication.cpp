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
#include <WDeclarativeApplication>

// Test includes
#include <Test.h>

//-------------------------------------------------------------------------------------------------
// TestDeclarativeApplication
//-------------------------------------------------------------------------------------------------

class TestDeclarativeApplication : public QObject
{
    Q_OBJECT

private slots:
    void children();
};

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestDeclarativeApplication::children()
{
    QPointer<QObject> objectA = new QObject;
    QPointer<QObject> objectB = new QObject;

    {
        WDeclarativeApplication application;

        QQmlListProperty<QObject> list = application.children();

        list.append(&list, objectA);

        QCOMPARE(static_cast<int> (list.count(&list)), 1);

        QVERIFY(list.at(&list, 0) == objectA);

        list.clear(&list);

        QCOMPARE(static_cast<int> (list.count(&list)), 0);

        QVERIFY(objectA.isNull());

        list.append(&list, objectB);
    }

    // NOTE: The application deletes its items.
    QVERIFY(objectB.isNull());
}

W_TEST(TestDeclarativeApplication)

#include "TestDeclarativeApplication.moc"
