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
#include <WCrypter>

// Test includes
#include <Test.h>

// Static variables
static const quint64 KEY = Q_UINT64_C(0x0123456789abcdef);

class TestCrypter : public QObject
{
    Q_OBJECT

private slots:
    void encrypt_data();
    void encrypt();

    void decrypt();

    void integrity_data();
    void integrity();

    void key();
};

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestCrypter::encrypt_data()
{
    QTest::addColumn<int>("compression");
    QTest::addColumn<int>("protection");

    for (int i = 0; i < 3; i++)
    {
        for (int j = 0; j < 3; j++)
        {
            QByteArray name = QByteArray::number(i) + ' ' + QByteArray::number(j);

            QTest::newRow(name) << i << j;
        }
    }
}

void TestCrypter::encrypt()
{
    QFETCH(int, compression);
    QFETCH(int, protection);

    WCrypter crypter(KEY);

    crypter.setCompressionMode(static_cast<WCrypter::CompressionMode> (compression));
    crypter.setProtectionMode (static_cast<WCrypter::ProtectionMode>  (protection));

    QCOMPARE((int) crypter.compressionMode(), compression);
    QCOMPARE((int) crypter.protectionMode (), protection);

    QStringList list = QStringList() << "" << "a" << QString::fromUtf8("\xc3\xa9 \xe2\x82\xac")
                                     << QString(1000, 'a');

    foreach (const QString & text, list)
    {
        QByteArray array = text.toUtf8();

        QCOMPARE(crypter.decryptToString(crypter.encryptToString(text)),  text);
        QCOMPARE(crypter.decryptToString(crypter.encryptToString(array)), text);

        QCOMPARE(crypter.decryptToByteArray(crypter.encryptToByteArray(text)),  array);
        QCOMPARE(crypter.decryptToByteArray(crypter.encryptToByteArray(array)), array);

        QCOMPARE(crypter.decryptToString   (crypter.encryptToByteArray(text)), text);
        QCOMPARE(crypter.decryptToByteArray(crypter.encryptToString   (text)), array);
    }
}

void TestCrypter::decrypt()
{
    // NOTE: The accounts are saved with this format, so it can't change.
    QCOMPARE(WCrypter(KEY).decryptToString(QString("AwLF62Cdn6L1")), QString("text"));
}

void TestCrypter::integrity_data()
{
    QTest::addColumn<int>("protection");

    QTest::newRow("checksum") << (int) WCrypter::ProtectionChecksum;
    QTest::newRow("hash")     << (int) WCrypter::ProtectionHash;
}

void TestCrypter::integrity()
{
    QFETCH(int, protection);

    WCrypter crypter(KEY);

    crypter.setProtectionMode(static_cast<WCrypter::ProtectionMode> (protection));

    QByteArray array = crypter.encryptToByteArray(QString("text"));

    QVERIFY(WCrypter(~KEY).decryptToByteArray(array).isEmpty());

    QVERIFY(crypter.decryptToByteArray(array.left(3)).isEmpty());

    array[array.length() - 1] = array.at(array.length() - 1) ^ 1;

    QVERIFY(crypter.decryptToByteArray(array).isEmpty());

    // NOTE: The first byte is the version.
    array[0] = 2;

    QVERIFY(crypter.decryptToByteArray(array).isEmpty());
}

void TestCrypter::key()
{
    WCrypter crypter;

    QVERIFY(crypter.encryptToString   (QString("text"))   .isEmpty());
    QVERIFY(crypter.decryptToByteArray(QByteArray("text")).isEmpty());

    crypter.setKey(KEY);

    QCOMPARE(crypter.key(), KEY);

    QCOMPARE(WCrypter(KEY).decryptToString(crypter.encryptToString(QString("text"))),
             QString("text"));
}

W_TEST(TestCrypter)

#include "TestCrypter.moc"
