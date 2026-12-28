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
#include <WControllerDownload>
#include <WLoaderVbml>
#include <WZipper>

// Test includes
#include <Test.h>

class TestLoaderVbml : public QObject
{
    Q_OBJECT

private slots:
    void decode();

    void load ();
    void abort();

    void deleteData();

private: // Functions
    QString encode(const QByteArray & data);
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

QString TestLoaderVbml::encode(const QByteArray & data)
{
    return "vbml:" + WZipper::compressBase64(data);
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestLoaderVbml::decode()
{
    QByteArray data = QByteArray(1000, 'a') + "é日本";

    QCOMPARE(WLoaderVbml::decode(encode(data)), data);

    QVERIFY(WLoaderVbml::decode("vbml:").isEmpty());
    QVERIFY(WLoaderVbml::decode("")     .isEmpty());
}

//-------------------------------------------------------------------------------------------------

void TestLoaderVbml::load()
{
    WLoaderVbml loader;

    QObject parent;

    WRemoteData * data = wControllerDownload->getData(&loader, encode("text"), &parent);

    QSignalSpy spy(data, SIGNAL(loaded(WRemoteData *)));

    QVERIFY(spy.wait());

    QVERIFY(data->hasError() == false);

    QVERIFY(data->networkReply() == NULL);

    QCOMPARE(data->readAll(), QByteArray("text"));
}

void TestLoaderVbml::abort()
{
    WLoaderVbml loader;

    QObject parent;

    WRemoteData * data = wControllerDownload->getData(&loader, encode("text"), &parent);

    QSignalSpy spy(data, SIGNAL(loaded(WRemoteData *)));

    data->abort();

    QCOMPARE(spy.count(), 1);

    QVERIFY(data->readAll().isEmpty());

    // NOTE: The loader still works after that.
    data = wControllerDownload->getData(&loader, encode("text"), &parent);

    QSignalSpy spyB(data, SIGNAL(loaded(WRemoteData *)));

    QVERIFY(spyB.wait());

    QCOMPARE(data->readAll(), QByteArray("text"));

    QCOMPARE(spy.count(), 1);
}

void TestLoaderVbml::deleteData()
{
    WLoaderVbml loader;

    WRemoteData * data = wControllerDownload->getData(&loader, encode("text"));

    QTest::ignoreMessage(QtWarningMsg,
                         "WAbstractLoader::complete: Cannot complete. Invalid reply.");

    delete data;

    // NOTE: We make sure that nothing comes back from the thread.
    QObject parent;

    data = wControllerDownload->getData(&loader, encode("a"), &parent);

    QSignalSpy spy(data, SIGNAL(loaded(WRemoteData *)));

    QVERIFY(spy.wait());

    QCOMPARE(data->readAll(), QByteArray("a"));
}

W_TEST(TestLoaderVbml)

#include "TestLoaderVbml.moc"
