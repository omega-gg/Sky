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
#include <WLibraryFolder>
#include <WModelLibraryFolder>

// Test includes
#include <Test.h>
#include "TestModel.h"

//-------------------------------------------------------------------------------------------------
// TestModelLibraryFolder
//-------------------------------------------------------------------------------------------------

class TestModelLibraryFolder : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void init   ();
    void cleanup();

    void create();
    void data  ();
    void insert();

    void move_data();
    void move     ();

    void remove   ();
    void update   ();
    void current  ();
    void destroyed();

    // WModelLibraryFolderFiltered

    void filteredCreate();
    void filteredFilter();
    void filteredLocal ();
    void filteredIndex ();
    void filteredUpdate();

private: // Functions
    void add(WLibraryItem::Type type, const QString & title, const QString & source = QString());

    QString text() const;

    QString textFiltered() const;

private: // Variables
    WLibraryFolder * _folder;

    WModelLibraryFolder * _model;

    WModelLibraryFolderFiltered * _filtered;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

void TestModelLibraryFolder::add(WLibraryItem::Type type, const QString & title,
                                 const QString    & source)
{
    WLibraryFolderItem item(type);

    item.title  = title;
    item.source = source;

    _folder->addItem(item);
}

QString TestModelLibraryFolder::text() const
{
    return modelText(*_model, WModelLibraryFolder::RoleTitle);
}

QString TestModelLibraryFolder::textFiltered() const
{
    return modelText(*_filtered, WModelLibraryFolder::RoleTitle);
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestModelLibraryFolder::initTestCase()
{
    if (WControllerPlaylist::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER(WControllerPlaylist);
    }
}

void TestModelLibraryFolder::init()
{
    _folder = new WLibraryFolder;

    add(WLibraryItem::Playlist, "a");
    add(WLibraryItem::Folder,   "b");
    add(WLibraryItem::Playlist, "c", "http://omega.invalid");
    add(WLibraryItem::Playlist, "d");

    _model = new WModelLibraryFolder;

    new QAbstractItemModelTester(_model, _model);

    _filtered = new WModelLibraryFolderFiltered;

    new QAbstractItemModelTester(_filtered, _filtered);
}

void TestModelLibraryFolder::cleanup()
{
    delete _filtered;

    // NOTE: The model leaves the folder.
    delete _model;

    if (_folder) add(WLibraryItem::Playlist, "last");

    delete _folder;
}

//-------------------------------------------------------------------------------------------------

void TestModelLibraryFolder::create()
{
    QVERIFY(_model->folder() == NULL);

    QCOMPARE(_model->rowCount(), 0);

    QVERIFY(_model->data(QModelIndex(), WModelLibraryFolder::RoleId).isValid() == false);

    QHash<int, QByteArray> roles = _model->roleNames();

    QCOMPARE(roles.count(), 9);

    QCOMPARE(roles.value(WModelLibraryFolder::RoleId),         QByteArray("id"));
    QCOMPARE(roles.value(WModelLibraryFolder::RoleType),       QByteArray("type"));
    QCOMPARE(roles.value(WModelLibraryFolder::RoleState),      QByteArray("loadState"));
    QCOMPARE(roles.value(WModelLibraryFolder::RoleStateQuery), QByteArray("loadStateQuery"));
    QCOMPARE(roles.value(WModelLibraryFolder::RoleSource),     QByteArray("source"));
    QCOMPARE(roles.value(WModelLibraryFolder::RoleTitle),      QByteArray("title"));
    QCOMPARE(roles.value(WModelLibraryFolder::RoleCover),      QByteArray("cover"));
    QCOMPARE(roles.value(WModelLibraryFolder::RoleLabel),      QByteArray("label"));
    QCOMPARE(roles.value(WModelLibraryFolder::RoleCurrent),    QByteArray("current"));

    QSignalSpy spy(_model, SIGNAL(folderChanged()));

    for (int i = 0; i < 2; i++) _model->setFolder(_folder);

    QVERIFY(_model->folder() == _folder);

    QCOMPARE(spy.count(), 1);

    QCOMPARE(text(), QString("a b c d"));

    WLibraryFolder folder;

    _model->setFolder(&folder);

    QCOMPARE(_model->rowCount(), 0);

    // NOTE: The model leaves the previous folder.
    _folder->clearItems();

    folder.addNewItem(WLibraryItem::Playlist);

    QCOMPARE(_model->rowCount(), 1);

    _model->setFolder(NULL);

    QCOMPARE(_model->rowCount(), 0);
}

void TestModelLibraryFolder::data()
{
    WLibraryFolderItem item(WLibraryItem::PlaylistFeed, WLocalObject::Loading);

    item.source = "source";
    item.title  = "title";
    item.cover  = "cover";
    item.label  = "label";

    _folder->addItem(item);

    _model->setFolder(_folder);

    QModelIndex index = _model->index(4);

    QCOMPARE(_model->data(index, WModelLibraryFolder::RoleId).toInt(), _folder->idAt(4));

    QCOMPARE(_model->data(index, WModelLibraryFolder::RoleType).toInt(),
             int (WLibraryItem::PlaylistFeed));

    QCOMPARE(_model->data(index, WModelLibraryFolder::RoleState).toInt(),
             int (WLocalObject::Default));

    QCOMPARE(_model->data(index, WModelLibraryFolder::RoleStateQuery).toInt(),
             int (WLocalObject::Loading));

    QCOMPARE(_model->data(index, WModelLibraryFolder::RoleSource).toString(), QString("source"));
    QCOMPARE(_model->data(index, WModelLibraryFolder::RoleTitle) .toString(), QString("title"));
    QCOMPARE(_model->data(index, WModelLibraryFolder::RoleCover) .toString(), QString("cover"));
    QCOMPARE(_model->data(index, WModelLibraryFolder::RoleLabel) .toString(), QString("label"));

    QVERIFY(_model->data(index, WModelLibraryFolder::RoleCurrent) == false);

    QVERIFY(_model->data(index,         Qt::DisplayRole)            .isValid() == false);
    QVERIFY(_model->data(QModelIndex(), WModelLibraryFolder::RoleId).isValid() == false);
}

//-------------------------------------------------------------------------------------------------

void TestModelLibraryFolder::insert()
{
    _model->setFolder(_folder);

    WLibraryFolderItem item(WLibraryItem::Playlist);

    item.title = "e";

    _folder->insertItems(1, QList<WLibraryFolderItem>() << item << item);

    QCOMPARE(text(), QString("a e e b c d"));

    _folder->addItem(item);

    QCOMPARE(text(), QString("a e e b c d e"));
}

void TestModelLibraryFolder::move_data()
{
    QTest::addColumn<int>("from");
    QTest::addColumn<int>("to");
    QTest::addColumn<QString>("result");

    QTest::newRow("down")  << 0 << 3 << "b c a d";
    QTest::newRow("up")    << 3 << 1 << "a d b c";
    QTest::newRow("first") << 3 << 0 << "d a b c";
    QTest::newRow("last")  << 0 << 4 << "b c d a";
    QTest::newRow("same")  << 2 << 2 << "a b c d";
}

void TestModelLibraryFolder::move()
{
    QFETCH(int,     from);
    QFETCH(int,     to);
    QFETCH(QString, result);

    _model->setFolder(_folder);

    _folder->moveAt(from, to);

    QCOMPARE(text(), result);
}

void TestModelLibraryFolder::remove()
{
    _model->setFolder(_folder);

    _folder->removeAt(1);

    QCOMPARE(text(), QString("a c d"));

    // NOTE: These items are not next to each other.
    _folder->removeItems(QList<int>() << 0 << 2);

    QCOMPARE(text(), QString("c"));

    _folder->clearItems();

    QCOMPARE(_model->rowCount(), 0);
}

void TestModelLibraryFolder::update()
{
    _model->setFolder(_folder);

    QSignalSpy spy(_model, &QAbstractItemModel::dataChanged);

    _folder->setItemTitle(1, "title");

    QCOMPARE(text(), QString("a title c d"));

    QCOMPARE(modelChanges(&spy), QString("1-1"));
}

void TestModelLibraryFolder::current()
{
    _model->setFolder(_folder);

    QSignalSpy spy(_model, &QAbstractItemModel::dataChanged);

    _folder->setCurrentIndex(1);

    QCOMPARE(modelText(*_model, WModelLibraryFolder::RoleCurrent),
             QString("false true false false"));

    QVERIFY(modelChanges(&spy).contains("1-1"));

    _folder->setCurrentIndex(3);

    QCOMPARE(modelText(*_model, WModelLibraryFolder::RoleCurrent),
             QString("false false false true"));

    QString changes = modelChanges(&spy);

    QVERIFY(changes.contains("1-1"));
    QVERIFY(changes.contains("3-3"));
}

void TestModelLibraryFolder::destroyed()
{
    _model->setFolder(_folder);

    _filtered->setModel(_model);

    delete _folder;

    _folder = NULL;

    QVERIFY(_model->folder() == NULL);

    QCOMPARE(_model   ->rowCount(), 0);
    QCOMPARE(_filtered->rowCount(), 0);
}

//-------------------------------------------------------------------------------------------------
// WModelLibraryFolderFiltered
//-------------------------------------------------------------------------------------------------

void TestModelLibraryFolder::filteredCreate()
{
    QVERIFY(_filtered->model () == NULL);
    QVERIFY(_filtered->folder() == NULL);

    QVERIFY(_filtered->local() == false);

    QVERIFY(_filtered->filter() == WLibraryItem::Item);

    // NOTE: Everything works without a folder.
    _filtered->setFolder(_folder);

    QCOMPARE(_filtered->idAt       (0), -1);
    QCOMPARE(_filtered->indexAt    (0), -1);
    QCOMPARE(_filtered->indexFromId(1), -1);

    QSignalSpy spyModel (_filtered, SIGNAL(modelChanged ()));
    QSignalSpy spyFolder(_filtered, SIGNAL(folderChanged()));

    for (int i = 0; i < 2; i++) _filtered->setModel(_model);

    QVERIFY(_filtered->model() == _model);

    _filtered->setFolder(_folder);

    QVERIFY(_filtered->folder() == _folder);

    QCOMPARE(spyModel .count(), 1);
    QCOMPARE(spyFolder.count(), 1);

    QCOMPARE(textFiltered(), QString("a b c d"));

    // NOTE: The filter leaves the previous model.
    WModelLibraryFolder model;

    model.setFolder(_folder);

    _filtered->setModel(&model);

    _model->setFolder(NULL);

    QCOMPARE(textFiltered(), QString("a b c d"));

    QCOMPARE(spyFolder.count(), 1);

    _filtered->setModel(_model);
}

void TestModelLibraryFolder::filteredFilter()
{
    _filtered->setModel(_model);

    _model->setFolder(_folder);

    QCOMPARE(textFiltered(), QString("a b c d"));

    QSignalSpy spy(_filtered, SIGNAL(filterChanged()));

    for (int i = 0; i < 2; i++) _filtered->setFilter(WLibraryItem::Playlist);

    QCOMPARE(textFiltered(), QString("a c d"));

    QCOMPARE(spy.count(), 1);

    _filtered->qmlSetFilter(WLibraryItem::Folder);

    QCOMPARE(_filtered->qmlFilter(), int (WLibraryItem::Folder));

    QCOMPARE(textFiltered(), QString("b"));

    _filtered->resetFilter();

    QCOMPARE(textFiltered(), QString("a b c d"));

    QCOMPARE(spy.count(), 3);
}

void TestModelLibraryFolder::filteredLocal()
{
    _filtered->setModel(_model);

    _model->setFolder(_folder);

    QSignalSpy spy(_filtered, SIGNAL(localChanged()));

    for (int i = 0; i < 2; i++) _filtered->setLocal(true);

    QVERIFY(_filtered->local());

    QCOMPARE(textFiltered(), QString("a b d"));

    QCOMPARE(spy.count(), 1);

    _filtered->setFilter(WLibraryItem::Playlist);

    QCOMPARE(textFiltered(), QString("a d"));

    _filtered->setLocal(false);

    QCOMPARE(textFiltered(), QString("a c d"));
}

void TestModelLibraryFolder::filteredIndex()
{
    _filtered->setModel(_model);

    _model->setFolder(_folder);

    _filtered->setFilter(WLibraryItem::Playlist);

    // NOTE: The folder is 'a b c d' and the model is 'a c d'.
    int id = _folder->idAt(2);

    QCOMPARE(_filtered->idAt       (1),  id);
    QCOMPARE(_filtered->indexAt    (1),  2);
    QCOMPARE(_filtered->indexFromId(id), 1);

    QCOMPARE(_filtered->indexFromId(_folder->idAt(1)), -1);

    QCOMPARE(_filtered->indexFromRole(WModelLibraryFolder::RoleTitle, "d"), 2);
    QCOMPARE(_filtered->indexFromRole(WModelLibraryFolder::RoleTitle, "b"), -1);

    QCOMPARE(_filtered->idAt   (3), -1);
    QCOMPARE(_filtered->indexAt(3), -1);
}

void TestModelLibraryFolder::filteredUpdate()
{
    _filtered->setModel(_model);

    _model->setFolder(_folder);

    _filtered->setFilter(WLibraryItem::Playlist);

    add(WLibraryItem::Folder,   "e");
    add(WLibraryItem::Playlist, "f");

    QCOMPARE(textFiltered(), QString("a c d f"));

    _folder->moveAt(0, 6);

    QCOMPARE(textFiltered(), QString("c d f a"));

    _folder->removeAt(1);

    QCOMPARE(textFiltered(), QString("d f a"));

    _folder->clearItems();

    QCOMPARE(_filtered->rowCount(), 0);
}

W_TEST(TestModelLibraryFolder)

#include "TestModelLibraryFolder.moc"
