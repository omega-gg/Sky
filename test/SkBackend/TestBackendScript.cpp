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
#include <WControllerPlaylist>
#include <WBackendUniversal>

// Test includes
#include <Test.h>

//-------------------------------------------------------------------------------------------------
// Static variables

// NOTE: This contains 'a.txt' and 'b/c.txt'.
static const QByteArray ZIP
    = "UEsDBBQAAAAIAAAAIVx9utdHBgAAADIAAAAFAAAAYS50eHRLTCQVAABQSwMEFAAAAAAAAAAh"
      "XG/fuQYBAAAAAQAAAAcAAABiL2MudHh0Y1BLAQIUAxQAAAAIAAAAIVx9utdHBgAAADIAAAAF"
      "AAAAAAAAAAAAAACkAQAAAABhLnR4dFBLAQIUAxQAAAAAAAAAIVxv37kGAQAAAAEAAAAHAAAA"
      "AAAAAAAAAACkASkAAABiL2MudHh0UEsFBgAAAAACAAIAaAAAAE8AAAAAAA==";

class TestBackendScript : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void functions_data();
    void functions();

    void parameters_data();
    void parameters();

    void variables_data();
    void variables();

    void conditions_data();
    void conditions();

    void loops_data();
    void loops();

    void load_data();
    void load();

    void loadInvalid_data();
    void loadInvalid();

    void runInvalid_data();
    void runInvalid();

    void loadMax();

    void time();
    void read();
    void html();
    void javaScript();
    void zip();
#ifndef SK_NO_TORRENT
    void torrent();
#endif
    void print();
    void dump();

    void value();

    void benchLoad();
    void benchRun ();

private: // Functions
    QVariant run(const QString & text, const QVariant & data = QVariant()) const;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

static void add(const char * function, const QString & result)
{
    QTest::newRow(function) << function << result;
}

QVariant TestBackendScript::run(const QString & text, const QVariant & data) const
{
    WBackendUniversalScript script(text);

    WBackendUniversalParameters parameters(script);

    parameters.add("data", data);

    return script.run(&parameters);
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestBackendScript::initTestCase()
{
    if (WControllerPlaylist::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER(WControllerPlaylist);
    }
}

//-------------------------------------------------------------------------------------------------

void TestBackendScript::functions_data()
{
    QTest::addColumn<QString>("function");
    QTest::addColumn<QString>("result");

    // Operators
    add("EQUAL 'a' 'a'",     "true");
    add("EQUAL 'a' 'A'",     "false");
    add("NOT_EQUAL 'a' 'b'", "true");
    add("NOT_EQUAL 'a' 'a'", "false");
    add("LESSER 2 10",       "true");
    add("LESSER 2 2",        "false");
    add("GREATER 10 2",      "true");
    add("GREATER 2 2",       "false");
    add("LESSER_EQUAL 2 2",  "true");
    add("LESSER_EQUAL 3 2",  "false");
    add("GREATER_EQUAL 2 2", "true");
    add("GREATER_EQUAL 1 2", "false");

    // Numbers
    add("NUMBER '1.5'",   "1.5");
    add("NUMBER 'a'",     "0");
    add("ADD 1 -3",       "-2");
    add("SUB 1.5 1",      "0.5");
    add("MULTIPLY 2 1.5", "3");
    add("DIVIDE 3 2",     "1.5");

    // Strings
    add("GET_CHAR 'abc' 1",          "b");
    add("PREPEND 'a' 'b' 'c'",       "cba");
    add("APPEND 'a' 'b' 'c'",        "abc");
    add("REMOVE 'abab' 'b'",         "aa");
    add("REMOVE 'abcd' 1 2",         "ad");
    add("CHOP 'abc' 2",              "a");
    add("REPLACE 'a.a' '.' '-'",     "a-a");
    add("REPLACE 'a1b22' (REGEXP '[0-9]+') '-'", "a-b-");
    add("MID 'abcd' 1",              "bcd");
    add("MID 'abcd' 1 2",            "bc");
    add("JOIN (SPLIT 'a,b' ',') '|'", "a|b");
    add("LOWER 'aBC'",               "abc");
    add("SIMPLIFY '  a   b '",       "a b");
    add("LENGTH 'abc'",              "3");
    add("COUNT_STRING 'abab' 'ab'",  "2");

    // Index
    add("INDEX_OF 'abab' 'b'",                         "1");
    add("INDEX_OF 'abab' 'b' 2",                       "3");
    add("INDEX_OF 'abab' 'c'",                         "-1");
    add("INDEX_OF 'a12b3' (REGEXP '[0-9]+')",          "1");
    add("INDEX_OF 'a12b3' (REGEXP '[0-9]+') 3",        "4");
    add("INDEX_END 'abcabc' 'ab'",                     "2");
    add("INDEX_END 'abcabc' 'ab' 1",                   "5");
    add("INDEX_END 'abcabc' 'd'",                      "-1");
    add("INDEX_END 'a12b3' (REGEXP '[0-9]+')",         "3");
    add("INDEX_END 'a12b3' (REGEXP '[0-9]+') 3",       "5");
    add("INDEX_END 'a12b3' (REGEXP 'c')",              "-1");
    add("INDEX_SKIP 'a b c' ' ' 1",                    "3");
    add("LAST_INDEX_OF 'abab' 'a'",                    "2");
    add("LAST_INDEX_OF 'abab' 'a' 1",                  "0");
    add("LAST_INDEX_OF 'a1b2' (REGEXP '[0-9]')",       "3");
    add("LAST_INDEX_OF 'a1b2' (REGEXP '[0-9]') 2",     "1");
    add("LAST_INDEX_END 'abab' 'ab'",                  "4");
    add("LAST_INDEX_END 'abab' 'ab' 1",                "2");
    add("LAST_INDEX_END 'abab' 'c'",                   "-1");
    add("LAST_INDEX_END 'a1b2' (REGEXP '[0-9]')",      "4");
    add("LAST_INDEX_END 'a1b2' (REGEXP '[0-9]') 2",    "2");
    add("LAST_INDEX_END 'a1b2' (REGEXP 'c')",          "-1");
    add("CONTAIN 'abc' 'b'",                           "true");
    add("CONTAIN 'abc' (REGEXP '[0-9]')",              "false");
    add("START_WITH 'abc' 'ab'",                       "true");
    add("START_WITH 'abc' 'b'",                        "false");
    add("START_WITH '1a' (REGEXP '[0-9]')",            "true");
    add("START_WITH 'a1' (REGEXP '[0-9]')",            "false");
    add("END_WITH 'abc' 'bc'",                         "true");
    add("END_WITH 'abc' 'b'",                          "false");
    add("END_WITH 'a1' (REGEXP '[0-9]')",              "true");
    add("END_WITH '1a' (REGEXP '[0-9]')",              "false");

    // Slices
    add("SLICE 'a(b)(c)' '(' ')'",                     "(b)");
    add("SLICE 'a(b)(c)' '(' ')' 2",                   "(c)");
    add("SLICE 'a(b)(c)' (REGEXP '\\(') '\\)'",        "(b)");
    add("SLICE 'a(b)(c)' (REGEXP '\\(') '\\)' 2",      "(c)");
    add("SLICE_IN 'a(b)(c)' '(' ')'",                  "b");
    add("SLICE_IN 'a(b)(c)' '(' ')' 2",                "c");
    add("SLICE_IN 'a[b][c]' (REGEXP '\\[') ']'",       "b");
    add("SLICE_IN 'a[b][c]' (REGEXP '\\[') ']' 2",     "c");
    add("JOIN (SLICES 'a[b][c]' '[' ']') '|'",         "[b]|[c]");
    add("JOIN (SLICES 'a[b][c]' '[' ']' 2) '|'",       "[c]");
    add("JOIN (SLICES 'a[b][c]' (REGEXP '\\[') ']') '|'",      "[b]|[c]");
    add("JOIN (SLICES 'a[b][c]' (REGEXP '\\[') ']' 2) '|'",    "[c]");
    add("JOIN (SLICES_IN 'a[b][c]' '[' ']') '|'",              "b|c");
    add("JOIN (SLICES_IN 'a[b][c]' '[' ']' 2) '|'",            "c");
    add("JOIN (SLICES_IN 'a[b][c]' (REGEXP '\\[') ']') '|'",   "b|c");
    add("JOIN (SLICES_IN 'a[b][c]' (REGEXP '\\[') ']' 2) '|'", "c");

    // Lists
    add("COUNT (LIST 'a' 'b')",            "2");
    add("LIST_GET (LIST 'a' 'b') 1",       "b");
    add("LIST_GET (LIST 'a' 'b') 2",       "");
    add("LIST_INDEX (LIST 'a' 'b') 'b'",   "1");
    add("LIST_INDEX (LIST 'a' 'b') 'a' 1", "-1");
    add("LIST_CONTAIN (LIST 'a') 'a'",     "true");
    add("LIST_CONTAIN (LIST 'a') 'b'",     "false");

    // RegExp
    add("REGEXP_CAP 'a=1 b=2' '([a-z])=([0-9])' 2",   "1");
    add("REGEXP_CAP 'a=1 b=2' '([a-z])=([0-9])' 2 1", "2");

    // Extension
    add("EXTENSION_IS_MEDIA 'mp4'",    "true");
    add("EXTENSION_IS_MEDIA 'txt'",    "false");
    add("EXTENSION_IS_VIDEO 'mp4'",    "true");
    add("EXTENSION_IS_VIDEO 'mp3'",    "false");
    add("EXTENSION_IS_AUDIO 'mp3'",    "true");
    add("EXTENSION_IS_AUDIO 'mp4'",    "false");
    add("EXTENSION_IS_SUBTITLE 'srt'", "true");
    add("EXTENSION_IS_SUBTITLE 'mp4'", "false");

    // Url
    add("URL_GENERATE 'www.a.gg'",                  "http://www.a.gg");
    add("URL_GENERATE 'b' 'http://a.gg/c'",         "http://a.gg/c/b");
    add("URL_ENCODE 'a b/c'",                       "a%20b%2Fc");
    add("URL_DECODE 'a%20b%2Fc'",                   "a b/c");
    add("URL_NAME 'http://www.a.gg/b'",             "a.gg");
    add("URL_VALUE 'http://a.gg?b=1&c=2' 'c'",      "2");
    add("URL_FRAGMENT 'http://a.gg#b'",             "b");
    add("URL_PATH 'http://a.gg/b/c'",               "b/c");
    add("URL_ELEMENT 'a/b/c' 2",                    "b");
    add("URL_ELEMENT 'a/b/c' 2 0",                  "a/b");
    add("URL_ELEMENTS 'a/b/c' 2",                   "a/b");
    add("URL_ELEMENTS 'a/b/c' 2 2",                 "b/c");
    add("URL_EXTENSION 'http://a.gg/b.mp4?c'",      "mp4");
    add("URL_REMOVE_PREFIX 'https://www.a.gg'",     "a.gg");
    add("URL_REMOVE_EXTENSION 'http://a.gg/b?c'",   "http://a.gg/b");

    // Html
    add("HTML_TO_UTF8 '&lt;a'",                       "<a");
    add("HTML_ATTRIBUTE '<a b=\"1\"/>' 'b'",          "1");
    add("HTML_ATTRIBUTE '<a b=\"1\"/>' 'b' 9",        "");
    add("HTML_ATTRIBUTE_AT '<a b=\"1\"/>' 6",         "1");
    add("HTML_ATTRIBUTE_UTF8 '<a b=\"&lt;\"/>' 'b'",  "<");
    add("HTML_ATTRIBUTE_UTF8 '<a b=\"&lt;\"/>' 'b' 9", "");
    add("HTML_ATTRIBUTE_UTF8_AT '<a b=\"&lt;\"/>' 6", "<");

    // Json
    add("JSON_EXTRACT '[1,2]'",                         "1,2");
    add("JSON_EXTRACT '{\"a\":1,\"b\":2}' 'b'",         "2");
    add("JSON_EXTRACT '{\"a\":1,\"a\":2}' 'a' 5",       "2");
    add("JSON_EXTRACT_UTF8 '\"&lt;\"'",                 "<");
    add("JSON_EXTRACT_UTF8 '{\"a\":\"&lt;\"}' 'a'",     "<");
    add("JSON_EXTRACT_UTF8 '{\"a\":\"&lt;\"}' 'a' 5",   "");
    add("JSON_EXTRACT_HTML '\"\\/\"'",                  "/");
    add("JSON_EXTRACT_HTML '{\"a\":\"\\/\"}' 'a'",      "/");
    add("JSON_EXTRACT_HTML '{\"a\":\"\\/\"}' 'a' 5",    "");
    add("JOIN (JSON_SPLIT '[\"a\", \"b\"]') '|'",       "a|b");

    // JavaScript
    add("JS_EXTRACT 'var a; function b() { return 1; } var c;' 'function b'",
        "function b() { return 1; }");
    add("JS_EXTRACT 'function b() { return 1; }' 'function b' 5", "");
}

void TestBackendScript::functions()
{
    QFETCH(QString, function);
    QFETCH(QString, result);

    QCOMPARE(run("RETURN (" + function + ')').toString(), result);
}

//-------------------------------------------------------------------------------------------------

void TestBackendScript::parameters_data()
{
    QTest::addColumn<QVariant>("result");

    // NOTE: These are the results without the required parameters.
    QHash<QString, QVariant> hash;

    hash.insert("EQUAL NOT_EQUAL LESSER GREATER LESSER_EQUAL GREATER_EQUAL SET ADD SUB MULTIPLY "
                "DIVIDE PREPEND APPEND CONTAIN START_WITH END_WITH LIST_SET LIST_APPEND "
                "LIST_INSERT LIST_REMOVE LIST_REMOVE_AT LIST_CONTAIN HASH_SET HASH_REMOVE "
                "EXTENSION_IS_MEDIA EXTENSION_IS_VIDEO EXTENSION_IS_AUDIO "
                "EXTENSION_IS_SUBTITLE", false);

    hash.insert("TIME_TEXT REMOVE CHOP REPLACE MID SPLIT JOIN LOWER SIMPLIFY READ LATIN_TO_UTF8 "
                "SLICE SLICE_IN REGEXP_CAP URL_GENERATE URL_ENCODE URL_DECODE URL_NAME "
                "URL_VALUE URL_FRAGMENT URL_PATH URL_ELEMENT URL_ELEMENTS URL_EXTENSION "
                "URL_ADD_QUERY URL_REMOVE_PREFIX URL_REMOVE_EXTENSION HTML_TO_UTF8 "
                "HTML_ATTRIBUTE HTML_ATTRIBUTE_AT HTML_ATTRIBUTE_UTF8 HTML_ATTRIBUTE_UTF8_AT "
                "JSON_EXTRACT JSON_EXTRACT_UTF8 JSON_EXTRACT_HTML JS_EXTRACT ZIP_FILENAMES "
                "ZIP_EXTRACT_FILE", QString());

    hash.insert("SLICES SLICES_IN LIST_GET LIST_TAKE_AT HASH_GET REGEXP HTML_EXTRACT "
                "HTML_TRACKS HTML_PLAYLISTS JSON_SPLIT JS_CALL JS_CALLS PRINT", QVariant());

    hash.insert("NUMBER LENGTH COUNT COUNT_STRING", 0);

    hash.insert("INDEX_OF INDEX_END INDEX_SKIP LAST_INDEX_OF LAST_INDEX_END LIST_INDEX", -1);

    hash.insert("GET_CHAR", QChar());
    hash.insert("LIST",     QVariantList());

#ifndef SK_NO_TORRENT
    hash.insert("TORRENT_STRING_AFTER TORRENT_LIST_AFTER", QString());

    hash.insert("TORRENT_ITEMS TORRENT_FOLDERS", QVariant());
    hash.insert("TORRENT_INTEGER_AFTER",         -1);
#endif

    QHashIterator<QString, QVariant> i(hash);

    while (i.hasNext())
    {
        i.next();

        foreach (const QString & name, i.key().split(' '))
        {
            QTest::newRow(name.toLatin1().constData()) << i.value();
        }
    }
}

void TestBackendScript::parameters()
{
    QFETCH(QVariant, result);

    QCOMPARE(run("RETURN (" + QString(QTest::currentDataTag()) + ')'), result);
}

//-------------------------------------------------------------------------------------------------

void TestBackendScript::variables_data()
{
    QTest::addColumn<QString>("function");
    QTest::addColumn<QString>("result");

    // NOTE: The variable is a list with '1', '2' and '3'.
    add("SET a 'b'",               "b");
    add("SET a 'b' 'c'",           "b|c");
    add("SET a a",                 "1|2|3");
    add("LIST_SET a 0 'b'",        "b|2|3");
    add("LIST_TAKE_AT a 1",        "1|3");
    add("LIST_TAKE_AT a 3",        "1|2|3");
    add("LIST_APPEND a 'b'",       "1|2|3|b");
    add("LIST_INSERT a 1 'b'",     "1|b|2|3");
    add("LIST_REMOVE a '2'",       "1|3");
    add("LIST_REMOVE a '4'",       "1|2|3");
    add("LIST_REMOVE_AT a 0",      "2|3");

    // NOTE: The functions do nothing without a variable.
    add("SET 'a' 'b'",             "1|2|3");
    add("LIST_SET 'a' 0 'b'",      "1|2|3");
    add("LIST_TAKE_AT 'a' 1",      "1|2|3");
    add("LIST_APPEND 'a' 'b'",     "1|2|3");
    add("LIST_INSERT 'a' 1 'b'",   "1|2|3");
    add("LIST_REMOVE 'a' '2'",     "1|2|3");
    add("LIST_REMOVE_AT 'a' 0",    "1|2|3");
    add("HASH_SET 'a' 'b' 'c'",    "1|2|3");
    add("HASH_REMOVE 'a' 'b'",     "1|2|3");
    add("URL_ADD_QUERY 'a' 'b' 1", "1|2|3");

    // NOTE: The next lines are part of the same script.
    add("LIST_SET a 1 'b' 'c'\nSET a (LIST_GET a 1)",                    "b|c");
    add("SET b 'c'\nHASH_SET b 'd' '4'\nSET a (HASH_GET b 'd')",         "4");
    add("SET b 'c'\nHASH_SET b 'd' '4' '5'\nSET a (HASH_GET b 'd')",     "4|5");
    add("SET b 'c'\nHASH_SET b 'd' '4'\nSET a (COUNT b)\nSET a 'e' a",   "e|1");
    add("HASH_SET b 'c' 1\nHASH_REMOVE b 'c'\nSET a 'd' (COUNT b)",      "d|0");
    add("SET b 'http://a.gg?c=1'\nURL_ADD_QUERY b 'd' 2\nSET a 'e' (URL_VALUE b 'd')", "e|2");
}

void TestBackendScript::variables()
{
    QFETCH(QString, function);
    QFETCH(QString, result);

    QCOMPARE(run("SET a '1' '2' '3'\n" + function + "\nRETURN (JOIN a '|')").toString(), result);
}

//-------------------------------------------------------------------------------------------------

void TestBackendScript::conditions_data()
{
    QTest::addColumn<QString>("function");
    QTest::addColumn<QString>("result");

    add("IF true",                      "if");
    add("IF 1",                         "if");
    add("IF (EQUAL 'a' 'a')",           "if");
    add("IF false\nELIF true",          "elif");
    add("IF true\nELIF true",           "if");
    add("IF 0",                         "else");
    add("IF 'a'",                       "else");
    add("IF false\nELIF false",         "else");
    add("IF true\nAND true",            "if");
    add("IF true\nAND false",           "else");
    add("IF false\nAND true",           "else");
    add("IF false\nOR true",            "if");
    add("IF true\nOR false",            "if");
    add("IF false\nOR false",           "else");
    add("IF true\nOR false\nAND false", "else");
    add("IF false\nOR true\nAND true",  "if");
    add("IF false\nELIF false\nOR true", "elif");
}

void TestBackendScript::conditions()
{
    QFETCH(QString, function);
    QFETCH(QString, result);

    // NOTE: We add the content after each condition.
    function.replace("\nELIF", "\nSET a 'if'\nELIF");

    if (function.contains("ELIF"))
    {
         function.append("\nSET a 'elif'");
    }
    else function.append("\nSET a 'if'");

    function.append("\nELSE\nSET a 'else'\nFI\n");

    QCOMPARE(run(function + "RETURN a").toString(), result);

    // Nested
    QCOMPARE(run("IF true\n" + function + "ELSE\nSET a 'none'\nFI\nRETURN a").toString(), result);

    QCOMPARE(run("SET a 'none'\nIF false\n" + function + "FI\nRETURN a").toString(),
             QString("none"));

    QCOMPARE(run("IF true\nSET a 'none'\nELIF true\n" + function + "FI\nRETURN a").toString(),
             QString("none"));

    QCOMPARE(run("IF false\nELSE\n" + function + "FI\nRETURN a").toString(), result);
}

//-------------------------------------------------------------------------------------------------

void TestBackendScript::loops_data()
{
    QTest::addColumn<QString>("function");
    QTest::addColumn<QString>("result");

    add("FOREACH list item\nSET a (APPEND a item)\nEND",   "123");
    add("FOREACH list item 2\nSET a (APPEND a item)\nEND", "12");
    add("FOREACH list item 9\nSET a (APPEND a item)\nEND", "123");

    add("FOREACH (LIST) item\nFOREACH list b\nEND\nSET a 'b'\nEND", "");

    add("FOREACH list item\nFOREACH list b\nSET a (APPEND a item b ' ')\nEND\nEND",
        "11 12 13 21 22 23 31 32 33 ");

    add("FOREACH list item\nIF (EQUAL item 2)\nCONTINUE\nFI\nSET a (APPEND a item)\nEND", "13");
    add("FOREACH list item\nIF (EQUAL item 2)\nBREAK\nFI\nSET a (APPEND a item)\nEND",    "1");

    add("FOREACH list item\nFOREACH list b\nBREAK\nEND\nSET a (APPEND a item b)\nEND", "112131");

    add("FOREACH list item\nCONTINUE\nFOREACH list b\nEND\nSET a 'b'\nEND", "");

    // NOTE: The conditions still work after leaving a loop from another one.
    add("IF true\nFOREACH list item\nIF true\nCONTINUE\nFI\nEND\n"
        "IF false\nSET a 'b'\nELSE\nSET a 'c'\nFI\nELSE\nSET a 'd'\nFI\n"
        "IF false\nSET a 'e'\nFI", "c");
}

void TestBackendScript::loops()
{
    QFETCH(QString, function);
    QFETCH(QString, result);

    QCOMPARE(run("SET list '1' '2' '3'\n" + function + "\nRETURN a").toString(), result);
}

//-------------------------------------------------------------------------------------------------

void TestBackendScript::load_data()
{
    QTest::addColumn<QString>("function");
    QTest::addColumn<QString>("result");

    add("RETURN 'a'",               "a");
    add("RETURN \"a'b\"",           "a'b");
    add("RETURN 'a\"b'",            "a\"b");
    add("RETURN \"a\\\"b\"",        "a\"b");
    add("RETURN 'a\\nb'",           "a\nb");
    add("RETURN 'a\\/nb'",          "a\\nb");
    add("RETURN 'a\\\\b'",          "a\\b");
    add("RETURN '(a) #b'",          "(a) #b");
    add("RETURN",                   "true");
    add("RETURN a",                 "");
    add("RETURN A",                 "A");
    add("RETURN 1.5",               "1.5");
    add("RETURN false",             "false");
    add("  RETURN   'a'  ",         "a");
    add("# a\n\nRETURN 'a' # 'b'",  "a");
    add("RETURN (LOWER 'A') # b",   "a");
    add("RETURN (APPEND (LOWER 'A') (LOWER (APPEND 'B' 'C')))", "abc");
    add("RETURN 'a'\nRETURN 'b'",   "a");
    add("SET a 'b'",                "");
}

void TestBackendScript::load()
{
    QFETCH(QString, function);
    QFETCH(QString, result);

    QVERIFY(WBackendUniversalScript(function).isValid());

    QCOMPARE(run(function).toString(), result);
}

//-------------------------------------------------------------------------------------------------

void TestBackendScript::loadInvalid_data()
{
    QTest::addColumn<QString>("function");
    QTest::addColumn<QString>("result");

    add("NONE 'a'",             "load: Invalid function [NONE 'a'].");
    add("RETURN 'a'\nreturn",   "load: Invalid function [return].");
    add("RETURN 'a' ) 'b'",     "load: Invalid function [RETURN 'a' ) 'b'].");
    add("RETURN (LOWER 'a'",    "load: Invalid parameters [RETURN (LOWER 'a'].");
}

void TestBackendScript::loadInvalid()
{
    QFETCH(QString, function);
    QFETCH(QString, result);

    if (result.contains("parameters"))
    {
        QTest::ignoreMessage(QtWarningMsg,
                             "WBackendUniversalScript::loadFunction: Missing parenthesis [].");
    }

    result.prepend("WBackendUniversalScript::");

    QTest::ignoreMessage(QtWarningMsg, result.toLatin1().constData());

    QVERIFY(WBackendUniversalScript(function).isValid() == false);
}

//-------------------------------------------------------------------------------------------------

void TestBackendScript::runInvalid_data()
{
    QTest::addColumn<QString>("function");
    QTest::addColumn<QString>("result");

    add("ELSE",              "Invalid 'ELSE' statement.");
    add("ELIF true",         "Invalid 'ELIF' statement.");
    add("FI",                "Invalid 'FI' statement.");
    add("END",               "Invalid 'END' statement.");
    add("BREAK",             "Invalid 'BREAK' statement.");
    add("CONTINUE",          "Invalid 'CONTINUE' statement.");
    add("FOREACH data",      "Invalid 'FOREACH' statement.");
    add("FOREACH data 'a'",  "Invalid 'FOREACH' parameters.");

    add("SET a 'b' 'c'\nFOREACH a b\nFOREACH a c\nFOREACH a d\nFOREACH a e",
        "Maximum 'FOREACH' depth reached.");
}

void TestBackendScript::runInvalid()
{
    QFETCH(QString, function);
    QFETCH(QString, result);

    result.prepend("WBackendUniversalScript::run: ");

    QTest::ignoreMessage(QtWarningMsg, result.toLatin1().constData());

    QVERIFY(run(function + "\nRETURN 'a'").isNull());
}

//-------------------------------------------------------------------------------------------------

void TestBackendScript::loadMax()
{
    QVERIFY(WBackendUniversalScript("").isValid() == false);

    QVERIFY(WBackendUniversalScript(QString("SET a 1\n").repeated(300)).isValid());

    QTest::ignoreMessage(QtWarningMsg,
                         "WBackendUniversalScript::load: Maximum nodes reached [SET a 1].");

    QVERIFY(WBackendUniversalScript(QString("SET a 1\n").repeated(400)).isValid() == false);

    // NOTE: Without a closing quote the string is empty.
    QTest::ignoreMessage(QtWarningMsg,
                         "WBackendUniversalScript::extractString: Missing closing quote ['a].");

    QVERIFY(run("RETURN 'a").toString().isEmpty());
}

//-------------------------------------------------------------------------------------------------

void TestBackendScript::time()
{
    int msecs = run("RETURN (TIME)").toInt();

    QVERIFY(msecs >= 0 && msecs < 24 * 60 * 60 * 1000);

    QCOMPARE(run("RETURN (TIME '01:02:03' 'hh:mm:ss')").toInt(), 3723000);

    QCOMPARE(run("RETURN (TIME_TEXT 3723000 'hh:mm:ss')").toString(), QString("01:02:03"));

    qint64 seconds = run("RETURN (DATE)").toLongLong();

    QVERIFY(qAbs(QDateTime::currentSecsSinceEpoch() - seconds) < 60);

    QCOMPARE(run("RETURN (DATE '2026-01-02' 'yyyy-MM-dd')").toLongLong(),
             QDateTime(QDate(2026, 1, 2), QTime(0, 0)).toSecsSinceEpoch());

    QVERIFY(run("RETURN (DATE 'a' 'yyyy')").toDateTime().isValid() == false);
    QVERIFY(run("RETURN (DATE 'a')")       .toDateTime().isValid() == false);
    QVERIFY(run("RETURN (TIME 'a')")       .toTime    ().isValid() == false);
}

void TestBackendScript::read()
{
    QString text = QString::fromUtf8("aé");

    QCOMPARE(run("RETURN (READ data 'ISO-8859-1')", QByteArray("a\xe9")).toString(), text);

    QCOMPARE(run("RETURN (READ data 'ascii')", QByteArray("a")).toString(), QString("a"));

    QCOMPARE(run("RETURN (LATIN_TO_UTF8 data)", QString::fromLatin1("a\xc3\xa9")).toString(),
             text);
}

void TestBackendScript::html()
{
    QByteArray data = "<html><head><title>Title</title></head><body>"
                      "<a href=\"/b\">b</a><p>'http://a.gg/c.mp4?d'</p></body></html>";

    QHash<QString, QVariant> hash
        = run("RETURN (HTML_EXTRACT data 'http://a.gg')", data).toHash();

    QCOMPARE(hash.value("title").toString(), QString("Title"));

    QCOMPARE(hash.value("cover")  .toString(), QString());
    QCOMPARE(hash.value("medias") .toList().count(), 0);
    QCOMPARE(hash.value("sources").toList().count(), 1);

    QCOMPARE(hash.value("sources").toList().first().toHash().value("url").toString(),
             QString("http://a.gg/b"));

    // NOTE: The slices are the start and the end of the urls.
    hash = run("RETURN (HTML_EXTRACT data 'http://a.gg' (LIST 'http://a.gg/c|d'))", data).toHash();

    QCOMPARE(hash.value("sources").toList().count(), 2);

    QCOMPARE(hash.value("sources").toList().last().toHash().value("url").toString(),
             QString("http://a.gg/c.mp4?d"));

    // NOTE: Without urls the page itself could be a media.
    hash = run("RETURN (HTML_EXTRACT 'a' 'http://a.gg/b.mp4')").toHash();

    QCOMPARE(hash.value("medias").toList().first().toHash().value("url").toString(),
             QString("http://a.gg/b.mp4"));

    QCOMPARE(run("RETURN (HTML_TRACKS 'a' 'http://a.gg/b.mp4' (LIST 'c'))").toStringList(),
             QStringList() << "http://a.gg/b.mp4");

    // NOTE: We need a backend to find a playlist.
    QVERIFY(run("RETURN (HTML_PLAYLISTS data 'http://a.gg' (LIST 'b'))", data).toList().isEmpty());
}

void TestBackendScript::javaScript()
{
    QCOMPARE(run("RETURN (JS_CALL '(function() { return 1 + 1; })')").toInt(), 2);

    QCOMPARE(run("RETURN (JS_CALL '(function(a, b) { return a + b; })' 'a' 'b')").toString(),
             QString("ab"));

    QCOMPARE(run("RETURN (JS_CALLS '(function(a, b) { return a + b; })'"
                 " (LIST (LIST 'a' 'b') (LIST 'c' 'd')))").toStringList(),
             QStringList() << "ab" << "cd");
}

void TestBackendScript::zip()
{
    QByteArray data = QByteArray::fromBase64(ZIP);

    QCOMPARE(run("RETURN (ZIP_FILENAMES data)", data).toStringList(),
             QStringList() << "a.txt" << "b/c.txt");

    QCOMPARE(run("RETURN (ZIP_EXTRACT_FILE data 'b/c.txt')", data).toByteArray(),
             QByteArray("c"));
}

#ifndef SK_NO_TORRENT

void TestBackendScript::torrent()
{
    QByteArray data = "d4:infod5:filesld6:lengthi1e4:pathl1:b5:2.mp4eed6:lengthi2e4:pathl1:b"
                      "5:1.mp4eee4:name1:nee";

    QCOMPARE(run("RETURN (TORRENT_STRING_AFTER data 'name')",    data).toString(), QString("n"));
    QCOMPARE(run("RETURN (TORRENT_INTEGER_AFTER data 'length')", data).toInt(),    1);

    QCOMPARE(run("RETURN (TORRENT_LIST_AFTER 'd1:al1:bee' 'a')").toString().left(3),
             QString("1:b"));

    // NOTE: The third parameter is the start index.
    QCOMPARE(run("RETURN (TORRENT_STRING_AFTER 'd1:a1:b1:c1:de' 'c' 7)").toString(),
             QString("d"));

    QCOMPARE(run("RETURN (TORRENT_INTEGER_AFTER 'd1:ai1e1:bi2ee' 'b' 7)").toInt(), 2);

    QCOMPARE(run("RETURN (TORRENT_LIST_AFTER 'd1:ai1e1:bl1:cee' 'b' 7)").toString().left(3),
             QString("1:c"));

    QVariantList items = run("RETURN (TORRENT_ITEMS data)", data).toList();

    QCOMPARE(items.count(), 2);

    QHash<QString, QVariant> hash = items.first().toHash();

    QCOMPARE(hash.value("id")   .toInt   (), 1);
    QCOMPARE(hash.value("path") .toString(), QString("b"));
    QCOMPARE(hash.value("name") .toString(), QString("2.mp4"));
    QCOMPARE(hash.value("index").toInt   (), 2);

    QVariantList folders = run("RETURN (TORRENT_FOLDERS (TORRENT_ITEMS data))", data).toList();

    QCOMPARE(folders.count(), 1);

    items = folders.first().toHash().value("items").toList();

    // NOTE: The items are sorted in a folder.
    QCOMPARE(items.count(), 2);

    QCOMPARE(items.first().toHash().value("name").toString(), QString("1.mp4"));
}

#endif

void TestBackendScript::print()
{
    QTest::ignoreMessage(QtDebugMsg, "PRINT [a 1]");

    run("PRINT 'a' 1");
}

void TestBackendScript::dump()
{
    QTest::ignoreMessage(QtDebugMsg, "FUNCTION [SET]");
    QTest::ignoreMessage(QtDebugMsg, "        VARIABLE [a]");
    QTest::ignoreMessage(QtDebugMsg, "        STRING [b]");

    WBackendUniversalScript("SET a 'b'").dump();
}

//-------------------------------------------------------------------------------------------------

void TestBackendScript::value()
{
    WBackendUniversalScript script("SET a (APPEND b (LOWER c) D 1 true 'e')");

    WBackendUniversalParameters parameters(script, "global");

    // NOTE: A variable starts with a lower case letter.
    QStringList names = parameters.parameters.keys();

    names.sort();

    QCOMPARE(names, QStringList() << "a" << "b" << "c" << "global");

    QCOMPARE(parameters.value("global")->toString(), QString("global"));

    QVERIFY(parameters.value     ("a")->isNull());
    QVERIFY(parameters.value     ("d") == NULL);
    QVERIFY(parameters.valueConst("d") == NULL);

    parameters.add("d", 1);

    QCOMPARE(parameters.value     ("d")->toInt(), 1);
    QCOMPARE(parameters.valueConst("d")->toInt(), 1);
}

//-------------------------------------------------------------------------------------------------
// Benchmarks
//-------------------------------------------------------------------------------------------------

void TestBackendScript::benchLoad()
{
    QString text = QString("SET a (APPEND (LOWER 'A') \"b\" c) # comment\n").repeated(100);

    QBENCHMARK
    {
        WBackendUniversalScript script(text);
    }
}

void TestBackendScript::benchRun()
{
    WBackendUniversalScript script("SET list (SPLIT data ',')\n"
                                   "FOREACH list item\n"
                                   "    IF (EQUAL item 'b')\n"
                                   "        CONTINUE\n"
                                   "    FI\n"
                                   "    SET a (APPEND a (SLICE_IN item '(' ')'))\n"
                                   "END\n");

    WBackendUniversalParameters parameters(script);

    parameters.add("data", QString("(a),b,").repeated(100));

    QBENCHMARK
    {
        script.run(&parameters);
    }
}

//-------------------------------------------------------------------------------------------------

W_TEST(TestBackendScript)

#include "TestBackendScript.moc"
