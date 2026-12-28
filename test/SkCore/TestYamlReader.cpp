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
#include <WYamlReader>

// Test includes
#include <Test.h>

class TestYamlReader : public QObject
{
    Q_OBJECT

private slots:
    void node();

    void load_data();
    void load();

    void shuffled();

    void dump();

    void extractBool_data();
    void extractBool();

    void extractInt_data();
    void extractInt();

    void extractMsecs_data();
    void extractMsecs();

    void extractString();
    void extractDate  ();
    void extractList  ();

    void benchLoad();

private: // Functions
    QString toString(const WYamlNodeBase & node) const;
};

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestYamlReader::node()
{
    WYamlNode child("child");

    child.value = "1";

    WYamlNode node("node");

    node.append(child);

    QCOMPARE(node.key, QString("node"));

    QCOMPARE(node.at("child")->value, QString("1"));

    QVERIFY(node.at("none") == NULL);

    WYamlNode copy(node);

    node.clear();

    QVERIFY(node.children.isEmpty());

    QCOMPARE(copy.key, QString("node"));

    QCOMPARE(toString(copy), QString("child=1"));

    copy = node;

    QVERIFY(copy.children.isEmpty());
}

//-------------------------------------------------------------------------------------------------

void TestYamlReader::load_data()
{
    QTest::addColumn<QByteArray>("data");
    QTest::addColumn<QString>   ("result");

    QTest::newRow("empty")   << QByteArray("")                    << "";
    QTest::newRow("value")   << QByteArray("a: 1")                << "a=1";
    QTest::newRow("spaces")  << QByteArray("  a:   1\nb:2")       << "a=1 b=2";
    QTest::newRow("windows") << QByteArray("a: 1\r\nb: 2\r\n")    << "a=1 b=2";
    QTest::newRow("comment") << QByteArray("# a: 1\n\nb: 2")      << "b=2";
    QTest::newRow("invalid") << QByteArray("text\n: 1\nb: 2")     << "b=2";
    QTest::newRow("url")     << QByteArray("a: http://omega.gg")  << "a=http://omega.gg";

    QTest::newRow("unicode") << QByteArray("a: \xc3\xa9\xe2\x82\xac")
                             << QString::fromUtf8("a=\xc3\xa9\xe2\x82\xac");

    QTest::newRow("children") << QByteArray("a:\n  b: 1\n  c:\n    d: 2\n  e: 3\nf: 4")
                              << "a{b=1 c{d=2} e=3} f=4";

    QTest::newRow("children comment") << QByteArray("a: # comment\n  # comment\n  b: 1\nc: 2")
                                      << "a{b=1} c=2";

    QTest::newRow("paragraph") << QByteArray("a: |\n  b\n    c\n  d: 1\ne: 2")
                               << "a=b\n  c\nd: 1 e=2";

    QTest::newRow("line") << QByteArray("a: >\n  b\n  c\nd: 1") << "a=b c d=1";

    QTest::newRow("children blank")  << QByteArray("a:\n  b: 1\n\n  c: 2") << "a{b=1 c=2}";
    QTest::newRow("paragraph blank") << QByteArray("a: |\n  b\n\n  c")     << "a=b\n\nc";
    QTest::newRow("value empty")     << QByteArray("a:\nb: 1")             << "a= b=1";
}

void TestYamlReader::load()
{
    QFETCH(QByteArray, data);
    QFETCH(QString,    result);

    WYamlReader reader;

    // NOTE: A second load has to replace the first one.
    reader.load("old: 1");
    reader.load(data);

    // FIXME: A blank line ends the children and the paragraphs.
    QEXPECT_FAIL("children blank",  "Blank line in children",    Continue);
    QEXPECT_FAIL("paragraph blank", "Blank line in a paragraph", Continue);

    // FIXME: An empty value takes the next key as a child.
    QEXPECT_FAIL("value empty", "Empty value", Continue);

    QCOMPARE(toString(reader.node()), result);

    QCOMPARE(reader.count(), reader.node().children.count());

    QCOMPARE(toString(WYamlReader(data).node()), toString(reader.node()));
}

//-------------------------------------------------------------------------------------------------

void TestYamlReader::shuffled()
{
    WYamlReader reader("a: 1\nb: 2\nc: 3\nd: 4\ne: 5\nf: 6");

    WYamlNodeBase node;

    node.children = reader.node().shuffled(1);

    // NOTE: The order has to be the same on every platform.
    QCOMPARE(toString(node), QString("b=2 a=1 e=5 c=3 f=6 d=4"));

    QCOMPARE(toString(reader.node()), QString("a=1 b=2 c=3 d=4 e=5 f=6"));

    QVERIFY(WYamlNodeBase().shuffled(1).isEmpty());
}

void TestYamlReader::dump()
{
    QTest::ignoreMessage(QtDebugMsg, "[a]");
    QTest::ignoreMessage(QtDebugMsg, "    [b] [1]");
    QTest::ignoreMessage(QtDebugMsg, " ");

    WYamlReader("a:\n  b: 1").dump();
}

//-------------------------------------------------------------------------------------------------

void TestYamlReader::extractBool_data()
{
    QTest::addColumn<QByteArray>("data");
    QTest::addColumn<bool>      ("result");

    QTest::newRow("true")    << QByteArray("a: true")  << true;
    QTest::newRow("case")    << QByteArray("a: True")  << true;
    QTest::newRow("1")       << QByteArray("a: 1")     << true;
    QTest::newRow("false")   << QByteArray("a: false") << false;
    QTest::newRow("0")       << QByteArray("a: 0")     << false;
    QTest::newRow("invalid") << QByteArray("a: text")  << false;
    QTest::newRow("none")    << QByteArray("b: true")  << false;
}

void TestYamlReader::extractBool()
{
    QFETCH(QByteArray, data);
    QFETCH(bool,       result);

    QCOMPARE(WYamlReader(data).extractBool("a"), result);
}

void TestYamlReader::extractInt_data()
{
    QTest::addColumn<QByteArray>("data");
    QTest::addColumn<int>       ("result");

    QTest::newRow("positive") << QByteArray("a: 2147483647")  << INT_MAX;
    QTest::newRow("negative") << QByteArray("a: -2147483648") << INT_MIN;
    QTest::newRow("overflow") << QByteArray("a: 2147483648")  << 0;
    QTest::newRow("invalid")  << QByteArray("a: text")        << 0;
    QTest::newRow("none")     << QByteArray("b: 1")           << 5;
}

void TestYamlReader::extractInt()
{
    QFETCH(QByteArray, data);
    QFETCH(int,        result);

    QCOMPARE(WYamlReader(data).extractInt("a", 5), result);
}

void TestYamlReader::extractMsecs_data()
{
    QTest::addColumn<QByteArray>("data");
    QTest::addColumn<int>       ("result");

    QTest::newRow("seconds") << QByteArray("a: 2")            << 2000;
    QTest::newRow("msecs")   << QByteArray("a: 2.003")        << 2003;
    QTest::newRow("minutes") << QByteArray("a: 01:02.003")    << 62003;
    QTest::newRow("hours")   << QByteArray("a: 01:01:02.003") << 3662003;
    QTest::newRow("invalid") << QByteArray("a: 1:1:1:1")      << 5;
    QTest::newRow("none")    << QByteArray("b: 1")            << 5;
}

void TestYamlReader::extractMsecs()
{
    QFETCH(QByteArray, data);
    QFETCH(int,        result);

    QCOMPARE(WYamlReader(data).extractMsecs("a", 5), result);
}

//-------------------------------------------------------------------------------------------------

void TestYamlReader::extractString()
{
    WYamlReader reader("a: text");

    QCOMPARE(reader.extractString("a"), QString("text"));

    QCOMPARE(reader.at("a")->value, QString("text"));

    QVERIFY(reader.extractString("none").isNull());

    QVERIFY(reader.at("none") == NULL);
}

void TestYamlReader::extractDate()
{
    WYamlReader reader("a: 2026-12-28T10:20:30\nb: text");

    QCOMPARE(reader.extractDate("a"), QDateTime(QDate(2026, 12, 28), QTime(10, 20, 30)));

    QVERIFY(reader.extractDate("b")   .isValid() == false);
    QVERIFY(reader.extractDate("none").isValid() == false);
}

void TestYamlReader::extractList()
{
    WYamlReader reader("a: |\n  b\n  c");

    QCOMPARE(reader.extractList("a"), QStringList() << "b" << "c");

    // FIXME: We get a list with an empty string.
    QEXPECT_FAIL("", "List without a key", Continue);

    QCOMPARE(reader.extractList("none"), QStringList());
}

//-------------------------------------------------------------------------------------------------
// Benchmarks
//-------------------------------------------------------------------------------------------------

void TestYamlReader::benchLoad()
{
    QByteArray data;

    for (int i = 0; i < 100; i++)
    {
        data.append("item:\n  title: title\n  tags: |\n    a\n    b\n");
    }

    QBENCHMARK
    {
        WYamlReader reader(data);

        QCOMPARE(reader.count(), 100);
    }
}

//-------------------------------------------------------------------------------------------------
// Private functions
//-------------------------------------------------------------------------------------------------

QString TestYamlReader::toString(const WYamlNodeBase & node) const
{
    QStringList list;

    foreach (const WYamlNode & child, node.children)
    {
        if (child.children.isEmpty())
        {
             list.append(child.key + '=' + child.value);
        }
        else list.append(child.key + '{' + toString(child) + '}');
    }

    return list.join(' ');
}

W_TEST(TestYamlReader)

#include "TestYamlReader.moc"
