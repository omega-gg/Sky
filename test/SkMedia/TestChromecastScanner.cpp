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
#include <QUdpSocket>

// Sk includes
#include <WChromecastScanner>

// Test includes
#include <Test.h>

// NOTE: On macOS and iOS we use Bonjour, there is nothing to send.
#if defined(SK_NO_CHROMECASTSCANNER) == false && defined(Q_OS_MACOS) == false \
    && \
    defined(Q_OS_IOS) == false

//-------------------------------------------------------------------------------------------------
// Static variables

static const int RECORD_A   =  1;
static const int RECORD_PTR = 12;
static const int RECORD_TXT = 16;
static const int RECORD_SRV = 33;

static const char * SERVICE = "_googlecast._tcp.local";

//-------------------------------------------------------------------------------------------------
// TestChromecastScanner
//-------------------------------------------------------------------------------------------------

// NOTE: We answer the scanner as a device does. A real device can be there, so we only look at the
//       ones that start with 'test'.
class TestChromecastScanner : public QObject
{
    Q_OBJECT

private slots:
    void init   ();
    void cleanup();

    void add       ();
    void addSplit  ();
    void addPointer();

    void video_data();
    void video     ();

    void invalid_data();
    void invalid     ();

private: // Functions
    QByteArray name(const QString & string) const;

    QByteArray getShort(int value) const;

    QByteArray record(const QByteArray & name, int type, const QByteArray & data) const;

    QByteArray server(const QByteArray & host) const;

    QByteArray text(const QList<QByteArray> & list) const;

    void send(const QList<QByteArray> & records, int questions = 0);

private slots:
    void onAdded(const WChromecastDevice & device);

private: // Variables
    WChromecastScanner * _scanner;

    QList<WChromecastDevice> _devices;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

QByteArray TestChromecastScanner::name(const QString & string) const
{
    QByteArray data;

    foreach (const QString & label, string.split('.'))
    {
        QByteArray bytes = label.toUtf8();

        data.append(char(bytes.size()));

        data.append(bytes);
    }

    return data + char(0);
}

QByteArray TestChromecastScanner::getShort(int value) const
{
    return QByteArray() + char(value >> 8) + char(value);
}

QByteArray TestChromecastScanner::record(const QByteArray & name, int type,
                                         const QByteArray & data) const
{
    // NOTE: The name, the type, the class, the time to live and the data.
    return name + getShort(type) + getShort(1) + QByteArray(4, 0) + getShort(data.size()) + data;
}

// NOTE: The priority, the weight, the port and the host.
QByteArray TestChromecastScanner::server(const QByteArray & host) const
{
    return QByteArray(4, 0) + getShort(8009) + host;
}

QByteArray TestChromecastScanner::text(const QList<QByteArray> & list) const
{
    QByteArray data;

    foreach (const QByteArray & entry, list)
    {
        data += char(entry.size()) + entry;
    }

    return data;
}

void TestChromecastScanner::send(const QList<QByteArray> & records, int questions)
{
    QByteArray data(12, 0);

    data[5] = char(questions);
    data[7] = char(records.count());

    for (int i = 0; i < questions; i++)
    {
        data += name(SERVICE) + getShort(RECORD_PTR) + getShort(1);
    }

    foreach (const QByteArray & record, records)
    {
        data += record;
    }

    QUdpSocket * socket = _scanner->findChild<QUdpSocket *>();

    QUdpSocket().writeDatagram(data, QHostAddress::LocalHost, socket->localPort());
}

void TestChromecastScanner::onAdded(const WChromecastDevice & device)
{
    if (device.id.startsWith("test")) _devices.append(device);
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestChromecastScanner::init()
{
    _scanner = new WChromecastScanner;

    connect(_scanner, SIGNAL(deviceAdded(const WChromecastDevice &)),
            this,     SLOT(onAdded(const WChromecastDevice &)));
}

void TestChromecastScanner::cleanup()
{
    delete _scanner;

    _devices.clear();
}

//-------------------------------------------------------------------------------------------------

void TestChromecastScanner::add()
{
    QByteArray id = name(QString("test-1.") + SERVICE);

    QList<QByteArray> records;

    records << record(name(SERVICE), RECORD_PTR, id)
            << record(id, RECORD_SRV, server(name("Host.local")))
            << record(id, RECORD_TXT, text(QList<QByteArray>() << "fn=Salon \xc3\xa9" << "none"
                                                               << "md=Chromecast" << "ca=5"))
            << record(name("host.local"), RECORD_A, QByteArray("\x01\x02\x03\x04"));

    // NOTE: The same device goes out once.
    for (int i = 0; i < 2; i++)
    {
        send(records, i);

        QTRY_COMPARE(_devices.count(), 1);
    }

    QTest::qWait(10);

    QCOMPARE(_devices.count(), 1);

    const WChromecastDevice & device = _devices.first();

    QCOMPARE(device.id, QString("test-1"));

    QCOMPARE(device.name,  QString::fromUtf8("Salon \xc3\xa9"));
    QCOMPARE(device.model, QString("Chromecast"));

    QCOMPARE(device.address, QHostAddress("1.2.3.4"));

    QCOMPARE(device.port, 8009);

    QVERIFY(device.video);
}

// NOTE: A device can answer in several messages.
void TestChromecastScanner::addSplit()
{
    QByteArray id = name(QString("test-2.") + SERVICE);

    send(QList<QByteArray>() << record(name(SERVICE), RECORD_PTR, id));

    send(QList<QByteArray>() << record(id, RECORD_SRV, server(name("host.local"))));

    send(QList<QByteArray>() << record(id, RECORD_TXT, text(QList<QByteArray>() << "fn=a")));

    QTest::qWait(10);

    QCOMPARE(_devices.count(), 0);

    send(QList<QByteArray>() << record(name("host.local"), RECORD_A,
                                       QByteArray("\x01\x02\x03\x04")));

    QTRY_COMPARE(_devices.count(), 1);

    QCOMPARE(_devices.first().name, QString("a"));
}

// NOTE: A name can point to another one, the first record is at 12.
void TestChromecastScanner::addPointer()
{
    QByteArray pointer("\xc0\x0c", 2);

    QByteArray service = name(SERVICE);

    QByteArray id = "\x06test-3" + pointer;

    int index = 12 + service.size() + 10;

    QByteArray pointerId;

    pointerId.append(char(0xc0));
    pointerId.append(char(index));

    send(QList<QByteArray>() << record(service, RECORD_PTR, id)
                             << record(pointerId, RECORD_SRV, server(name("host.local")))
                             << record(pointerId, RECORD_TXT, text(QList<QByteArray>() << "fn=a"))
                             << record(name("host.local"), RECORD_A,
                                       QByteArray("\x01\x02\x03\x04")));

    QTRY_COMPARE(_devices.count(), 1);

    QCOMPARE(_devices.first().id, QString("test-3"));
}

//-------------------------------------------------------------------------------------------------

void TestChromecastScanner::video_data()
{
    QTest::addColumn<QByteArray>("entry");
    QTest::addColumn<bool>("video");

    QTest::newRow("none")  << QByteArray("a=1")     << true;
    QTest::newRow("empty") << QByteArray("ca=")     << true;
    QTest::newRow("video") << QByteArray("ca=4101") << true;
    QTest::newRow("audio") << QByteArray("ca=2052") << false;
}

void TestChromecastScanner::video()
{
    QFETCH(QByteArray, entry);
    QFETCH(bool,       video);

    QByteArray id = name(QString("test-4.") + SERVICE);

    send(QList<QByteArray>() << record(id, RECORD_SRV, server(name("host.local")))
                             << record(id, RECORD_TXT, text(QList<QByteArray>() << "fn=a"
                                                                                << entry))
                             << record(name("host.local"), RECORD_A,
                                       QByteArray("\x01\x02\x03\x04")));

    QTRY_COMPARE(_devices.count(), 1);

    QCOMPARE(_devices.first().video, video);
}

//-------------------------------------------------------------------------------------------------

void TestChromecastScanner::invalid_data()
{
    QTest::addColumn<QByteArray>("data");

    QByteArray header(12, 0);

    header[7] = 1;

    QByteArray service = name(SERVICE);

    QByteArray id = name(QString("test-5.") + SERVICE);

    QTest::newRow("empty")  << QByteArray();
    QTest::newRow("short")  << QByteArray(11, 0);
    QTest::newRow("header") << header;

    // NOTE: This name points to itself.
    QTest::newRow("loop") << header + QByteArray("\xc0\x0c", 2) + QByteArray(10, 0);

    QTest::newRow("pointer") << header + QByteArray("\xc0", 1);
    QTest::newRow("label")   << header + QByteArray("\x3f""abc", 4);

    QTest::newRow("record") << header + id + getShort(RECORD_SRV);

    // NOTE: These are longer than the message.
    QTest::newRow("length") << header + id + getShort(RECORD_TXT) + QByteArray(6, 0)
                                      + getShort(1000);

    QTest::newRow("text") << header + record(id, RECORD_TXT, QByteArray("\x50""fn=a", 5));

    QTest::newRow("server")  << header + record(id, RECORD_SRV, QByteArray(3, 0));
    QTest::newRow("address") << header + record(name("host.local"), RECORD_A, QByteArray(3, 0));

    QTest::newRow("other") << header + record(name("a.local"), RECORD_PTR, id);
}

// NOTE: After these the scanner should still find a device.
void TestChromecastScanner::invalid()
{
    QFETCH(QByteArray, data);

    QUdpSocket * socket = _scanner->findChild<QUdpSocket *>();

    QUdpSocket().writeDatagram(data, QHostAddress::LocalHost, socket->localPort());

    QTest::qWait(5);

    QCOMPARE(_devices.count(), 0);

    addSplit();
}

W_TEST(TestChromecastScanner)

#include "TestChromecastScanner.moc"

#endif
