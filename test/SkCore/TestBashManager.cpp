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
#include <WBashManager>
#include <WControllerFile>

// Test includes
#include <Test.h>

class TestBashManager : public QObject
{
    Q_OBJECT

private slots:
    void properties ();
    void resultToMap();

    void runInvalid();

    void queue();

    void clear();

private: // Functions
    QString write(const QString & name, const QByteArray & data);

private: // Variables
    QTemporaryDir dir;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

QString TestBashManager::write(const QString & name, const QByteArray & data)
{
    QString fileName = dir.path() + '/' + name;

    WControllerFile::writeFile(fileName, "#!/bin/bash\n" + data);

    QFile::setPermissions(fileName, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);

    return fileName;
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestBashManager::properties()
{
    WBashManager manager;

    QCOMPARE(manager.maxJobs(), 8);

    QSignalSpy spyPath (&manager, SIGNAL(pathBashChanged    ()));
    QSignalSpy spyLogin(&manager, SIGNAL(loginEnabledChanged()));
    QSignalSpy spyJobs (&manager, SIGNAL(maxJobsChanged     ()));

    for (int i = 0; i < 2; i++)
    {
        manager.setPathBash    ("a/bash");
        manager.setLoginEnabled(false);
        manager.setMaxJobs     (2);
    }

    QCOMPARE(manager.pathBash    (), QString("a/bash"));
    QCOMPARE(manager.loginEnabled(), false);
    QCOMPARE(manager.maxJobs     (), 2);

    QCOMPARE(spyPath .count(), 1);
    QCOMPARE(spyLogin.count(), 1);
    QCOMPARE(spyJobs .count(), 1);
}

void TestBashManager::resultToMap()
{
    QVariantMap map = WBashManager::resultToMap(WBashManagerResult(2, true));

    QCOMPARE(map.count(), 4);

    QCOMPARE(map.value("id").toInt (), 2);
    QCOMPARE(map.value("ok").toBool(), true);
}

//-------------------------------------------------------------------------------------------------

void TestBashManager::runInvalid()
{
    WBashManager manager;

    QTest::ignoreMessage(QtWarningMsg, "WBashScript::run: fileName none does not exist.");

    WBashManagerResult result = manager.run("none");

    QCOMPARE(result.id, -1);

    QVERIFY(result.bash.ok == false);

    QVERIFY(manager.stop(1) == false);
}

void TestBashManager::queue()
{
    WBashManager manager;

    manager.setPathBash(WBashScript::findBash());

    manager.setMaxJobs(1);

    QList<WBashManagerResult> results;

    connect(&manager, &WBashManager::finished, this,
            [&results](const WBashManagerResult & result) { results.append(result); });

    // NOTE: The first one waits for an input that never comes, the others wait for the first one.
    // FIXME: A pending script crashes when its file doesn't exist.
    int idA = manager.run(write("a.sh", "read")).id;
    int idB = manager.run(write("b.sh", "echo b $1"), QStringList() << "1").id;
    int idC = manager.run(write("c.sh", "echo c")).id;

    QVERIFY(idA != idB && idB != idC);

    QVERIFY(manager.stop(idC));

    QVERIFY(results.isEmpty());

    QVERIFY(manager.stop(idA));

    QVERIFY(manager.stop(idA) == false);

    QTRY_COMPARE(results.count(), 1);

    QCOMPARE(results.first().id, idB);

    QVERIFY(results.first().bash.ok);

    QCOMPARE(results.first().bash.output.trimmed(), QString("b 1"));
}

void TestBashManager::clear()
{
    WBashManager manager;

    manager.setMaxJobs(2);

    QString fileName = write("a.sh", "read");

    int id = manager.run(fileName).id;

    manager.run(fileName);
    manager.run(fileName);

    QVERIFY(manager.clear());

    QVERIFY(manager.stop(id) == false);
}

W_TEST(TestBashManager)

#include "TestBashManager.moc"
