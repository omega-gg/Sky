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
#include <WModelList>

// Test includes
#include <Test.h>
#include "TestModel.h"

//-------------------------------------------------------------------------------------------------
// TestModelList
//-------------------------------------------------------------------------------------------------

class TestModelList : public QObject
{
    Q_OBJECT

private slots:
    void create();
    void titles();
};

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestModelList::create()
{
    WModelList model;

    QCOMPARE(model.rowCount(), 0);

    QVERIFY(model.titles().isEmpty());

    QVERIFY(model.titleAt(0).isNull());

    QCOMPARE(model.roleNames().value(WModelList::RoleTitle), QByteArray("title"));
}

void TestModelList::titles()
{
    WModelList model;

    QAbstractItemModelTester tester(&model);

    QSignalSpy spy(&model, SIGNAL(titlesChanged()));

    for (int i = 0; i < 2; i++) model.setTitles(QStringList() << "a" << "b");

    QCOMPARE(model.titles(), QStringList() << "a" << "b");

    QCOMPARE(modelText(model, WModelList::RoleTitle), QString("a b"));

    QCOMPARE(spy.count(), 1);

    QCOMPARE(model.titleAt(1), QString("b"));

    QVERIFY(model.titleAt(-1).isNull());
    QVERIFY(model.titleAt(2) .isNull());

    QVERIFY(model.data(QModelIndex(),  WModelList::RoleTitle).isValid() == false);
    QVERIFY(model.data(model.index(0), Qt::DisplayRole)      .isValid() == false);

    model.clear();

    QCOMPARE(model.rowCount(), 0);

    QCOMPARE(spy.count(), 2);
}

W_TEST(TestModelList)

#include "TestModelList.moc"
