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

// Sk includes
#include <WBroadcastServer>

// Test includes
#include <Test.h>

class TestBroadcastServer : public QObject
{
    Q_OBJECT

private slots:
    void source     ();
    void startSource();

    void messages();

signals:
    void complete(const QString & text);
};

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestBroadcastServer::source()
{
    QString source = WBroadcastServer::source(9300);

    if (source.isEmpty()) QSKIP("This computer has no network");

    QVERIFY(source.contains(":9300/"));

    QCOMPARE(WBroadcastServer::source(9300, "vox.gg/connect"), "vox.gg/connect/" + source);

    QVERIFY(WBroadcastClient::extractSource("connect/" + source).isValid());
}

void TestBroadcastServer::startSource()
{
    QSignalSpy spy(this, SIGNAL(complete(const QString &)));

    WBroadcastServer::startSource(9300, "vox.gg/connect", this, SIGNAL(complete(const QString &)));

    QVERIFY(spy.wait());

    QCOMPARE(spy.first().first().toString(), WBroadcastServer::source(9300, "vox.gg/connect"));
}

//-------------------------------------------------------------------------------------------------

void TestBroadcastServer::messages()
{
#ifdef Q_OS_WIN
    // NOTE: The server listens on every address, so Windows asks the user to allow it.
    if (qEnvironmentVariableIsSet("CI") == false) QSKIP("This only runs on the CI");
#endif

    // NOTE: We look for a free port.
    QTcpServer tcpServer;

    tcpServer.listen(QHostAddress::LocalHost);

    int port = tcpServer.serverPort();

    tcpServer.close();

    WBroadcastServer server(port);

    QTest::ignoreMessage(QtWarningMsg, "WBroadcastServer::sendReply: Not connected.");

    QVERIFY(server.sendReply(WBroadcastReply::CLEAR) == false);

    QTest::ignoreMessage(QtWarningMsg, "WBroadcastServer::sendReply: Invalid reply.");

    QVERIFY(server.sendReply(WBroadcastReply()) == false);

    server.start();

    WBroadcastClient client;

    QSignalSpy spy(&client, SIGNAL(connectedChanged()));

    // NOTE: The server starts in a thread, so the first connection can be refused.
    for (int i = 0; i < 50 && client.isConnected() == false; i++)
    {
        client.connectToHost("connect/127.0.0.1:" + QString::number(port));

        spy.wait(100);
    }

    QVERIFY(client.isConnected());

    QTRY_VERIFY(server.isConnected());

    QList<WBroadcastMessage> messages;

    connect(&server, &WBroadcastServer::message, this,
            [&messages](const WBroadcastMessage & message) { messages.append(message); });

    QList<WBroadcastReply> replies;

    connect(&client, &WBroadcastClient::reply, this,
            [&replies](const WBroadcastReply & reply) { replies.append(reply); });

    client.sendMessage(WBroadcastMessage::PLAY);
    client.sendMessage(WBroadcastMessage::SEEK, "10");

    QTRY_COMPARE(messages.count(), 2);

    QCOMPARE(messages.at(0).type, WBroadcastMessage::PLAY);

    QCOMPARE(messages.at(1).parameters, QStringList() << "10");

    QVERIFY(server.sendReply(WBroadcastReply::CLEAR));
    QVERIFY(server.sendReply(WBroadcastReply::TIME, "10"));

    QTRY_COMPARE(replies.count(), 2);

    QCOMPARE(replies.at(0).type, WBroadcastReply::CLEAR);

    QCOMPARE(replies.at(1).parameters, QStringList() << "10");

    client.disconnectHost();

    QTRY_VERIFY(server.isConnected() == false);
}

W_TEST(TestBroadcastServer)

#include "TestBroadcastServer.moc"
