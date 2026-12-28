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
#include <WSubtitle>

// Test includes
#include <Test.h>

class TestSubtitle : public QObject
{
    Q_OBJECT

private slots:
    void properties();

    void compare();
};

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestSubtitle::properties()
{
    WSubtitle subtitle;

    QVERIFY(subtitle.isValid() == false);

    subtitle.setSource("source");
    subtitle.setTitle (" a  b ");

    QVERIFY(subtitle.isValid());

    // NOTE: The title is always simplified.
    QCOMPARE(subtitle.source(), QString("source"));
    QCOMPARE(subtitle.title (), QString("a b"));

    QVariantMap map = subtitle.toMap();

    QCOMPARE(map.count(), 2);

    QCOMPARE(map.value("source").toString(), QString("source"));
    QCOMPARE(map.value("title") .toString(), QString("a b"));
}

void TestSubtitle::compare()
{
    WSubtitle subtitle("source", "title");

    WSubtitle other = subtitle;

    QVERIFY(other == subtitle);

    other.setSource("other");

    QVERIFY((other == subtitle) == false);

    QCOMPARE(subtitle.source(), QString("source"));

    other = subtitle;

    QVERIFY(other == subtitle);
}

W_TEST(TestSubtitle)

#include "TestSubtitle.moc"
