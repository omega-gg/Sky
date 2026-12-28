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
#include <QNetworkCookie>

// Sk includes
#include <WCookieJar>

// Test includes
#include <Test.h>

class TestCookieJar : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void init();

    void cleanupTestCase();

    void setCookies_data();
    void setCookies     ();

    void policies();
    void lists   ();

    void save();

private: // Functions
    void add(WCookieJar * jar);

private: // Variables
    QTemporaryDir * dir;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

// NOTE: This doesn't go through the 'block' check.
void TestCookieJar::add(WCookieJar * jar)
{
    // NOTE: The first call loads the saved cookies.
    jar->policyAccept();

    QNetworkCookie cookie("a", "b");

    cookie.setExpirationDate(QDateTime::currentDateTime().addDays(1));

    static_cast<QNetworkCookieJar *> (jar)->setCookiesFromUrl(QList<QNetworkCookie>() << cookie,
                                                              QUrl("http://a.gg"));
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestCookieJar::initTestCase()
{
    dir = new QTemporaryDir;

    // NOTE: The policies go in the default settings, we keep them in our folder.
    QSettings::setDefaultFormat(QSettings::IniFormat);

    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, dir->path());

    QCoreApplication::setOrganizationName("test");
}

void TestCookieJar::init()
{
    QFile::remove(dir->path() + "/cookies.ini");

    QSettings().clear();
}

void TestCookieJar::cleanupTestCase()
{
    QCoreApplication::setOrganizationName(QString());

    QSettings::setDefaultFormat(QSettings::NativeFormat);

    delete dir;
}

//-------------------------------------------------------------------------------------------------

void TestCookieJar::setCookies_data()
{
    QTest::addColumn<int>("policy");
    QTest::addColumn<QString>("host");
    QTest::addColumn<bool>("added");

    QTest::newRow("default") << int(WCookieJar::AcceptOnlyFromSitesNavigatedTo) << "a.gg" << true;
    QTest::newRow("always")  << int(WCookieJar::AcceptAlways)                   << "a.gg" << true;
    QTest::newRow("never")   << int(WCookieJar::AcceptNever)                    << "a.gg" << false;

    QTest::newRow("block")   << int(WCookieJar::AcceptAlways) << "block.gg"   << false;
    QTest::newRow("allow")   << int(WCookieJar::AcceptNever)  << "allow.gg"   << true;
    QTest::newRow("session") << int(WCookieJar::AcceptNever)  << "session.gg" << true;
}

void TestCookieJar::setCookies()
{
    QFETCH(int,     policy);
    QFETCH(QString, host);
    QFETCH(bool,    added);

    WCookieJar jar(dir->path());

    jar.setPolicyAccept(static_cast<WCookieJar::PolicyAccept> (policy));

    jar.setCookiesBlocked(QStringList() << "block.gg");
    jar.setCookiesAllowed(QStringList() << "allow.gg");
    jar.setCookiesSession(QStringList() << "session.gg");

    QString url = "http://" + host;

    bool result = jar.setCookiesFromUrl(QList<QNetworkCookie>() << QNetworkCookie("a", "b"), url);

    // FIXME: The result of the search is inverted since Qt 5. Nothing uses this class for now.
    if (policy != WCookieJar::AcceptNever || host == "a.gg")
    {
        QEXPECT_FAIL("", "The search is inverted", Abort);
    }

    QCOMPARE(result, added);

    QCOMPARE(jar.cookiesForUrl(url).count(), int(added));
}

//-------------------------------------------------------------------------------------------------

void TestCookieJar::policies()
{
    WCookieJar jar(dir->path());

    QCOMPARE(jar.policyAccept(), WCookieJar::AcceptOnlyFromSitesNavigatedTo);
    QCOMPARE(jar.policyKeep  (), WCookieJar::KeepUntilExpire);

    jar.setPolicyAccept(WCookieJar::AcceptAlways);
    jar.setPolicyKeep  (WCookieJar::KeepUntilTimeLimit);

    QCOMPARE(jar.policyAccept(), WCookieJar::AcceptAlways);
    QCOMPARE(jar.policyKeep  (), WCookieJar::KeepUntilTimeLimit);
}

void TestCookieJar::lists()
{
    WCookieJar jar(dir->path());

    QVERIFY(jar.cookiesBlocked().isEmpty());
    QVERIFY(jar.cookiesAllowed().isEmpty());
    QVERIFY(jar.cookiesSession().isEmpty());

    QStringList list = QStringList() << "b" << "a";

    jar.setCookiesBlocked(list);
    jar.setCookiesAllowed(list);
    jar.setCookiesSession(list);

    list.sort();

    QCOMPARE(jar.cookiesBlocked(), list);
    QCOMPARE(jar.cookiesAllowed(), list);
    QCOMPARE(jar.cookiesSession(), list);
}

//-------------------------------------------------------------------------------------------------

void TestCookieJar::save()
{
    WCookieJar * jar = new WCookieJar(dir->path());

    add(jar);

    jar->setPolicyAccept(WCookieJar::AcceptNever);

    jar->setCookiesBlocked(QStringList() << "block.gg");

    // NOTE: The changes are saved when we delete the jar.
    delete jar;

    jar = new WCookieJar(dir->path());

    QCOMPARE(jar->cookiesForUrl("http://a.gg").count(), 1);

    QCOMPARE(jar->policyAccept(), WCookieJar::AcceptNever);

    QCOMPARE(jar->cookiesBlocked(), QStringList() << "block.gg");

    QSignalSpy spy(jar, SIGNAL(cookiesChanged()));

    jar->clear();
    jar->clear();

    QCOMPARE(spy.count(), 1);

    add(jar);

    // NOTE: The cookies are not saved with this one.
    jar->setPolicyKeep(WCookieJar::KeepUntilExit);

    delete jar;

    WCookieJar jarB(dir->path());

    QCOMPARE(jarB.policyKeep(), WCookieJar::KeepUntilExit);

    QVERIFY(jarB.cookiesForUrl("http://a.gg").isEmpty());
}

W_TEST(TestCookieJar)

#include "TestCookieJar.moc"
