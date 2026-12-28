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
#include <QBuffer>

// Sk includes
#include <WUnzipper>
#include <WControllerFile>

// Test includes
#include <Test.h>

// Static variables

// NOTE: This archive contains 'a.txt' with 50 'a' and 'b/c.txt' with a 'c'.
static const QByteArray ZIP
    = "UEsDBBQAAAAIAAAAIVx9utdHBgAAADIAAAAFAAAAYS50eHRLTCQVAABQSwMEFAAAAAAAAAAh"
      "XG/fuQYBAAAAAQAAAAcAAABiL2MudHh0Y1BLAQIUAxQAAAAIAAAAIVx9utdHBgAAADIAAAAF"
      "AAAAAAAAAAAAAACkAQAAAABhLnR4dFBLAQIUAxQAAAAAAAAAIVxv37kGAQAAAAEAAAAHAAAA"
      "AAAAAAAAAACkASkAAABiL2MudHh0UEsFBgAAAAACAAIAaAAAAE8AAAAAAA==";

class TestUnzipper : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void getFileNames();
    void extractFile ();
    void extract     ();

    void run();

private: // Variables
    QTemporaryDir dir;

    QString fileName;

    QByteArray data;
};

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestUnzipper::initTestCase()
{
    data = QByteArray::fromBase64(ZIP);

    fileName = dir.path() + "/test.zip";

    QVERIFY(WControllerFile::writeFile(fileName, data));
}

void TestUnzipper::getFileNames()
{
    QStringList list = QStringList() << "a.txt" << "b/c.txt";

    QBuffer buffer(&data);

    QCOMPARE(WUnzipper::getFileNames(fileName), list);
    QCOMPARE(WUnzipper::getFileNames(&buffer),  list);

    QByteArray text = "text";

    QBuffer invalid(&text);

    QVERIFY(WUnzipper::getFileNames(dir.path() + "/none").isEmpty());
    QVERIFY(WUnzipper::getFileNames(&invalid)            .isEmpty());
}

void TestUnzipper::extractFile()
{
    QBuffer buffer(&data);

    QCOMPARE(WUnzipper::extractFile(fileName, "a.txt"),   QByteArray(50, 'a'));
    QCOMPARE(WUnzipper::extractFile(&buffer,  "b/c.txt"), QByteArray("c"));

    QByteArray text = "text";

    QBuffer invalid(&text);

    QVERIFY(WUnzipper::extractFile(fileName, "none")               .isEmpty());
    QVERIFY(WUnzipper::extractFile(dir.path() + "/none", "a.txt").isEmpty());
    QVERIFY(WUnzipper::extractFile(&invalid, "a.txt")              .isEmpty());
}

void TestUnzipper::extract()
{
    QString path = dir.path() + "/extract";

    WUnzipper::extract(fileName, path);

    QCOMPARE(WControllerFile::readAll(path + "/a.txt"),   QByteArray(50, 'a'));
    QCOMPARE(WControllerFile::readAll(path + "/b/c.txt"), QByteArray("c"));
}

//-------------------------------------------------------------------------------------------------

void TestUnzipper::run()
{
    QString path = dir.path() + "/run";

    WUnzipper unzipper;

    QSignalSpy spyA(&unzipper, SIGNAL(fileNameChanged   ()));
    QSignalSpy spyB(&unzipper, SIGNAL(destinationChanged()));
    QSignalSpy spyC(&unzipper, SIGNAL(fileNamesChanged  ()));

    for (int i = 0; i < 2; i++)
    {
        unzipper.setFileName   (fileName);
        unzipper.setDestination(path);
        unzipper.setFileNames  (QStringList() << "b/c.txt");
    }

    QCOMPARE(unzipper.fileName   (), fileName);
    QCOMPARE(unzipper.destination(), path);
    QCOMPARE(unzipper.fileNames  (), QStringList() << "b/c.txt");

    // NOTE: The signals are only emitted when the values change.
    QCOMPARE(spyA.count(), 1);
    QCOMPARE(spyB.count(), 1);
    QCOMPARE(spyC.count(), 1);

    unzipper.run();

    QVERIFY(QFile::exists(path + "/b/c.txt"));
    QVERIFY(QFile::exists(path + "/a.txt") == false);
}

W_TEST(TestUnzipper)

#include "TestUnzipper.moc"
