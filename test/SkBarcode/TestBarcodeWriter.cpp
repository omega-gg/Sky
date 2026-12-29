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
#include <WControllerApplication>
#include <WUnzipper>

// Test includes
#include <Test.h>

//-------------------------------------------------------------------------------------------------
// TestBarcodeWriter
//-------------------------------------------------------------------------------------------------

class TestBarcodeWriter : public QObject
{
    Q_OBJECT

private slots:
    void init();

    void encode_data();
    void encode     ();

    void write_data();
    void write     ();

    void writeMargins();
    void writeEmpty  ();
    void writeLong   ();

    void benchWrite();

    void writeTag       ();
    void writeTagCover  ();
    void writeTagGray   ();
    void writeTagMissing();
    void writeTagFile   ();

    void startEncode      ();
    void startWrite       ();
    void startWriteTag    ();
    void startWriteTagFile();

    void getTagName_data();
    void getTagName     ();

    void generateCover_data();
    void generateCover     ();

private: // Functions
    QString write(const QString & name, const QImage & image);

    // NOTE: An image with black bars at the top and the bottom.
    QImage cover(int top, int bottom);

private slots: // Functions
    void onEncode(const QString & text);

    void onWrite(const QImage & image, const QString & text);

    void onFile(bool ok);

private: // Variables
    QTemporaryDir _dir;

    QString _background;

    QImage  _image;
    QString _text;

    int _count;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

QString TestBarcodeWriter::write(const QString & name, const QImage & image)
{
    QString fileName = _dir.filePath(name);

    image.save(fileName);

    return fileName;
}

QImage TestBarcodeWriter::cover(int top, int bottom)
{
    QImage image(64, 90, QImage::Format_RGB32);

    image.fill(Qt::black);

    QPainter painter(&image);

    painter.fillRect(0, top, 64, 90 - top - bottom, Qt::white);

    return image;
}

//-------------------------------------------------------------------------------------------------

void TestBarcodeWriter::onEncode(const QString & text)
{
    _text = text;

    _count++;
}

void TestBarcodeWriter::onWrite(const QImage & image, const QString & text)
{
    _image = image;
    _text  = text;

    _count++;
}

void TestBarcodeWriter::onFile(bool ok)
{
    if (ok) _count++;
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestBarcodeWriter::init()
{
    QImage image(32, 32, QImage::Format_RGB32);

    image.fill(Qt::white);

    _background = write("background.png", image);

    _image = QImage ();
    _text  = QString();

    _count = 0;
}

//-------------------------------------------------------------------------------------------------

void TestBarcodeWriter::encode_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<int>    ("type");
    QTest::addColumn<QString>("prefix");
    QTest::addColumn<QString>("start");

    int text = WBarcodeWriter::Text;
    int vbml = WBarcodeWriter::Vbml;

    QString url = "https://vbml.omega.gg/";

    QTest::newRow("empty")      << ""                       << vbml << url << "";
    QTest::newRow("text")       << "a"                      << text << url << "a";
    QTest::newRow("vbml")       << "a"                      << vbml << ""  << "vbml:";
    QTest::newRow("vbmlPrefix") << QString::fromUtf8("a é") << vbml << url << url;
}

void TestBarcodeWriter::encode()
{
    QFETCH(QString, text);
    QFETCH(int,     type);
    QFETCH(QString, prefix);
    QFETCH(QString, start);

    QString result = WBarcodeWriter::encode(text, static_cast<WBarcodeWriter::Type> (type),
                                            prefix);

    if (type == WBarcodeWriter::Text || text.isEmpty())
    {
        QCOMPARE(result, start);

        return;
    }

    QVERIFY(result.startsWith(start));

    QByteArray data = WUnzipper::extractBase64(result.mid(start.length()).toUtf8());

    QCOMPARE(QString::fromUtf8(data), text);
}

//-------------------------------------------------------------------------------------------------

void TestBarcodeWriter::write_data()
{
    QTest::addColumn<QString>("text");

    QTest::newRow("text")  << "a";
    QTest::newRow("url")   << "https://omega.gg/a?b=c#d";
    QTest::newRow("latin") << QString::fromUtf8("héllo");
    QTest::newRow("long")  << QString(1000, 'a');

    // FIXME: A text with other characters throws an exception. Our applications only write urls
    //        and base64.
}

void TestBarcodeWriter::write()
{
    QFETCH(QString, text);

    WBarcodeData data = WBarcodeWriter::write(text, WBarcodeWriter::Text, QString(), 4);

    QCOMPARE(data.text, text);

    QCOMPARE(data.image.format(), QImage::Format_Grayscale8);

    QCOMPARE(data.image.width(), data.image.height());

    // NOTE: We read it with a few pixels for each module.
    QImage image = data.image.scaledToWidth(data.image.width() * 4);

    QCOMPARE(WBarcodeReader::read(image), text);
}

void TestBarcodeWriter::writeMargins()
{
    QImage image = WBarcodeWriter::write("a", WBarcodeWriter::Text, QString(), 0).image;

    // NOTE: The smallest QR code.
    QCOMPARE(image.size(), QSize(21, 21));

    QCOMPARE(image.pixelColor(0, 0), QColor(Qt::black));

    QImage imageMargins = WBarcodeWriter::write("a", WBarcodeWriter::Text, QString(), 3).image;

    QCOMPARE(imageMargins.size(), QSize(27, 27));

    QCOMPARE(imageMargins.pixelColor(2, 2), QColor(Qt::white));

    QCOMPARE(imageMargins.copy(3, 3, 21, 21), image);
}

void TestBarcodeWriter::writeEmpty()
{
    WBarcodeData data = WBarcodeWriter::write(QString());

    QVERIFY(data.image.isNull());

    QVERIFY(data.text.isEmpty());
}

void TestBarcodeWriter::writeLong()
{
    // NOTE: This is the maximum.
    QVERIFY(WBarcodeWriter::write(QString(2953, 'a')).image.isNull() == false);

    QTest::ignoreMessage(QtWarningMsg, "WBarcodeWriter::write: The text is too long (2954).");

    WBarcodeData data = WBarcodeWriter::write(QString(2954, 'a'));

    QVERIFY(data.image.isNull());

    QCOMPARE(data.text.length(), 2954);
}

void TestBarcodeWriter::benchWrite()
{
    QString text(100, 'a');

    QBENCHMARK
    {
        WBarcodeWriter::write(text);
    }
}

//-------------------------------------------------------------------------------------------------

void TestBarcodeWriter::writeTag()
{
    WBarcodeTag parameters;

    parameters.prefix = "https://vbml.omega.gg/";

    WBarcodeData data = WBarcodeWriter::writeTag("a", _background, parameters);

    QCOMPARE(data.image.size(), QSize(512, 512));

    // NOTE: This is the background.
    QCOMPARE(data.image.pixelColor(1, 1), QColor(Qt::white));

    QCOMPARE(data.text, WBarcodeWriter::encode("a", WBarcodeWriter::Vbml, parameters.prefix));

    QCOMPARE(WBarcodeReader::read(data.image), data.text);

    QVERIFY(WBarcodeWriter::writeTag(QString(), _background).image.isNull());
}

// NOTE: The tag is in the center of the cover.
void TestBarcodeWriter::writeTagCover()
{
    QImage image(160, 90, QImage::Format_RGB32);

    image.fill(Qt::red);

    WBarcodeTag parameters;

    parameters.cover = write("cover.png", image);

    parameters.size    = 256;
    parameters.padding = 20;

    WBarcodeData data = WBarcodeWriter::writeTag("a", _background, parameters);

    QCOMPARE(data.image.size(), QSize(512, 512));

    QCOMPARE(data.image.pixelColor(10,  256), QColor(Qt::red));
    QCOMPARE(data.image.pixelColor(501, 256), QColor(Qt::red));
    QCOMPARE(data.image.pixelColor(256, 10),  QColor(Qt::red));
    QCOMPARE(data.image.pixelColor(130, 130), QColor(Qt::white));

    QCOMPARE(WBarcodeReader::read(data.image), data.text);
}

// NOTE: The cover of a black and white video.
void TestBarcodeWriter::writeTagGray()
{
    QImage image = cover(10, 10).scaled(1920, 1080).convertToFormat(QImage::Format_Grayscale8);

    WBarcodeTag parameters;

    parameters.cover = write("gray.png", image);

    parameters.size = 256;

    WBarcodeData data = WBarcodeWriter::writeTag("a", _background, parameters);

    // NOTE: The black bars are removed.
    QCOMPARE(data.image.pixelColor(256,   5), QColor(Qt::white));
    QCOMPARE(data.image.pixelColor(256, 506), QColor(Qt::white));

    QCOMPARE(WBarcodeReader::read(data.image), data.text);
}

void TestBarcodeWriter::writeTagMissing()
{
    WBarcodeTag parameters;

    parameters.cover = _dir.filePath("none.png");

    WBarcodeData data = WBarcodeWriter::writeTag("a", _background, parameters);

    QCOMPARE(data.image.size(), QSize(512, 512));

    // NOTE: The tag is transparent without a background.
    data = WBarcodeWriter::writeTag("a", _dir.filePath("none.png"));

    QCOMPARE(data.image.size(), QSize(512, 512));

    QCOMPARE(data.image.pixelColor(1, 1).alpha(), 0);
}

void TestBarcodeWriter::writeTagFile()
{
    QString fileName = _dir.filePath("tag.png");

    QVERIFY(WBarcodeWriter::writeTagFile(fileName, "a", _background));

    QCOMPARE(WBarcodeReader::readFile(fileName),
             WBarcodeWriter::encode("a", WBarcodeWriter::Vbml));

    QVERIFY(WBarcodeWriter::writeTagFile(_dir.filePath("none/tag.png"), "a", _background)
            ==
            false);
}

//-------------------------------------------------------------------------------------------------

void TestBarcodeWriter::startEncode()
{
    WBarcodeWriter::startEncode("a", this, SLOT(onEncode(const QString &)), WBarcodeWriter::Vbml,
                                "b:");

    QTRY_COMPARE(_count, 1);

    QCOMPARE(_text, WBarcodeWriter::encode("a", WBarcodeWriter::Vbml, "b:"));
}

void TestBarcodeWriter::startWrite()
{
    WBarcodeWriter::startWrite("a", this, SLOT(onWrite(const QImage &, const QString &)),
                               WBarcodeWriter::Text, QString(), 2);

    QTRY_COMPARE(_count, 1);

    QCOMPARE(_text, QString("a"));

    QCOMPARE(_image.size(), QSize(25, 25));

    // NOTE: The reply never comes when we abort it.
    WAbstractThreadAction * action
        = WBarcodeWriter::startWrite("b", this, SLOT(onWrite(const QImage &, const QString &)));

    action->abortAndDelete();

    WBarcodeWriter::startEncode("c", this, SLOT(onEncode(const QString &)));

    QTRY_COMPARE(_text, QString("c"));

    QCOMPARE(_count, 2);
}

void TestBarcodeWriter::startWriteTag()
{
    WBarcodeWriter::startWriteTag("a", _background,
                                  this, SLOT(onWrite(const QImage &, const QString &)));

    QTRY_COMPARE(_count, 1);

    QCOMPARE(WBarcodeReader::read(_image), _text);
}

void TestBarcodeWriter::startWriteTagFile()
{
    QString fileName = _dir.filePath("tagFile.jpg");

    WBarcodeWriter::startWriteTagFile(fileName, "a", _background, this, SLOT(onFile(bool)),
                                      WBarcodeTag(), "jpg");

    QTRY_COMPARE(_count, 1);

    QCOMPARE(QImage(fileName).size(), QSize(512, 512));
}

//-------------------------------------------------------------------------------------------------

void TestBarcodeWriter::getTagName_data()
{
    QTest::addColumn<QString>("title");
    QTest::addColumn<QString>("prefix");
    QTest::addColumn<QString>("start");

    QTest::newRow("empty")  << ""      << ""     << "";
    QTest::newRow("prefix") << ""      << "Tag-" << "Tag-";
    QTest::newRow("title")  << "Title" << ""     << "Title-";
    QTest::newRow("both")   << "Title" << "Tag-" << "Tag-Title-";

    QTest::newRow("characters") << QString::fromUtf8("  A: é/b\\  2.0 ") << "" << "A_b_2.0-";

    QTest::newRow("long") << QString(60, 'a') << "" << QString(50, 'a') + '-';
}

void TestBarcodeWriter::getTagName()
{
    QFETCH(QString, title);
    QFETCH(QString, prefix);
    QFETCH(QString, start);

    QString name = WBarcodeWriter::getTagName(title, prefix);

    QVERIFY(name.startsWith(start));

    // NOTE: The rest is the date.
    QCOMPARE(name.length(), start.length() + Sk::currentDateString().length());
}

//-------------------------------------------------------------------------------------------------

void TestBarcodeWriter::generateCover_data()
{
    QTest::addColumn<int>("top");
    QTest::addColumn<int>("bottom");
    QTest::addColumn<int>("height");

    QTest::newRow("none")   <<  0 <<  0 << 90;
    QTest::newRow("bars")   << 10 << 10 << 70;
    QTest::newRow("top")    << 10 <<  0 << 90;
    QTest::newRow("small")  << 10 << 20 << 70;
    QTest::newRow("large")  << 29 << 29 << 32;
    QTest::newRow("larger") << 30 << 30 << 90;
}

void TestBarcodeWriter::generateCover()
{
    QFETCH(int, top);
    QFETCH(int, bottom);
    QFETCH(int, height);

    QImage image = cover(top, bottom);

    QCOMPARE(WBarcodeWriter::getBarTop   (image), top);
    QCOMPARE(WBarcodeWriter::getBarBottom(image), bottom);

    QCOMPARE(WBarcodeWriter::generateCover(image).size(), QSize(64, height));
}

W_TEST(TestBarcodeWriter)

#include "TestBarcodeWriter.moc"
