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
#include <WChapter>

// Test includes
#include <Test.h>

class TestChapter : public QObject
{
    Q_OBJECT

private slots:
    void properties();

    void compare();
};

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestChapter::properties()
{
    WChapter chapter;

    QCOMPARE(chapter.time(), -1);

    QVERIFY(chapter.isValid() == false);

    chapter.setTime (1000);
    chapter.setTitle(" a  b ");
    chapter.setCover("cover");

    QVERIFY(chapter.isValid());

    // NOTE: The title is always simplified.
    QCOMPARE(chapter.time (), 1000);
    QCOMPARE(chapter.title(), QString("a b"));
    QCOMPARE(chapter.cover(), QString("cover"));

    QVariantMap map = chapter.toMap();

    QCOMPARE(map.count(), 3);

    QCOMPARE(map.value("time") .toInt   (), 1000);
    QCOMPARE(map.value("title").toString(), QString("a b"));
    QCOMPARE(map.value("cover").toString(), QString("cover"));
}

void TestChapter::compare()
{
    WChapter chapter(1000);

    chapter.setTitle("title");
    chapter.setCover("cover");

    WChapter other = chapter;

    QVERIFY(other == chapter);

    other.setTitle("other");

    QVERIFY((other == chapter) == false);

    QCOMPARE(chapter.title(), QString("title"));

    other = chapter;

    QVERIFY(other == chapter);
}

W_TEST(TestChapter)

#include "TestChapter.moc"
