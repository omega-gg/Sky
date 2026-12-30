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
#include <WBackendSubtitle>
#include <WControllerPlaylist>

// Test includes
#include <Test.h>
#include <TestServer.h>

//-------------------------------------------------------------------------------------------------
// TestBackendSubtitle
//-------------------------------------------------------------------------------------------------

class TestBackendSubtitle : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void init   ();
    void cleanup();

    void properties();

    void load_data();
    void load     ();

    void loadLast  ();
    void loadLength();
    void loadSync  ();

    void loadInvalid_data();
    void loadInvalid     ();

    void currentTime    ();
    void currentTimeBack();

    void delay      ();
    void enabled    ();
    void timer      ();

    void setSource();
    void clear    ();

    void benchLoad();

private: // Functions
    void add(const QByteArray & data);

    bool loadData(const QByteArray & data);

private: // Variables
    TestServer * _server;

    WBackendSubtitle * _subtitle;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

void TestBackendSubtitle::add(const QByteArray & data)
{
    _server->add("/a.srt", data);

    _subtitle->setSource(_server->url("/a.srt"));
}

bool TestBackendSubtitle::loadData(const QByteArray & data)
{
    QSignalSpy spy(_subtitle, SIGNAL(loaded(bool)));

    add(data);

    return (spy.wait() && spy.first().first().toBool());
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestBackendSubtitle::initTestCase()
{
    if (WControllerPlaylist::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER(WControllerPlaylist);
    }
}

void TestBackendSubtitle::init()
{
    _server = new TestServer;

    _subtitle = new WBackendSubtitle;
}

void TestBackendSubtitle::cleanup()
{
    delete _subtitle;
    delete _server;
}

//-------------------------------------------------------------------------------------------------

void TestBackendSubtitle::properties()
{
    QVERIFY(_subtitle->thread());
    QVERIFY(_subtitle->isEnabled());

    QCOMPARE(_subtitle->source(), QString());
    QCOMPARE(_subtitle->text  (), QString());

    QCOMPARE(_subtitle->retry(), true);

    QCOMPARE(_subtitle->currentTime(), -1);
    QCOMPARE(_subtitle->delay      (),  0);

    QSignalSpy spyThread (_subtitle, SIGNAL(threadChanged ()));
    QSignalSpy spyEnabled(_subtitle, SIGNAL(enabledChanged()));
    QSignalSpy spyRetry  (_subtitle, SIGNAL(retryChanged  ()));
    QSignalSpy spyTime   (_subtitle, SIGNAL(currentTimeChanged()));
    QSignalSpy spyDelay  (_subtitle, SIGNAL(delayChanged()));

    for (int i = 0; i < 2; i++)
    {
        _subtitle->setThread (NULL);
        _subtitle->setEnabled(false);
        _subtitle->setRetry  (0);

        _subtitle->setCurrentTime(1000);
        _subtitle->setDelay      (100);
    }

    QVERIFY(_subtitle->thread() == NULL);

    QCOMPARE(_subtitle->isEnabled(), false);
    QCOMPARE(_subtitle->retry    (), false);

    QCOMPARE(_subtitle->currentTime(), 1000);
    QCOMPARE(_subtitle->delay      (),  100);

    QCOMPARE(spyThread .count(), 1);
    QCOMPARE(spyEnabled.count(), 1);
    QCOMPARE(spyRetry  .count(), 1);
    QCOMPARE(spyTime   .count(), 1);
    QCOMPARE(spyDelay  .count(), 1);
}

//-------------------------------------------------------------------------------------------------

void TestBackendSubtitle::load_data()
{
    QTest::addColumn<QByteArray>("data");
    QTest::addColumn<QString>   ("result");

    QByteArray time = "1\n00:00:01,000 --> 00:00:02,000\n";

    QTest::newRow("text")  << time + "a\n\n"    << "a";
    QTest::newRow("lines") << time + "a\nb\n\n" << "a<br>b";
    QTest::newRow("html")  << time + "<i>a</i>\n\n" << "<i>a</i>";

    QTest::newRow("windows")
        << QByteArray("1\r\n00:00:01,000 --> 00:00:02,000\r\na\r\nb\r\n\r\n") << "a<br>b";

    QTest::newRow("bom") << "\xEF\xBB\xBF" + time + "a\n\n" << "a";

    QTest::newRow("utf8") << time + "\xC3\xA9t\xC3\xA9\n\n"
                          << QString::fromUtf8("\xC3\xA9t\xC3\xA9");

    QTest::newRow("latin")
        << time + "l'\xE9t\xE9 \xE0 la plage, tr\xE8s t\xF4t le matin\n\n"
        << QString::fromUtf8("l'\xC3\xA9t\xC3\xA9 \xC3\xA0 la plage, tr\xC3\xA8s t\xC3\xB4t le "
                             "matin");

    QTest::newRow("noNumber") << time.mid(2)              + "a\n\n" << "a";
    QTest::newRow("empty")    << time + '\n' + time + "a\n\n" << "a";
}

void TestBackendSubtitle::load()
{
    QFETCH(QByteArray, data);
    QFETCH(QString,    result);

    _subtitle->setCurrentTime(1500);

    QVERIFY(loadData(data));

    QCOMPARE(_subtitle->text(), result);
}

void TestBackendSubtitle::loadLast()
{
    QVERIFY(loadData("1\n00:00:01,000 --> 00:00:02,000\na\n\n"
                     "2\n00:00:03,000 --> 00:00:04,000\nb\n"));

    _subtitle->setCurrentTime(3500);

    // FIXME: We only add a text when it's followed by an empty line.
    QEXPECT_FAIL("", "The last text is missing", Continue);

    QCOMPARE(_subtitle->text(), QString("b"));
}

void TestBackendSubtitle::loadLength()
{
    _subtitle->setCurrentTime(1500);

    QVERIFY(loadData("1\n00:00:01,000 --> 00:00:02,000\n" + QByteArray(2000, 'a') + "\n\n"));

    QVERIFY(_subtitle->text().length() <= 1000);
}

void TestBackendSubtitle::loadSync()
{
    _subtitle->setThread(NULL);

    _subtitle->setCurrentTime(1500);

    QVERIFY(loadData("1\n00:00:01,000 --> 00:00:02,000\na\n\n"));

    QCOMPARE(_subtitle->text(), QString("a"));
}

void TestBackendSubtitle::loadInvalid_data()
{
    QTest::addColumn<QByteArray>("data");
    QTest::addColumn<QByteArray>("status");

    QTest::newRow("error") << QByteArray() << QByteArray("404 Not Found");
    QTest::newRow("empty") << QByteArray() << QByteArray("200 OK");

    QTest::newRow("text") << QByteArray("a\n\nb\n\n") << QByteArray("200 OK");
}

void TestBackendSubtitle::loadInvalid()
{
    QFETCH(QByteArray, data);
    QFETCH(QByteArray, status);

    _server->add("/a.srt", data, "Content-Type: text/plain", status);

    QSignalSpy spy(_subtitle, SIGNAL(loaded(bool)));

    _subtitle->setSource(_server->url("/a.srt"));

    QTRY_COMPARE(spy.count(), 1);

    QCOMPARE(spy.first().first().toBool(), false);

    _subtitle->setCurrentTime(1500);

    QCOMPARE(_subtitle->text(), QString());
}

//-------------------------------------------------------------------------------------------------

void TestBackendSubtitle::currentTime()
{
    QVERIFY(loadData("1\n00:00:01,000 --> 00:00:02,000\na\n\n"
                     "2\n00:00:02,000 --> 00:00:03,000\nb\n\n"
                     "3\n01:00:00,500 --> 01:00:01,000\nc\n\n"));

    const int times[] = { 0, 1001, 1500, 2500, 3500, 3600600, 3700000, 1500, 0, 2500, 1500, 3500 };

    const char * texts[] = { "", "a", "a", "b", "", "c", "", "a", "", "b", "a", "" };

    for (int i = 0; i < 12; i++)
    {
        _subtitle->setCurrentTime(times[i]);

        QCOMPARE(_subtitle->text(), QString(texts[i]));
    }
}

// NOTE: We go back to the last text, once it's gone.
void TestBackendSubtitle::currentTimeBack()
{
    QVERIFY(loadData("1\n00:00:01,000 --> 00:00:02,000\na\n\n"
                     "2\n00:00:03,000 --> 00:00:04,000\nb\n\n"));

    _subtitle->setCurrentTime(1500);
    _subtitle->setCurrentTime(2500);

    QCOMPARE(_subtitle->text(), QString());

    _subtitle->setCurrentTime(1500);

    // FIXME: We think that this text is still there. A player buffers on seek, which clears it.
    QEXPECT_FAIL("", "The text is missing", Continue);

    QCOMPARE(_subtitle->text(), QString("a"));

    _subtitle->setCurrentTime(3500);
    _subtitle->setCurrentTime(4500);
    _subtitle->setCurrentTime(5000);

    _subtitle->setCurrentTime(3500);

    QEXPECT_FAIL("", "The last text is missing", Continue);

    QCOMPARE(_subtitle->text(), QString("b"));
}

void TestBackendSubtitle::delay()
{
    QVERIFY(loadData("1\n00:00:01,000 --> 00:00:02,000\na\n\n"));

    _subtitle->setCurrentTime(500);

    QCOMPARE(_subtitle->text(), QString());

    _subtitle->setDelay(1000);

    QCOMPARE(_subtitle->text(), QString("a"));

    _subtitle->setDelay(0);

    QCOMPARE(_subtitle->text(), QString());

    _subtitle->setCurrentTime(2500);
    _subtitle->setDelay(-1000);

    QCOMPARE(_subtitle->text(), QString("a"));
}

void TestBackendSubtitle::enabled()
{
    QVERIFY(loadData("1\n00:00:01,000 --> 00:00:02,000\na\n\n"));

    _subtitle->setCurrentTime(1500);

    QSignalSpy spy(_subtitle, SIGNAL(textChanged()));

    _subtitle->setEnabled(false);

    QCOMPARE(_subtitle->text(), QString());

    _subtitle->setCurrentTime(1600);

    QCOMPARE(_subtitle->text(), QString());

    _subtitle->setEnabled(true);

    QCOMPARE(_subtitle->text(), QString("a"));

    QCOMPARE(spy.count(), 2);
}

// NOTE: The text goes away on its own, without waiting for the player.
void TestBackendSubtitle::timer()
{
    QVERIFY(loadData("1\n00:00:01,000 --> 00:00:01,100\na\n\n"
                     "2\n00:00:01,100 --> 00:00:01,200\nb\n\n"));

    _subtitle->setCurrentTime(1000);

    QCOMPARE(_subtitle->text(), QString("a"));

    QTRY_COMPARE_WITH_TIMEOUT(_subtitle->text(), QString("b"), 1000);
    QTRY_COMPARE_WITH_TIMEOUT(_subtitle->text(), QString(),    1000);

    QVERIFY(_subtitle->currentTime() >= 1200);
}

//-------------------------------------------------------------------------------------------------

void TestBackendSubtitle::setSource()
{
    _server->add("/b.srt", "1\n00:00:01,000 --> 00:00:02,000\nb\n\n");

    _subtitle->setCurrentTime(1500);

    QSignalSpy spy      (_subtitle, SIGNAL(loaded(bool)));
    QSignalSpy spySource(_subtitle, SIGNAL(sourceChanged()));

    // NOTE: This one never replies.
    _subtitle->setSource(_server->url("/a.srt"));

    for (int i = 0; i < 2; i++)
    {
        _subtitle->setSource(_server->url("/b.srt"));
    }

    QCOMPARE(_subtitle->source(), _server->url("/b.srt"));

    QCOMPARE(spySource.count(), 2);

    QTRY_COMPARE(_subtitle->text(), QString("b"));

    // NOTE: The first source is not loaded.
    QCOMPARE(spy.count(), 2);

    QCOMPARE(spy.first().first().toBool(), false);
    QCOMPARE(spy.last ().first().toBool(), true);

    // NOTE: The text goes away while we load the next one.
    add("1\n00:00:01,000 --> 00:00:02,000\na\n\n");

    QCOMPARE(_subtitle->text(), QString());

    QTRY_COMPARE(_subtitle->text(), QString("a"));
}

void TestBackendSubtitle::clear()
{
    QSignalSpy spy(_subtitle, SIGNAL(loaded(bool)));

    _subtitle->setSource(_server->url("/a.srt"));
    _subtitle->setSource(QString());

    QCOMPARE(spy.count(), 1);

    QCOMPARE(spy.first().first().toBool(), false);

    _subtitle->setCurrentTime(1500);

    QVERIFY(loadData("1\n00:00:01,000 --> 00:00:02,000\na\n\n"));

    QCOMPARE(_subtitle->text(), QString("a"));

    _subtitle->setSource(QString());

    QCOMPARE(_subtitle->text(), QString());
}

//-------------------------------------------------------------------------------------------------

// NOTE: This is the size of a movie.
void TestBackendSubtitle::benchLoad()
{
    QByteArray data;

    for (int i = 0; i < 1500; i++)
    {
        data.append("1\n00:00:01,000 --> 00:00:02,000\nHello there,\nhow are you today?\n\n");
    }

    _subtitle->setThread(NULL);

    QBENCHMARK
    {
        loadData(data);

        _subtitle->setSource(QString());
    }
}

W_TEST(TestBackendSubtitle)

#include "TestBackendSubtitle.moc"
