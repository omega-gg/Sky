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

// Test includes
#include "TestQml.h"

//-------------------------------------------------------------------------------------------------
// TestScrollList
//-------------------------------------------------------------------------------------------------

class TestScrollList : public TestQml
{
    Q_OBJECT

public:
    TestScrollList() : TestQml("components") {}

private slots:
    void init();

    void create();

    void benchScroll();
};

//-------------------------------------------------------------------------------------------------
// Private slots
//-------------------------------------------------------------------------------------------------

void TestScrollList::init()
{
    load("ScrollList"
         "{"
         "    width: 200; height: 200;"

         "    list.itemSize: 20;"

         "    model: ListModel"
         "    {"
         "        Component.onCompleted: { for (var i = 0; i < 1000; i++) append({ 'title': i }) }"
         "    }"

         "    delegate: Text { height: 20; text: title }"
         "}");
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestScrollList::create()
{
    QCOMPARE(run("count").toInt(), 1000);

    QCOMPARE(run("contentHeight").toInt(), 20000);

    QCOMPARE(run("atTop")   .toBool(), true);
    QCOMPARE(run("atBottom").toBool(), false);
}

void TestScrollList::benchScroll()
{
    QBENCHMARK
    {
        run("scrollToTop()");

        run("for (var i = 0; i < 100; i++) scrollDown(5)");
    }

    QCOMPARE(run("value").toInt(), 10000);

    // NOTE: The list only creates the items around the visible ones.
    QVERIFY(run("list.children.length").toInt() < 20);
}

W_TEST(TestScrollList)

#include "TestScrollList.moc"
