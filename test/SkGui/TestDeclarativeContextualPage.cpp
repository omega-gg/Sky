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
#include <WDeclarativeContextualPage>

// Test includes
#include <Test.h>

//-------------------------------------------------------------------------------------------------
// PageWatcher
//-------------------------------------------------------------------------------------------------

// NOTE: This watcher stores the calls that it gets.
class PageWatcher : public WContextualPageWatcher
{
public: // Interface
    // NOTE: This returns the calls since the last time.
    QString text()
    {
        QString string = calls.join(' ');

        calls.clear();

        return string;
    }

protected: // WContextualPageWatcher reimplementation
    /* virtual */ void beginItemsInsert(int first, int last)
    {
        calls.append(QString("insert:%1-%2").arg(first).arg(last));
    }

    /* virtual */ void endItemsInsert() { calls.append("inserted"); }

    /* virtual */ void itemUpdated(int index) { calls.append(QString("update:%1").arg(index)); }

    /* virtual */ void beginItemsClear() { calls.append("clear");   }
    /* virtual */ void endItemsClear  () { calls.append("cleared"); }

    /* virtual */ void selectedIndexChanged(int index)
    {
        calls.append(QString("selected:%1").arg(index));
    }

    /* virtual */ void currentIndexChanged(int index)
    {
        calls.append(QString("current:%1").arg(index));
    }

    /* virtual */ void contextualPageDestroyed() { calls.append("destroyed"); }

public: // Variables
    QStringList calls;
};

//-------------------------------------------------------------------------------------------------
// TestDeclarativeContextualPage
//-------------------------------------------------------------------------------------------------

class TestDeclarativeContextualPage : public QObject
{
    Q_OBJECT

private slots:
    void init   ();
    void cleanup();

    void items ();
    void insert();
    void set   ();
    void clear ();

    void visible();
    void enabled();

    void values();

    void selected  ();
    void current   ();
    void selectNext();
    void selectNone();

    void watchers();

private: // Variables
    WDeclarativeContextualPage * _page;

    PageWatcher _watcher;
};

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestDeclarativeContextualPage::init()
{
    _page = new WDeclarativeContextualPage;

    _page->addItem(WDeclarativeContextualPage::Category, -1, "a");

    _page->addItem(WDeclarativeContextualPage::Item,        1, "b", "icon", QSizeF(1, 2));
    _page->addItem(WDeclarativeContextualPage::ItemCover,   2, "c");
    _page->addItem(WDeclarativeContextualPage::ItemConfirm, 3, "d");

    _watcher.calls.clear();

    _page->registerWatcher(&_watcher);
}

void TestDeclarativeContextualPage::cleanup()
{
    delete _page;
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeContextualPage::items()
{
    QCOMPARE(_page->count(), 4);

    QCOMPARE(_page->idAt( 0), -1);
    QCOMPARE(_page->idAt( 2), 2);
    QCOMPARE(_page->idAt(-1), -1);
    QCOMPARE(_page->idAt( 4), -1);

    QCOMPARE(_page->indexFromId(3), 3);
    QCOMPARE(_page->indexFromId(4), -1);

    const WDeclarativeContextualItem * item = _page->itemAt(1);

    QCOMPARE(item->type, WDeclarativeContextualPage::Item);

    QCOMPARE(item->id,       1);
    QCOMPARE(item->title,    QString("b"));
    QCOMPARE(item->icon,     QString("icon"));
    QCOMPARE(item->iconSize, QSizeF(1, 2));

    QVERIFY(item->visible);
    QVERIFY(item->enabled);

    QVERIFY(_page->itemFromId(1) == item);

    QCOMPARE(_page->indexOf(item), 1);
    QCOMPARE(_page->indexOf(NULL), -1);

    QVERIFY(_page->itemAt    (-1) == NULL);
    QVERIFY(_page->itemAt    ( 4) == NULL);
    QVERIFY(_page->itemFromId( 4) == NULL);

    QCOMPARE(_page->getItemAt    (2).title, QString("c"));
    QCOMPARE(_page->getItemFromId(3).title, QString("d"));

    QVERIFY(_page->getItemAt    (4).title.isEmpty());
    QVERIFY(_page->getItemFromId(4).title.isEmpty());
}

void TestDeclarativeContextualPage::insert()
{
    _page->insertItem(1, WDeclarativeContextualPage::Item, 4, "e", QString(), QSizeF(), false,
                      false);

    QCOMPARE(_watcher.text(), QString("insert:1-1 inserted"));

    QCOMPARE(_page->count(), 5);

    const WDeclarativeContextualItem * item = _page->itemAt(1);

    QCOMPARE(item->id, 4);

    QVERIFY(item->visible == false);
    QVERIFY(item->enabled == false);

    QCOMPARE(_page->indexFromId(1), 2);
}

void TestDeclarativeContextualPage::set()
{
    QVariantMap map;

    _page->set(1, map);

    map.insert("unknown", 1);

    _page->set( 1, map);
    _page->set(-1, map);
    _page->set( 4, map);

    QCOMPARE(_watcher.text(), QString());

    map.insert("title", "x");

    _page->set(1, map);

    QCOMPARE(_page->itemAt(1)->title, QString("x"));
    QCOMPARE(_page->itemAt(1)->icon,  QString("icon"));

    map.insert("type",     WDeclarativeContextualPage::ItemCover);
    map.insert("id",       5);
    map.insert("icon",     "y");
    map.insert("iconSize", QSizeF(3, 4));
    map.insert("visible",  false);
    map.insert("enabled",  false);

    _page->set(1, map);

    const WDeclarativeContextualItem * item = _page->itemAt(1);

    QCOMPARE(item->type, WDeclarativeContextualPage::ItemCover);

    QCOMPARE(item->id,       5);
    QCOMPARE(item->icon,     QString("y"));
    QCOMPARE(item->iconSize, QSizeF(3, 4));

    QVERIFY(item->visible == false);
    QVERIFY(item->enabled == false);

    QCOMPARE(_watcher.text(), QString("update:1 update:1"));
}

void TestDeclarativeContextualPage::clear()
{
    _page->setSelectedId(1);
    _page->setCurrentId (2);

    _watcher.text();

    _page->clearItems();

    QCOMPARE(_watcher.text(), QString("clear cleared"));

    QCOMPARE(_page->count(), 0);

    QCOMPARE(_page->selectedId(), -1);
    QCOMPARE(_page->currentId (), -1);
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeContextualPage::visible()
{
    _page->setItemVisible(-1, false);
    _page->setItemVisible( 4, false);

    for (int i = 0; i < 2; i++)
    {
        _page->setItemVisible(1, false);
    }

    QCOMPARE(_watcher.text(), QString("clear cleared"));

    QVERIFY(_page->itemAt(1)->visible == false);
}

void TestDeclarativeContextualPage::enabled()
{
    _page->setItemEnabled(-1, false);
    _page->setItemEnabled( 4, false);

    for (int i = 0; i < 2; i++)
    {
        _page->setItemEnabled(1, false);
    }

    QCOMPARE(_watcher.text(), QString("update:1"));

    QVERIFY(_page->itemAt(1)->enabled == false);
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeContextualPage::values()
{
    QSignalSpy spy(_page, SIGNAL(valuesChanged(const QVariantList &)));

    QVariantMap mapA;

    mapA.insert("title", "x");

    QVariantMap mapB;

    mapB.insert("type",     WDeclarativeContextualPage::ItemConfirm);
    mapB.insert("id",       5);
    mapB.insert("title",    "y");
    mapB.insert("icon",     "z");
    mapB.insert("iconSize", QSizeF(3, 4));
    mapB.insert("visible",  false);
    mapB.insert("enabled",  false);

    QVariantList list;

    list.append(mapA);
    list.append(mapB);

    _page->setValues(list);

    QCOMPARE(spy.count(), 1);

    QCOMPARE(_page->values(), list);

    QCOMPARE(_page->count(), 2);

    const WDeclarativeContextualItem * item = _page->itemAt(0);

    QCOMPARE(item->type, WDeclarativeContextualPage::Item);

    QCOMPARE(item->id,    -1);
    QCOMPARE(item->title, QString("x"));

    QVERIFY(item->visible);
    QVERIFY(item->enabled);

    item = _page->itemAt(1);

    QCOMPARE(item->type, WDeclarativeContextualPage::ItemConfirm);

    QCOMPARE(item->id,       5);
    QCOMPARE(item->title,    QString("y"));
    QCOMPARE(item->icon,     QString("z"));
    QCOMPARE(item->iconSize, QSizeF(3, 4));

    QVERIFY(item->visible == false);
    QVERIFY(item->enabled == false);
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeContextualPage::selected()
{
    QSignalSpy spy(_page, SIGNAL(selectedIdChanged()));

    // FIXME: Without a selection we get the first item that has no id.
    QEXPECT_FAIL("", "This is the category", Continue);

    QVERIFY(_page->itemSelected() == NULL);

    for (int i = 0; i < 2; i++)
    {
        _page->setSelectedId(2);
    }

    // NOTE: This one doesn't exist.
    _page->setSelectedId(4);

    QCOMPARE(_page->selectedId   (), 2);
    QCOMPARE(_page->selectedIndex(), 2);

    QVERIFY(_page->itemSelected() == _page->itemAt(2));

    for (int i = 0; i < 2; i++)
    {
        _page->setSelectedIndex(3);
    }

    QCOMPARE(_page->selectedId(), 3);

    _page->setSelectedId(-1);

    QCOMPARE(_page->selectedId(), -1);

    QVERIFY(_watcher.text().startsWith("selected:2 selected:3 selected:"));

    QCOMPARE(spy.count(), 3);
}

void TestDeclarativeContextualPage::current()
{
    QSignalSpy spy(_page, SIGNAL(currentIdChanged()));

    // FIXME: Same thing for the current item.
    QEXPECT_FAIL("", "This is the category", Continue);

    QVERIFY(_page->itemCurrent() == NULL);

    for (int i = 0; i < 2; i++)
    {
        _page->setCurrentId(2);
    }

    // NOTE: This one doesn't exist.
    _page->setCurrentId(4);

    QCOMPARE(_page->currentId   (), 2);
    QCOMPARE(_page->currentIndex(), 2);

    QVERIFY(_page->itemCurrent() == _page->itemAt(2));

    for (int i = 0; i < 2; i++)
    {
        _page->setCurrentIndex(3);
    }

    QCOMPARE(_page->currentId(), 3);

    _page->setCurrentId(-1);

    QCOMPARE(_page->currentId(), -1);

    QVERIFY(_watcher.text().startsWith("current:2 current:3 current:"));

    QCOMPARE(spy.count(), 3);
}

void TestDeclarativeContextualPage::selectNext()
{
    // NOTE: We skip the category and the item that is disabled, then we start again.
    _page->setItemEnabled(2, false);

    _page->selectNext();

    QCOMPARE(_page->selectedId(), 1);

    _page->selectNext();

    QCOMPARE(_page->selectedId(), 3);

    _page->selectNext();

    QCOMPARE(_page->selectedId(), 1);

    _page->selectPrevious();

    QCOMPARE(_page->selectedId(), 3);

    _page->selectPrevious();

    QCOMPARE(_page->selectedId(), 1);

    _page->setSelectedId(-1);

    _page->selectPrevious();

    QCOMPARE(_page->selectedId(), 3);
}

void TestDeclarativeContextualPage::selectNone()
{
    for (int i = 0; i < 4; i++)
    {
        _page->setItemVisible(i, false);
    }

    _page->selectNext    ();
    _page->selectPrevious();

    QCOMPARE(_page->selectedId(), -1);

    _page->clearItems();

    _page->selectNext    ();
    _page->selectPrevious();

    QCOMPARE(_page->selectedId(), -1);
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeContextualPage::watchers()
{
    // NOTE: This one doesn't handle anything.
    WContextualPageWatcher watcher;

    _page->registerWatcher(&watcher);

    // NOTE: We only register once.
    _page->registerWatcher(&_watcher);

    _page->setSelectedId (1);
    _page->setCurrentId  (1);
    _page->setItemEnabled(1, false);

    QCOMPARE(_watcher.text(), QString("selected:1 current:1 update:1"));

    for (int i = 0; i < 2; i++)
    {
        _page->unregisterWatcher(&_watcher);
    }

    _page->addItem(WDeclarativeContextualPage::Item, 4, "e");

    _page->clearItems();

    QCOMPARE(_watcher.text(), QString());

    _page->registerWatcher(&_watcher);

    delete _page;

    _page = NULL;

    QCOMPARE(_watcher.text(), QString("destroyed"));
}

W_TEST(TestDeclarativeContextualPage)

#include "TestDeclarativeContextualPage.moc"
