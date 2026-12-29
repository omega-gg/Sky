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

// Qt includes
#include <QPainter>

// Sk includes
#include <WAbstractThreadAction>
#include <WBarcodeReader>
#include <WBarcodeWriter>

// Test includes
#include <Test.h>

//-------------------------------------------------------------------------------------------------
// TestBarcodeReader
//-------------------------------------------------------------------------------------------------

class TestBarcodeReader : public QObject
{
    Q_OBJECT

private slots:
    void init();

    void read_data();
    void read     ();

    void readEmpty  ();
    void readFormats();

    void benchRead();

    void reads();

    void readFile();

    void scan_data();
    void scan     ();

    void scanEmpty    ();
    void scanPrecision();

    void benchScan();

    void startRead_data();
    void startRead     ();

    void startReadFile();
    void startScan    ();

private: // Functions
    // NOTE: A white image with a code of 100x100.
    QImage create(int x, int y, const QString & text = "a");

    void draw(QImage * image, int x, int y, const QString & text);

private slots: // Functions
    void onRead(const QString        & text);
    void onScan(const WBarcodeResult & result);

private: // Variables
    WBarcodeResult _result;

    int _count;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

QImage TestBarcodeReader::create(int x, int y, const QString & text)
{
    QImage image(400, 300, QImage::Format_RGB32);

    image.fill(Qt::white);

    draw(&image, x, y, text);

    return image;
}

void TestBarcodeReader::draw(QImage * image, int x, int y, const QString & text)
{
    // NOTE: This one is 25x25 with its margins.
    QImage code = WBarcodeWriter::write(text, WBarcodeWriter::Text, QString(), 2).image;

    QPainter painter(image);

    painter.drawImage(QRect(x, y, 100, 100), code);
}

void TestBarcodeReader::onRead(const QString & text)
{
    _result.text = text;

    _count++;
}

void TestBarcodeReader::onScan(const WBarcodeResult & result)
{
    _result = result;

    _count++;
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestBarcodeReader::init()
{
    _result = WBarcodeResult();

    _count = 0;
}

//-------------------------------------------------------------------------------------------------

void TestBarcodeReader::read_data()
{
    QTest::addColumn<int>("format");

    QTest::newRow("rgb32")     << int(QImage::Format_RGB32);
    QTest::newRow("argb32")    << int(QImage::Format_ARGB32);
    QTest::newRow("rgb888")    << int(QImage::Format_RGB888);
    QTest::newRow("rgba8888")  << int(QImage::Format_RGBA8888);
    QTest::newRow("grayscale") << int(QImage::Format_Grayscale8);
    QTest::newRow("mono")      << int(QImage::Format_Mono);
}

void TestBarcodeReader::read()
{
    QFETCH(int, format);

    QImage image = create(150, 100).convertToFormat(static_cast<QImage::Format> (format));

    QCOMPARE(WBarcodeReader::read(image), QString("a"));

    QCOMPARE(WBarcodeReader::reads(image), QStringList("a"));

    QCOMPARE(WBarcodeReader::scan(image, 200, 150).text, QString("a"));
}

void TestBarcodeReader::readEmpty()
{
    QImage image(100, 100, QImage::Format_RGB32);

    image.fill(Qt::white);

    QVERIFY(WBarcodeReader::read(QImage()).isEmpty());
    QVERIFY(WBarcodeReader::read(image)   .isEmpty());

    QVERIFY(WBarcodeReader::reads(QImage()).isEmpty());
    QVERIFY(WBarcodeReader::reads(image)   .isEmpty());
}

void TestBarcodeReader::readFormats()
{
    QImage image = create(150, 100);

    QCOMPARE(WBarcodeReader::read(image, WBarcodeReader::QRCode), QString("a"));

    QVERIFY(WBarcodeReader::read (image, WBarcodeReader::OneDCodes).isEmpty());
    QVERIFY(WBarcodeReader::reads(image, WBarcodeReader::Aztec)    .isEmpty());

    QVERIFY(WBarcodeReader::scan(image, 200, 150, 1, WBarcodeReader::EAN13).text.isEmpty());
}

void TestBarcodeReader::benchRead()
{
    QImage image = create(150, 100);

    QBENCHMARK
    {
        WBarcodeReader::read(image, WBarcodeReader::QRCode);
    }
}

void TestBarcodeReader::reads()
{
    QImage image = create(20, 100, "a");

    draw(&image, 260, 100, "b");

    QStringList list = WBarcodeReader::reads(image);

    list.sort();

    QCOMPARE(list, QStringList() << "a" << "b");
}

void TestBarcodeReader::readFile()
{
    QTemporaryDir dir;

    QString fileName = dir.filePath("a.png");

    QVERIFY(create(150, 100).save(fileName));

    QCOMPARE(WBarcodeReader::readFile(fileName), QString("a"));

    QVERIFY(WBarcodeReader::readFile(dir.filePath("none.png")).isEmpty());
}

//-------------------------------------------------------------------------------------------------

void TestBarcodeReader::scan_data()
{
    QTest::addColumn<QPoint>("code");
    QTest::addColumn<QPoint>("position");
    QTest::addColumn<int>   ("size");
    QTest::addColumn<bool>  ("result");

    QTest::newRow("center")  << QPoint(150, 100) << QPoint(200, 150) <<  1 << true;
    QTest::newRow("corner")  << QPoint(150, 100) << QPoint(162, 112) <<  1 << true;
    QTest::newRow("outside") << QPoint(150, 100) << QPoint(140, 150) <<  1 << false;
    QTest::newRow("size")    << QPoint(150, 100) << QPoint(140, 150) << 60 << true;

    // NOTE: These are at the borders of the image.
    QTest::newRow("topLeft")     << QPoint(  0,   0) << QPoint( 50,  50) << 1 << true;
    QTest::newRow("bottomRight") << QPoint(300, 200) << QPoint(350, 250) << 1 << true;
}

void TestBarcodeReader::scan()
{
    QFETCH(QPoint, code);
    QFETCH(QPoint, position);
    QFETCH(int,    size);
    QFETCH(bool,   result);

    WBarcodeResult scan = WBarcodeReader::scan(create(code.x(), code.y()),
                                               position.x(), position.y(), size);

    QCOMPARE(scan.text, (result) ? QString("a") : QString());

    if (result == false)
    {
        QCOMPARE(scan.rect, QRect());

        return;
    }

    // NOTE: We remove the margins, that's 8 pixels on each side.
    QRect rect = QRect(code, QSize(100, 100)).adjusted(8, 8, -8, -8);

    // NOTE: The position can be off by a few pixels.
    QVERIFY(rect.adjusted(-3, -3, 3, 3).contains(scan.rect));

    QVERIFY(scan.rect.contains(rect.adjusted(3, 3, -3, -3)));

    QVERIFY((scan.topLeft     - rect.topLeft    ()).manhattanLength() < 7);
    QVERIFY((scan.topRight    - rect.topRight   ()).manhattanLength() < 7);
    QVERIFY((scan.bottomLeft  - rect.bottomLeft ()).manhattanLength() < 7);
    QVERIFY((scan.bottomRight - rect.bottomRight()).manhattanLength() < 7);
}

void TestBarcodeReader::scanEmpty()
{
    QImage image(100, 100, QImage::Format_RGB32);

    image.fill(Qt::white);

    QVERIFY(WBarcodeReader::scan(QImage(), 50, 50).text.isEmpty());
    QVERIFY(WBarcodeReader::scan(image,    50, 50).text.isEmpty());
}

void TestBarcodeReader::scanPrecision()
{
    QImage image = create(150, 100);

    for (int i = 1; i < 8; i++)
    {
        QCOMPARE(WBarcodeReader::scan(image, 200, 150, 1, WBarcodeReader::Any, i).text,
                 QString("a"));
    }

    QVERIFY(WBarcodeReader::scan(image, 200, 150, 1, WBarcodeReader::Any, 0).text.isEmpty());
}

void TestBarcodeReader::benchScan()
{
    QImage image = create(150, 100);

    QBENCHMARK
    {
        WBarcodeReader::scan(image, 200, 150, 1, WBarcodeReader::QRCode);
    }
}

//-------------------------------------------------------------------------------------------------

void TestBarcodeReader::startRead_data()
{
    QTest::addColumn<QRect>  ("target");
    QTest::addColumn<int>    ("rotate");
    QTest::addColumn<bool>   ("mirror");
    QTest::addColumn<QString>("text");

    // NOTE: The target is applied after the rotation.
    QTest::newRow("image")  << QRect()                  <<  0 << false << "a";
    QTest::newRow("rotate") << QRect()                  << 90 << false << "a";
    QTest::newRow("mirror") << QRect()                  <<  0 << true  << "a";
    QTest::newRow("target") << QRect(  0, 80, 150, 140) <<  0 << false << "a";
    QTest::newRow("other")  << QRect(200, 80, 150, 140) <<  0 << false << "";
    QTest::newRow("both")   << QRect( 80,  0, 140, 150) << 90 << false << "a";
}

void TestBarcodeReader::startRead()
{
    QFETCH(QRect,   target);
    QFETCH(int,     rotate);
    QFETCH(bool,    mirror);
    QFETCH(QString, text);

    WBarcodeReader::startRead(create(20, 100), WBarcodeReader::Any,
                              this, SLOT(onRead(const QString &)), target, rotate, mirror);

    QTRY_COMPARE(_count, 1);

    QCOMPARE(_result.text, text);
}

void TestBarcodeReader::startReadFile()
{
    QTemporaryDir dir;

    QString fileName = dir.filePath("a.png");

    QVERIFY(create(150, 100).save(fileName));

    WBarcodeReader::startReadFile(fileName, WBarcodeReader::Any,
                                  this, SLOT(onRead(const QString &)));

    QTRY_COMPARE(_count, 1);

    QCOMPARE(_result.text, QString("a"));
}

void TestBarcodeReader::startScan()
{
    QImage image = create(150, 100);

    WBarcodeReader::startScan(image, 200, 150, 1, WBarcodeReader::Any,
                              this, SLOT(onScan(const WBarcodeResult &)));

    QTRY_COMPARE(_count, 1);

    QCOMPARE(_result.text, QString("a"));

    QCOMPARE(_result.rect, WBarcodeReader::scan(image, 200, 150).rect);
}

W_TEST(TestBarcodeReader)

#include "TestBarcodeReader.moc"
