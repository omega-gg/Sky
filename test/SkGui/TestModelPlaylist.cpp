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
#include <WModelPlaylist>
#include <WPlaylist>

// Test includes
#include <Test.h>
#include "TestModel.h"

//-------------------------------------------------------------------------------------------------
// TestModelPlaylist
//-------------------------------------------------------------------------------------------------

class TestModelPlaylist : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void init   ();
    void cleanup();

    void create();
    void data  ();
    void index ();

    void insert();

    void move_data();
    void move     ();

    void remove   ();
    void update   ();
    void select   ();
    void current  ();
    void destroyed();

    // WModelPlaylistFiltered

    void filteredCreate();
    void filteredSort  ();
    void filteredIndex ();
    void filteredSelect();
    void filteredUpdate();

private: // Functions
    QString text() const;

    QString textFiltered() const;

private: // Variables
    WPlaylist * _playlist;

    WModelPlaylist * _model;

    WModelPlaylistFiltered * _filtered;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

QString TestModelPlaylist::text() const
{
    return modelText(*_model, WModelPlaylist::RoleSource);
}

QString TestModelPlaylist::textFiltered() const
{
    return modelText(*_filtered, WModelPlaylist::RoleSource);
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestModelPlaylist::initTestCase()
{
    if (WControllerPlaylist::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER(WControllerPlaylist);
    }
}

void TestModelPlaylist::init()
{
    _playlist = new WPlaylist;

    // NOTE: The dates are not in the same order as the tracks.
    QString titles = "badc";

    for (int i = 0; i < titles.length(); i++)
    {
        WTrack track(titles.at(i));

        track.setTitle(titles.at(i).toUpper());

        track.setDate(QDateTime(QDate(2020, 1, 1 + titles.at(i).unicode() - 'a'), QTime(0, 0)));

        _playlist->addTrack(track);
    }

    _model = new WModelPlaylist;

    new QAbstractItemModelTester(_model, _model);

    _filtered = new WModelPlaylistFiltered;

    new QAbstractItemModelTester(_filtered, _filtered);
}

void TestModelPlaylist::cleanup()
{
    delete _filtered;

    // NOTE: The model leaves the playlist.
    delete _model;

    if (_playlist) _playlist->addSource("last");

    delete _playlist;
}

//-------------------------------------------------------------------------------------------------

void TestModelPlaylist::create()
{
    QVERIFY(_model->playlist() == NULL);

    QCOMPARE(_model->rowCount(), 0);

    QVERIFY(_model->data(QModelIndex(), WModelPlaylist::RoleId).isValid() == false);

    // NOTE: Everything works without a playlist.
    _model->selectTrack   (0);
    _model->selectTracks  (0, 1);
    _model->unselectTrack (0);
    _model->unselectTracks();

    _model->setSelectedTracks(QList<int>() << 0);

    QVERIFY(_model->selectedTracks().isEmpty());

    QVERIFY(_model->selectedAligned() == false);

    QCOMPARE(_model->idAt           (0), -1);
    QCOMPARE(_model->indexFromId    (1), -1);
    QCOMPARE(_model->closestSelected(0), -1);

    QHash<int, QByteArray> roles = _model->roleNames();

    QCOMPARE(roles.count(), 9);

    QCOMPARE(roles.value(WModelPlaylist::RoleId),       QByteArray("id"));
    QCOMPARE(roles.value(WModelPlaylist::RoleType),     QByteArray("type"));
    QCOMPARE(roles.value(WModelPlaylist::RoleState),    QByteArray("loadState"));
    QCOMPARE(roles.value(WModelPlaylist::RoleSource),   QByteArray("source"));
    QCOMPARE(roles.value(WModelPlaylist::RoleTitle),    QByteArray("title"));
    QCOMPARE(roles.value(WModelPlaylist::RoleCover),    QByteArray("cover"));
    QCOMPARE(roles.value(WModelPlaylist::RoleDate),     QByteArray("date"));
    QCOMPARE(roles.value(WModelPlaylist::RoleSelected), QByteArray("selected"));
    QCOMPARE(roles.value(WModelPlaylist::RoleCurrent),  QByteArray("current"));

    QSignalSpy spy(_model, SIGNAL(playlistChanged()));

    for (int i = 0; i < 2; i++) _model->setPlaylist(_playlist);

    QVERIFY(_model->playlist() == _playlist);

    QCOMPARE(spy.count(), 1);

    QCOMPARE(text(), QString("b a d c"));

    WPlaylist playlist;

    playlist.addSource("x");

    _model->setPlaylist(&playlist);

    QCOMPARE(text(), QString("x"));

    // NOTE: The model leaves the previous playlist.
    _playlist->clearTracks();

    QCOMPARE(text(), QString("x"));

    _model->setPlaylist(NULL);

    QCOMPARE(_model->rowCount(), 0);
}

void TestModelPlaylist::data()
{
    WTrack track("e");

    track.setType (WTrack::Channel);
    track.setTitle("title");
    track.setCover("cover");

    QDateTime date(QDate(2020, 2, 3), QTime(4, 5));

    track.setDate(date);

    _playlist->addTrack(track);

    _model->setPlaylist(_playlist);

    QModelIndex index = _model->index(4);

    QCOMPARE(_model->data(index, WModelPlaylist::RoleId)  .toInt(), _playlist->idAt(4));
    QCOMPARE(_model->data(index, WModelPlaylist::RoleType).toInt(), int (WTrack::Channel));

    QCOMPARE(_model->data(index, WModelPlaylist::RoleState).toInt(), int (WTrack::Loaded));

    QCOMPARE(_model->data(index, WModelPlaylist::RoleSource).toString(), QString("e"));
    QCOMPARE(_model->data(index, WModelPlaylist::RoleTitle) .toString(), QString("title"));
    QCOMPARE(_model->data(index, WModelPlaylist::RoleCover) .toString(), QString("cover"));

    QCOMPARE(_model->data(index, WModelPlaylist::RoleDate).toDateTime(), date);

    QVERIFY(_model->data(index, WModelPlaylist::RoleSelected) == false);
    QVERIFY(_model->data(index, WModelPlaylist::RoleCurrent)  == false);

    QVERIFY(_model->data(index,         Qt::DisplayRole)       .isValid() == false);
    QVERIFY(_model->data(QModelIndex(), WModelPlaylist::RoleId).isValid() == false);
}

void TestModelPlaylist::index()
{
    _model->setPlaylist(_playlist);

    int id = _playlist->idAt(2);

    QCOMPARE(_model->idAt       (2),  id);
    QCOMPARE(_model->indexFromId(id), 2);

    QCOMPARE(_model->idAt       (4),   -1);
    QCOMPARE(_model->indexFromId(100), -1);

    QCOMPARE(_model->indexAt       (2), 2);
    QCOMPARE(_model->indexFromIndex(2), 2);

    QCOMPARE(_model->indexFromRole(WModelPlaylist::RoleTitle, "D"), 2);
    QCOMPARE(_model->indexFromRole(WModelPlaylist::RoleTitle, "E"), -1);
}

//-------------------------------------------------------------------------------------------------

void TestModelPlaylist::insert()
{
    _model->setPlaylist(_playlist);

    _playlist->insertSources(1, "e\nf");

    QCOMPARE(text(), QString("b e f a d c"));

    _playlist->addSource("g");

    QCOMPARE(text(), QString("b e f a d c g"));
}

void TestModelPlaylist::move_data()
{
    QTest::addColumn<int>("from");
    QTest::addColumn<int>("to");
    QTest::addColumn<QString>("result");

    QTest::newRow("down")  << 0 << 3 << "a d b c";
    QTest::newRow("up")    << 3 << 1 << "b c a d";
    QTest::newRow("first") << 3 << 0 << "c b a d";
    QTest::newRow("last")  << 0 << 4 << "a d c b";
    QTest::newRow("same")  << 2 << 2 << "b a d c";
    QTest::newRow("next")  << 2 << 3 << "b a d c";
}

void TestModelPlaylist::move()
{
    QFETCH(int,     from);
    QFETCH(int,     to);
    QFETCH(QString, result);

    _model->setPlaylist(_playlist);

    _playlist->moveTrack(from, to);

    QCOMPARE(text(), result);
}

void TestModelPlaylist::remove()
{
    _model->setPlaylist(_playlist);

    _playlist->addSources("e\nf\ng");

    _playlist->removeTrack(1);

    QCOMPARE(text(), QString("b d c e f g"));

    // NOTE: These tracks are not next to each other.
    _playlist->removeTracks(QList<int>() << 0 << 2 << 3);

    QCOMPARE(text(), QString("d f g"));

    _playlist->clearTracks();

    QCOMPARE(_model->rowCount(), 0);
}

void TestModelPlaylist::update()
{
    _model->setPlaylist(_playlist);

    QSignalSpy spy(_model, &QAbstractItemModel::dataChanged);

    _playlist->setTrackTitle(1, "title");

    QCOMPARE(modelText(*_model, WModelPlaylist::RoleTitle), QString("B title D C"));

    QCOMPARE(modelChanges(&spy), QString("1-1"));
}

void TestModelPlaylist::select()
{
    _model->setPlaylist(_playlist);

    QSignalSpy spy        (_model, &QAbstractItemModel::dataChanged);
    QSignalSpy spySelected(_model, SIGNAL(selectedTracksChanged()));

    _model->selectTrack(1);

    QCOMPARE(modelText(*_model, WModelPlaylist::RoleSelected), QString("false true false false"));

    QCOMPARE(modelChanges(&spy), QString("1-1"));

    QCOMPARE(spySelected.count(), 1);

    _model->selectTracks(2, 3);

    QCOMPARE(modelChanges(&spy), QString("2-3"));

    QCOMPARE(_model->selectedTracks(), QList<int>() << 1 << 2 << 3);

    QVERIFY(_model->selectedAligned());

    _model->unselectTrack(2);

    QCOMPARE(_model->selectedTracks(), QList<int>() << 1 << 3);

    QVERIFY(_model->selectedAligned() == false);

    QCOMPARE(_model->closestSelected(0), 1);

    _model->unselectTracks();

    QVERIFY(_model->selectedTracks().isEmpty());

    _model->setSelectedTracks(QList<int>() << 0);

    QCOMPARE(_model->selectedTracks(), QList<int>() << 0);
}

void TestModelPlaylist::current()
{
    _model->setPlaylist(_playlist);

    QSignalSpy spy(_model, &QAbstractItemModel::dataChanged);

    _playlist->setCurrentIndex(1);

    QCOMPARE(modelText(*_model, WModelPlaylist::RoleCurrent), QString("false true false false"));

    QCOMPARE(modelChanges(&spy), QString("1-1"));

    _playlist->setCurrentIndex(3);

    QCOMPARE(modelText(*_model, WModelPlaylist::RoleCurrent), QString("false false false true"));

    QCOMPARE(modelChanges(&spy), QString("1-1 3-3"));

    _playlist->removeTrack(3);

    QCOMPARE(modelText(*_model, WModelPlaylist::RoleCurrent), QString("false false false"));
}

void TestModelPlaylist::destroyed()
{
    _model->setPlaylist(_playlist);

    _filtered->setModel(_model);

    delete _playlist;

    _playlist = NULL;

    QVERIFY(_model->playlist() == NULL);

    QCOMPARE(_model   ->rowCount(), 0);
    QCOMPARE(_filtered->rowCount(), 0);
}

//-------------------------------------------------------------------------------------------------
// WModelPlaylistFiltered
//-------------------------------------------------------------------------------------------------

void TestModelPlaylist::filteredCreate()
{
    QVERIFY(_filtered->model   () == NULL);
    QVERIFY(_filtered->playlist() == NULL);

    QCOMPARE(_filtered->sortOrder(), Qt::AscendingOrder);

    // NOTE: Everything works without a playlist.
    _filtered->setPlaylist(_playlist);

    _filtered->selectTrack   (0);
    _filtered->selectTracks  (0, 1);
    _filtered->unselectTrack (0);
    _filtered->unselectTracks();

    _filtered->setSelectedTracks(QList<int>() << 0);

    QVERIFY(_filtered->selectedTracks().isEmpty());

    QVERIFY(_filtered->selectedAligned() == false);

    QCOMPARE(_filtered->idAt           (0), -1);
    QCOMPARE(_filtered->indexAt        (0), -1);
    QCOMPARE(_filtered->indexFromId    (1), -1);
    QCOMPARE(_filtered->indexFromIndex (0), -1);
    QCOMPARE(_filtered->closestSelected(0), -1);

    QSignalSpy spyModel   (_filtered, SIGNAL(modelChanged   ()));
    QSignalSpy spyPlaylist(_filtered, SIGNAL(playlistChanged()));

    for (int i = 0; i < 2; i++) _filtered->setModel(_model);

    QVERIFY(_filtered->model() == _model);

    _filtered->setPlaylist(_playlist);

    QVERIFY(_filtered->playlist() == _playlist);

    QCOMPARE(spyModel   .count(), 1);
    QCOMPARE(spyPlaylist.count(), 1);

    // NOTE: Without a role we keep the order of the playlist.
    QCOMPARE(textFiltered(), QString("b a d c"));

    WModelPlaylist model;

    model.setPlaylist(_playlist);

    _filtered->setModel(&model);

    _model->setPlaylist(NULL);

    QCOMPARE(textFiltered(), QString("b a d c"));

    QCOMPARE(spyPlaylist.count(), 1);

    _filtered->setModel(_model);
}

void TestModelPlaylist::filteredSort()
{
    _filtered->setModel(_model);

    _model->setPlaylist(_playlist);

    _filtered->setSortRole(WModelPlaylist::RoleDate);

    QCOMPARE(textFiltered(), QString("a b c d"));

    QSignalSpy spy(_filtered, SIGNAL(sortOrderChanged()));

    for (int i = 0; i < 2; i++) _filtered->setSortOrder(Qt::DescendingOrder);

    QCOMPARE(_filtered->sortOrder(), Qt::DescendingOrder);

    QCOMPARE(textFiltered(), QString("d c b a"));

    QCOMPARE(spy.count(), 1);

    // NOTE: We can set the role before the model.
    WModelPlaylistFiltered filtered;

    filtered.setSortOrder(Qt::DescendingOrder);
    filtered.setSortRole (WModelPlaylist::RoleTitle);

    filtered.setModel(_model);

    QCOMPARE(modelText(filtered, WModelPlaylist::RoleSource), QString("d c b a"));
}

void TestModelPlaylist::filteredIndex()
{
    _filtered->setModel(_model);

    _model->setPlaylist(_playlist);

    _filtered->setSortRole(WModelPlaylist::RoleTitle);

    // NOTE: The playlist is 'b a d c' and the model is 'a b c d'.
    int id = _playlist->idAt(3);

    QCOMPARE(_filtered->idAt       (2),  id);
    QCOMPARE(_filtered->indexFromId(id), 2);

    QCOMPARE(_filtered->indexAt       (2), 3);
    QCOMPARE(_filtered->indexFromIndex(3), 2);

    QCOMPARE(_filtered->indexFromRole(WModelPlaylist::RoleTitle, "D"), 3);
    QCOMPARE(_filtered->indexFromRole(WModelPlaylist::RoleTitle, "E"), -1);

    QCOMPARE(_filtered->idAt          (4), -1);
    QCOMPARE(_filtered->indexAt       (4), -1);
    QCOMPARE(_filtered->indexFromIndex(4), -1);
}

void TestModelPlaylist::filteredSelect()
{
    _filtered->setModel(_model);

    _model->setPlaylist(_playlist);

    _filtered->setSortRole(WModelPlaylist::RoleTitle);

    QSignalSpy spy(_filtered, SIGNAL(selectedTracksChanged()));

    _filtered->selectTrack(2);

    QCOMPARE(_filtered->selectedTracks(), QList<int>() << 2);
    QCOMPARE(_playlist->selectedTracks(), QList<int>() << 3);

    QCOMPARE(spy.count(), 1);

    _filtered->selectTracks(0, 1);

    QCOMPARE(_filtered->selectedTracks(), QList<int>() << 0 << 1 << 2);

    QVERIFY(_filtered->selectedAligned());

    _filtered->unselectTrack(1);

    QCOMPARE(_filtered->selectedTracks(), QList<int>() << 0 << 2);

    // NOTE: These tracks are next to each other in the playlist, not in the model.
    _filtered->unselectTrack(0);
    _filtered->selectTrack  (3);

    QCOMPARE(_filtered->closestSelected(0), 2);
    QCOMPARE(_filtered->closestSelected(3), 2);

    _filtered->unselectTracks();

    QVERIFY(_playlist->selectedTracks().isEmpty());

    // NOTE: We can select a range from the bottom.
    _filtered->selectTracks(3, 1);

    QCOMPARE(_filtered->selectedTracks(), QList<int>() << 1 << 2 << 3);

    _filtered->unselectTracks();

    _filtered->selectTrack(0);
    _filtered->selectTrack(2);

    QVERIFY(_filtered->selectedAligned() == false);
}

void TestModelPlaylist::filteredUpdate()
{
    _filtered->setModel(_model);

    _model->setPlaylist(_playlist);

    _filtered->setSortRole(WModelPlaylist::RoleTitle);

    WTrack track("e");

    track.setTitle("BB");

    // NOTE: The model stays sorted.
    _playlist->addTrack(track);

    QCOMPARE(textFiltered(), QString("a b e c d"));

    _playlist->setTrackTitle(4, "Z");

    QCOMPARE(textFiltered(), QString("a b c d e"));

    _playlist->removeTrack(1);

    QCOMPARE(textFiltered(), QString("b c d e"));

    _playlist->moveTrack(0, 4);

    QCOMPARE(textFiltered(), QString("b c d e"));

    _playlist->clearTracks();

    QCOMPARE(_filtered->rowCount(), 0);
}

W_TEST(TestModelPlaylist)

#include "TestModelPlaylist.moc"
