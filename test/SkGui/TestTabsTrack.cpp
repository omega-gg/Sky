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
#include <WControllerApplication>
#include <WControllerFile>
#include <WControllerPlaylist>
#include <WTabTrack>
#include <WTabsTrack>

// Test includes
#include <Test.h>

//-------------------------------------------------------------------------------------------------
// TabsWatcher
//-------------------------------------------------------------------------------------------------

class TabsWatcher : public WAbstractTabsWatcher
{
public:
    TabsWatcher(WAbstractTabs * tabs)
    {
        this->tabs = tabs;

        tabs->registerWatcher(this);
        tabs->registerWatcher(this);
    }

    /* virtual */ ~TabsWatcher()
    {
        if (tabs) tabs->unregisterWatcher(this);
    }

public: // Interface
    QStringList takeCalls()
    {
        QStringList list = calls;

        calls.clear();

        return list;
    }

protected: // WAbstractTabsWatcher reimplementation
    /* virtual */ void beginTabsInsert(int first, int last)
    {
        calls.append(QString("insert %1 %2").arg(first).arg(last));
    }

    /* virtual */ void endTabsInsert()
    {
        calls.append("end");
    }

    /* virtual */ void beginTabsMove(int first, int last, int to)
    {
        calls.append(QString("move %1 %2 %3").arg(first).arg(last).arg(to));
    }

    /* virtual */ void endTabsMove()
    {
        calls.append("end");
    }

    /* virtual */ void beginTabsRemove(int first, int last)
    {
        calls.append(QString("remove %1 %2").arg(first).arg(last));
    }

    /* virtual */ void endTabsRemove()
    {
        calls.append("end");
    }

    /* virtual */ void beginTabsClear()
    {
        calls.append("clear");
    }

    /* virtual */ void endTabsClear()
    {
        calls.append("end");
    }

    /* virtual */ void tabsDestroyed()
    {
        calls.append("destroyed");

        tabs = NULL;
    }

public: // Variables
    WAbstractTabs * tabs;

    QStringList calls;
};

//-------------------------------------------------------------------------------------------------
// TestTabsTrack
//-------------------------------------------------------------------------------------------------

class TestTabsTrack : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void init   ();
    void cleanup();

    void create();

    void insert ();
    void move   ();
    void remove ();
    void clear  ();
    void current();
    void focus  ();

    void closeTabs     ();
    void closeOtherTabs();

    void highlighted();

    void fromSource();
    void loadTracks();

    void save       ();
    void saveInvalid();

    void watcher();

private: // Functions
    QString text() const;

private: // Variables
    WTabsTrack * _tabs;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

QString TestTabsTrack::text() const
{
    QStringList list;

    for (int i = 0; i < _tabs->count(); i++)
    {
        list.append(QString::number(_tabs->tabAt(i)->id()));
    }

    return list.join(" ");
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestTabsTrack::initTestCase()
{
    if (WControllerPlaylist::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER(WControllerPlaylist);
    }

    // NOTE: The name is the root element of the file.
    sk->setName("Test");
}

void TestTabsTrack::init()
{
    _tabs = new WTabsTrack;
}

void TestTabsTrack::cleanup()
{
    delete _tabs;
}

//-------------------------------------------------------------------------------------------------

void TestTabsTrack::create()
{
    QCOMPARE(_tabs->count           (), 0);
    QCOMPARE(_tabs->maxCount        (), 16);
    QCOMPARE(_tabs->currentIndex    (), -1);
    QCOMPARE(_tabs->currentId       (), -1);
    QCOMPARE(_tabs->highlightedIndex(), -1);

    QVERIFY(_tabs->isEmpty());

    QVERIFY(_tabs->isFull() == false);

    QVERIFY(_tabs->currentTab     () == NULL);
    QVERIFY(_tabs->currentTabTrack() == NULL);
    QVERIFY(_tabs->highlightedTab () == NULL);

    QVERIFY(_tabs->tabAt        (0) == NULL);
    QVERIFY(_tabs->tabBookmarkAt(0) == NULL);
    QVERIFY(_tabs->tabFromId    (0) == NULL);
}

//-------------------------------------------------------------------------------------------------

void TestTabsTrack::insert()
{
    QSignalSpy spy(_tabs, SIGNAL(countChanged()));

    WAbstractTab * tab = _tabs->addTab();

    QCOMPARE(tab->parentTabs(), _tabs);

    QVERIFY(tab->isTabTrack());

    QCOMPARE(static_cast<WAbstractTab *> (tab->toTabTrack()), tab);

    _tabs->addTab();

    _tabs->insertTab(1);

    QCOMPARE(text(), QString("1 3 2"));

    QVERIFY(_tabs->insertTab(-1) == NULL);
    QVERIFY(_tabs->insertTab(4)  == NULL);

    QCOMPARE(_tabs->indexOf(tab), 0);

    QCOMPARE(_tabs->tabFromId(3), _tabs->tabAt(1));

    QCOMPARE(static_cast<WAbstractTab *> (_tabs->tabBookmarkAt(1)), _tabs->tabAt(1));

    QVERIFY(_tabs->contains(tab));

    QVERIFY(_tabs->contains(NULL) == false);

    QCOMPARE(spy.count(), 3);

    QSignalSpy spyMax(_tabs, SIGNAL(maxCountChanged()));

    _tabs->setMaxCount(3);
    _tabs->setMaxCount(3);

    QCOMPARE(spyMax.count(), 1);

    QVERIFY(_tabs->isFull());

    QVERIFY(_tabs->addTab() == NULL);
}

void TestTabsTrack::move()
{
    for (int i = 0; i < 4; i++) _tabs->addTab();

    _tabs->setCurrentIndex(1);

    QSignalSpy spy(_tabs, SIGNAL(tabsMoved()));

    _tabs->moveTab(0, 2);

    QCOMPARE(text(), QString("2 3 1 4"));

    QCOMPARE(_tabs->currentIndex(), 0);
    QCOMPARE(_tabs->currentId   (), 2);

    _tabs->moveTab(3, 0);

    QCOMPARE(text(), QString("4 2 3 1"));

    QCOMPARE(_tabs->currentIndex(), 1);

    _tabs->moveTab(-1, 0);
    _tabs->moveTab(0, -1);
    _tabs->moveTab(5,  0);
    _tabs->moveTab(0,  5);

    QCOMPARE(text(), QString("4 2 3 1"));

    QCOMPARE(spy.count(), 2);
}

void TestTabsTrack::remove()
{
    for (int i = 0; i < 4; i++) _tabs->addTab();

    _tabs->setCurrentIndex(2);

    QPointer<WAbstractTab> tab = _tabs->tabAt(1);

    _tabs->deleteAt(1);
    _tabs->deleteAt(5);

    QCOMPARE(text(), QString("1 3 4"));

    QCOMPARE(_tabs->currentIndex(), 1);

    QCoreApplication::sendPostedEvents(NULL, QEvent::DeferredDelete);

    QVERIFY(tab == NULL);

    _tabs->deleteTab(_tabs->currentTab());

    QVERIFY(_tabs->currentTab() == NULL);

    QCOMPARE(_tabs->currentIndex(), -1);

    // NOTE: A tab from somewhere else.
    WTabTrack tabTrack;

    _tabs->deleteTab(&tabTrack);

    QCOMPARE(text(), QString("1 4"));

    // NOTE: The id is available again.
    _tabs->addTab();

    QCOMPARE(text(), QString("1 4 2"));
}

void TestTabsTrack::clear()
{
    _tabs->addTab();
    _tabs->addTab();

    QSignalSpy spy(_tabs, SIGNAL(countChanged()));

    _tabs->clearTabs();
    _tabs->clearTabs();

    QCOMPARE(spy.count(), 1);

    QVERIFY(_tabs->isEmpty());

    QVERIFY(_tabs->currentTab() == NULL);

    _tabs->addTab();

    QCOMPARE(text(), QString("1"));
}

void TestTabsTrack::current()
{
    _tabs->selectNext    ();
    _tabs->selectPrevious();

    QCOMPARE(_tabs->currentIndex(), -1);

    for (int i = 0; i < 3; i++) _tabs->addTab();

    // NOTE: A new tab becomes the current one.
    QCOMPARE(_tabs->currentIndex(), 2);

    _tabs->selectNext();

    QCOMPARE(_tabs->currentIndex(), 2);

    _tabs->selectPrevious();

    QCOMPARE(_tabs->currentIndex(), 1);

    _tabs->selectNext();

    QCOMPARE(_tabs->currentIndex(), 2);

    _tabs->setCurrentIndex(0);

    _tabs->selectPrevious();

    QCOMPARE(_tabs->currentIndex(), 0);

    QSignalSpy spy(_tabs, SIGNAL(currentTabChanged()));

    _tabs->setCurrentId(2);
    _tabs->setCurrentId(2);
    _tabs->setCurrentId(9);

    QCOMPARE(spy.count(), 1);

    QCOMPARE(_tabs->currentId(), 2);

    QCOMPARE(static_cast<WAbstractTab *> (_tabs->currentTabTrack()), _tabs->currentTab());

    WTabTrack tab;

    _tabs->setCurrentTab(&tab);

    QCOMPARE(_tabs->currentId(), 2);

    _tabs->setCurrentIndex(-1);

    QVERIFY(_tabs->currentTab() == NULL);
}

void TestTabsTrack::focus()
{
    WAbstractTab * tab = _tabs->addTab();

    QVERIFY(tab->hasFocus());

    QSignalSpy spy(tab, SIGNAL(focusChanged()));

    WAbstractTab * tabB = _tabs->addTab();

    QVERIFY(tabB->hasFocus());

    QVERIFY(tab->hasFocus() == false);

    _tabs->setCurrentTab(tab);

    QVERIFY(tab->hasFocus());

    QVERIFY(tabB->hasFocus() == false);

    QCOMPARE(spy.count(), 2);
}

//-------------------------------------------------------------------------------------------------

void TestTabsTrack::closeTabs()
{
    for (int i = 0; i < 3; i++)
    {
        _tabs->addTab()->toTabTrack()->pushBookmark(WBookmarkTrack(WTrack("a")));
    }

    _tabs->closeTabs();

    QCOMPARE(text(), QString("1"));

    QCOMPARE(_tabs->currentIndex(), 0);

    QCOMPARE(_tabs->currentTabTrack()->count(), 0);

    _tabs->clearTabs();
    _tabs->closeTabs();

    QVERIFY(_tabs->isEmpty());
}

void TestTabsTrack::closeOtherTabs()
{
    for (int i = 0; i < 4; i++) _tabs->addTab();

    _tabs->closeOtherTabs(_tabs->tabAt(2));

    QCOMPARE(text(), QString("3"));

    QCOMPARE(_tabs->currentIndex(), 0);
}

//-------------------------------------------------------------------------------------------------

void TestTabsTrack::highlighted()
{
    for (int i = 0; i < 3; i++) _tabs->addTab();

    QSignalSpy spy(_tabs, SIGNAL(highlightedTabChanged()));

    _tabs->setHighlightedIndex(1);
    _tabs->setHighlightedIndex(1);
    _tabs->setHighlightedIndex(5);

    QCOMPARE(spy.count(), 1);

    QCOMPARE(_tabs->highlightedTab(), _tabs->tabBookmarkAt(1));

    _tabs->moveTab(1, 0);

    QCOMPARE(_tabs->highlightedIndex(), 0);

    _tabs->setHighlightedIndex(-1);

    QVERIFY(_tabs->highlightedTab() == NULL);

    _tabs->setHighlightedIndex(2);

    WTabTrack tab;

    _tabs->setHighlightedTab(&tab);

    QCOMPARE(_tabs->highlightedIndex(), 2);

    _tabs->deleteAt(2);

    QCOMPARE(_tabs->highlightedIndex(), -1);

    QCoreApplication::sendPostedEvents(NULL, QEvent::DeferredDelete);

    QVERIFY(_tabs->highlightedTab() == NULL);
}

//-------------------------------------------------------------------------------------------------

void TestTabsTrack::fromSource()
{
    _tabs->addTab()->toTabTrack()->pushBookmark(WBookmarkTrack(WTrack("a")));
    _tabs->addTab()->toTabTrack()->pushBookmark(WBookmarkTrack(WTrack("b")));

    QCOMPARE(_tabs->tabFromSource("b"), _tabs->tabBookmarkAt(1));

    QVERIFY(_tabs->tabFromSource("c") == NULL);
}

void TestTabsTrack::loadTracks()
{
    WPlaylist playlist;

    playlist.addSource("http://a.gg/a.mp4");

    WTabTrack * tab = _tabs->addTab()->toTabTrack();

    tab->setPlaylist  (&playlist);
    tab->setTrackIndex(0);

    // NOTE: A media has nothing to load.
    _tabs->loadTracks  ();
    _tabs->reloadTracks();

    QCOMPARE(tab->source(), QString("http://a.gg/a.mp4"));

    // NOTE: The tab uses the playlist.
    _tabs->clearTabs();

    QCoreApplication::sendPostedEvents(NULL, QEvent::DeferredDelete);
}

//-------------------------------------------------------------------------------------------------

void TestTabsTrack::save()
{
    _tabs->setId         (1);
    _tabs->setSaveEnabled(true);

    for (int i = 0; i < 3; i++)
    {
        WTrack track(QString::number(i));

        _tabs->addTab()->toTabTrack()->pushBookmark(WBookmarkTrack(track));
    }

    _tabs->moveTab(2, 0);

    _tabs->setCurrentIndex(1);

    for (int i = 0; i < 3; i++)
    {
        QVERIFY(_tabs->tabAt(i)->save(true));
    }

    QVERIFY(_tabs->save(true));

    QCOMPARE(_tabs->getFilePath(), wControllerPlaylist->pathStorageTabs() + "/1.xml");

    QCOMPARE(_tabs->tabAt(0)->getFilePath(), wControllerPlaylist->pathStorageTabs() + "/1/3.xml");

    WTabsTrack tabs;

    tabs.setId(1);

    // NOTE: The previous tabs are replaced.
    tabs.addTab();

    QVERIFY(tabs.load(true));

    QCOMPARE(tabs.count       (), 3);
    QCOMPARE(tabs.currentIndex(), 1);

    QTRY_COMPARE(tabs.tabBookmarkAt(2)->source(), QString("1"));
    QTRY_COMPARE(tabs.tabBookmarkAt(1)->source(), QString("0"));
    QTRY_COMPARE(tabs.tabBookmarkAt(0)->source(), QString("2"));

    // NOTE: We save the highlighted tab instead of the current one.
    _tabs->setHighlightedIndex(2);

    QVERIFY(_tabs->save(true));

    WTabsTrack tabsB;

    tabsB.setId(1);

    QVERIFY(tabsB.load(true));

    QCOMPARE(tabsB.currentIndex(), 2);

    // NOTE Windows: We can't remove a file while it's loading.
    for (int i = 0; i < 3; i++)
    {
        QTRY_VERIFY(tabsB.tabAt(i)->isLoaded());
    }

    // NOTE: The files are removed with their tabs.
    QString path = wControllerPlaylist->pathStorageTabs() + "/1";

    _tabs->deleteAt(0);

    QTRY_VERIFY(QFile::exists(path + "/3.xml") == false);

    QVERIFY(QFile::exists(path + "/1.xml"));

    _tabs->clearTabs();

    QVERIFY(QFile::exists(path) == false);
}

void TestTabsTrack::saveInvalid()
{
    QString path = wControllerPlaylist->pathStorageTabs() + "/2.xml";

    WControllerFile::createFolder(wControllerPlaylist->pathStorageTabs());

    WControllerFile::writeFile(path, "<Test><tabsTrack></tabsTrack></Test>");

    _tabs->setId(2);

    _tabs->addTab();

    QTest::ignoreMessage(QtWarningMsg,
                         qPrintable("WTabsTrackRead::run: Invalid file " + path + '.'));

    QVERIFY(_tabs->load(true));

    QVERIFY(_tabs->isDefault());

    QCOMPARE(_tabs->count(), 1);
}

//-------------------------------------------------------------------------------------------------

void TestTabsTrack::watcher()
{
    TabsWatcher watcher(_tabs);

    _tabs->addTab();

    QCOMPARE(watcher.takeCalls(), QStringList() << "insert 0 0" << "end");

    _tabs->addTab();
    _tabs->addTab();

    watcher.takeCalls();

    _tabs->moveTab(0, 2);

    // NOTE: Like in Qt, we give the position before the tab is removed.
    QCOMPARE(watcher.takeCalls(), QStringList() << "move 0 0 3" << "end");

    _tabs->moveTab(2, 0);

    QCOMPARE(watcher.takeCalls(), QStringList() << "move 2 2 0" << "end");

    _tabs->deleteAt(1);

    QCOMPARE(watcher.takeCalls(), QStringList() << "remove 1 1" << "end");

    _tabs->clearTabs();

    QCOMPARE(watcher.takeCalls(), QStringList() << "clear" << "end");

    delete _tabs;

    QCOMPARE(watcher.takeCalls(), QStringList() << "destroyed");

    _tabs = new WTabsTrack;
}

W_TEST(TestTabsTrack)

#include "TestTabsTrack.moc"
