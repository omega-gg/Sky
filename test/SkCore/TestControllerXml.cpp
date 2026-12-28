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
// Qt includes
#include <QXmlStreamReader>
#include <QTemporaryFile>

// Sk includes
#include <WControllerXml>

// Test includes
#include <Test.h>

class TestControllerXml : public QObject
{
    Q_OBJECT

private slots:
    void loadFromFile();

    void firstElementDocument();
    void firstElement        ();

    void readNext();

    void readNextStartElement();

    void benchReadNextStartElement();
};

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestControllerXml::loadFromFile()
{
    QDomDocument document;

    QVERIFY(WControllerXml::loadFromFile(&document, "none") == false);

    QTemporaryFile file;

    QVERIFY(file.open());

    file.write("<a>1</a>");
    file.flush();

    QVERIFY(WControllerXml::loadFromFile(&document, file.fileName()));

    QCOMPARE(document.documentElement().text(), QString("1"));

    file.write("<");
    file.flush();

    QString error;

    QVERIFY(WControllerXml::loadFromFile(&document, file.fileName(), &error) == false);

    QVERIFY(error.isEmpty() == false);
}

//-------------------------------------------------------------------------------------------------

void TestControllerXml::firstElementDocument()
{
    QDomDocument document;

    document.setContent(QByteArray("<a><b id='1'>x</b><b id='2'>y</b></a>"));

    QCOMPARE(WControllerXml::firstElementFromName(document, "b").tagName(), QString("b"));

    QCOMPARE(WControllerXml::firstElementValue(document, "b"), QString("x"));

    QCOMPARE(WControllerXml::firstElementAttributes(document, "b").count(), 1);

    QCOMPARE(WControllerXml::firstElementAttribute(document, "b", "id"), QString("1"));

    QVERIFY(WControllerXml::firstElementFromName (document, "none")     .isNull());
    QVERIFY(WControllerXml::firstElementValue    (document, "none")     .isEmpty());
    QVERIFY(WControllerXml::firstElementAttribute(document, "b", "none").isEmpty());
}

void TestControllerXml::firstElement()
{
    QDomDocument document;

    document.setContent(QByteArray("<a><b>x</b><c><b id='2'>y</b></c></a>"));

    QDomElement element = WControllerXml::firstElementFromName(document, "c");

    // NOTE: We only search inside the element.
    QCOMPARE(WControllerXml::firstElementValue(element, "b"), QString("y"));

    QCOMPARE(WControllerXml::firstElementAttributes(element, "b").count(), 1);

    QCOMPARE(WControllerXml::firstElementAttribute(element, "b", "id"), QString("2"));

    QVERIFY(WControllerXml::firstElementFromName (element, "a")        .isNull());
    QVERIFY(WControllerXml::firstElementAttribute(element, "b", "none").isEmpty());
}

//-------------------------------------------------------------------------------------------------

void TestControllerXml::readNext()
{
    QXmlStreamReader stream("<a><b>-1</b><b>4294967295</b><b>-9000000000</b><b>1.5</b><b>-2.25</b>"
                            "<b>a &amp; \xc3\xa9</b><b>http://omega.gg/a%20b?c=1&amp;d=2</b>"
                            "<b>1000000000</b><b>0</b><b/></a>");

    WControllerXml::readNextStartElement(&stream, "b");
    QCOMPARE(WControllerXml::readNextInt(&stream), -1);

    WControllerXml::readNextStartElement(&stream, "b");
    QCOMPARE(WControllerXml::readNextUInt(&stream), UINT_MAX);

    WControllerXml::readNextStartElement(&stream, "b");
    QCOMPARE(WControllerXml::readNextInt64(&stream), Q_INT64_C(-9000000000));

    WControllerXml::readNextStartElement(&stream, "b");
    QCOMPARE(WControllerXml::readNextFloat(&stream), 1.5f);

    WControllerXml::readNextStartElement(&stream, "b");
    QCOMPARE(WControllerXml::readNextDouble(&stream), -2.25);

    WControllerXml::readNextStartElement(&stream, "b");
    QCOMPARE(WControllerXml::readNextString(&stream), QString::fromUtf8("a & \xc3\xa9"));

    WControllerXml::readNextStartElement(&stream, "b");
    QCOMPARE(WControllerXml::readNextUrl(&stream), QUrl("http://omega.gg/a%20b?c=1&d=2"));

    WControllerXml::readNextStartElement(&stream, "b");
    QCOMPARE(WControllerXml::readNextDate(&stream).toMSecsSinceEpoch(),
             Q_INT64_C(1000000000000));

    // NOTE: Zero means that we have no date.
    WControllerXml::readNextStartElement(&stream, "b");
    QVERIFY(WControllerXml::readNextDate(&stream).isValid() == false);

    WControllerXml::readNextStartElement(&stream, "b");
    QVERIFY(WControllerXml::readNextString(&stream).isEmpty());
}

void TestControllerXml::readNextStartElement()
{
    QXmlStreamReader stream("<a><b/><c/></a>");

    QVERIFY(WControllerXml::readNextStartElement(&stream, "c"));

    // NOTE: We never go back.
    QVERIFY(WControllerXml::readNextStartElement(&stream, "b") == false);
}

//-------------------------------------------------------------------------------------------------
// Benchmarks
//-------------------------------------------------------------------------------------------------

void TestControllerXml::benchReadNextStartElement()
{
    QByteArray data = "<a>" + QByteArray("<b>text</b>").repeated(100) + "<c/></a>";

    QBENCHMARK
    {
        QXmlStreamReader stream(data);

        WControllerXml::readNextStartElement(&stream, "c");
    }
}

W_TEST(TestControllerXml)

#include "TestControllerXml.moc"
