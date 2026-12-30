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
#include <QTcpServer>
#include <QTcpSocket>

// Sk includes
#include <WBroadcastClient>

// Test includes
#include <Test.h>

class TestBroadcastClient : public QObject
{
    Q_OBJECT

private slots:
    void extractSource_data();
    void extractSource     ();

    void source();

    void message_data();
    void message     ();

    void messageTypes();
    void messageData ();

    void reply_data();
    void reply     ();

    void replyTypes();

    void parameters_data();
    void parameters     ();

    void integers();

    void buffer();

    void connectToHost ();
    void sendMessage   ();
    void receive       ();
    void disconnectHost();
    void serverClose   ();

private: // Functions
    QTcpSocket * connectClient(QTcpServer * server, WBroadcastClient * client);
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

// NOTE: This returns the socket on the server side.
QTcpSocket * TestBroadcastClient::connectClient(QTcpServer * server, WBroadcastClient * client)
{
    if (server->isListening() == false) server->listen(QHostAddress::LocalHost);

    QSignalSpy spy(client, SIGNAL(connectedChanged()));

    client->connectToHost("connect/127.0.0.1:" + QString::number(server->serverPort()));

    if (spy.wait() && QTest::qWaitFor([server]() { return server->hasPendingConnections(); }))
    {
        return server->nextPendingConnection();
    }
    else return NULL;
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestBroadcastClient::extractSource_data()
{
    QTest::addColumn<QString>("url");

    QTest::addColumn<QString>("address");
    QTest::addColumn<int>("port");
    QTest::addColumn<QString>("name");
    QTest::addColumn<QString>("label");

    QTest::newRow("full") << "https://vox.gg/connect/10.0.0.1:80/name/label"
                          << "10.0.0.1" << 80 << "name" << "label";

    QTest::newRow("no port")  << "vox.gg/connect/10.0.0.1" << "10.0.0.1" << 9300 << "" << "";
    QTest::newRow("no label") << "connect/10.0.0.1:80/a"   << "10.0.0.1" << 80   << "a" << "";

    QTest::newRow("upper case") << "vox.gg/CONNECT/10.0.0.1" << "10.0.0.1" << 9300 << "" << "";

    QTest::newRow("empty")      << ""                  << "" << 0 << "" << "";
    QTest::newRow("no address") << "vox.gg/connect/"   << "" << 0 << "" << "";
    QTest::newRow("no connect") << "vox.gg/10.0.0.1/a" << "" << 0 << "" << "";
}

void TestBroadcastClient::extractSource()
{
    QFETCH(QString, url);

    WBroadcastSource source = WBroadcastClient::extractSource(url);

    // FIXME: Qt::CaseInsensitive is passed as the start index.
    QEXPECT_FAIL("upper case", "Case sensitive", Abort);

    QTEST(source.address, "address");
    QTEST(source.port,    "port");
    QTEST(source.name,    "name");
    QTEST(source.label,   "label");

    QCOMPARE(source.isValid(), source.address.isEmpty() == false);
}

void TestBroadcastClient::source()
{
    WBroadcastSource sourceA = WBroadcastClient::extractSource("connect/10.0.0.1:80/a/b");
    WBroadcastSource sourceB = sourceA;

    QVERIFY(sourceA == sourceB);

    sourceB.label = "c";

    QVERIFY((sourceA == sourceB) == false);
}

//-------------------------------------------------------------------------------------------------

void TestBroadcastClient::message_data()
{
    QTest::addColumn<QByteArray>("data");
    QTest::addColumn<bool>("valid");

    QTest::newRow("play")       << QByteArray("PLAY")                          << true;
    QTest::newRow("play more")  << QByteArray("PLAY \"a\"")                    << false;
    QTest::newRow("seek")       << QByteArray("SEEK \"10\"")                   << true;
    QTest::newRow("seek none")  << QByteArray("SEEK")                          << false;
    QTest::newRow("source")     << QByteArray("SOURCE \"a\" \"b\" \"c\"")      << true;
    QTest::newRow("source two") << QByteArray("SOURCE \"a\" \"b\"")            << false;
    QTest::newRow("adjust")     << QByteArray("ADJUST \"1\" \"2\" \"3\" \"4\" \"5\" \"6\"")
                                << true;
    QTest::newRow("adjust one") << QByteArray("ADJUST \"1\"")                  << false;
    QTest::newRow("unknown")    << QByteArray("NONE")                          << false;
    QTest::newRow("empty")      << QByteArray()                                << false;
}

void TestBroadcastClient::message()
{
    QFETCH(QByteArray, data);

    QTEST(WBroadcastMessage(data).isValid(), "valid");
}

void TestBroadcastClient::messageTypes()
{
    for (int i = WBroadcastMessage::SOURCE; i <= WBroadcastMessage::SHUTDOWN; i++)
    {
        WBroadcastMessage::Type type = static_cast<WBroadcastMessage::Type> (i);

        QString string = WBroadcastMessage::typeToString(type);

        QVERIFY(string.isEmpty() == false);

        QCOMPARE(WBroadcastMessage::typeFromString(string), type);
    }

    QVERIFY(WBroadcastMessage::typeToString(WBroadcastMessage::Unknown).isEmpty());

    QCOMPARE(WBroadcastMessage::typeFromString("play"), WBroadcastMessage::Unknown);
}

void TestBroadcastClient::messageData()
{
    WBroadcastMessage message(WBroadcastMessage::SEEK, QStringList() << "10");

    QCOMPARE(message.generateData(), QByteArray("\0\0\0\x09SEEK \"10\"", 13));

    QVERIFY(message == WBroadcastMessage("SEEK \"10\""));

    QVERIFY((message == WBroadcastMessage("SEEK \"11\"")) == false);

    QVERIFY(WBroadcastMessage().isValid() == false);

    QVERIFY(WBroadcastMessage().generateData().isEmpty());
}

//-------------------------------------------------------------------------------------------------

void TestBroadcastClient::reply_data()
{
    QTest::addColumn<QByteArray>("data");
    QTest::addColumn<bool>("valid");

    QTest::newRow("clear")          << QByteArray("CLEAR")               << true;
    QTest::newRow("clear more")     << QByteArray("CLEAR \"a\"")         << false;
    QTest::newRow("time")           << QByteArray("TIME \"10\"")         << true;
    QTest::newRow("time none")      << QByteArray("TIME")                << false;
    QTest::newRow("screen")         << QByteArray("SCREEN \"0\" \"1\"")  << true;
    QTest::newRow("screen one")     << QByteArray("SCREEN \"0\"")        << false;
    QTest::newRow("videos")         << QByteArray("VIDEOS \"a\" \"b\"")  << true;
    QTest::newRow("videos none")    << QByteArray("VIDEOS")              << false;
    QTest::newRow("subtitles")      << QByteArray("SUBTITLES \"a\"")     << true;
    QTest::newRow("subtitles none") << QByteArray("SUBTITLES")           << true;
    QTest::newRow("unknown")        << QByteArray("NONE")                << false;
}

void TestBroadcastClient::reply()
{
    QFETCH(QByteArray, data);

    QTEST(WBroadcastReply(data).isValid(), "valid");
}

void TestBroadcastClient::replyTypes()
{
    for (int i = WBroadcastReply::SOURCE; i <= WBroadcastReply::SHUTDOWN; i++)
    {
        WBroadcastReply::Type type = static_cast<WBroadcastReply::Type> (i);

        QString string = WBroadcastReply::typeToString(type);

        QVERIFY(string.isEmpty() == false);

        QCOMPARE(WBroadcastReply::typeFromString(string), type);
    }

    QVERIFY(WBroadcastReply::typeToString(WBroadcastReply::Unknown).isEmpty());

    QCOMPARE(WBroadcastReply::typeFromString("clear"), WBroadcastReply::Unknown);

    QVERIFY(WBroadcastReply().isValid() == false);

    QVERIFY(WBroadcastReply().generateData().isEmpty());
}

//-------------------------------------------------------------------------------------------------

void TestBroadcastClient::parameters_data()
{
    QTest::addColumn<QStringList>("parameters");

    QTest::newRow("one")     << (QStringList() << "a");
    QTest::newRow("empty")   << (QStringList() << "" << "" << "");
    QTest::newRow("spaces")  << (QStringList() << " a " << "b c");
    QTest::newRow("quotes")  << (QStringList() << "\"a\"" << "b\"c" << "\"");
    QTest::newRow("unicode") << (QStringList() << QString::fromUtf8("é日本😀"));
    QTest::newRow("lines")   << (QStringList() << "a\nb\r\n");
    QTest::newRow("path")    << (QStringList() << "C:\\a\\b" << "a");
}

void TestBroadcastClient::parameters()
{
    QFETCH(QStringList, parameters);

    WBroadcastReply reply(WBroadcastReply::SUBTITLES, parameters);

    // NOTE: We skip the size.
    QCOMPARE(WBroadcastReply(reply.generateData().mid(4)).parameters, parameters);

    QVERIFY(WBroadcastReply(reply.generateData().mid(4)) == reply);
}

//-------------------------------------------------------------------------------------------------

void TestBroadcastClient::integers()
{
    foreach (qint32 value, QList<qint32>() << 0 << 1 << 256 << 0x01020304 << 0x7fffffff)
    {
        QByteArray array;

        WBroadcastClient::appendInt(&array, value);

        QCOMPARE(array.length(), 4);

        QCOMPARE(WBroadcastClient::getInt(array.constData()), value);
    }

    QByteArray array;

    WBroadcastClient::appendInt(&array, 0x01020304);

    QCOMPARE(array, QByteArray("\x01\x02\x03\x04"));
}

void TestBroadcastClient::buffer()
{
    QByteArray data = WBroadcastMessage("SEEK \"10\"").generateData();

    WBroadcastBuffer buffer;

    // NOTE: One byte at a time.
    for (int i = 0; i < data.length(); i++)
    {
        QByteArray array = data.mid(i, 1);

        QCOMPARE(buffer.append(&array), int(i == data.length() - 1));

        QVERIFY(array.isEmpty());
    }

    QCOMPARE(buffer.getData(), QByteArray("SEEK \"10\""));

    buffer.clear();

    // NOTE: Two messages at once.
    QByteArray array = data + data;

    QCOMPARE(buffer.append(&array), 0);
    QCOMPARE(buffer.append(&array), 1);

    QCOMPARE(array, data);

    buffer.clear();

    array = QByteArray(4, '\0');

    QCOMPARE(buffer.append(&array), -1);
}

//-------------------------------------------------------------------------------------------------

void TestBroadcastClient::connectToHost()
{
    QTcpServer server;

    WBroadcastClient client;

    QVERIFY(client.connectToHost("none") == false);

    QSignalSpy spy(&client, SIGNAL(sourceChanged()));

    QVERIFY(connectClient(&server, &client));

    QVERIFY(client.isConnected());

    QCOMPARE(spy.count(), 1);

    QCOMPARE(client.source().address, QString("127.0.0.1"));
    QCOMPARE(client.source().port,    int(server.serverPort()));
}

void TestBroadcastClient::sendMessage()
{
    QTcpServer server;

    WBroadcastClient client;

    QTest::ignoreMessage(QtWarningMsg, "WBroadcastClient::sendMessage: Not connected.");

    QVERIFY(client.sendMessage(WBroadcastMessage::PLAY) == false);

    QTcpSocket * socket = connectClient(&server, &client);

    QVERIFY(socket);

    QTest::ignoreMessage(QtWarningMsg, "WBroadcastClient::sendMessage: Invalid message.");

    QVERIFY(client.sendMessage(WBroadcastMessage()) == false);

    QVERIFY(client.sendMessage(WBroadcastMessage::PLAY));
    QVERIFY(client.sendMessage(WBroadcastMessage::SEEK, "10"));

    QByteArray data = WBroadcastMessage("PLAY")       .generateData()
                    + WBroadcastMessage("SEEK \"10\"").generateData();

    QTRY_COMPARE(socket->bytesAvailable(), data.length());

    QCOMPARE(socket->readAll(), data);
}

void TestBroadcastClient::receive()
{
    QTcpServer server;

    WBroadcastClient client;

    QTcpSocket * socket = connectClient(&server, &client);

    QVERIFY(socket);

    QList<WBroadcastReply> replies;

    connect(&client, &WBroadcastClient::reply, this, [&replies](const WBroadcastReply & reply)
    {
        replies.append(reply);
    });

    // NOTE: We print the replies and GitHub takes an hour to show the long one.
    QLoggingCategory::setFilterRules("default.debug=false");

    // NOTE: This one doesn't fit in a single packet.
    WBroadcastReply reply(WBroadcastReply::VBML, QStringList() << QString(1000000, 'a'));

    QByteArray invalid;

    WBroadcastClient::appendInt(&invalid, 4);

    socket->write(invalid + "NONE");

    socket->write(reply.generateData());

    socket->write(WBroadcastReply("CLEAR").generateData());

    QTRY_COMPARE(replies.count(), 2);

    QLoggingCategory::setFilterRules(QString());

    QVERIFY(replies.at(0) == reply);

    QCOMPARE(replies.at(1).type, WBroadcastReply::CLEAR);
}

void TestBroadcastClient::disconnectHost()
{
    QTcpServer server;

    WBroadcastClient client;

    QTcpSocket * socket = connectClient(&server, &client);

    QVERIFY(socket);

    client.disconnectHost();

    // NOTE: The client is disconnected right away.
    QVERIFY(client.isConnected() == false);

    QTRY_COMPARE(socket->state(), QAbstractSocket::UnconnectedState);

    // NOTE: We can connect again.
    QVERIFY(connectClient(&server, &client));

    QVERIFY(client.isConnected());
}

void TestBroadcastClient::serverClose()
{
    QTcpServer server;

    WBroadcastClient client;

    QTcpSocket * socket = connectClient(&server, &client);

    QVERIFY(socket);

    QSignalSpy spy(&client, SIGNAL(connectedChanged()));

    socket->close();

    QVERIFY(spy.wait());

    QVERIFY(client.isConnected() == false);
}

W_TEST(TestBroadcastClient)

#include "TestBroadcastClient.moc"
