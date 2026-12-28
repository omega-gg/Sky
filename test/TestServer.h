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

#ifndef TESTSERVER_H
#define TESTSERVER_H

// Qt includes
#include <QPointer>
#include <QTcpServer>
#include <QTcpSocket>
#include <QUrl>

// NOTE: A small HTTP server on the local host. It can be used as a proxy too.
class TestServer : public QTcpServer
{
public:
    TestServer()
    {
        connect(this, &QTcpServer::newConnection, this, &TestServer::onConnection);

        listen(QHostAddress::LocalHost);
    }

public: // Interface
    void add(const QString & path, const QByteArray & data,
             const QByteArray & header = "Content-Type: text/plain",
             const QByteArray & status = "200 OK")
    {
        replies.insert(path, "HTTP/1.1 " + status + "\r\nConnection: close\r\nContent-Length: "
                             + QByteArray::number(data.length()) + "\r\n" + header + "\r\n\r\n"
                             + data);

        // NOTE: This replies to the open requests.
        foreach (const QPointer<QTcpSocket> & socket, pending.values(path))
        {
            if (socket) write(socket, path);
        }

        pending.remove(path);
    }

    QString url(const QString & path) const
    {
        return "http://127.0.0.1:" + QString::number(serverPort()) + path;
    }

private: // Functions
    void onConnection()
    {
        QTcpSocket * socket = nextPendingConnection();

        connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);

        connect(socket, &QTcpSocket::readyRead, this, [this, socket]() { onRead(socket); });
    }

    void onRead(QTcpSocket * socket)
    {
        QByteArray data = socket->peek(socket->bytesAvailable());

        int index = data.indexOf("\r\n\r\n");

        if (index == -1) return;

        int length = 0;

        foreach (const QByteArray & line, data.left(index).split('\n'))
        {
            if (line.toLower().startsWith("content-length:")) length = line.mid(15).toInt();
        }

        if (data.length() < index + 4 + length) return;

        requests.append(socket->readAll());

        QString path = QUrl(data.split(' ').at(1)).path();

        // NOTE: Without a reply the request stays open, an empty reply closes the connection.
        if (replies.contains(path) == false)
        {
            pending.insert(path, socket);

            return;
        }

        write(socket, path);
    }

    void write(QTcpSocket * socket, const QString & path)
    {
        socket->write(replies.value(path));

        socket->disconnectFromHost();
    }

public: // Variables
    QHash<QString, QByteArray> replies;

    QList<QByteArray> requests;

private:
    QMultiHash<QString, QPointer<QTcpSocket> > pending;
};

#endif // TESTSERVER_H
