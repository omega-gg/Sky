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
#include <QUrlQuery>

// Sk includes
#include <WControllerApplication>
#include <WControllerNetwork>

// Test includes
#include <Test.h>

// Defines
#define Network WControllerNetwork

class TestControllerNetwork : public QObject
{
    Q_OBJECT

private slots:
    void textIsUri_data();
    void textIsUri();

    void textIs();
    void urlIs ();

    void urlName  ();
    void urlTitle ();
    void urlScheme();

    void generateUrl    ();
    void generateUrlData();

    void encodeUrl();

    void extractBaseUrl_data();
    void extractBaseUrl();

    void extractUrl       ();
    void extractUrlValue  ();
    void extractUrlElement();

    void extractUrlFileName_data();
    void extractUrlFileName();

    void extractUrlQuery_data();
    void extractUrlQuery();

    void applyUrlQuery_data();
    void applyUrlQuery();

    void removeUrlQuery_data();
    void removeUrlQuery();

    void fragment     ();
    void fragmentValue();

    void removeUrlPrefix_data();
    void removeUrlPrefix();

    void removeUrl();

    void ip();

    void extractUrls();

    void getUrlRedirect();
    void getUrlOAuth   ();

    void htmlToUtf8_data();
    void htmlToUtf8();

    void extractHtml();

    void extractCharset_data();
    void extractCharset();

    void extractHead    ();
    void extractEntityAt();

    void node     ();
    void value    ();
    void attribute();

    void fixAttributes_data();
    void fixAttributes();

    void extractJson_data();
    void extractJson();

    void json     ();
    void splitJson();
    void stripJson();

    void extractScript();

    void bencode     ();
    void bencodeAfter();
    void bencodeSkip ();
    void bencodeList ();

#ifndef SK_NO_TORRENT
    void torrentItems  ();
    void torrentFolders();
#endif

    void connected();

    void benchHtmlToUtf8  ();
    void benchIndexJsonEnd();
#ifndef SK_NO_TORRENT
    void benchTorrentItems();
#endif
};

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestControllerNetwork::textIsUri_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<bool>   ("result");

    QTest::newRow("empty")  << ""                << false;
    QTest::newRow("http")   << "http://omega.gg" << true;
    QTest::newRow("file")   << "file:///a b"     << true;
    QTest::newRow("path")   << "/a b"            << true;
    QTest::newRow("drive")  << "C:/a"            << true;
    QTest::newRow("scheme") << "vbml:a"          << true;
    QTest::newRow("domain") << "omega.gg"        << true;
    QTest::newRow("word")   << "omega"           << false;
    QTest::newRow("text")   << "omega. a"        << false;
    QTest::newRow("colon")  << "a: b"            << false;
    QTest::newRow("time")   << "12:30"           << false;
}

void TestControllerNetwork::textIsUri()
{
    QFETCH(QString, text);
    QFETCH(bool,    result);

    QCOMPARE(Network::textIsUri(text), result);
}

void TestControllerNetwork::textIs()
{
    QVERIFY(Network::textIsUrl("https://omega.gg"));
    QVERIFY(Network::textIsUrl("file:///a"));
    QVERIFY(Network::textIsUrl("omega.gg") == false);

    QVERIFY(Network::textIsIp("127.0.0.1:80"));
    QVERIFY(Network::textIsIp("omega.gg") == false);

    QVERIFY(Network::textIsData("DATA:image/png"));
    QVERIFY(Network::textIsData("image") == false);
}

void TestControllerNetwork::urlIs()
{
    QVERIFY(Network::urlIsApp("APP://a"));
    QVERIFY(Network::urlIsApp("http://a") == false);

    QVERIFY(Network::urlIsFile("FILE:///a"));
    QVERIFY(Network::urlIsFile("/a") == false);

    QVERIFY(Network::urlIsHttp("HTTP://a"));
    QVERIFY(Network::urlIsHttp("https://a"));
    QVERIFY(Network::urlIsHttp("httpa://a") == false);

    QVERIFY(Network::urlIsIp("http://127.0.0.1:80"));
    QVERIFY(Network::urlIsIp("http://omega.gg") == false);

    QVERIFY(Network::urlIsDataImage("image://data:image/png;base64,"));
    QVERIFY(Network::urlIsDataImage("data:image/png;base64,") == false);
}

//-------------------------------------------------------------------------------------------------

void TestControllerNetwork::urlName()
{
    QCOMPARE(Network::urlName(QUrl("http://www.omega.gg/a")), QString("omega.gg"));
    QCOMPARE(Network::urlName(QUrl("http://sky.omega.gg")),   QString("sky.omega.gg"));

    QCOMPARE(Network::urlName(QUrl("a%20b")), QString("a b"));
}

void TestControllerNetwork::urlTitle()
{
    QCOMPARE(Network::urlTitle(QUrl("http://omega.gg/a")),     QString("Omega"));
    QCOMPARE(Network::urlTitle(QUrl("http://www.omega.gg")),   QString("Omega"));
    QCOMPARE(Network::urlTitle(QUrl("http://www.omega.co.uk")), QString("Omega"));
    QCOMPARE(Network::urlTitle(QUrl("http://localhost")),      QString("localhost"));
}

void TestControllerNetwork::urlScheme()
{
    QCOMPARE(Network::urlScheme("http://omega.gg"), QString("http"));

    QVERIFY(Network::urlScheme("omega.gg:80").isEmpty());
    QVERIFY(Network::urlScheme("omega").isEmpty());
}

//-------------------------------------------------------------------------------------------------

void TestControllerNetwork::generateUrl()
{
    QString base = "http://omega.gg/a";

    QCOMPARE(Network::generateUrl("http://a.gg", base),  QString("http://a.gg"));
    QCOMPARE(Network::generateUrl("www.a.gg",    base),  QString("http://www.a.gg"));
    QCOMPARE(Network::generateUrl("//a.gg",      base),  QString("https://a.gg"));
    QCOMPARE(Network::generateUrl("b",           base),  QString("http://omega.gg/a/b"));
    QCOMPARE(Network::generateUrl("b", base + '/'),      QString("http://omega.gg/a/b"));
    QCOMPARE(Network::generateUrl("/b",          base),  QString("http://omega.gg/b"));
    QCOMPARE(Network::generateUrl("b"),                  QString("b"));

    QCOMPARE(Network::resolveUrl("../c", "http://omega.gg/a/b/"), QString("http://omega.gg/a/c"));

    QCOMPARE(Network::generateScheme("omega.gg"),        QString("https://omega.gg"));
    QCOMPARE(Network::generateScheme("http://omega.gg"), QString("http://omega.gg"));
}

void TestControllerNetwork::generateUrlData()
{
    QTemporaryDir dir;

    QString fileName = dir.path() + "/a.png";

    QVERIFY(Network::generateUrlData(fileName).isEmpty());

    QFile file(fileName);

    QVERIFY(file.open(QIODevice::WriteOnly));

    file.write("test");
    file.close();

    QCOMPARE(Network::generateUrlData(fileName), QString("data:image/png;base64,dGVzdA=="));

    QCOMPARE(Network::generateUrlData(fileName, "a/b"), QString("data:a/b;base64,dGVzdA=="));

    QCOMPARE(Network::extractUrlDataImage("image://data:image/png;base64,dGVzdA%3D%3D"),
             QByteArray("test"));

    QVERIFY(Network::extractUrlDataImage("image").isEmpty());

    QCOMPARE(Network::mimeFromFile("a.JPG"),  QString("image/jpeg"));
    QCOMPARE(Network::mimeFromFile("a.jpeg"), QString("image/jpeg"));
    QCOMPARE(Network::mimeFromFile("a"),      QString("application/octet-stream"));
}

void TestControllerNetwork::encodeUrl()
{
    QString text = QString::fromUtf8("a b&\xc3\xa9");

    QCOMPARE(Network::encodeUrl(text), QString("a%20b%26%C3%A9"));

    QCOMPARE(Network::decodeUrl("a%20b%26%C3%A9"), text);

    QCOMPARE(Network::encodedUrl("http://omega.gg/a%2Fb").toEncoded(),
             QByteArray("http://omega.gg/a%2Fb"));
}

//-------------------------------------------------------------------------------------------------

void TestControllerNetwork::extractBaseUrl_data()
{
    QTest::addColumn<QString>("url");
    QTest::addColumn<QString>("result");

    QTest::newRow("host")   << "http://omega.gg"           << "http://omega.gg";
    QTest::newRow("slash")  << "http://omega.gg/"          << "http://omega.gg";
    QTest::newRow("folder") << "http://omega.gg/a/b/"      << "http://omega.gg/a/b";
    QTest::newRow("file")   << "http://omega.gg/a/b.html"  << "http://omega.gg/a";
    QTest::newRow("query")  << "http://omega.gg/a.php?b=/" << "http://omega.gg";
    QTest::newRow("text")   << "omega"                     << "omega";
}

void TestControllerNetwork::extractBaseUrl()
{
    QFETCH(QString, url);
    QFETCH(QString, result);

    QCOMPARE(Network::extractBaseUrl(url), result);
}

void TestControllerNetwork::extractUrl()
{
    QCOMPARE(Network::extractUrlHost("http://omega.gg/a/b"), QString("http://omega.gg"));
    QCOMPARE(Network::extractUrlHost("http://omega.gg"),     QString("http://omega.gg"));
    QCOMPARE(Network::extractUrlHost("omega.gg/a"),          QString("omega.gg"));

    QCOMPARE(Network::extractUrlPath("http://omega.gg/a/b"), QString("a/b"));
    QCOMPARE(Network::extractUrlPath("/a/b"),                QString("a/b"));
    QCOMPARE(Network::extractUrlPath("a/b"),                 QString("a/b"));

    QVERIFY(Network::extractUrlPath("http://omega.gg").isEmpty());
}

void TestControllerNetwork::extractUrlValue()
{
    QUrl url("http://omega.gg?a=1&b=c%2Fd");

    QCOMPARE(Network::extractUrlValue(url, "a"), QString("1"));

    QCOMPARE(Network::extractUrlEncoded(url, "b"), QString("c/d"));

    QVERIFY(Network::extractUrlValue(url, "c").isEmpty());
}

void TestControllerNetwork::extractUrlElement()
{
    QString string = "a/b?c&d#e";

    QCOMPARE(Network::indexUrlElement(string),       1);
    QCOMPARE(Network::indexUrlElement(string, 2),    3);
    QCOMPARE(Network::indexUrlElement(string, 8),    -1);
    QCOMPARE(Network::indexUrlElement(string, 2, 0), 3);
    QCOMPARE(Network::indexUrlElement(string, 9, 0), 9);

    QCOMPARE(Network::extractUrlElement(string),       QString("a"));
    QCOMPARE(Network::extractUrlElement(string, 2),    QString("b"));
    QCOMPARE(Network::extractUrlElement(string, 8),    QString("e"));
    QCOMPARE(Network::extractUrlElement(string, 2, 0), QString("a/b"));

    QCOMPARE(Network::extractUrlElements(string, 2),    QString("a/b"));
    QCOMPARE(Network::extractUrlElements(string, 2, 2), QString("b?c"));
    QCOMPARE(Network::extractUrlElements(string, 9),    string);

    QVERIFY(Network::extractUrlElements(string, 0).isEmpty());
}

void TestControllerNetwork::extractUrlFileName_data()
{
    QTest::addColumn<QString>("url");
    QTest::addColumn<QString>("fileName");
    QTest::addColumn<QString>("extension");

    QTest::newRow("file")     << "http://omega.gg/a.b.PNG"     << "a.b.PNG" << "png";
    QTest::newRow("query")    << "http://omega.gg/a.png?b=/c"  << "a.png"   << "png";
    QTest::newRow("fragment") << "http://omega.gg/a.png#b"     << "a.png"   << "png";
    QTest::newRow("folder")   << "http://omega.gg/a/"          << ""        << "";
    QTest::newRow("host")     << "http://omega.gg"             << ""        << "";
    QTest::newRow("name")     << "a.png"                       << "a.png"   << "png";
    QTest::newRow("none")     << "a"                           << "a"       << "";
    QTest::newRow("invalid")  << "a.b c"                       << "a.b c"   << "";
}

void TestControllerNetwork::extractUrlFileName()
{
    QFETCH(QString, url);
    QFETCH(QString, fileName);
    QFETCH(QString, extension);

    QCOMPARE(Network::extractUrlFileName (url), fileName);
    QCOMPARE(Network::extractUrlExtension(url), extension);
}

//-------------------------------------------------------------------------------------------------

void TestControllerNetwork::extractUrlQuery_data()
{
    QTest::addColumn<QString>("url");
    QTest::addColumn<int>    ("index");
    QTest::addColumn<QString>("result");

    QTest::newRow("first")    << "a?key=1&b=2"  << 2  << "1";
    QTest::newRow("last")     << "a?b=2&key=1"  << 6  << "1";
    QTest::newRow("fragment") << "a?key=1#b"    << 2  << "1";
    QTest::newRow("empty")    << "a?key=&b=2"   << 2  << "";
    QTest::newRow("suffix")   << "a?thekey=1"   << -1 << "";
    QTest::newRow("inside")   << "a?b=1#&key=1" << -1 << "";
    QTest::newRow("none")     << "a"            << -1 << "";
}

void TestControllerNetwork::extractUrlQuery()
{
    QFETCH(QString, url);
    QFETCH(int,     index);
    QFETCH(QString, result);

    QCOMPARE(Network::hasQuery       (url, "key"), index != -1);
    QCOMPARE(Network::queryIndex     (url, "key"), index);
    QCOMPARE(Network::extractUrlQuery(url, "key"), result);
}

void TestControllerNetwork::applyUrlQuery_data()
{
    QTest::addColumn<QString>("url");
    QTest::addColumn<QString>("result");

    QTest::newRow("none")         << "a"            << "a?key=2";
    QTest::newRow("append")       << "a?b=1"        << "a?b=1&key=2";
    QTest::newRow("first")        << "a?key=10&b=1" << "a?key=2&b=1";
    QTest::newRow("last")         << "a?b=1&key=10" << "a?b=1&key=2";
    QTest::newRow("only")         << "a?key=10"     << "a?key=2";
    QTest::newRow("fragment")     << "a#c"          << "a?key=2#c";
    QTest::newRow("append hash")  << "a?b=1#c"      << "a?b=1&key=2#c";
    QTest::newRow("replace hash") << "a?key=10#c&d" << "a?key=2#c&d";
}

void TestControllerNetwork::applyUrlQuery()
{
    QFETCH(QString, url);
    QFETCH(QString, result);

    QCOMPARE(Network::applyUrlQuery(url, "key", "2"), result);
}

void TestControllerNetwork::removeUrlQuery_data()
{
    QTest::addColumn<QString>("url");
    QTest::addColumn<QString>("result");

    QTest::newRow("none")       << "a"               << "a";
    QTest::newRow("other")      << "a?b=1"           << "a?b=1";
    QTest::newRow("only")       << "a?key=1"         << "a";
    QTest::newRow("first")      << "a?key=1&b=2"     << "a?b=2";
    QTest::newRow("middle")     << "a?b=2&key=1&c=3" << "a?b=2&c=3";
    QTest::newRow("last")       << "a?b=2&key=1"     << "a?b=2";
    QTest::newRow("hash")       << "a?key=1#c"       << "a#c";
    QTest::newRow("first hash") << "a?key=1&b=2#c"   << "a?b=2#c";
    QTest::newRow("inside")     << "a?b=2#c&key=1"   << "a?b=2#c&key=1";
}

void TestControllerNetwork::removeUrlQuery()
{
    QFETCH(QString, url);
    QFETCH(QString, result);

    QCOMPARE(Network::removeUrlQuery(url, "key"), result);
}

//-------------------------------------------------------------------------------------------------

void TestControllerNetwork::fragment()
{
    QCOMPARE(Network::extractFragment    ("a#b#c"), QString("b#c"));
    QCOMPARE(Network::extractFragmentLast("a#b#c"), QString("c"));

    QVERIFY(Network::extractFragment    ("a").isNull());
    QVERIFY(Network::extractFragmentLast("a").isNull());

    QCOMPARE(Network::removeFragment    ("a#b#c"), QString("a"));
    QCOMPARE(Network::removeFragmentLast("a#b#c"), QString("a#b"));

    QCOMPARE(Network::removeFragment    ("a"), QString("a"));
    QCOMPARE(Network::removeFragmentLast("a"), QString("a"));
}

void TestControllerNetwork::fragmentValue()
{
    QString string = "a#b=1&c=2&d=3";

    QVERIFY(Network::hasFragment(string, "c"));
    QVERIFY(Network::hasFragment(string, "e") == false);

    QCOMPARE(Network::fragmentIndex(string, "c"), 6);

    QCOMPARE(Network::extractFragmentValue(string, "b"), QString("1"));
    QCOMPARE(Network::extractFragmentValue(string, "d"), QString("3"));

    QCOMPARE(Network::applyFragmentValue("a", "b", "1"), QString("a#b=1"));

    QCOMPARE(Network::applyFragmentValue(string, "b", "4"), QString("a#b=4&c=2&d=3"));
    QCOMPARE(Network::applyFragmentValue(string, "d", "4"), QString("a#b=1&c=2&d=4"));
    QCOMPARE(Network::applyFragmentValue(string, "e", "4"), string + "&e=4");

    QCOMPARE(Network::removeFragmentValue(string, "b"), QString("a#c=2&d=3"));
    QCOMPARE(Network::removeFragmentValue(string, "c"), QString("a#b=1&d=3"));
    QCOMPARE(Network::removeFragmentValue(string, "d"), QString("a#b=1&c=2"));
    QCOMPARE(Network::removeFragmentValue(string, "e"), string);

    QCOMPARE(Network::removeFragmentValue("a#b=1", "b"), QString("a"));
    QCOMPARE(Network::removeFragmentValue("a",     "b"), QString("a"));
}

//-------------------------------------------------------------------------------------------------

void TestControllerNetwork::removeUrlPrefix_data()
{
    QTest::addColumn<QString>("url");
    QTest::addColumn<QString>("result");

    QTest::newRow("http")   << "http://omega.gg"       << "omega.gg";
    QTest::newRow("www")    << "https://www.omega.gg"  << "omega.gg";
    QTest::newRow("file")   << "file:///a"             << "a";
    QTest::newRow("inside") << "http://a.gg/www.b"     << "a.gg/www.b";
    QTest::newRow("none")   << "omega.gg"              << "omega.gg";
}

void TestControllerNetwork::removeUrlPrefix()
{
    QFETCH(QString, url);
    QFETCH(QString, result);

    QCOMPARE(Network::removeUrlPrefix(url), result);
}

void TestControllerNetwork::removeUrl()
{
    QCOMPARE(Network::removeUrlExtension("a?b#c"), QString("a"));
    QCOMPARE(Network::removeUrlExtension("a#c"),   QString("a"));
    QCOMPARE(Network::removeUrlExtension("a"),     QString("a"));

    QCOMPARE(Network::removeUrlFragment("a?b#c"), QString("a?b"));
    QCOMPARE(Network::removeUrlFragment("a"),     QString("a"));

    QCOMPARE(Network::removeFileExtension("a.b.c"), QString("a.b"));
    QCOMPARE(Network::removeFileExtension("a"),     QString("a"));
}

void TestControllerNetwork::ip()
{
    QCOMPARE(Network::extractIpBase("127.0.0.1:80"), QString("127.0.0.1"));
    QCOMPARE(Network::extractIpBase("127.0.0.1"),    QString("127.0.0.1"));

    QCOMPARE(Network::extractIpPort("127.0.0.1:80"), QString("80"));

    QVERIFY(Network::extractIpPort("127.0.0.1").isEmpty());
}

//-------------------------------------------------------------------------------------------------

void TestControllerNetwork::extractUrls()
{
    QString text = "<a href=\"b\">b</a> <a class=\"c\" href='/c'>c</a> <a href=\"b\">b</a> "
                   "<a>none</a> <img href=\"d\">";

    QString base = "http://omega.gg/a";

    QCOMPARE(Network::extractUrls(text, "a", "href", base),
             QStringList() << "http://omega.gg/a/b" << "http://omega.gg/c");

    QCOMPARE(Network::extractUrls(text, "a", "href", base, "b"),
             QStringList() << "http://omega.gg/a/b");

    QCOMPARE(Network::extractUrlAt("a \"b\"", base, 3), QString("http://omega.gg/a/b"));
}

void TestControllerNetwork::getUrlRedirect()
{
    QUrl origin("http://omega.gg/a");

    QCOMPARE(Network::getUrlRedirect(origin, QUrl("/b")), QString("http://omega.gg/b"));

    QCOMPARE(Network::getUrlRedirect(origin, QUrl("https://a.gg/b")), QString("https://a.gg/b"));

    QCOMPARE(Network::getUrlRedirect(origin, QUrl("http://a.gg?b=http://c.gg")),
             QString("http://c.gg"));
}

void TestControllerNetwork::getUrlOAuth()
{
    QUrl url("http://omega.gg/a?z=1");

    url = Network::getUrlOAuth(url, "get", "key", "secret", "token");

    QUrlQuery query(url);

    QCOMPARE(query.queryItemValue("z"),                      QString("1"));
    QCOMPARE(query.queryItemValue("oauth_consumer_key"),     QString("key"));
    QCOMPARE(query.queryItemValue("oauth_token"),            QString("token"));
    QCOMPARE(query.queryItemValue("oauth_signature_method"), QString("HMAC-SHA1"));

    QString nonce = query.queryItemValue("oauth_nonce");
    QString time  = query.queryItemValue("oauth_timestamp");

    QCOMPARE(nonce.length(), 16);

    // NOTE: This is the base string of the OAuth specification, with its parameters sorted.
    QString parameters = "oauth_consumer_key=key&oauth_nonce=" + nonce
                         +
                         "&oauth_signature_method=HMAC-SHA1&oauth_timestamp=" + time
                         +
                         "&oauth_token=token&z=1";

    QByteArray base = "GET&http%3A%2F%2Fomega.gg%2Fa&" + QUrl::toPercentEncoding(parameters);

    QCOMPARE(query.queryItemValue("oauth_signature", QUrl::FullyDecoded).toLatin1(),
             Sk::generateHmacSha1(base, "secret&token"));
}

//-------------------------------------------------------------------------------------------------

void TestControllerNetwork::htmlToUtf8_data()
{
    QTest::addColumn<QString>("html");
    QTest::addColumn<QString>("result");

    QTest::newRow("tags")      << "a <b class=\"c\">b</b>" << "a b";
    QTest::newRow("name")      << "a &amp; &lt;b&gt;"      << "a & <b>";
    QTest::newRow("first")     << "&AElig;"                << QString(QChar(0xc6));
    QTest::newRow("last")      << "&zwnj;"                 << QString(QChar(0x200c));
    QTest::newRow("decimal")   << "it&#39;s"               << "it's";
    QTest::newRow("hexa")      << "it&#x27;s"              << "it's";
    QTest::newRow("windows")   << "&#146;"                 << QString(QChar(0x2019));
    QTest::newRow("unicode")   << "\\u0041b"               << "Ab";
    QTest::newRow("ampersand") << "a & b"                  << "a & b";
    QTest::newRow("unknown")   << "&none;"                 << "&none;";
    QTest::newRow("query")     << "a?b=1&c=2"              << "a?b=1&c=2";

    // FIXME: An emoji like "&#x1F600;" gives a wrong character, and asserts in debug.
}

void TestControllerNetwork::htmlToUtf8()
{
    QFETCH(QString, html);
    QFETCH(QString, result);

    QCOMPARE(Network::htmlToUtf8(html), result);
}

void TestControllerNetwork::extractHtml()
{
    QString text = "http:\\/\\/omega.gg";

    QCOMPARE(Network::extractHtml(text), QString("http://omega.gg"));

    QCOMPARE(Network::fixHtml(text), QString("http://omega.gg"));

    QCOMPARE(text, QString("http://omega.gg"));
}

void TestControllerNetwork::extractCharset_data()
{
    QTest::addColumn<QString>("meta");
    QTest::addColumn<QString>("result");

    QTest::newRow("html5")    << "<meta charset=\"utf-8\">" << "utf-8";
    QTest::newRow("unquoted") << "<meta charset=utf-8>"     << "utf-8";
    QTest::newRow("html4")    << "<meta http-equiv='Content-Type' "
                                 "content='text/html; charset=iso-8859-1'>" << "iso-8859-1";
    QTest::newRow("none")     << "<meta name=\"a\">"        << "";
}

void TestControllerNetwork::extractCharset()
{
    QFETCH(QString, meta);
    QFETCH(QString, result);

    QCOMPARE(Network::extractCharset("<html><head>" + meta + "</head></html>"), result);
}

void TestControllerNetwork::extractHead()
{
    QCOMPARE(Network::extractHead("<html><head>a</head><body>"), QString("a"));

    QVERIFY(Network::extractHead("<html><head id=\"a\">b</head>").endsWith("b"));

    QCOMPARE(Network::extractTitle("<title id=\"a\">\n a  &amp; b\n</title>"), QString("a & b"));

    QVERIFY(Network::extractTitle("<meta>").isNull());

    QCOMPARE(Network::extractImage("<a><meta property=\"og:image\" content=\"b\">"), QString("b"));
    QCOMPARE(Network::extractImage("<a><meta content=\"b\" property=\"og:image\">"), QString("b"));
    QCOMPARE(Network::extractImage("<a><link rel=\"image_src\" href=\"b\">"),        QString("b"));

    QVERIFY(Network::extractImage("<meta>").isEmpty());
}

void TestControllerNetwork::extractEntityAt()
{
    QCOMPARE(Network::extractEntityAt("a&lt;b", 1), QString("<"));

    int index = 1;

    QCOMPARE(Network::extractEntityAt("a&lt;b", &index), QString("<"));

    QCOMPARE(index, 4);

    // NOTE: The index does not move when this is not an entity.
    index = 1;

    QCOMPARE(Network::extractEntityAt("a&none;b", &index), QString("&"));

    QCOMPARE(index, 1);
}

//-------------------------------------------------------------------------------------------------

void TestControllerNetwork::node()
{
    QString text = "<a b=\"1\"><c d=\"2\" e=\"3\">f</c>";

    QCOMPARE(Network::indexNode(text, "<c"), 11);
    QCOMPARE(Network::indexNode(text, "<g"), -1);

    QCOMPARE(Network::indexNodeBegin(text, 20), 9);
    QCOMPARE(Network::indexNodeBegin(text, -1), -1);
    QCOMPARE(Network::indexNodeBegin(text, 99), -1);

    // FIXME: The node is not found when it starts the text.
    QEXPECT_FAIL("", "First character", Continue);

    QCOMPARE(Network::indexNodeBegin(text, 1), 0);

    QCOMPARE(Network::extractNodeAt(text, "=", 1), QString("a b"));

    QVERIFY(Network::extractNodeAt(text, "g", 1).isNull());

    QCOMPARE(Network::extractNodeAttribute(text, "e=\"3", "d"), QString("2"));

    QVERIFY(Network::extractNodeAttribute(text, "g", "d").isNull());

    QCOMPARE(Network::extractNodeAttributeAt(text, "e", 12), QString("3"));

    QVERIFY(Network::extractNodeAttributeAt(text, "e", -1).isNull());
}

void TestControllerNetwork::value()
{
    QString text = "<a>1</a><b c=\"d\">&lt;2</b>";

    QCOMPARE(Network::indexValue(text),    3);
    QCOMPARE(Network::indexValue(text, 8), 17);

    QCOMPARE(Network::extractValue(text),      QString("1"));
    QCOMPARE(Network::extractValue(text, "b"), QString("&lt;2"));

    QVERIFY(Network::extractValue(text, 99) .isNull());
    QVERIFY(Network::extractValue(text, "e").isNull());

    QCOMPARE(Network::extractValueAt(text, 3), QString("1"));

    QCOMPARE(Network::extractValueUtf8(text),      QString("1"));
    QCOMPARE(Network::extractValueUtf8(text, "b"), QString("<2"));

    QVERIFY(Network::extractValueUtf8(text, 99) .isNull());
    QVERIFY(Network::extractValueUtf8(text, "e").isNull());

    QCOMPARE(Network::extractValueUtf8At(text, 17), QString("<2"));
}

void TestControllerNetwork::attribute()
{
    QString text = "<a b=\"1\" c=\"&lt;2\">";

    QCOMPARE(Network::indexAttribute(text, "b"), 6);
    QCOMPARE(Network::indexAttribute(text, "d"), -1);

    QCOMPARE(Network::extractAttribute(text, "b"), QString("1"));
    QCOMPARE(Network::extractAttribute(text, "c"), QString("&lt;2"));

    QVERIFY(Network::extractAttribute(text, "d").isNull());

    QCOMPARE(Network::extractAttributeAt(text, 6), QString("1"));

    QCOMPARE(Network::extractAttributeUtf8(text, "c"), QString("<2"));

    QVERIFY(Network::extractAttributeUtf8(text, "d").isNull());

    QCOMPARE(Network::extractAttributeUtf8At(text, 12), QString("<2"));
}

void TestControllerNetwork::fixAttributes_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<QString>("result");

    QTest::newRow("quotes")   << "a=\"b\"" << "a=\"b\"";
    QTest::newRow("single")   << "a='b=c'" << "a=\"b=c\"";
    QTest::newRow("unquoted") << "a=b c=d" << "a=\"b\" c=\"d\"";
    QTest::newRow("none")     << "a"       << "a";
}

void TestControllerNetwork::fixAttributes()
{
    QFETCH(QString, text);
    QFETCH(QString, result);

    QCOMPARE(Network::fixAttributes(text), result);

    QCOMPARE(text, result);
}

//-------------------------------------------------------------------------------------------------

void TestControllerNetwork::extractJson_data()
{
    QTest::addColumn<QString>("json");
    QTest::addColumn<QString>("result");

    QTest::newRow("string")    << "\"a, }\""          << "a, }";
    QTest::newRow("quote")     << "\"a \\\"b\\\"\""   << "a \"b\"";
    QTest::newRow("line")      << "\"a\\nb\""         << "a\nb";
    QTest::newRow("backslash") << "\"a\\\\\""         << "a\\";
    QTest::newRow("escaped")   << "\"C:\\\\new\""     << "C:\\new";
    QTest::newRow("number")    << "-1.5"              << "-1.5";
    QTest::newRow("bool")      << "true"              << "true";
    QTest::newRow("object")    << "{\"a\":{\"b\":1}}" << "\"a\":{\"b\":1}";
    QTest::newRow("braces")    << "{\"a\":\"}\"}"     << "\"a\":\"}\"";
    QTest::newRow("array")     << "[[1],[\"]\"]]"     << "[1],[\"]\"]";
    QTest::newRow("empty")     << "{}"                << "";
}

void TestControllerNetwork::extractJson()
{
    QFETCH(QString, json);
    QFETCH(QString, result);

    // FIXME: '\\n' is a backslash followed by a 'n', not a new line.
    QEXPECT_FAIL("escaped", "Escaped backslash", Continue);

    QCOMPARE(Network::extractJson("{\"x\":0,\"key\": " + json + ",\"y\":0}", "key"), result);
}

void TestControllerNetwork::json()
{
    QString text = "{\"a\":\"&lt;\\/b\",\"c\":1}";

    QCOMPARE(Network::indexJson(text, "a"), 5);
    QCOMPARE(Network::indexJson(text, "d"), -1);

    QCOMPARE(Network::indexJsonEnd(text, 0), text.length() - 1);

    QCOMPARE(Network::indexJsonEnd(text, -1),    -1);
    QCOMPARE(Network::indexJsonEnd(text, 99),    -1);
    QCOMPARE(Network::indexJsonEnd("{\"a\"", 0), -1);
    QCOMPARE(Network::indexJsonEnd("{\"a",   0), -1);

    QCOMPARE(Network::extractJson("[1,2]"), QString("1,2"));

    QVERIFY(Network::extractJson(text, "d").isNull());

    QCOMPARE(Network::extractJsonAt(text, 5), QString("&lt;\\/b"));

    QCOMPARE(Network::extractJsonUtf8("\"&lt;\""), QString("<"));

    QCOMPARE(Network::extractJsonUtf8  (text, "a"), QString("<\\/b"));
    QCOMPARE(Network::extractJsonUtf8At(text, 5),   QString("<\\/b"));

    QVERIFY(Network::extractJsonUtf8(text, "d").isNull());

    QCOMPARE(Network::extractJsonHtml("\"\\/\""), QString("/"));

    QCOMPARE(Network::extractJsonHtml  (text, "a"), QString("&lt;/b"));
    QCOMPARE(Network::extractJsonHtmlAt(text, 5),   QString("&lt;/b"));

    QVERIFY(Network::extractJsonHtml(text, "d").isNull());
}

void TestControllerNetwork::splitJson()
{
    QCOMPARE(Network::splitJson("[{\"a\":{\"b\":1}},{\"c\":2}]"),
             QStringList() << "\"a\":{\"b\":1}" << "\"c\":2");

    QCOMPARE(Network::splitJson("[\"a\", \"b,c\"]"), QStringList() << "a" << "b,c");

    QVERIFY(Network::splitJson("[]").isEmpty());
}

void TestControllerNetwork::stripJson()
{
    QString text = "{\"a\":\"b\",\"c\":{\"d\":1},\"e\":2}";

    QCOMPARE(Network::stripJson(text, "a"), QString("{\"c\":{\"d\":1},\"e\":2}"));
    QCOMPARE(Network::stripJson(text, "c"), QString("{\"a\":\"b\",\"e\":2}"));

    QVERIFY(Network::stripJson(text, "f").isNull());
}

void TestControllerNetwork::extractScript()
{
    QString text = "var a = 1; function b() { if (a) { return \"\\/}\"; } } var c;";

    QCOMPARE(Network::extractScript(text, "function b"),
             QString("function b() { if (a) { return \"\\/}\"; } }"));

    QCOMPARE(Network::extractScriptHtml(text, "function b"),
             QString("function b() { if (a) { return \"/}\"; } }"));

    QVERIFY(Network::extractScript(text, "function d").isNull());
    QVERIFY(Network::extractScript(text, "var c")     .isNull());
}

//-------------------------------------------------------------------------------------------------

void TestControllerNetwork::bencode()
{
    QString text = "i-5e1:al1:beded";

    QCOMPARE(Network::extractBencodeType(text, 0),  Network::Integer);
    QCOMPARE(Network::extractBencodeType(text, 4),  Network::String);
    QCOMPARE(Network::extractBencodeType(text, 7),  Network::List);
    QCOMPARE(Network::extractBencodeType(text, 12), Network::Dictionary);
    QCOMPARE(Network::extractBencodeType(text, 11), Network::Null);
    QCOMPARE(Network::extractBencodeType(text, -1), Network::Null);
    QCOMPARE(Network::extractBencodeType(text, 99), Network::Null);

    QCOMPARE(Network::extractBencodeInteger(text), -5);

    QCOMPARE(Network::extractBencodeInteger("i5"), -1);

    QCOMPARE(Network::extractBencodeString(text, 4), QString("a"));

    QVERIFY(Network::extractBencodeString("0:").isNull());
    QVERIFY(Network::extractBencodeString("5") .isNull());
}

void TestControllerNetwork::bencodeAfter()
{
    QString text = "d1:ai5e1:bl1:c1:dee4:infod4:name3:abc5:filesl1:xeee";

    QCOMPARE(Network::integerBencodeAfter(text, "a"), 5);

    // NOTE: The key can be inside a dictionary.
    QCOMPARE(Network::stringBencodeAfter(text, "name"), QString("abc"));

    QVERIFY(Network::listBencodeAfter(text, "files").startsWith("1:x"));

    QCOMPARE(Network::indexBencodeAfter(text, "none"),  -1);
    QCOMPARE(Network::indexBencodeAfter("x",  "none"),  -1);
    QCOMPARE(Network::indexBencodeAfter("5",  "none"),  -1);
    QCOMPARE(Network::indexBencodeAfter("l5", "none"),  -1);
    QCOMPARE(Network::indexBencodeAfter("lx", "none"),  -1);

    QCOMPARE(Network::integerBencodeAfter(text, "none"), -1);

    QVERIFY(Network::stringBencodeAfter(text, "none").isNull());
    QVERIFY(Network::listBencodeAfter  (text, "none").isNull());
}

void TestControllerNetwork::bencodeSkip()
{
    QCOMPARE(Network::skipBencodeString("3:abci5e"),    5);
    QCOMPARE(Network::skipBencodeString("3:abci5e", 9), 9);

    QCOMPARE(Network::skipBencodeInteger("i15e1:a"), 4);

    QCOMPARE(Network::skipBencodeList("li5e1:eld1:ai1eeee"), 18);
}

void TestControllerNetwork::bencodeList()
{
    QString list = Network::extractBencodeList("ld1:ai1eed1:ai2eee");

    QStringList items = Network::splitBencodeList(list);

    QCOMPARE(items, QStringList() << "d1:ai1ee" << "d1:ai2ee");

    QCOMPARE(Network::integerBencodeAfter(items.last(), "a"), 2);
}

#ifndef SK_NO_TORRENT

void TestControllerNetwork::torrentItems()
{
    QString text = "d4:infod5:filesld6:lengthi1e4:pathl1:b5:2.mp4ee"
                   "d6:lengthi2e4:pathl1:b5:1.mp4eed6:lengthi3e4:pathl5:a.txteee4:name1:nee";

    QList<WTorrentItemData> items = Network::torrentItems(text);

    QCOMPARE(items.count(), 3);

    QCOMPARE(items.at(0).id,    1);
    QCOMPARE(items.at(0).path,  QString("b"));
    QCOMPARE(items.at(0).name,  QString("2.mp4"));
    QCOMPARE(items.at(0).index, 2);

    QCOMPARE(items.at(2).id,    3);
    QCOMPARE(items.at(2).path,  QString());
    QCOMPARE(items.at(2).name,  QString("a.txt"));
    QCOMPARE(items.at(2).index, -1);

    QVERIFY(Network::torrentItems("d4:infod4:name1:aee").isEmpty());
    QVERIFY(Network::torrentItems("")                   .isEmpty());
}

void TestControllerNetwork::torrentFolders()
{
    QList<WTorrentItemData> items;

    QStringList names = QStringList() << "10.a" << "2.a" << "B" << "a";

    for (int i = 0; i < names.count(); i++)
    {
        WTorrentItemData item;

        item.id    = i;
        item.path  = QString::number(i / 2);
        item.name  = names.at(i);
        item.index = QString(names.at(i)).remove(".a").toInt();

        if (item.index == 0) item.index = -1;

        items.append(item);
    }

    QList<WTorrentItemFolder> folders = Network::torrentFolders(items);

    QCOMPARE(folders.count(), 2);

    // NOTE: We sort on the number when there is one, on the name otherwise.
    QCOMPARE(folders.at(0).items.at(0).name, QString("2.a"));
    QCOMPARE(folders.at(0).items.at(1).name, QString("10.a"));
    QCOMPARE(folders.at(1).items.at(0).name, QString("a"));
    QCOMPARE(folders.at(1).items.at(1).name, QString("B"));
}

#endif

//-------------------------------------------------------------------------------------------------

void TestControllerNetwork::connected()
{
    // NOTE: We don't check the connection because this requires internet.
    QVERIFY(wControllerNetwork->isCheckingConnected() == false);
    QVERIFY(wControllerNetwork->isConnected        () == false);
}

//-------------------------------------------------------------------------------------------------
// Benchmarks
//-------------------------------------------------------------------------------------------------

void TestControllerNetwork::benchHtmlToUtf8()
{
    QString html = QString("<b>text</b> &amp; &#39;text&#39; ").repeated(100);

    QBENCHMARK
    {
        Network::htmlToUtf8(html);
    }
}

void TestControllerNetwork::benchIndexJsonEnd()
{
    QString json = '[' + QString("{\"a\":\"text\",\"b\":[1,2]},").repeated(100) + "{}]";

    QBENCHMARK
    {
        Network::indexJsonEnd(json, 0);
    }
}

#ifndef SK_NO_TORRENT

void TestControllerNetwork::benchTorrentItems()
{
    QString text = "d5:filesl" + QString("d6:lengthi1e4:pathl1:b5:1.mp4ee").repeated(100) + "ee";

    QBENCHMARK
    {
        Network::torrentItems(text);
    }
}

#endif

W_TEST(TestControllerNetwork)

#include "TestControllerNetwork.moc"
