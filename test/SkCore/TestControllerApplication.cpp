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
// Qt includes
#include <QMimeData>
#include <QTimeZone>

// Sk includes
#include <WControllerApplication>
#include <WRegExp>

// Test includes
#include <Test.h>

class TestControllerApplication : public QObject
{
    Q_OBJECT

private slots:
    void extractParameter();
    void variantsToInts  ();
    void duplicateMime   ();

    void env();

    void versionCheck_data();
    void versionCheck();

    void getVersionLite();

    void file();

    void wait();

    void indexBefore();
    void indexSkip  ();

    void format      ();
    void base64      ();
    void replaceFirst();

    void split();

    void splitArguments_data();
    void splitArguments();

    void insertLine ();
    void insertLines();

    void removeLine ();
    void removeLines();

    void slice_data();
    void slice();

    void slices_data();
    void slices();

    void sliceIndex();

    void extractText   ();
    void extractLine   ();
    void skipCharacters();
    void checkEscaped  ();

    void regExp();

    void readCodec    ();
    void unicodeToUtf8();
    void detectCodec  ();

    void random          ();
    void generateHmacSha1();

    void extractMessage();

    void date       ();
    void currentDate();
    void dateString ();

    void dateToText     ();
    void dateToTextToday();

    void extractMsecs_data();
    void extractMsecs();

    void languages();

    void readBml();
    void bml    ();

    void type();

    void properties_data();
    void properties();

    void benchSlices  ();
    void benchReadUtf8();
};

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestControllerApplication::extractParameter()
{
    QCOMPARE(Sk::extractParameter("--a=b=c"), QString("b=c"));

    QVERIFY(Sk::extractParameter("--a").isNull());
}

void TestControllerApplication::variantsToInts()
{
    QCOMPARE(Sk::variantsToInts(QVariantList() << 1 << "2" << "a"), QList<int>() << 1 << 2 << 0);
}

void TestControllerApplication::duplicateMime()
{
    QMimeData data;

    data.setData("a", "1");
    data.setData("b", "2");

    QMimeData * mime = Sk::duplicateMime(&data);

    QCOMPARE(mime->formats(), data.formats());

    QCOMPARE(mime->data("b"), QByteArray("2"));

    delete mime;
}

//-------------------------------------------------------------------------------------------------

void TestControllerApplication::env()
{
    Sk::setEnv("SK_TEST_ENV", "1");

    QCOMPARE(Sk::getEnv("SK_TEST_ENV"), QByteArray("1"));

    QVERIFY(Sk::getEnv("SK_TEST_NONE").isNull());
}

//-------------------------------------------------------------------------------------------------

void TestControllerApplication::versionCheck_data()
{
    QTest::addColumn<QString>("versionA");
    QTest::addColumn<QString>("versionB");
    QTest::addColumn<int>    ("result");

    QTest::newRow("equal")  << "1.2.3"   << "1.2.3"   << 0;
    QTest::newRow("dash")   << "1.2.3-4" << "1.2.3.4" << 0;
    QTest::newRow("empty")  << ""        << "1.2.3"   << 0;
    QTest::newRow("number") << "1.9.0"   << "1.10.0"  << -1;
    QTest::newRow("major")  << "2.0"     << "1.9.9"   << 1;
    QTest::newRow("length") << "1.2"     << "1.2.0"   << -1;
}

void TestControllerApplication::versionCheck()
{
    QFETCH(QString, versionA);
    QFETCH(QString, versionB);
    QFETCH(int,     result);

    QCOMPARE(Sk::versionCheck(versionA, versionB), result);
    QCOMPARE(Sk::versionCheck(versionB, versionA), -result);

    QCOMPARE(Sk::versionIsLower (versionA, versionB), result == -1);
    QCOMPARE(Sk::versionIsHigher(versionA, versionB), result == 1);
}

void TestControllerApplication::getVersionLite()
{
    QCOMPARE(Sk::getVersionLite("3.1.3-0"), QString("3.1.3"));
    QCOMPARE(Sk::getVersionLite("3.1.3"),   QString("3.1.3"));
}

//-------------------------------------------------------------------------------------------------

void TestControllerApplication::file()
{
    QString path = QDir::currentPath();

    QTemporaryDir dir;

    QVERIFY(Sk::fileExists(dir.path() + "/none") == false);

    Sk::setCurrentPath(dir.path());

    QCOMPARE(QDir(QDir::currentPath()).canonicalPath(), QDir(dir.path()).canonicalPath());

    Sk::setCurrentPath(path);

    QVERIFY(Sk::fileExists(QCoreApplication::applicationFilePath()));
}

void TestControllerApplication::wait()
{
    QTime time = Sk::getTime();

    Sk::wait(5);

    QVERIFY(Sk::getElapsed(time) >= 5);
}

//-------------------------------------------------------------------------------------------------

void TestControllerApplication::indexBefore()
{
    QCOMPARE(Sk::indexBefore("a.b.c", '.'),     3);
    QCOMPARE(Sk::indexBefore("a.b.c", '.', 10), 3);
    QCOMPARE(Sk::indexBefore("a.b.c", '.', 3),  3);
    QCOMPARE(Sk::indexBefore("a.b.c", '.', 2),  1);
    QCOMPARE(Sk::indexBefore("a.b.c", '.', 0),  -1);
    QCOMPARE(Sk::indexBefore("a.b.c", '.', -2), -1);
    QCOMPARE(Sk::indexBefore("",      '.'),     -1);
}

void TestControllerApplication::indexSkip()
{
    QCOMPARE(Sk::indexSkip("a b c", " ", 0), 1);
    QCOMPARE(Sk::indexSkip("a b c", " ", 1), 3);
    QCOMPARE(Sk::indexSkip("a b c", " ", 2), 5);
    QCOMPARE(Sk::indexSkip("a b c", " ", 3), -1);
}

//-------------------------------------------------------------------------------------------------

void TestControllerApplication::format()
{
    QCOMPARE(Sk::trim    (" a  b\n"), QString("a  b"));
    QCOMPARE(Sk::simplify(" a  b\n"), QString("a b"));

    QCOMPARE(Sk::reverse("abc"), QString("cba"));

    QCOMPARE(Sk::capitalize("abc"), QString("Abc"));
    QCOMPARE(Sk::capitalize(""),    QString());

    QCOMPARE(Sk::quote("a"), QString("\"a\""));

    QCOMPARE(Sk::tabs(2),    QString("        "));
    QCOMPARE(Sk::tabs(2, 1), QString("  "));
}

void TestControllerApplication::base64()
{
    QString text = QString::fromUtf8("a \xc3\xa9 \xe2\x82\xac");

    QCOMPARE(Sk::extractBase64(Sk::compressBase64(text)), text);
}

void TestControllerApplication::replaceFirst()
{
    QString string = "a-b-c-d";

    Sk::replaceFirst(&string, "-", "+");

    QCOMPARE(string, QString("a+b-c-d"));

    Sk::replaceFirst(&string, "-", "", 4);

    QCOMPARE(string, QString("a+b-cd"));

    Sk::replaceFirst(&string, "none", "+");

    QCOMPARE(string, QString("a+b-cd"));
}

//-------------------------------------------------------------------------------------------------

void TestControllerApplication::split()
{
    QStringList list = QStringList() << "a" << "b";

    QCOMPARE(Sk::split(",a,,b,", ","), list);
    QCOMPARE(Sk::split(",a,,b,", ','), list);

    QVERIFY(Sk::split("", ",").isEmpty());

    QCOMPARE(Sk::splitCommand("a  \"b c\" d"), QStringList() << "a" << "b c" << "d");
}

void TestControllerApplication::splitArguments_data()
{
    QTest::addColumn<QString>    ("arguments");
    QTest::addColumn<QStringList>("result");

    QTest::newRow("empty")  << ""              << QStringList();
    QTest::newRow("spaces") << " a  b "        << (QStringList() << "a" << "b");
    QTest::newRow("quotes") << "a \"b c\" d"   << (QStringList() << "a" << "b c" << "d");
    QTest::newRow("middle") << "a=\"b c\" d"   << (QStringList() << "a=b c" << "d");
    QTest::newRow("escape") << "\"a \\\"b\\\"" << (QStringList() << "a \"b\"");
}

void TestControllerApplication::splitArguments()
{
    QFETCH(QString,     arguments);
    QFETCH(QStringList, result);

    QCOMPARE(Sk::splitArguments(arguments), result);
}

//-------------------------------------------------------------------------------------------------

void TestControllerApplication::insertLine()
{
    QString string = "a\nb\na\n";

    Sk::insertLine(&string, "x", "a", 1);

    QCOMPARE(string, QString("a\nb\na\nx\n"));

    Sk::insertLine(&string, "x", "none");

    QCOMPARE(string, QString("a\nb\na\nx\n"));
}

void TestControllerApplication::insertLines()
{
    QString string = "a\nb\na\n";

    // NOTE: The line contains the pattern.
    Sk::insertLines(&string, "aa", "a");

    QCOMPARE(string, QString("a\naa\nb\na\naa\n"));

    string = "a\nb\na\n";

    Sk::insertLines(&string, "x", "a", 0, 3);

    QCOMPARE(string, QString("a\nx\nb\na\n"));
}

void TestControllerApplication::removeLine()
{
    QString string = "a1\nb1\nb2";

    Sk::removeLine(&string, "b");

    QCOMPARE(string, QString("a1\nb2"));

    Sk::removeLine(&string, "2");

    QCOMPARE(string, QString("a1\n"));

    Sk::removeLine(&string, "none");
    Sk::removeLine(&string, "a");

    QCOMPARE(string, QString(""));
}

void TestControllerApplication::removeLines()
{
    QString string = "b1\na1\nb2\na2\nb3";

    Sk::removeLines(&string, "b");

    QCOMPARE(string, QString("a1\na2\n"));

    string = "b1\na1\nb2";

    // FIXME: The 'to' index is not taken into account.
    Sk::removeLines(&string, "b", 0, 2);

    QEXPECT_FAIL("", "The 'to' index", Continue);

    QCOMPARE(string, QString("a1\nb2"));
}

//-------------------------------------------------------------------------------------------------

void TestControllerApplication::slice_data()
{
    QTest::addColumn<int>    ("from");
    QTest::addColumn<QString>("start");
    QTest::addColumn<QString>("end");
    QTest::addColumn<QString>("result");
    QTest::addColumn<QString>("resultIn");

    QTest::newRow("match")    << 0 << "<b>"  << "</b>" << "<b>1</b>" << "1";
    QTest::newRow("from")     << 2 << "<b>"  << "</b>" << "<b>2</b>" << "2";
    QTest::newRow("no start") << 0 << "none" << "</b>" << ""         << "";
    QTest::newRow("no end")   << 2 << "2"    << "none" << "2</b>c"   << "</b>c";
}

void TestControllerApplication::slice()
{
    QFETCH(int,     from);
    QFETCH(QString, start);
    QFETCH(QString, end);
    QFETCH(QString, result);
    QFETCH(QString, resultIn);

    QString string = "a<b>1</b><b>2</b>c";

    QCOMPARE(Sk::slice(string, start,          end,          from), result);
    QCOMPARE(Sk::slice(string, WRegExp(start), WRegExp(end), from), result);

    QCOMPARE(Sk::sliceIn(string, start,          end,          from), resultIn);
    QCOMPARE(Sk::sliceIn(string, WRegExp(start), WRegExp(end), from), resultIn);
}

void TestControllerApplication::slices_data()
{
    QTest::addColumn<int>        ("from");
    QTest::addColumn<QString>    ("start");
    QTest::addColumn<QString>    ("end");
    QTest::addColumn<QStringList>("result");
    QTest::addColumn<QStringList>("resultIn");

    QTest::newRow("match") << 0 << "<b>" << "</b>" << (QStringList() << "<b>1</b>" << "<b>2</b>")
                                                   << (QStringList() << "1" << "2");

    QTest::newRow("from") << 2 << "<b>" << "</b>" << (QStringList() << "<b>2</b>")
                                                  << (QStringList() << "2");

    QTest::newRow("no start") << 0 << "none" << "</b>" << QStringList() << QStringList();

    QTest::newRow("no end") << 2 << "2" << "none" << (QStringList() << "2</b>c")
                                                  << (QStringList() << "</b>c");
}

void TestControllerApplication::slices()
{
    QFETCH(int,         from);
    QFETCH(QString,     start);
    QFETCH(QString,     end);
    QFETCH(QStringList, result);
    QFETCH(QStringList, resultIn);

    QString string = "a<b>1</b><b>2</b>c";

    QCOMPARE(Sk::slices(string, start,          end,          from), result);
    QCOMPARE(Sk::slices(string, WRegExp(start), WRegExp(end), from), result);

    QCOMPARE(Sk::slicesIn(string, start,          end,          from), resultIn);
    QCOMPARE(Sk::slicesIn(string, WRegExp(start), WRegExp(end), from), resultIn);
}

void TestControllerApplication::sliceIndex()
{
    QCOMPARE(Sk::slice("abcdef", 2, 4),  QString("cd"));
    QCOMPARE(Sk::slice("abcdef", 4, 10), QString("ef"));

    // NOTE: An empty start would match forever.
    QVERIFY(Sk::slices("abc", "",        "b")         .isEmpty());
    QVERIFY(Sk::slices("abc", WRegExp(), WRegExp("b")).isEmpty());
}

//-------------------------------------------------------------------------------------------------

void TestControllerApplication::extractText()
{
    QString string = "ab,cd;ef";

    QCOMPARE(Sk::extractText(&string, ",", 1), QString("b"));

    QCOMPARE(string, QString(",cd;ef"));

    QCOMPARE(Sk::extractText(&string, WRegExp("[,;]"), 1), QString("cd"));

    QCOMPARE(string, QString(";ef"));

    QCOMPARE(Sk::extractText(&string, WRegExp("[0-9]"), 1), QString("ef"));

    QVERIFY(string.isEmpty());

    string = "ab";

    QCOMPARE(Sk::extractText(&string, ","), QString("ab"));

    QVERIFY(string.isEmpty());
}

void TestControllerApplication::extractLine()
{
    QString string = "ab\n\ncd";

    QCOMPARE(Sk::getLine(string),    QString("ab"));
    QCOMPARE(Sk::getLine(string, 4), QString("cd"));

    QCOMPARE(Sk::extractLine(&string, 1), QString("b"));
    QCOMPARE(Sk::extractLine(&string),    QString(""));
    QCOMPARE(Sk::extractLine(&string),    QString("cd"));

    QVERIFY(string.isEmpty());
}

void TestControllerApplication::skipCharacters()
{
    QString string = "--  a -";

    Sk::skipCharacters(&string, '-');

    QCOMPARE(string, QString("  a -"));

    Sk::skipSpaces(&string);

    QCOMPARE(string, QString("a -"));
}

void TestControllerApplication::checkEscaped()
{
    QVERIFY(Sk::checkEscaped("a\\\"", 2));

    QVERIFY(Sk::checkEscaped("a\\\\\"", 3) == false);
    QVERIFY(Sk::checkEscaped("\"",      0) == false);
}

//-------------------------------------------------------------------------------------------------

void TestControllerApplication::regExp()
{
    WRegExp regExp("([a-z])=([0-9])");

    QCOMPARE(Sk::regExpCap("a=1 b=2", regExp, 2),    QString("1"));
    QCOMPARE(Sk::regExpCap("a=1 b=2", regExp, 2, 1), QString("2"));

    QStringList captured;

    QCOMPARE(Sk::regExpCapture(&captured, "a=1 b=2", regExp, 1), 4);

    QCOMPARE(captured, QStringList() << "b=2" << "b" << "2");

    QCOMPARE(Sk::regExpCapture(&captured, "a", regExp, 0), -1);
}

//-------------------------------------------------------------------------------------------------

void TestControllerApplication::readCodec()
{
    QString text = QString::fromUtf8("a\xc3\xa9");

    QCOMPARE(Sk::readUtf8 ("a\xc3\xa9"), text);
    QCOMPARE(Sk::readAscii("a\xe9"),     text);

    QCOMPARE(Sk::readCodec("a\xe9",     "iso-8859-1"), text);
    QCOMPARE(Sk::readCodec("a\xc3\xa9", "none"),       text);

    // NOTE: When the data is invalid we read it as latin.
    QCOMPARE(Sk::readUtf8("a\xe9 b"), text + " b");

    QCOMPARE(Sk::latinToUtf8(QString::fromLatin1("a\xc3\xa9")), text);
}

void TestControllerApplication::unicodeToUtf8()
{
    QCOMPARE(Sk::unicodeToUtf8("\\u00e9 a\\u20AC\\u12"),
             QString::fromUtf8("\xc3\xa9 a\xe2\x82\xac\\u12"));
}

void TestControllerApplication::detectCodec()
{
    QCOMPARE(Sk::detectCodec("\xc3\xa9t\xc3\xa9 \xe2\x82\xac"), QString("utf-8"));
}

//-------------------------------------------------------------------------------------------------

void TestControllerApplication::random()
{
    QVERIFY(Sk::randomInt() >= 0);

    QByteArray string = Sk::randomString(32);

    QVERIFY(WRegExp("^[a-zA-Z0-9]{32}$").exactMatch(string));

    QVERIFY(Sk::randomString(32) != string);
}

void TestControllerApplication::generateHmacSha1()
{
    // NOTE: These are the test cases 1 and 6 from the RFC 2202.
    QCOMPARE(Sk::generateHmacSha1("Hi There", QByteArray(20, '\x0b')),
             QByteArray("thcxhlUFcmTii8C2+zeMjvFGvgA="));

    QCOMPARE(Sk::generateHmacSha1("Test Using Larger Than Block-Size Key - Hash Key First",
                                  QByteArray(80, '\xaa')),
             QByteArray("qkrl4VJy0A6VcFY3zoo7Ve1AIRI="));
}

//-------------------------------------------------------------------------------------------------

void TestControllerApplication::extractMessage()
{
    QVERIFY(Sk::extractMessage("app").isEmpty());

    QCOMPARE(Sk::extractMessage("app http://omega.gg"), QString("http://omega.gg"));

    // FIXME Windows: The backslashes are removed from the path.
    QEXPECT_FAIL("", "Windows path", Continue);

    QCOMPARE(Sk::extractMessage("C:\\app.exe C:\\a\\b.vbml"), QString("C:\\a\\b.vbml"));
}

//-------------------------------------------------------------------------------------------------

void TestControllerApplication::date()
{
    QDateTime date = Sk::dateFromSecs(1000000000);

    QCOMPARE(Sk::dateToSecs (date), Q_INT64_C(1000000000));
    QCOMPARE(Sk::dateToMSecs(date), Q_INT64_C(1000000000000));

    QCOMPARE(Sk::dateToStringNumber(date), QString("1000000000"));

    QVERIFY(Sk::dateFromSecs(0).isValid() == false);

    QVERIFY(Sk::dateToStringNumber(QDateTime()).isNull());

    QCOMPARE(Sk::getMsecs(QTime(1, 2, 3, 4)), 3723004);

    // NOTE: The week starts on Monday.
    QCOMPARE(Sk::getMsecsWeek(QDateTime(QDate(2026, 12, 28), QTime(1, 0))), 3600000);
    QCOMPARE(Sk::getMsecsWeek(QDateTime(QDate(2026, 12, 27), QTime(0, 0))), 518400000);
}

void TestControllerApplication::currentDate()
{
    qint64 msecs = QDateTime::currentMSecsSinceEpoch();

    QVERIFY(qAbs(Sk::dateToMSecs(Sk::getDate()) - msecs) < 60000);

    QVERIFY(qAbs(Sk::currentDateToMSecs() - msecs)        < 60000);
    QVERIFY(qAbs(Sk::currentDateToSecs () - msecs / 1000) < 60);

    QVERIFY(Sk::currentDateToMSecsWeek() >= 0 && Sk::currentDateToMSecsWeek() < 604800000);

    QCOMPARE(Sk::currentDateUtc("")          .offsetFromUtc(), 0);
    QCOMPARE(Sk::currentDateUtc("Asia/Tokyo").offsetFromUtc(), 32400);
}

void TestControllerApplication::dateString()
{
    QDateTime date(QDate(2026, 12, 28), QTime(10, 20, 30));

    QCOMPARE(Sk::dateToString(date, "yyyy/MM/dd hh:mm"), QString("2026/12/28 10:20"));

    QCOMPARE(Sk::bmlDate(date), QString("2026-12-28T10:20:30"));

    QCOMPARE(Sk::currentDateString().length(), 23);
}

//-------------------------------------------------------------------------------------------------

void TestControllerApplication::dateToText()
{
    QDateTime date = QDateTime::currentDateTime();

    QCOMPARE(Sk::dateToText(date.addDays  (-800)), QString("2 years ago"));
    QCOMPARE(Sk::dateToText(date.addDays  (-400)), QString("1 year ago"));
    QCOMPARE(Sk::dateToText(date.addMonths(-2)),   QString("2 months ago"));
    QCOMPARE(Sk::dateToText(date.addDays  (-3)),   QString("3 days ago"));
    QCOMPARE(Sk::dateToText(date.addDays  (-1)),   QString("1 day ago"));

    date.setTime(QTime(0, 0));

    QCOMPARE(Sk::dateToText(date), QString("Moments ago"));

    QVERIFY(Sk::dateToText(QDateTime()).isNull());
}

void TestControllerApplication::dateToTextToday()
{
    QDateTime date = QDateTime::currentDateTime();

    if (date.time().hour() < 3) QSKIP("Three hours ago was yesterday.");

    QCOMPARE(Sk::dateToText(date.addSecs(-9000)), QString("2 hours ago"));
    QCOMPARE(Sk::dateToText(date.addSecs(-5400)), QString("1 hour ago"));
    QCOMPARE(Sk::dateToText(date.addSecs(-150)),  QString("2 minutes ago"));
    QCOMPARE(Sk::dateToText(date.addSecs(-90)),   QString("1 minute ago"));

    QVERIFY(Sk::dateToText(date.addSecs(-30)).endsWith(" seconds ago"));
}

//-------------------------------------------------------------------------------------------------

void TestControllerApplication::extractMsecs_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<int>    ("result");

    QTest::newRow("empty")         << ""             << 0;
    QTest::newRow("seconds")       << "2"            << 2000;
    QTest::newRow("seconds msecs") << "2.003"        << 2003;
    QTest::newRow("minutes")       << "01:02"        << 62000;
    QTest::newRow("minutes msecs") << "01:02.003"    << 62003;
    QTest::newRow("hours")         << "01:01:02"     << 3662000;
    QTest::newRow("hours msecs")   << "01:01:02.003" << 3662003;
    QTest::newRow("invalid")       << "1:1:1:1"      << 5;
}

void TestControllerApplication::extractMsecs()
{
    QFETCH(QString, text);
    QFETCH(int,     result);

    QCOMPARE(Sk::extractMsecs(text, 5), result);
}

//-------------------------------------------------------------------------------------------------

void TestControllerApplication::languages()
{
    QVERIFY(Sk::getLocales  ().contains("fr_FR"));
    QVERIFY(Sk::getLanguages().contains("French"));

    QCOMPARE(Sk::getLocales().count(), Sk::getLanguages().count());

    QCOMPARE(Sk::localeFromLanguage("French"), QString("fr_FR"));
    QCOMPARE(Sk::localeToLanguage  ("fr_FR"),  QString("French"));

    QVERIFY(Sk::localeFromLanguage("none").isNull());
}

//-------------------------------------------------------------------------------------------------

void TestControllerApplication::readBml()
{
    QCOMPARE(Sk::readBml("a\\\r\nb\tc\r\n"), QString("ab c\n"));
}

void TestControllerApplication::bml()
{
    QString bml;

    Sk::bmlVersion(bml, "vbml", "1.0");

    Sk::bmlTag  (bml, "a");
    Sk::bmlPair (bml, "  b", "1");
    Sk::bmlPair (bml, "  c", "");
    Sk::bmlList (bml, "d");
    Sk::bmlValue(bml, "  e", "\n\n");
    Sk::bmlValue(bml, "");

    QCOMPARE(bml, QString("# vbml 1.0\na:\n  b: 1\nd: |\n  e\n\n"));
}

//-------------------------------------------------------------------------------------------------

void TestControllerApplication::type()
{
    QCOMPARE(sk->type(), Sk::Multiple);

    QVERIFY(sk->isMultiple());
    QVERIFY(sk->isCore    ());

    QVERIFY(sk->isSingle  () == false);
    QVERIFY(sk->isGui     () == false);
    QVERIFY(sk->isQuitting() == false);

    QCOMPARE(sk->osWin() + sk->osMac() + sk->osLinux(), 1);

    QVERIFY(Sk::versionSky().isEmpty() == false);

    QCOMPARE(Sk::versionQt(), QString(QT_VERSION_STR));
}

void TestControllerApplication::properties_data()
{
    QTest::addColumn<QByteArray>("name");
    QTest::addColumn<QVariant>  ("value");

    QTest::newRow("cli")            << QByteArray("cli")            << QVariant(true);
    QTest::newRow("qrc")            << QByteArray("qrc")            << QVariant(false);
    QTest::newRow("name")           << QByteArray("name")           << QVariant("test");
    QTest::newRow("icon")           << QByteArray("icon")           << QVariant("test");
    QTest::newRow("version")        << QByteArray("version")        << QVariant("test");
    QTest::newRow("applicationUrl") << QByteArray("applicationUrl") << QVariant("test");
    QTest::newRow("locale")         << QByteArray("locale")         << QVariant("ja_JP");
    QTest::newRow("defaultScreen")  << QByteArray("defaultScreen")  << QVariant(10);
    QTest::newRow("defaultWidth")   << QByteArray("defaultWidth")   << QVariant(10);
    QTest::newRow("defaultHeight")  << QByteArray("defaultHeight")  << QVariant(10);
    QTest::newRow("defaultMargins") << QByteArray("defaultMargins") << QVariant(10);
}

void TestControllerApplication::properties()
{
    QFETCH(QByteArray, name);
    QFETCH(QVariant,   value);

    QSignalSpy spy(sk, '2' + name + "Changed()");

    QVariant old = sk->property(name);

    sk->setProperty(name, value);
    sk->setProperty(name, value);

    QCOMPARE(sk->property(name), value);

    // NOTE: The signal is only emitted when the value changes.
    QCOMPARE(spy.count(), 1);

    sk->setProperty(name, old);

    QCOMPARE(sk->property(name), old);
}

//-------------------------------------------------------------------------------------------------
// Benchmarks
//-------------------------------------------------------------------------------------------------

void TestControllerApplication::benchSlices()
{
    QString string = QString("<b>text</b> text ").repeated(100);

    QBENCHMARK
    {
        Sk::slices(string, "<b>", "</b>");
    }
}

void TestControllerApplication::benchReadUtf8()
{
    QByteArray array = QByteArray("text \xc3\xa9 ").repeated(1000);

    QBENCHMARK
    {
        Sk::readUtf8(array);
    }
}

W_TEST(TestControllerApplication)

#include "TestControllerApplication.moc"
