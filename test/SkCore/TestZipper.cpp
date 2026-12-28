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
#include <WZipper>
#include <WUnzipper>

// Test includes
#include <Test.h>

class TestZipper : public QObject
{
    Q_OBJECT

private slots:
    void compress_data();
    void compress();

    void compressBase64();

    void benchCompress();
};

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestZipper::compress_data()
{
    QTest::addColumn<QByteArray>("data");

    QTest::newRow("empty")  << QByteArray();
    QTest::newRow("text")   << QByteArray("text");
    QTest::newRow("binary") << QByteArray("\0\xff\0", 3);
    QTest::newRow("large")  << QByteArray("0123456789").repeated(10000);
}

void TestZipper::compress()
{
    QFETCH(QByteArray, data);

    QCOMPARE(WUnzipper::extract(WZipper::compress(data)), data);

    QCOMPARE(WUnzipper::extractBase64(WZipper::compressBase64(data)), data);
}

void TestZipper::compressBase64()
{
    QByteArray data = QByteArray("0123456789").repeated(100);

    QByteArray result = WZipper::compressBase64(data);

    QVERIFY(result.size() < data.size());

    // NOTE: The result is used in URLs.
    QVERIFY(result.contains('+') == false);
    QVERIFY(result.contains('/') == false);
    QVERIFY(result.contains('=') == false);
}

//-------------------------------------------------------------------------------------------------
// Benchmarks
//-------------------------------------------------------------------------------------------------

void TestZipper::benchCompress()
{
    QByteArray data = QByteArray("0123456789").repeated(1000);

    QBENCHMARK
    {
        WUnzipper::extract(WZipper::compress(data));
    }
}

W_TEST(TestZipper)

#include "TestZipper.moc"
