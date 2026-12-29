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
#include <WBarcodeWriter>
#include <WControllerDownload>
#include <WControllerPlaylist>
#include <WControllerView>
#include <WLoaderBarcode>

// Test includes
#include <Test.h>
#include <TestServer.h>

//-------------------------------------------------------------------------------------------------
// TestLoaderBarcode
//-------------------------------------------------------------------------------------------------

class TestLoaderBarcode : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void init   ();
    void cleanup();

    void load_data();
    void load     ();

    void loadPrefix  ();
    void loadMultiple();
    void loadError   ();

    void abort        ();
    void abortRead    ();
    void deleteLoading();

private: // Functions
    QByteArray create(const QStringList & texts);

    WRemoteData * get(const QString & url);

private: // Variables
    TestServer * _server;

    WLoaderBarcode * _loader;

    // NOTE: The parent of our queries.
    QObject * _parent;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

// NOTE: An image with these codes, side by side.
QByteArray TestLoaderBarcode::create(const QStringList & texts)
{
    QImage image(texts.count() * 200 + 20, 200, QImage::Format_RGB32);

    image.fill(Qt::white);

    QPainter painter(&image);

    for (int i = 0; i < texts.count(); i++)
    {
        QImage code = WBarcodeWriter::write(texts.at(i), WBarcodeWriter::Text).image;

        painter.drawImage(QRect(i * 200 + 20, 20, 160, 160), code);
    }

    return WControllerView::imageData(image, "png");
}

WRemoteData * TestLoaderBarcode::get(const QString & url)
{
    return wControllerDownload->getData(_loader, url, _parent);
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestLoaderBarcode::initTestCase()
{
    if (WControllerPlaylist::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER(WControllerPlaylist);
    }
}

void TestLoaderBarcode::init()
{
    _server = new TestServer;
    _loader = new WLoaderBarcode;
    _parent = new QObject;
}

void TestLoaderBarcode::cleanup()
{
    delete _parent;
    delete _loader;
    delete _server;
}

//-------------------------------------------------------------------------------------------------

void TestLoaderBarcode::load_data()
{
    QTest::addColumn<QStringList>("texts");
    QTest::addColumn<QString>    ("result");
    QTest::addColumn<bool>       ("source");

    QString vbml = WBarcodeWriter::encode("# VBML 1.0.0", WBarcodeWriter::Vbml);

    QString url = WBarcodeWriter::encode("# VBML 1.0.0", WBarcodeWriter::Vbml,
                                         "https://vbml.omega.gg/");

    // NOTE: This one is not VBML once extracted.
    QString hash = WBarcodeWriter::encode("#a", WBarcodeWriter::Vbml);

    QTest::newRow("none") << QStringList()           << ""             << false;
    QTest::newRow("text") << QStringList("a")        << "a"            << false;
    QTest::newRow("vbml") << QStringList(vbml)       << "# VBML 1.0.0" << true;
    QTest::newRow("url")  << QStringList(url)        << "# VBML 1.0.0" << true;
    QTest::newRow("hash") << QStringList(hash)       << ""             << false;
    QTest::newRow("skip") << (QStringList() << hash << vbml) << "# VBML 1.0.0" << true;
}

void TestLoaderBarcode::load()
{
    QFETCH(QStringList, texts);
    QFETCH(QString,     result);
    QFETCH(bool,        source);

    _server->add("/a.png", create(texts), "Content-Type: image/png");

    QString url = _server->url("/a.png");

    WRemoteData * data = get(url);

    QSignalSpy spy(data, SIGNAL(loaded(WRemoteData *)));

    QTRY_COMPARE(spy.count(), 1);

    QVERIFY(data->hasError() == false);

    QCOMPARE(QString::fromUtf8(data->readAll()), result);

    // NOTE: We get the VBML instead of the url of the image.
    QCOMPARE(data->url() != url, source);
}

void TestLoaderBarcode::loadPrefix()
{
    _server->add("/a.png", create(QStringList("a")), "Content-Type: image/png");

    WRemoteData * data = get("image:" + _server->url("/a.png"));

    QSignalSpy spy(data, SIGNAL(loaded(WRemoteData *)));

    QTRY_COMPARE(spy.count(), 1);

    QCOMPARE(data->readAll(), QByteArray("a"));
}

// NOTE: We don't know which one to choose.
void TestLoaderBarcode::loadMultiple()
{
    _server->add("/a.png", create(QStringList() << "a" << "b"), "Content-Type: image/png");

    WRemoteData * data = get(_server->url("/a.png"));

    QSignalSpy spy(data, SIGNAL(loaded(WRemoteData *)));

    QTRY_COMPARE(spy.count(), 1);

    QVERIFY(data->readAll().isEmpty());
}

void TestLoaderBarcode::loadError()
{
    _server->add("/a.png", QByteArray(), "Content-Type: image/png", "404 Not Found");

    WRemoteData * data = get(_server->url("/a.png"));

    QSignalSpy spy(data, SIGNAL(loaded(WRemoteData *)));

    QTRY_COMPARE(spy.count(), 1);

    QVERIFY(data->hasError());

    QVERIFY(data->readAll().isEmpty());
}

//-------------------------------------------------------------------------------------------------

void TestLoaderBarcode::abort()
{
    delete get(_server->url("/a.png"));

    WRemoteData * data = get(_server->url("/b.png"));

    QTRY_VERIFY(_server->requests.count());

    delete data;

    // NOTE: The loader still works.
    loadPrefix();
}

// NOTE: This happens while we read the image.
void TestLoaderBarcode::abortRead()
{
    _server->add("/a.png", create(QStringList("a")), "Content-Type: image/png");

    for (int i = 0; i < 5; i++)
    {
        WRemoteData * data = get(_server->url("/a.png"));

        QTRY_COMPARE(_server->requests.count(), i + 1);

        QTest::qWait(i * 2);

        delete data;
    }

    loadPrefix();
}

// NOTE: The query never completes.
void TestLoaderBarcode::deleteLoading()
{
    WRemoteData * data = get(_server->url("/a.png"));

    QSignalSpy spy(data, SIGNAL(loaded(WRemoteData *)));

    QTRY_COMPARE(_server->requests.count(), 1);

    delete _loader;

    _loader = NULL;

    _server->add("/a.png", create(QStringList("a")), "Content-Type: image/png");

    QTest::qWait(20);

    QCOMPARE(spy.count(), 0);
}

W_TEST(TestLoaderBarcode)

#include "TestLoaderBarcode.moc"
