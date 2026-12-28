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
#include <WListId>

// Test includes
#include <Test.h>

class TestListId : public QObject
{
    Q_OBJECT

private slots:
    void generateId();
    void insertId  ();

    void removeAt ();
    void removeOne();
    void clear    ();

    void takeAt ();
    void indexOf();

    void benchGenerateId();

private: // Functions
    WListId create(int count) const;
};

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestListId::generateId()
{
    WListId list = create(3);

    QCOMPARE(list.at(0), 1);
    QCOMPARE(list.at(2), 3);

    // NOTE: We reuse the first id available.
    list.removeOne(2);

    QCOMPARE(list.generateId(), 2);
    QCOMPARE(list.generateId(), 4);

    WListId ports;

    QCOMPARE(ports.generateId(8080), 8080);
    QCOMPARE(ports.generateId(8080), 8081);
    QCOMPARE(ports.generateId(80),   80);
}

void TestListId::insertId()
{
    WListId list;

    QVERIFY(list.insertId(5));
    QVERIFY(list.insertId(1));
    QVERIFY(list.insertId(3));

    QVERIFY(list.insertId(3) == false);

    // NOTE: The ids are sorted.
    QCOMPARE(list.at(0), 1);
    QCOMPARE(list.at(1), 3);
    QCOMPARE(list.at(2), 5);
}

//-------------------------------------------------------------------------------------------------

void TestListId::removeAt()
{
    WListId list = create(3);

    list.removeAt(0);

    QCOMPARE(list.at(0), 2);
}

void TestListId::removeOne()
{
    WListId list = create(3);

    QVERIFY(list.removeOne(2));

    QVERIFY(list.removeOne(2) == false);

    QCOMPARE(list.at(1), 3);
}

void TestListId::clear()
{
    WListId list = create(3);

    list.clear();

    QCOMPARE(list.indexOf(1), -1);

    QCOMPARE(list.generateId(), 1);
}

//-------------------------------------------------------------------------------------------------

void TestListId::takeAt()
{
    WListId list = create(3);

    QCOMPARE(list.takeAt(1), 2);

    QCOMPARE(list.at(1), 3);
}

void TestListId::indexOf()
{
    WListId list = create(3);

    QCOMPARE(list.indexOf(3), 2);
    QCOMPARE(list.indexOf(4), -1);
}

//-------------------------------------------------------------------------------------------------
// Benchmarks
//-------------------------------------------------------------------------------------------------

void TestListId::benchGenerateId()
{
    QBENCHMARK
    {
        create(100);
    }
}

//-------------------------------------------------------------------------------------------------
// Private functions
//-------------------------------------------------------------------------------------------------

WListId TestListId::create(int count) const
{
    WListId list;

    for (int i = 0; i < count; i++)
    {
        list.generateId();
    }

    return list;
}

W_TEST(TestListId)

#include "TestListId.moc"
