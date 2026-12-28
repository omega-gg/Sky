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
#include <WLibraryFolderRelated>
#include <WPlaylist>

// Test includes
#include <Test.h>

//-------------------------------------------------------------------------------------------------
// FolderWatcher
//-------------------------------------------------------------------------------------------------

// NOTE: This applies the changes to its own list, like a model does.
class FolderWatcher : public WLibraryFolderWatcher
{
public:
    FolderWatcher(WLibraryFolder * folder)
    {
        this->folder = folder;

        currentIndex = -1;

        folder->registerWatcher(this);
        folder->registerWatcher(this);

        sources = getSources();
    }

    /* virtual */ ~FolderWatcher()
    {
        if (folder) folder->unregisterWatcher(this);
    }

public: // Interface
    QStringList getSources() const
    {
        QStringList list;

        foreach (const WLibraryFolderItem * item, folder->items())
        {
            list.append(item->source);
        }

        return list;
    }

protected: // WLibraryFolderWatcher reimplementation
    /* virtual */ void beginItemsInsert(int first, int last)
    {
        this->first = first;
        this->last  = last;
    }

    /* virtual */ void endItemsInsert()
    {
        for (int i = first; i <= last; i++)
        {
            sources.insert(i, folder->itemSource(i));
        }
    }

    /* virtual */ void beginItemsMove(int first, int, int to)
    {
        // NOTE: The 'to' is the index before the move.
        if (first < to) to--;

        sources.move(first, to);
    }

    /* virtual */ void beginItemsRemove(int first, int)
    {
        sources.removeAt(first);
    }

    /* virtual */ void itemUpdated(int index)
    {
        updated.append(index);
    }

    /* virtual */ void beginItemsClear()
    {
        sources.clear();
    }

    /* virtual */ void currentIndexChanged(int index)
    {
        currentIndex = index;
    }

    /* virtual */ void folderDestroyed()
    {
        folder = NULL;
    }

public: // Variables
    WLibraryFolder * folder;

    QStringList sources;

    QList<int> updated;

    int currentIndex;

    int first;
    int last;
};

//-------------------------------------------------------------------------------------------------
// TestLibraryFolder
//-------------------------------------------------------------------------------------------------

class TestLibraryFolder : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void init   ();
    void cleanup();

    void item  ();
    void create();

    void insert       ();
    void insertMax    ();
    void insertLibrary();

    void move_data();
    void move();

    void moveFolder();

    void remove();
    void clear ();

    void find();

    void itemData();
    void itemNone();
    void itemType();

    void libraryItem_data();
    void libraryItem();

    void libraryItemSame();

    void current       ();
    void currentRemoved();
    void currentLoading();
    void currentIds    ();

    void active();
    void ids   ();

    void loadLibraryItems  ();
    void loadLibraryLoading();

    void toVbml();

    void save       ();
    void saveCache  ();
    void saveInvalid();

    void related    ();
    void relatedData();

    void watcher();

private: // Functions
    QString text() const;

private: // Variables
    WLibraryFolder * _folder;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

QString TestLibraryFolder::text() const
{
    QString string;

    foreach (const WLibraryFolderItem * item, _folder->items())
    {
        string.append(item->source);
    }

    return string;
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestLibraryFolder::initTestCase()
{
    if (WControllerPlaylist::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER(WControllerPlaylist);
    }

    // NOTE: The name is the root element of the file.
    sk->setName("Test");
}

void TestLibraryFolder::init()
{
    _folder = new WLibraryFolder;

    foreach (const QChar & source, QString("abcde"))
    {
        _folder->addNewItem(WLibraryItem::Playlist, source);
    }
}

void TestLibraryFolder::cleanup()
{
    delete _folder;
}

//-------------------------------------------------------------------------------------------------

void TestLibraryFolder::item()
{
    WLibraryFolderItem item;

    QCOMPARE(item.type,       WLibraryItem::Item);
    QCOMPARE(item.state,      WLocalObject::Default);
    QCOMPARE(item.stateQuery, WLocalObject::Loaded);

    QVERIFY(item.isLocal());

    QVERIFY(item.isValid   () == false);
    QVERIFY(item.isFolder  () == false);
    QVERIFY(item.isPlaylist() == false);

    item.source = "a";

    QVERIFY(item.isOnline());

    QVERIFY(WLibraryFolderItem(WLibraryItem::FolderRelated) .isFolder  ());
    QVERIFY(WLibraryFolderItem(WLibraryItem::PlaylistSearch).isPlaylist());
}

void TestLibraryFolder::create()
{
    WLibraryFolder folder;

    QCOMPARE(folder.count       (), 0);
    QCOMPARE(folder.maxCount    (), 500);
    QCOMPARE(folder.currentId   (), -1);
    QCOMPARE(folder.currentIndex(), -1);
    QCOMPARE(folder.activeId    (), -1);
    QCOMPARE(folder.activeIndex (), -1);

    QVERIFY(folder.isEmpty     ());
    QVERIFY(folder.isFolder    ());
    QVERIFY(folder.isFolderBase());

    QVERIFY(folder.isFull     () == false);
    QVERIFY(folder.isPlaylist () == false);
    QVERIFY(folder.currentItem() == NULL);

    QCOMPARE(folder.toFolder(), &folder);

    QVERIFY(folder.toPlaylist() == NULL);

    WLibraryFolder * base       = WLibraryFolder::create();
    WLibraryFolder * search     = WLibraryFolder::create(WLibraryItem::FolderSearch);
    WLibraryFolder * searchable = WLibraryFolder::create(WLibraryItem::FolderSearchable);
    WLibraryFolder * related    = WLibraryFolder::create(WLibraryItem::FolderRelated);

    QVERIFY(base      ->isFolderBase      ());
    QVERIFY(search    ->isFolderSearch    ());
    QVERIFY(searchable->isFolderSearchable());
    QVERIFY(related   ->isFolderRelated   ());

    delete base;
    delete search;
    delete searchable;
    delete related;
}

//-------------------------------------------------------------------------------------------------

void TestLibraryFolder::insert()
{
    QSignalSpy spy     (_folder, SIGNAL(itemsInserted(int, int)));
    QSignalSpy spyCount(_folder, SIGNAL(countChanged()));

    QCOMPARE(_folder->insertNewItem(1, WLibraryItem::Folder, "f", "title", "cover"), 1);

    QCOMPARE(text(), QString("afbcde"));

    QCOMPARE(spy.takeFirst(), QVariantList() << 1 << 1);

    QCOMPARE(_folder->itemType (1), WLibraryItem::Folder);
    QCOMPARE(_folder->itemTitle(1), QString("title"));
    QCOMPARE(_folder->itemCover(1), QString("cover"));

    WLibraryFolderItem item(WLibraryItem::Playlist);

    item.source = "g";

    // NOTE: An invalid index adds the item at the end.
    QCOMPARE(_folder->insertItem(-1, item), 1);
    QCOMPARE(_folder->insertItem(99, item), 1);

    QCOMPARE(_folder->addItem(item), 1);

    QCOMPARE(_folder->addItems(QList<WLibraryFolderItem>()), 0);

    QCOMPARE(_folder->addItems(QList<WLibraryFolderItem>() << item << item), 2);

    QCOMPARE(text(), QString("afbcdeggggg"));

    QCOMPARE(spyCount.count(), 5);

    // NOTE: Each item has its own id.
    QSet<int> ids;

    for (int i = 0; i < _folder->count(); i++)
    {
        ids.insert(_folder->idAt(i));
    }

    QCOMPARE(ids.count(), _folder->count());
}

void TestLibraryFolder::insertMax()
{
    _folder->setMaxCount(6);
    _folder->setMaxCount(6);

    QCOMPARE(_folder->maxCount(), 6);

    QVERIFY(_folder->checkFull(2));

    QVERIFY(_folder->checkFull() == false);
    QVERIFY(_folder->isFull   () == false);

    WLibraryFolderItem item;

    item.source = "f";

    QCOMPARE(_folder->addItems(QList<WLibraryFolderItem>() << item << item), 1);

    QVERIFY(_folder->isFull());

    QCOMPARE(_folder->addItem(item), 0);

    QCOMPARE(text(), QString("abcdef"));
}

void TestLibraryFolder::insertLibrary()
{
    WPlaylist * playlist = new WPlaylist;

    playlist->applySource("f");

    playlist->setTitle("title");

    QCOMPARE(_folder->addLibraryItem(playlist), 1);

    QCOMPARE(playlist->parentFolder(), _folder);

    QCOMPARE(_folder->itemTitle(5), QString("title"));

    QCOMPARE(_folder->idAt            (5), playlist->id());
    QCOMPARE(_folder->getLibraryItemAt(5), static_cast<WLibraryItem *> (playlist));

    // NOTE: The folder follows its items.
    playlist->setTitle("a");
    playlist->setCover("b");
    playlist->setLabel("c");

    playlist->applySource("d");

    QCOMPARE(_folder->itemTitle (5), QString("a"));
    QCOMPARE(_folder->itemCover (5), QString("b"));
    QCOMPARE(_folder->itemLabel (5), QString("c"));
    QCOMPARE(_folder->itemSource(5), QString("d"));

    WLibraryFolder folder;

    QTest::ignoreMessage(QtWarningMsg, "WLibraryFolder::createFolderItem: "
                                       "Item already has a parent folder.");

    QVERIFY(folder.createFolderItem(playlist).isValid() == false);

    QTest::ignoreMessage(QtWarningMsg, "WLibraryItem::setParentFolder: "
                                       "Item already has a parent folder.");

    playlist->setParentFolder(&folder);

    QCOMPARE(playlist->parentFolder(), _folder);

    int id = playlist->id();

    WPlaylist * playlistA = new WPlaylist;
    WPlaylist * playlistB = new WPlaylist;

    playlistA->setId(id);

    QByteArray number = QByteArray::number(id);

    QTest::ignoreMessage(QtWarningMsg, "WLibraryFolder::createFolderItem: "
                                       "Id is already taken '" + number + "'.");

    QTest::ignoreMessage(QtWarningMsg, "WLocalObject::setId: Id already set '" + number + "'.");

    QCOMPARE(_folder->insertLibraryItems(0, QList<WLibraryItem *>() << playlistA << playlistB), 2);

    // FIXME: An item can't change its id, so both items have the same one.
    QEXPECT_FAIL("", "Id already taken", Continue);

    QVERIFY(_folder->idAt(0) != id);

    QCOMPARE(_folder->insertLibraryItem(0, new WPlaylist), 1);

    QCOMPARE(_folder->addLibraryItems(QList<WLibraryItem *>()), 0);

    QCOMPARE(_folder->getLibraryItemAt(2), static_cast<WLibraryItem *> (playlistB));

    delete playlistA;

    QCOMPARE(_folder->count(), 9);
}

//-------------------------------------------------------------------------------------------------

void TestLibraryFolder::move_data()
{
    QTest::addColumn<int>("from");
    QTest::addColumn<int>("to");
    QTest::addColumn<QString>("result");

    QTest::newRow("down")    << 0  << 3  << "bcade";
    QTest::newRow("up")      << 3  << 0  << "dabce";
    QTest::newRow("last")    << 0  << 5  << "bcdea";
    QTest::newRow("same")    << 2  << 2  << "abcde";
    QTest::newRow("next")    << 2  << 3  << "abcde";
    QTest::newRow("invalid") << -1 << 2  << "abcde";
    QTest::newRow("before")  << 2  << -1 << "abcde";
    QTest::newRow("too far") << 2  << 6  << "abcde";

    // FIXME: This goes past the end of the list.
    //QTest::newRow("from count") << 5 << 0 << "abcde";
}

void TestLibraryFolder::move()
{
    QFETCH(int,     from);
    QFETCH(int,     to);
    QFETCH(QString, result);

    _folder->setCurrentIndex(1);

    FolderWatcher watcher(_folder);

    QSignalSpy spy(_folder, SIGNAL(itemsMoved(const QList<int> &, int)));

    _folder->moveAt(from, to);

    QCOMPARE(text(), result);

    QCOMPARE(watcher.sources, watcher.getSources());

    QCOMPARE(spy.count(), static_cast<int> (result != "abcde"));

    // NOTE: The current item stays the same.
    QCOMPARE(_folder->itemSource(_folder->currentIndex()), QString("b"));
}

void TestLibraryFolder::moveFolder()
{
    WLibraryFolder folderA;
    WLibraryFolder folderB;

    folderA.setId(60);
    folderB.setId(61);

    folderA.setSaveEnabled(true);
    folderB.setSaveEnabled(true);

    // NOTE: This creates the folders.
    QVERIFY(folderA.save(true));
    QVERIFY(folderB.save(true));

    folderA.addNewItem(WLibraryItem::Folder, "", "folder");
    folderA.addNewItem(WLibraryItem::Playlist, "", "playlist");

    WLibraryFolder * folder = folderA.createLibraryItemAt(0)->toFolder();

    folder->addNewItem(WLibraryItem::Playlist, "", "child");

    WLibraryItem * child = folder->createLibraryItemAt(0);

    QVERIFY(child ->save(true));
    QVERIFY(folder->save(true));

    QString pathA = folderA.pathChildFolder(folderA.idAt(0));

    QVERIFY(QFile::exists(pathA));
    QVERIFY(QFile::exists(folderA.pathChildFile(folderA.idAt(0))));

    child ->tryDelete();
    folder->tryDelete();

    // NOTE: The new item can have another id.
    folderB.addNewItem(WLibraryItem::Playlist);

    folderB.moveItemFrom(&folderA, 0, 1);

    QCOMPARE(folderA.count(), 1);
    QCOMPARE(folderB.count(), 2);

    QVERIFY(QFile::exists(pathA) == false);

    folder = folderB.createLibraryItemAt(1, true)->toFolder();

    QCOMPARE(folder->title(), QString("folder"));

    QCOMPARE(folder->itemTitle(0), QString("child"));

    QVERIFY(QFile::exists(folder->pathChildFile(folder->idAt(0))));

    folder->tryDelete();

    folderA.moveItemTo(0, &folderB, -1);

    QVERIFY(folderA.isEmpty());

    QCOMPARE(folderB.itemTitle(2), QString("playlist"));

    // NOTE: We can keep the original item.
    QVERIFY(WLibraryFolder::move(&folderB, 2, &folderA, 0, false));

    QCOMPARE(folderA.count(), 1);
    QCOMPARE(folderB.count(), 3);

    QVERIFY(WLibraryFolder::move(&folderB, 3,  &folderA, 0) == false);
    QVERIFY(WLibraryFolder::move(&folderB, -1, &folderA, 0) == false);
}

//-------------------------------------------------------------------------------------------------

void TestLibraryFolder::remove()
{
    FolderWatcher watcher(_folder);

    QSignalSpy spy(_folder, SIGNAL(itemsRemoved(const QList<int> &)));

    _folder->removeAt(1);

    QCOMPARE(text(), QString("acde"));

    _folder->removeItem(_folder->idAt(0));

    QCOMPARE(text(), QString("cde"));

    _folder->removeItems(QList<int>() << 2 << 9 << 0 << -1);

    QCOMPARE(text(), QString("d"));

    QCOMPARE(spy.count(), 3);

    _folder->removeItems(QList<int>());

    QCOMPARE(spy.count(), 3);

    _folder->addNewItem(WLibraryItem::Playlist, "f");
    _folder->addNewItem(WLibraryItem::Playlist, "g");

    _folder->removeItems(1, 2);

    QCOMPARE(text(), QString("d"));

    QCOMPARE(watcher.sources, watcher.getSources());
}

void TestLibraryFolder::clear()
{
    FolderWatcher watcher(_folder);

    _folder->setCurrentIndex(1);
    _folder->setActiveIndex (2);
    _folder->setScrollValue (10);

    QSignalSpy spy(_folder, SIGNAL(itemsCleared()));

    _folder->clearItems();
    _folder->clearItems();

    QCOMPARE(spy.count(), 1);

    QVERIFY(_folder->isEmpty());

    QVERIFY(watcher.sources.isEmpty());

    QVERIFY(_folder->currentItem() == NULL);

    QCOMPARE(_folder->currentId  (), -1);
    QCOMPARE(_folder->activeId   (), -1);
    QCOMPARE(_folder->scrollValue(), 0.0);

    QCOMPARE(watcher.currentIndex, -1);
}

//-------------------------------------------------------------------------------------------------

void TestLibraryFolder::find()
{
    _folder->addNewItem(WLibraryItem::Playlist, "http://a.gg#1");

    _folder->setItemLabel(2, "label");

    int id = _folder->idAt(2);

    QCOMPARE(_folder->indexFromId(id), 2);
    QCOMPARE(_folder->indexFromId(99), -1);

    QVERIFY(_folder->contains(id));

    QVERIFY(_folder->contains(99) == false);

    QCOMPARE(_folder->idAt(6),  -1);
    QCOMPARE(_folder->idAt(-1), -1);

    QCOMPARE(_folder->indexFromLabel("label"), 2);
    QCOMPARE(_folder->indexFromLabel("none"),  -1);

    QCOMPARE(_folder->indexFromSource("c"),    2);
    QCOMPARE(_folder->indexFromSource("none"), -1);

    QCOMPARE(_folder->indexFromSource("http://a.gg#2"),       -1);
    QCOMPARE(_folder->indexFromSource("http://a.gg#2", true), 5);

    QVERIFY(_folder->containsSource("a"));

    QVERIFY(_folder->containsSource("none") == false);

    const WLibraryFolderItem * item = _folder->itemAt(2);

    QCOMPARE(_folder->indexOf(item), 2);
    QCOMPARE(_folder->indexOf(NULL), -1);

    QCOMPARE(_folder->itemFromId(id), item);

    QCOMPARE(_folder->getItemAt    (2) .source, QString("c"));
    QCOMPARE(_folder->getItemFromId(id).source, QString("c"));

    QVERIFY(_folder->getItemAt    (6) .isValid() == false);
    QVERIFY(_folder->getItemFromId(99).isValid() == false);

    QVERIFY(_folder->itemAt(6) == NULL);
}

//-------------------------------------------------------------------------------------------------

void TestLibraryFolder::itemData()
{
    FolderWatcher watcher(_folder);

    _folder->setItemTitle(1, "title");
    _folder->setItemCover(1, "cover");
    _folder->setItemLabel(1, "label");

    QCOMPARE(_folder->itemTitle(1), QString("title"));
    QCOMPARE(_folder->itemCover(1), QString("cover"));
    QCOMPARE(_folder->itemLabel(1), QString("label"));

    _folder->setItemSource(1, "");

    QCOMPARE(_folder->itemSource(1), QString());

    QVERIFY(_folder->itemIsLocal(1));

    QVERIFY(_folder->itemIsLocal(0) == false);

    QVERIFY(watcher.updated.count(1) >= 4);
}

void TestLibraryFolder::itemNone()
{
    _folder->setItemTitle (5, "title");
    _folder->setItemCover (5, "cover");
    _folder->setItemLabel (5, "label");
    _folder->setItemSource(5, "source");

    QCOMPARE(_folder->itemTitle (5), QString());
    QCOMPARE(_folder->itemCover (5), QString());
    QCOMPARE(_folder->itemLabel (5), QString());
    QCOMPARE(_folder->itemSource(5), QString());

    QCOMPARE(_folder->itemType      (5), WLibraryItem::Item);
    QCOMPARE(_folder->itemState     (5), WLocalObject::Default);
    QCOMPARE(_folder->itemStateQuery(5), WLocalObject::Loaded);

    QVERIFY(_folder->itemIsPlaylist(4));

    QVERIFY(_folder->itemIsPlaylist(5) == false);

    QVERIFY(_folder->createLibraryItemAt    (5)  == NULL);
    QVERIFY(_folder->createLibraryItemFromId(99) == NULL);

    // NOTE: This item has no id.
    QVERIFY(_folder->createLibraryItem(WLibraryFolderItem()) == NULL);

    QCOMPARE(_folder->count(), 5);
}

void TestLibraryFolder::itemType()
{
    FolderWatcher watcher(_folder);

    WLibraryItem * item = _folder->createLibraryItemAt(1);

    watcher.updated.clear();

    item->setType(WLibraryItem::PlaylistFeed);

    QCOMPARE(_folder->itemType(1), WLibraryItem::PlaylistFeed);

    // FIXME: The watchers get the type instead of the index.
    QEXPECT_FAIL("", "Type update", Continue);

    QCOMPARE(watcher.updated, QList<int>() << 1);

    item->tryDelete();
}

//-------------------------------------------------------------------------------------------------

void TestLibraryFolder::libraryItem_data()
{
    QTest::addColumn<int>("type");

    QTest::newRow("item")              << static_cast<int> (WLibraryItem::Item);
    QTest::newRow("folder")            << static_cast<int> (WLibraryItem::Folder);
    QTest::newRow("folder search")     << static_cast<int> (WLibraryItem::FolderSearch);
    QTest::newRow("folder searchable") << static_cast<int> (WLibraryItem::FolderSearchable);
    QTest::newRow("folder related")    << static_cast<int> (WLibraryItem::FolderRelated);
    QTest::newRow("playlist")          << static_cast<int> (WLibraryItem::Playlist);
    QTest::newRow("playlist feed")     << static_cast<int> (WLibraryItem::PlaylistFeed);
    QTest::newRow("playlist search")   << static_cast<int> (WLibraryItem::PlaylistSearch);
}

void TestLibraryFolder::libraryItem()
{
    QFETCH(int, type);

    WLibraryItem::Type itemType = static_cast<WLibraryItem::Type> (type);

    _folder->insertNewItem(0, itemType, "source", "title", "cover");

    WLibraryItem * item = _folder->createLibraryItemAt(0);

    QCOMPARE(item->type        (), itemType);
    QCOMPARE(item->parentFolder(), _folder);
    QCOMPARE(item->source      (), QString("source"));
    QCOMPARE(item->title       (), QString("title"));
    QCOMPARE(item->cover       (), QString("cover"));

    QCOMPARE(item->isPlaylist(), WLibraryItem::typeIsPlaylist(itemType));

    // FIXME: A simple item is not a folder.
    QEXPECT_FAIL("item", "Item is a folder", Continue);

    QCOMPARE(item->isFolder(), WLibraryItem::typeIsFolder(itemType));

    item->tryDelete();
}

void TestLibraryFolder::libraryItemSame()
{
    WLibraryItem * item = _folder->createLibraryItemAt(0);

    QCOMPARE(_folder->createLibraryItemAt(0), item);

    QCOMPARE(_folder->getLibraryItemAt(0), item);

    // NOTE: The item is deleted after the last call.
    QVERIFY(item->tryDelete() == false);

    QCOMPARE(_folder->getLibraryItemAt(0), item);

    QVERIFY(item->tryDelete());
}

//-------------------------------------------------------------------------------------------------

void TestLibraryFolder::current()
{
    FolderWatcher watcher(_folder);

    QSignalSpy spy(_folder, SIGNAL(currentIdChanged()));

    int id = _folder->idAt(1);

    _folder->loadCurrentId(id);
    _folder->loadCurrentId(id);

    QCOMPARE(spy.count(), 1);

    QCOMPARE(_folder->currentId   (), id);
    QCOMPARE(_folder->currentIndex(), 1);

    QCOMPARE(watcher.currentIndex, 1);

    QCOMPARE(_folder->currentItem(), _folder->getLibraryItemAt(1));

    QCOMPARE(_folder->currentItemPointer(), _folder->itemAt(1));

    // NOTE: An invalid index does nothing.
    _folder->setCurrentIndex(5);
    _folder->setCurrentIndex(-1);
    _folder->setCurrentId   (99);

    QCOMPARE(_folder->currentIndex(), 1);

    _folder->loadCurrentIndex(3);

    QCOMPARE(_folder->currentIndex(), 3);

    _folder->setCurrentId(-1);

    QCOMPARE(_folder->currentIndex(), -1);

    QVERIFY(_folder->currentItem       () == NULL);
    QVERIFY(_folder->currentItemPointer() == NULL);
}

void TestLibraryFolder::currentRemoved()
{
    _folder->setCurrentIndex(1);
    _folder->setActiveIndex (1);

    int id = _folder->currentId();

    _folder->removeAt(0);

    QCOMPARE(_folder->currentId   (), id);
    QCOMPARE(_folder->currentIndex(), 0);
    QCOMPARE(_folder->activeIndex (), 0);

    _folder->removeAt(0);

    QCOMPARE(_folder->currentId   (), -1);
    QCOMPARE(_folder->currentIndex(), -1);
    QCOMPARE(_folder->activeId    (), -1);
}

void TestLibraryFolder::currentLoading()
{
    _folder->setId         (62);
    _folder->setSaveEnabled(true);

    for (int i = 0; i < 3; i++)
    {
        WLibraryItem * item = _folder->createLibraryItemAt(i);

        item->toPlaylist()->addSource(QString::number(i));

        QVERIFY(item->save(true));

        QVERIFY(item->tryDelete());

        QTRY_VERIFY(_folder->getLibraryItemAt(i) == NULL);
    }

    // NOTE: The current item changes when its file is loaded.
    _folder->setCurrentIndex(0);

    QVERIFY(_folder->currentItem() == NULL);

    QTRY_COMPARE(_folder->currentIndex(), 0);

    QCOMPARE(_folder->currentItem()->toPlaylist()->trackSource(0), QString("0"));

    QPointer<WLibraryItem> item = _folder->currentItem();

    // NOTE: The last call wins.
    _folder->setCurrentIndex(1);
    _folder->setCurrentIndex(2);

    QCOMPARE(_folder->currentIndex(), 0);

    QTRY_COMPARE(_folder->currentIndex(), 2);

    // NOTE: The old item is deleted.
    QTRY_VERIFY(item == NULL);

    // NOTE: Going back to the current item stops the loading.
    _folder->setCurrentIndex(1);
    _folder->setCurrentIndex(2);

    QCOMPARE(_folder->currentIndex(), 2);

    _folder->loadCurrentIndex(1, true);

    QCOMPARE(_folder->currentIndex(), 1);

    _folder->loadCurrentIndex(0, true, true);

    QCOMPARE(_folder->currentItem()->toPlaylist()->trackSource(0), QString("0"));

    // FIXME: Going back to an item that was just left. It's about to be deleted, so we lose it.
    _folder->loadCurrentIndex(1, true, true);
    _folder->loadCurrentIndex(0, true, true);

    QCoreApplication::sendPostedEvents(NULL, QEvent::DeferredDelete);

    QEXPECT_FAIL("", "Deleted item", Continue);

    QCOMPARE(_folder->currentIndex(), 0);
}

void TestLibraryFolder::currentIds()
{
    _folder->addNewItem(WLibraryItem::Folder);

    WLibraryFolder * folder = _folder->createLibraryItemAt(5)->toFolder();

    folder->addNewItem(WLibraryItem::Playlist);
    folder->addNewItem(WLibraryItem::Playlist);

    QSignalSpy spy(_folder, SIGNAL(currentIdUpdated()));

    _folder->setCurrentIds(QList<int>() << folder->id() << folder->idAt(1));
    _folder->setCurrentIds(QList<int>());

    QCOMPARE(spy.count(), 1);

    QCOMPARE(_folder->currentIndex(), 5);
    QCOMPARE(folder ->currentIndex(), 1);

    _folder->setFutureId(_folder->idAt(2));

    QCOMPARE(_folder->currentIndex(), 2);

    folder->tryDelete();
}

//-------------------------------------------------------------------------------------------------

void TestLibraryFolder::active()
{
    _folder->addNewItem(WLibraryItem::Folder);

    WLibraryFolder * folder = _folder->createLibraryItemAt(5)->toFolder();

    folder->addNewItem(WLibraryItem::Playlist);

    QSignalSpy spy(_folder, SIGNAL(activeIdChanged()));

    // NOTE: The parent folder follows.
    folder->setActiveIndex(0);
    folder->setActiveIndex(0);

    QCOMPARE(spy.count(), 1);

    QCOMPARE(folder ->activeIndex(), 0);
    QCOMPARE(_folder->activeIndex(), 5);
    QCOMPARE(_folder->activeId   (), folder->id());

    folder->setActiveId(-1);

    QCOMPARE(folder ->activeIndex(), -1);
    QCOMPARE(_folder->activeIndex(), -1);

    folder->tryDelete();
}

void TestLibraryFolder::ids()
{
    _folder->addNewItem(WLibraryItem::Folder);

    WLibraryFolder * folder = _folder->createLibraryItemAt(5)->toFolder();

    folder->addNewItem(WLibraryItem::Playlist);

    WLibraryItem * item = folder->createLibraryItemAt(0);

    int idA = folder->id();
    int idB = item  ->id();

    QCOMPARE(item->idFull(), QList<int>() << -1 << idA << idB);

    // NOTE: The items follow their folder.
    _folder->setId(64);

    QCOMPARE(item->idFull(), QList<int>() << 64 << idA << idB);

    QCOMPARE(item->getParentPath(), wControllerPlaylist->pathStorage() + "/64/"
                                    + QString::number(idA));

    // Controller

    QCOMPARE(wControllerPlaylist->getLibraryItem(item->idFull()), item);

    QCOMPARE(wControllerPlaylist->getLibraryItem(QList<int>() << 64),
             static_cast<WLibraryItem *> (_folder));

    QVERIFY(wControllerPlaylist->getLibraryItem(QList<int>())                == NULL);
    QVERIFY(wControllerPlaylist->getLibraryItem(QList<int>() << 65 << idA)   == NULL);
    QVERIFY(wControllerPlaylist->getLibraryItem(QList<int>() << 64 << 99 << 1) == NULL);

    // NOTE: A playlist has no children.
    QVERIFY(wControllerPlaylist->getLibraryItem(item->idFull() << 1) == NULL);

    item  ->tryDelete();
    folder->tryDelete();
}

//-------------------------------------------------------------------------------------------------

void TestLibraryFolder::loadLibraryItems()
{
    _folder->addNewItem(WLibraryItem::Folder);

    WLibraryFolder * folder = _folder->createLibraryItemAt(5)->toFolder();

    folder->addNewItem(WLibraryItem::Playlist);

    int id = folder->idAt(0);

    // NOTE: This creates the items to load their files.
    _folder->loadLibraryItems(QList<int>());
    _folder->loadLibraryItems(QList<int>() << -1);
    _folder->loadLibraryItems(QList<int>() << 99);
    _folder->loadLibraryItems(QList<int>() << 99 << 1);
    _folder->loadLibraryItems(QList<int>() << _folder->idAt(0));
    _folder->loadLibraryItems(QList<int>() << folder->id() << id);

    QVERIFY(_folder->getLibraryItemAt(0));
    QVERIFY(folder ->getLibraryItemAt(0));

    QVERIFY(_folder->getLibraryItemAt(1) == NULL);

    folder->tryDelete();
}

void TestLibraryFolder::loadLibraryLoading()
{
    _folder->setId         (66);
    _folder->setSaveEnabled(true);

    _folder->insertNewItem(0, WLibraryItem::Folder);

    WLibraryFolder * folder = _folder->createLibraryItemAt(0)->toFolder();

    folder->addNewItem(WLibraryItem::Playlist);

    WLibraryItem * item = folder->createLibraryItemAt(0);

    QList<int> ids = item->idFull();

    ids.removeFirst();

    QVERIFY(item   ->save(true));
    QVERIFY(folder ->save(true));
    QVERIFY(_folder->save(true));

    item  ->tryDelete();
    folder->tryDelete();

    WLibraryFolder library;

    library.setId(66);

    QVERIFY(library.load());

    // NOTE: The items get loaded after the folder.
    library.loadLibraryItems(ids);

    bool loaded = false;

    connect(&library, &WLocalObject::loaded, this, [&library, &loaded]()
    {
        loaded = library.getLibraryItemAt(0);
    });

    QTRY_VERIFY(library.isLoaded());

    QVERIFY(loaded);

    QTRY_VERIFY(library.getLibraryItemAt(0) == NULL);

    folder = library.createLibraryItemAt(0)->toFolder();

    QVERIFY(folder->isLoading());

    library.loadLibraryItems(ids);

    connect(folder, &WLocalObject::loaded, this, [folder, &loaded]()
    {
        loaded = folder->getLibraryItemAt(0);
    });

    QTRY_VERIFY(folder->isLoaded());

    // FIXME: The items of a sub folder are never loaded when it's still loading.
    QEXPECT_FAIL("", "Sub folder", Continue);

    QVERIFY(loaded);

    folder->tryDelete();
}

//-------------------------------------------------------------------------------------------------

void TestLibraryFolder::toVbml()
{
    QString text = WControllerPlaylist::vbml();

    WLibraryFolder folder;

    QCOMPARE(folder.toVbml(), text + "type: folder\n");

    folder.setTitle("title");
    folder.setCover("cover");

    folder.addNewItem(WLibraryItem::Playlist, "http://a.gg", "a");
    folder.addNewItem(WLibraryItem::Folder,   "http://b.gg", "b", "cover");

    text.append("type: folder\n\ntitle: title\n\ncover: cover\n\n");

    QCOMPARE(folder.toVbml(), text + "items: |\n"
                                     "    http://a.gg\n"
                                     "    http://b.gg\n");

    QCOMPARE(folder.toVbml(1, 1), text + "items: |\n"
                                         "    http://a.gg\n");

    QString full = text + "items:\n"
                          "    playlist:\n"
                          "        source: http://a.gg\n"
                          "        title: a\n"
                          "\n"
                          "    folder:\n"
                          "        source: http://b.gg\n"
                          "        title: b\n"
                          "        cover: cover\n";

    QCOMPARE(folder.toVbml(2).simplified(), full.simplified());

    // NOTE: We never share the path of a file.
    folder.addNewItem(WLibraryItem::Playlist, "file:///c.mp4", "c");

    QVERIFY(folder.toVbml( ).contains("title: c\n"));
    QVERIFY(folder.toVbml(2).contains("title: c\n"));

    QVERIFY(folder.toVbml( ).contains("file:") == false);
    QVERIFY(folder.toVbml(2).contains("file:") == false);

    QVERIFY(folder.toVbml().contains("title: a\n") == false);

    // NOTE: With a source we don't need the items.
    folder.applySource("http://d.gg");

    QVERIFY(folder.toVbml().contains("origin: http://d.gg\n"));

    QVERIFY(folder.toVbml().contains("items") == false);
}

//-------------------------------------------------------------------------------------------------

void TestLibraryFolder::save()
{
    _folder->setId         (67);
    _folder->setSaveEnabled(true);

    _folder->applySource("http://a.gg?b&c");

    _folder->setTitle(QString::fromUtf8("<é>"));
    _folder->setCover("cover");
    _folder->setLabel("label");

    _folder->setItemTitle(1, "title");
    _folder->setItemCover(1, "cover");
    _folder->setItemLabel(1, "label");

    _folder->setCurrentIndex(1);
    _folder->setScrollValue (10.5);

    QVERIFY(_folder->save(true));

    QCOMPARE(_folder->getFilePath(), wControllerPlaylist->pathStorage() + "/67.xml");

    WLibraryFolder folder;

    folder.setId(67);

    // NOTE: The new items replace the old ones.
    folder.addNewItem(WLibraryItem::Playlist, "z");

    QVERIFY(folder.load(true));

    QVERIFY(folder.isLoaded());

    QCOMPARE(folder.source      (), QString("http://a.gg?b&c"));
    QCOMPARE(folder.title       (), QString::fromUtf8("<é>"));
    QCOMPARE(folder.cover       (), QString("cover"));
    QCOMPARE(folder.label       (), QString("label"));
    QCOMPARE(folder.scrollValue (), 10.5);
    QCOMPARE(folder.currentIndex(), 1);

    QCOMPARE(folder.count(), 5);

    for (int i = 0; i < 5; i++)
    {
        const WLibraryFolderItem * itemA = _folder->itemAt(i);
        const WLibraryFolderItem * itemB = folder  .itemAt(i);

        QCOMPARE(itemA->id,         itemB->id);
        QCOMPARE(itemA->type,       itemB->type);
        QCOMPARE(itemA->stateQuery, itemB->stateQuery);
        QCOMPARE(itemA->source,     itemB->source);
        QCOMPARE(itemA->title,      itemB->title);
        QCOMPARE(itemA->cover,      itemB->cover);
        QCOMPARE(itemA->label,      itemB->label);
    }

    // NOTE: The files are deleted with the items.
    QString path = _folder->pathChildFile(_folder->idAt(0));

    WLibraryItem * item = _folder->createLibraryItemAt(0);

    QVERIFY(item->save(true));

    QVERIFY(QFile::exists(path));

    item->tryDelete();

    _folder->removeAt(0);

    QTRY_VERIFY(QFile::exists(path) == false);
}

void TestLibraryFolder::saveCache()
{
    _folder->setId         (68);
    _folder->setSaveEnabled(true);

    _folder->insertNewItem(0, WLibraryItem::Folder, "", "title");

    WLibraryFolder * folder = _folder->createLibraryItemAt(0)->toFolder();

    folder->setCover("cover");

    folder->addNewItem(WLibraryItem::Playlist, "a");

    QVERIFY(folder->save(true));

    QVERIFY(folder->tryDelete());

    // NOTE: The parent folder already has the title and the cover.
    folder = _folder->createLibraryItemAt(0, true)->toFolder();

    QCOMPARE(folder->title     (),  QString("title"));
    QCOMPARE(folder->cover     (),  QString("cover"));
    QCOMPARE(folder->itemSource(0), QString("a"));

    folder->tryDelete();
}

void TestLibraryFolder::saveInvalid()
{
    QString path = wControllerPlaylist->pathStorage() + "/69.xml";

    WControllerFile::createFolder(wControllerPlaylist->pathStorage());

    WControllerFile::writeFile(path, "<Test><folder><type>1</type></folder></Test>");

    _folder->setId(69);

    QTest::ignoreMessage(QtWarningMsg,
                         qPrintable("WLibraryFolderRead::run: Invalid file " + path + '.'));

    QVERIFY(_folder->load(true));

    QVERIFY(_folder->isDefault());

    WLibraryFolder folder;

    folder.setId(70);

    QVERIFY(folder.load(true) == false);
}

//-------------------------------------------------------------------------------------------------

void TestLibraryFolder::related()
{
    WLibraryFolderRelated folder;

    QSignalSpy spy(&folder, SIGNAL(playlistChanged()));

    QCOMPARE(folder.maxCount(), 16);

    // NOTE: Without a source there is nothing to load.
    folder.loadTracks(WTrack());

    QVERIFY(folder.isEmpty());

    QVERIFY(folder.hasPreviousPlaylist() == false);
    QVERIFY(folder.hasNextPlaylist    () == false);

    for (int i = 0; i < 20; i++)
    {
        WTrack track("file:///none/" + QString::number(i) + ".mp4");

        track.setTitle(QString::number(i));

        folder.loadTracks(track);

        folder.currentItem()->abortQuery();
    }

    QCOMPARE(folder.count       (), 16);
    QCOMPARE(folder.currentIndex(), 15);

    QCOMPARE(folder.itemTitle(0),  QString("4"));
    QCOMPARE(folder.itemTitle(15), QString("19"));

    QVERIFY(folder.hasPreviousPlaylist());

    QVERIFY(folder.hasNextPlaylist() == false);

    spy.clear();

    folder.setPreviousPlaylist();
    folder.setPreviousPlaylist();

    QCOMPARE(folder.currentIndex(), 13);

    folder.setNextPlaylist();

    QCOMPARE(folder.currentIndex(), 14);

    QVERIFY(spy.count() >= 3);

    // NOTE: The next playlists are removed.
    folder.loadTracks(WTrack("file:///none/a.mp4"));

    folder.currentItem()->abortQuery();

    QCOMPARE(folder.count       (), 16);
    QCOMPARE(folder.currentIndex(), 15);

    folder.setNextPlaylist();

    QCOMPARE(folder.currentIndex(), 15);
}

void TestLibraryFolder::relatedData()
{
    WLibraryFolderRelated folder;

    WTrack track("file:///none/a.mp4");

    track.setType    (WTrack::Live);
    track.setState   (WTrack::Loading);
    track.setTitle   ("title");
    track.setCover   ("cover");
    track.setAuthor  ("author");
    track.setFeed    ("feed");
    track.setDuration(1000);
    track.setDate    (QDateTime(QDate(2026, 1, 2), QTime(3, 4, 5)));

    folder.loadTracks(track.toMap());

    WPlaylist * playlist = folder.currentItem()->toPlaylist();

    playlist->abortQuery();

    // NOTE: The loading state is not kept.
    track.setState(WTrack::Default);

    QCOMPARE(playlist->trackPointerAt(0)->toVbml(), track.toVbml());

    QVERIFY(playlist->trackIsDefault(0));

    QCOMPARE(playlist->title(), QString("title"));
    QCOMPARE(playlist->cover(), QString("cover"));

    // NOTE: Loading the source of the current playlist adds the track again.
    QString source = playlist->source();

    playlist->clearTracks();

    folder.loadTracks(WTrack(source));

    playlist->abortQuery();

    QCOMPARE(folder.count(), 1);

    QVERIFY(playlist->containsSource(source));
}

//-------------------------------------------------------------------------------------------------

void TestLibraryFolder::watcher()
{
    WLibraryFolder * folder = new WLibraryFolder;

    FolderWatcher watcher(folder);

    folder->addNewItem(WLibraryItem::Playlist, "a");
    folder->addNewItem(WLibraryItem::Playlist, "b");

    QCOMPARE(watcher.sources, QStringList() << "a" << "b");

    // NOTE: The default watcher does nothing.
    WLibraryFolderWatcher empty;

    folder->registerWatcher(&empty);

    folder->insertNewItem(0, WLibraryItem::Playlist, "c");

    folder->setItemTitle(0, "title");

    folder->moveItem  (folder->idAt(0), 3);
    folder->removeItem(folder->idAt(0));

    folder->setCurrentIndex(0);

    folder->clearItems();

    QVERIFY(watcher.sources.isEmpty());

    delete folder;

    QVERIFY(watcher.folder == NULL);
}

W_TEST(TestLibraryFolder)

#include "TestLibraryFolder.moc"
