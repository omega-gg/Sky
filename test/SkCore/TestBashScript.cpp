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
#include <WBashScript>
#include <WControllerFile>

// Test includes
#include <Test.h>

class TestBashScript : public QObject
{
    Q_OBJECT

private slots:
    void quote_data();
    void quote     ();

    void resultToMap();

    void findBash();
    void pathBash();

    void loginEnabled();

    void run       ();
    void runInvalid();

    void stop();

private: // Functions
    QString write(const QString & name, const QByteArray & data);

private: // Variables
    QTemporaryDir dir;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

QString TestBashScript::write(const QString & name, const QByteArray & data)
{
    QString fileName = dir.path() + '/' + name;

    WControllerFile::writeFile(fileName, "#!/bin/bash\n" + data);

    QFile::setPermissions(fileName, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);

    return fileName;
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestBashScript::quote_data()
{
    QTest::addColumn<QString>("string");
    QTest::addColumn<QString>("result");

    QTest::newRow("empty")  << ""      << "''";
    QTest::newRow("spaces") << "a b"   << "'a b'";
    QTest::newRow("quote")  << "a'b"   << "'a'\"'\"'b'";
    QTest::newRow("shell")  << "$a \"" << "'$a \"'";
}

void TestBashScript::quote()
{
    QFETCH(QString, string);

    QTEST(WBashScript::quote(string), "result");
}

void TestBashScript::resultToMap()
{
    WBashScriptResult result(true);

    result.output      = "a";
    result.outputError = "b";

    QVariantMap map = WBashScript::resultToMap(result);

    QCOMPARE(map.count(), 3);

    QCOMPARE(map.value("ok").toBool(), true);

    QCOMPARE(map.value("output")     .toString(), QString("a"));
    QCOMPARE(map.value("outputError").toString(), QString("b"));
}

//-------------------------------------------------------------------------------------------------

void TestBashScript::findBash()
{
    QByteArray path = qgetenv("SKY_PATH_BASH");

    qputenv("SKY_PATH_BASH", "a/bash");

    QCOMPARE(WBashScript::findBash(), QString("a/bash"));

    qunsetenv("SKY_PATH_BASH");

    QVERIFY(WBashScript::findBash().contains("bash"));

    if (path.isEmpty() == false) qputenv("SKY_PATH_BASH", path);
}

void TestBashScript::pathBash()
{
    WBashScript script;

    QSignalSpy spy(&script, SIGNAL(pathBashChanged()));

    script.setPathBash("a/bash");
    script.setPathBash("a/bash");

    QCOMPARE(script.pathBash(), QString("a/bash"));

    QCOMPARE(spy.count(), 1);
}

void TestBashScript::loginEnabled()
{
    WBashScript script;

    QVERIFY(script.loginEnabled());

    QSignalSpy spy(&script, SIGNAL(loginEnabledChanged()));

    script.setLoginEnabled(false);
    script.setLoginEnabled(false);

    QVERIFY(script.loginEnabled() == false);

    QCOMPARE(spy.count(), 1);

    // NOTE: The script finds its commands without the login.
    QVERIFY(script.run(write("a.sh", "uname"), QStringList(), false).ok);
}

//-------------------------------------------------------------------------------------------------

void TestBashScript::run()
{
    // NOTE: Starting bash can take a second on Windows, so we run both scripts at the same time.
    WBashScript scriptB;

    QList<WBashScriptResult> results;

    connect(&scriptB, &WBashScript::finished, this,
            [&results](const WBashScriptResult & result) { results.append(result); });

    // NOTE: The second one replaces the first one, that waits for an input that never comes.
    QVERIFY(scriptB.run(write("b.sh", "read"))  .ok);
    QVERIFY(scriptB.run(write("c.sh", "echo a")).ok);

    QVERIFY(scriptB.isRunning());

    WBashScript script;

    QSignalSpy spy(&script, SIGNAL(runningChanged()));

    QString fileName = write("it's a script.sh",
                             "echo \"$#|$1|$2|$3\"; echo error >&2; exit 3");

    // NOTE macOS: Qt splits the accents of the arguments, so we test another alphabet.
    WBashScriptResult result = script.run(fileName, QStringList() << "it's \"$a\"" << ""
                                                                  << QString::fromUtf8("日本"),
                                          false);

    QVERIFY(result.ok == false);

    QCOMPARE(result.output.trimmed(), QString::fromUtf8("3|it's \"$a\"||日本"));

    QCOMPARE(result.outputError.trimmed(), QString("error"));

    QVERIFY(script.isRunning() == false);

    QCOMPARE(spy.count(), 2);

    QTRY_COMPARE(results.count(), 1);

    QVERIFY(results.first().ok);

    QCOMPARE(results.first().output.trimmed(), QString("a"));

    QVERIFY(scriptB.isRunning() == false);
}

void TestBashScript::runInvalid()
{
    WBashScript script;

    QTest::ignoreMessage(QtWarningMsg, "WBashScript::run: fileName none does not exist.");

    QVERIFY(script.run("none").ok == false);

    QVERIFY(script.isRunning() == false);

    script.setPathBash("none");

    QVERIFY(script.run(write("a.sh", ""), QStringList(), false).ok == false);

    QVERIFY(script.isRunning() == false);
}

void TestBashScript::stop()
{
    WBashScript script;

    QSignalSpy spy(&script, SIGNAL(finished(const WBashScriptResult &)));

    QVERIFY(script.run(write("a.sh", "read")).ok);

    QVERIFY(script.isRunning());

    script.stop();
    script.stop();

    QVERIFY(script.isRunning() == false);

    // NOTE: A script that we stop doesn't finish.
    QCOMPARE(spy.count(), 0);
}

W_TEST(TestBashScript)

#include "TestBashScript.moc"
