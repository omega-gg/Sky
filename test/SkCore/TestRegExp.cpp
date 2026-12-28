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
#include <WRegExp>

// Test includes
#include <Test.h>

class TestRegExp : public QObject
{
    Q_OBJECT

private slots:
    void exactMatch ();
    void indexIn    ();
    void lastIndexIn();

    void cap();

    void fromVariant();

    void copy ();
    void equal();

    void caseSensitivity();
};

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestRegExp::exactMatch()
{
    WRegExp regExp("^[a-z]+$");

    QVERIFY(regExp.exactMatch("abc"));

    QVERIFY(regExp.exactMatch("abc1") == false);
    QVERIFY(regExp.exactMatch("")     == false);
}

void TestRegExp::indexIn()
{
    WRegExp regExp("[0-9]+");

    QCOMPARE(regExp.indexIn("ab12cd345"), 2);

    QCOMPARE(regExp.matchedLength(), 2);

    QCOMPARE(regExp.indexIn("ab12cd345", 4), 6);

    QCOMPARE(regExp.matchedLength(), 3);

    QCOMPARE(regExp.indexIn("abc"), -1);
}

void TestRegExp::lastIndexIn()
{
    WRegExp regExp("[0-9]");

    QCOMPARE(regExp.lastIndexIn("a1b2c"), 3);

    QCOMPARE(regExp.cap(0), QString("2"));

    QCOMPARE(regExp.lastIndexIn("a1b2c", 2), 1);

    QCOMPARE(regExp.lastIndexIn("abc"), -1);
}

//-------------------------------------------------------------------------------------------------

void TestRegExp::cap()
{
    WRegExp regExp("([a-z]+)=([0-9]+)");

    QVERIFY(regExp.cap(0).isEmpty());

    regExp.indexIn("- a=12");

    QCOMPARE(regExp.cap(0), QString("a=12"));
    QCOMPARE(regExp.cap(2), QString("12"));

    QVERIFY(regExp.cap(3).isEmpty());

    QCOMPARE(regExp.capturedTexts(), QStringList() << "a=12" << "a" << "12");
}

//-------------------------------------------------------------------------------------------------

void TestRegExp::fromVariant()
{
    QVariant variant = QRegularExpression("[a-z]");

    QVERIFY(WRegExp::isRegExp(variant));

    QVERIFY(WRegExp::isRegExp("[a-z]") == false);

    QCOMPARE(WRegExp::fromVariant(variant).pattern(), QString("[a-z]"));
}

//-------------------------------------------------------------------------------------------------

void TestRegExp::copy()
{
    WRegExp regExp("[0-9]");

    regExp.indexIn("a1");

    WRegExp other(regExp);

    // NOTE: The match is copied too.
    QCOMPARE(other.cap(0), QString("1"));

    QRegularExpression expression("[a-z]");

    other = expression;

    QCOMPARE(other.pattern(), QString("[a-z]"));

    QVERIFY(other.cap(0).isEmpty());

    QCOMPARE(WRegExp(expression).pattern(), QString("[a-z]"));
}

void TestRegExp::equal()
{
    WRegExp regExp("a");

    QVERIFY(regExp == WRegExp("a"));
    QVERIFY(regExp == QRegularExpression("a"));

    QVERIFY((regExp == WRegExp("b"))                      == false);
    QVERIFY((regExp == WRegExp("a", Qt::CaseInsensitive)) == false);

    QVERIFY((WRegExp() == regExp) == false);
}

//-------------------------------------------------------------------------------------------------

void TestRegExp::caseSensitivity()
{
    WRegExp regExp("a", Qt::CaseInsensitive);

    QCOMPARE(regExp.caseSensitivity(), Qt::CaseInsensitive);

    QCOMPARE(regExp.indexIn("bA"), 1);

    regExp.setCaseSensitivity(Qt::CaseSensitive);

    QCOMPARE(regExp.caseSensitivity(), Qt::CaseSensitive);

    QCOMPARE(regExp.indexIn("bA"), -1);
}

W_TEST(TestRegExp)

#include "TestRegExp.moc"
