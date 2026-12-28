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
#include <WBackendCache>
#include <WBackendUniversal>

// Test includes
#include <Test.h>

class TestBackendCache : public QObject
{
    Q_OBJECT

private slots:
    void getScript();

    void removeScripts();

    void clear();

    void maxCount();
};

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestBackendCache::getScript()
{
    WBackendCache cache;

    WBackendUniversalScript * script = cache.getScript("a", "SET a 1");

    QVERIFY(script);

    QCOMPARE(script->nodes.count(), 1);

    // NOTE: The data is only used the first time.
    QCOMPARE(cache.getScript("a", "SET a 1\nSET b 1")->nodes.count(), 1);
    QCOMPARE(cache.getScript("b", "SET a 1\nSET b 1")->nodes.count(), 2);

    QVERIFY(cache.getScript("a", "") == NULL);

    QTest::ignoreMessage(QtWarningMsg,
                         "WBackendUniversalScript::load: Invalid function [none].");

    QTest::ignoreMessage(QtWarningMsg, "WBackendCache::getScript: Cannot load [c] script.");

    QVERIFY(cache.getScript("c", "none") == NULL);
}

void TestBackendCache::removeScripts()
{
    WBackendCache cache;

    cache.getScript("a.1", "SET a 1");
    cache.getScript("a.2", "SET a 1");
    cache.getScript("b.1", "SET a 1");

    cache.removeScripts("a");

    QString text = "SET a 1\nSET b 1";

    QCOMPARE(cache.getScript("a.1", text)->nodes.count(), 2);
    QCOMPARE(cache.getScript("a.2", text)->nodes.count(), 2);
    QCOMPARE(cache.getScript("b.1", text)->nodes.count(), 1);
}

void TestBackendCache::clear()
{
    WBackendCache cache;

    cache.getScript("a", "SET a 1");

    cache.clear();

    QCOMPARE(cache.getScript("a", "SET a 1\nSET b 1")->nodes.count(), 2);
}

void TestBackendCache::maxCount()
{
    WBackendCache cache;

    QSignalSpy spy(&cache, SIGNAL(maxCountChanged()));

    QCOMPARE(cache.maxCount(), 20);

    cache.setMaxCount(2);
    cache.setMaxCount(2);

    QCOMPARE(cache.maxCount(), 2);

    QCOMPARE(spy.count(), 1);

    cache.getScript("a", "SET a 1");
    cache.getScript("b", "SET a 1");
    cache.getScript("a", "SET a 1");
    cache.getScript("c", "SET a 1");

    // NOTE: We remove the script that was not used for the longest time.
    QString text = "SET a 1\nSET b 1";

    QCOMPARE(cache.getScript("a", text)->nodes.count(), 1);
    QCOMPARE(cache.getScript("c", text)->nodes.count(), 1);
    QCOMPARE(cache.getScript("b", text)->nodes.count(), 2);

    // NOTE: We always keep one script.
    cache.setMaxCount(0);

    QCOMPARE(cache.maxCount(), 1);

    QCOMPARE(cache.getScript("b", "SET a 1")->nodes.count(), 2);
    QCOMPARE(cache.getScript("c", text)     ->nodes.count(), 2);
}

W_TEST(TestBackendCache)

#include "TestBackendCache.moc"
