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
#include <WPlaylist>

// Test includes
#include <Test.h>

//-------------------------------------------------------------------------------------------------
// PlaylistWatcher
//-------------------------------------------------------------------------------------------------

// NOTE: This applies the changes to its own list, like a model does.
class PlaylistWatcher : public WPlaylistWatcher
{
public:
    PlaylistWatcher(WPlaylist * playlist)
    {
        this->playlist = playlist;

        currentIndex = -1;

        playlist->registerWatcher(this);
        playlist->registerWatcher(this);

        update();
    }

    /* virtual */ ~PlaylistWatcher()
    {
        if (playlist) playlist->unregisterWatcher(this);
    }

public: // Interface
    void update()
    {
        sources = getSources();
    }

    QStringList getSources() const
    {
        QStringList list;

        foreach (const WTrack * track, playlist->trackPointers())
        {
            list.append(track->source());
        }

        return list;
    }

protected: // WPlaylistWatcher reimplementation
    /* virtual */ void beginTracksInsert(int first, int last)
    {
        this->first = first;
        this->last  = last;
    }

    /* virtual */ void endTracksInsert()
    {
        for (int i = first; i <= last; i++)
        {
            sources.insert(i, playlist->trackSource(i));
        }
    }

    /* virtual */ void beginTracksMove(int first, int, int to)
    {
        // NOTE: The 'to' is the index before the move.
        if (first < to) to--;

        sources.move(first, to);
    }

    /* virtual */ void beginTracksRemove(int first, int)
    {
        sources.removeAt(first);
    }

    /* virtual */ void trackUpdated(int index)
    {
        sources[index] = playlist->trackSource(index);
    }

    /* virtual */ void beginTracksClear()
    {
        sources.clear();
    }

    /* virtual */ void selectedTracksChanged(const QList<int> & indexes)
    {
        selected = indexes;
    }

    /* virtual */ void currentIndexChanged(int index)
    {
        currentIndex = index;
    }

    /* virtual */ void playlistDestroyed()
    {
        playlist = NULL;
    }

public: // Variables
    WPlaylist * playlist;

    QStringList sources;

    QList<int> selected;

    int currentIndex;

    int first;
    int last;
};

//-------------------------------------------------------------------------------------------------
// TestPlaylist
//-------------------------------------------------------------------------------------------------

class TestPlaylist : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void init   ();
    void cleanup();

    void create();

    void insert     ();
    void insertFeed ();
    void insertIds  ();
    void insertFull ();
    void sources    ();

    void move_data();
    void move();

    void remove         ();
    void removeSelected ();
    void clearDuplicates();
    void clearTracks    ();

    void updateCover();

    void find();

    void current     ();
    void currentCycle();
    void currentFeed ();

    void select      ();
    void selectOrder ();
    void selectSetter();
    void selectSources();

    void moveSelected_data();
    void moveSelected();

    void duplicate();
    void copy     ();

    void track     ();
    void trackNone ();
    void trackType ();
    void trackState();

    void toVbml();

    void save       ();
    void saveInvalid();
    void savePatch  ();

    void watcher();

    void benchInsert();

private: // Functions
    QString text() const;

private: // Variables
    WPlaylist * _playlist;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

QString TestPlaylist::text() const
{
    QString string;

    foreach (const WTrack * track, _playlist->trackPointers())
    {
        string.append(track->source());
    }

    return string;
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestPlaylist::initTestCase()
{
    if (WControllerPlaylist::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER(WControllerPlaylist);
    }

    // NOTE: The name is the root element of the file.
    sk->setName("Test");
}

void TestPlaylist::init()
{
    _playlist = new WPlaylist;

    _playlist->addSources("a\nb\nc\nd\ne");
}

void TestPlaylist::cleanup()
{
    delete _playlist;
}

//-------------------------------------------------------------------------------------------------

void TestPlaylist::create()
{
    WPlaylist playlist;

    QCOMPARE(playlist.type(), WLibraryItem::Playlist);

    QCOMPARE(playlist.count       (), 0);
    QCOMPARE(playlist.maxCount    (), 500);
    QCOMPARE(playlist.currentIndex(), -1);
    QCOMPARE(playlist.currentId   (), -1);
    QCOMPARE(playlist.currentTime (), -1);

    QVERIFY(playlist.isEmpty   ());
    QVERIFY(playlist.isBase    ());
    QVERIFY(playlist.isPlaylist());
    QVERIFY(playlist.isLocal   ());

    QVERIFY(playlist.isFull  () == false);
    QVERIFY(playlist.isFolder() == false);

    QCOMPARE(playlist.toPlaylist(), &playlist);

    QVERIFY(playlist.toFolder() == NULL);

    WPlaylist * feed   = WPlaylist::create(WLibraryItem::PlaylistFeed);
    WPlaylist * search = WPlaylist::create(WLibraryItem::PlaylistSearch);

    QVERIFY(feed  ->isFeed  ());
    QVERIFY(search->isSearch());

    delete feed;
    delete search;
}

//-------------------------------------------------------------------------------------------------

void TestPlaylist::insert()
{
    QSignalSpy spy     (_playlist, SIGNAL(tracksInserted(int, int)));
    QSignalSpy spyCount(_playlist, SIGNAL(countChanged()));

    QCOMPARE(_playlist->insertTrack(1, WTrack("f")), 1);

    QCOMPARE(text(), QString("afbcde"));

    QCOMPARE(spy.takeFirst(), QVariantList() << 1 << 1);

    // NOTE: An invalid index adds the track at the end.
    QCOMPARE(_playlist->insertTrack(-1, WTrack("g")), 1);
    QCOMPARE(_playlist->insertTrack(99, WTrack("h")), 1);

    QCOMPARE(text(), QString("afbcdegh"));

    QCOMPARE(_playlist->addTrack(WTrack("i")), 1);

    QCOMPARE(_playlist->addTracks(QList<WTrack>()), 0);

    QCOMPARE(text(), QString("afbcdeghi"));

    QCOMPARE(spyCount.count(), 4);

    QCOMPARE(_playlist->count(), 9);

    QVERIFY(_playlist->isEmpty() == false);

    QCOMPARE(_playlist->trackPointerAt(0)->playlist(), _playlist);
}

void TestPlaylist::insertFeed()
{
    WPlaylistFeed playlist;

    playlist.addSources("a\nb");

    // NOTE: The last track of a feed is on top.
    playlist.insertSource(-1, "c");

    QCOMPARE(playlist.trackSource(0), QString("c"));
}

void TestPlaylist::insertIds()
{
    WTrack track("f");

    track.setId(50);

    _playlist->addTrack(track);

    QCOMPARE(_playlist->idAt(5), 50);

    QTest::ignoreMessage(QtWarningMsg,
                         "WPlaylistPrivate::insertTrack: Id is already taken '50'.");

    _playlist->addTrack(track);

    QList<int> ids;

    for (int i = 0; i < _playlist->count(); i++)
    {
        int id = _playlist->idAt(i);

        QVERIFY(id != -1 && ids.contains(id) == false);

        ids.append(id);
    }

    QCOMPARE(_playlist->idAt(-1), -1);
    QCOMPARE(_playlist->idAt(7),  -1);
}

void TestPlaylist::insertFull()
{
    QSignalSpy spy(_playlist, SIGNAL(maxCountChanged()));

    _playlist->setMaxCount(7);
    _playlist->setMaxCount(7);

    QCOMPARE(spy.count(), 1);

    QVERIFY(_playlist->checkFull(2) == false);
    QVERIFY(_playlist->checkFull(3));

    // NOTE: We only add the tracks that fit.
    QCOMPARE(_playlist->addSources("f\ng\nh"), 2);

    QVERIFY(_playlist->isFull());

    QCOMPARE(_playlist->addSource("h"),       0);
    QCOMPARE(_playlist->addSource("h", true), 0);

    QCOMPARE(text(), QString("abcdefg"));
}

void TestPlaylist::sources()
{
    QCOMPARE(_playlist->insertSources(1, "f\n\ng\n"), 2);

    QCOMPARE(text(), QString("afgbcde"));

    QCOMPARE(_playlist->trackState(1), WTrack::Default);

    QCOMPARE(_playlist->addSource("h"), 1);

    QCOMPARE(text(), QString("afgbcdeh"));
}

//-------------------------------------------------------------------------------------------------

void TestPlaylist::move_data()
{
    QTest::addColumn<int>("from");
    QTest::addColumn<int>("to");
    QTest::addColumn<QString>("result");
    QTest::addColumn<int>("current");

    QTest::newRow("down")    << 0  << 3 << "bcade" << 0;
    QTest::newRow("up")      << 3  << 1 << "adbce" << 3;
    QTest::newRow("first")   << 4  << 0 << "eabcd" << 3;
    QTest::newRow("last")    << 0  << 5 << "bcdea" << 1;
    QTest::newRow("same")    << 2  << 2 << "abcde" << 2;
    QTest::newRow("next")    << 2  << 3 << "abcde" << 2;
    QTest::newRow("invalid") << -1 << 2 << "abcde" << 2;
    QTest::newRow("too far") << 2  << 6 << "abcde" << 2;
}

void TestPlaylist::move()
{
    QFETCH(int,     from);
    QFETCH(int,     to);
    QFETCH(QString, result);

    PlaylistWatcher watcher(_playlist);

    _playlist->setCurrentIndex(2);

    QSignalSpy spy(_playlist, SIGNAL(tracksMoved(const QList<int> &, int)));

    _playlist->moveTrack(from, to);

    QCOMPARE(text(), result);

    QCOMPARE(spy.count(), (result == "abcde") ? 0 : 1);

    QCOMPARE(watcher.sources, watcher.getSources());

    // NOTE: The current track stays the same.
    QCOMPARE(_playlist->currentTrackPointer()->source(), QString("c"));

    QCOMPARE(_playlist->currentIndex(), result.indexOf('c'));

    QCOMPARE(watcher.currentIndex, result.indexOf('c'));
}

//-------------------------------------------------------------------------------------------------

void TestPlaylist::remove()
{
    PlaylistWatcher watcher(_playlist);

    _playlist->setCurrentIndex(3);

    QSignalSpy spy(_playlist, SIGNAL(tracksRemoved(const QList<int> &)));

    int id = _playlist->idAt(1);

    _playlist->removeTracks(QList<int>() << 2 << 1);

    QCOMPARE(text(), QString("ade"));

    QCOMPARE(spy.first().first().value<QList<int> >(), QList<int>() << 1 << 2);

    QCOMPARE(_playlist->currentIndex(), 1);

    QCOMPARE(_playlist->indexFromId(id), -1);

    // NOTE: Removing the current track clears it.
    _playlist->setCurrentTime(1000);

    _playlist->removeTrack(1);

    QCOMPARE(text(), QString("ae"));

    QCOMPARE(_playlist->currentIndex(), -1);
    QCOMPARE(_playlist->currentTime (), -1);

    _playlist->removeTrack(-1);
    _playlist->removeTrack(2);

    _playlist->removeTracks(QList<int>());

    QCOMPARE(text(), QString("ae"));

    QCOMPARE(watcher.sources, watcher.getSources());

    _playlist->removeTracks(0, 2);

    QVERIFY(_playlist->isEmpty());
}

void TestPlaylist::removeSelected()
{
    _playlist->selectTrack(3);
    _playlist->selectTrack(1);

    QSignalSpy spy(_playlist, SIGNAL(selectedTracksChanged()));

    _playlist->removeSelectedTracks();

    QCOMPARE(text(), QString("ace"));

    QCOMPARE(_playlist->selectedCount(), 0);

    QCOMPARE(spy.count(), 1);
}

void TestPlaylist::clearDuplicates()
{
    _playlist->addSources("a\nf\nc\na");

    _playlist->clearDuplicates();

    QCOMPARE(text(), QString("abcdef"));
}

void TestPlaylist::clearTracks()
{
    PlaylistWatcher watcher(_playlist);

    _playlist->setCurrentIndex(1);
    _playlist->setScrollValue(10);

    _playlist->selectAll();

    QSignalSpy spy(_playlist, SIGNAL(tracksCleared()));

    _playlist->clearTracks();
    _playlist->clearTracks();

    QCOMPARE(spy.count(), 1);

    QVERIFY(_playlist->isEmpty());

    QCOMPARE(_playlist->currentIndex (), -1);
    QCOMPARE(_playlist->scrollValue  (), 0.0);
    QCOMPARE(_playlist->selectedCount(), 0);

    QVERIFY(watcher.sources.isEmpty());
}

//-------------------------------------------------------------------------------------------------

void TestPlaylist::updateCover()
{
    WTrack track("f");

    track.setCover("cover");

    _playlist->addTrack(track);

    QCOMPARE(_playlist->cover(), QString("cover"));

    track.setCover("other");

    _playlist->insertTrack(0, track);

    QCOMPARE(_playlist->cover(), QString("cover"));

    // NOTE: The cover of a search doesn't change.
    WPlaylistSearch playlist;

    playlist.addTrack(track);

    QCOMPARE(playlist.cover(), QString());
}

//-------------------------------------------------------------------------------------------------

void TestPlaylist::find()
{
    _playlist->setTrackSource(2, "http://a.gg#t=5");

    QCOMPARE(_playlist->indexFromSource("b"),                 1);
    QCOMPARE(_playlist->indexFromSource("http://a.gg"),       -1);
    QCOMPARE(_playlist->indexFromSource("http://a.gg", true), 2);
    QCOMPARE(_playlist->indexFromSource("f", true),           -1);

    QVERIFY(_playlist->containsSource("http://a.gg#t=5"));
    QVERIFY(_playlist->containsSource("http://a.gg#t=9", true));

    QVERIFY(_playlist->containsSource("f") == false);

    int id = _playlist->idAt(3);

    const WTrack * track = _playlist->trackPointerFromId(id);

    QCOMPARE(track->source(), QString("d"));

    QCOMPARE(_playlist->indexFromId(id),    3);
    QCOMPARE(_playlist->indexOf    (track), 3);

    QVERIFY(_playlist->contains(*track));

    QVERIFY(_playlist->containsTrackPointer(track));

    // NOTE: The track is a copy, so it doesn't keep the id.
    WTrack copy = _playlist->getTrackAt(3);

    QCOMPARE(copy.source(), QString("d"));
    QCOMPARE(copy.id    (), -1);

    QVERIFY(_playlist->contains(copy) == false);

    QVERIFY(_playlist->trackPointerFromId(99) == NULL);
    QVERIFY(_playlist->trackPointerAt    (5)  == NULL);

    QVERIFY(_playlist->getTrackAt(5).isValid() == false);
}

//-------------------------------------------------------------------------------------------------

void TestPlaylist::current()
{
    WTrack track("f");

    track.setTitle   ("title");
    track.setCover   ("cover");
    track.setDuration(1000);

    _playlist->addTrack(track);

    QCOMPARE(_playlist->currentTitle   (), QString());
    QCOMPARE(_playlist->currentCover   (), QString());
    QCOMPARE(_playlist->currentDuration(), -1);

    QSignalSpy spy     (_playlist, SIGNAL(currentTrackChanged()));
    QSignalSpy spyIndex(_playlist, SIGNAL(currentIndexChanged()));
    QSignalSpy spyTime (_playlist, SIGNAL(currentTimeChanged ()));

    _playlist->setCurrentIndex(5);
    _playlist->setCurrentIndex(5);

    // NOTE: An invalid index doesn't change the current track.
    _playlist->setCurrentIndex(-1);
    _playlist->setCurrentIndex(6);

    QCOMPARE(spy     .count(), 1);
    QCOMPARE(spyIndex.count(), 1);

    QCOMPARE(_playlist->currentId      (), _playlist->idAt(5));
    QCOMPARE(_playlist->currentTitle   (), QString("title"));
    QCOMPARE(_playlist->currentCover   (), QString("cover"));
    QCOMPARE(_playlist->currentDuration(), 1000);

    _playlist->setCurrentTime(2000);
    _playlist->setCurrentTime(2000);

    QCOMPARE(spyTime.count(), 1);

    QCOMPARE(_playlist->currentTime(), 2000);

    _playlist->setCurrentTrackPointer(_playlist->trackPointerAt(1));

    QCOMPARE(_playlist->currentIndex(), 1);

    _playlist->setCurrentId(-1);

    QCOMPARE(_playlist->currentIndex(), -1);
    QCOMPARE(_playlist->currentTime (), -1);
}

void TestPlaylist::currentCycle()
{
    // NOTE: Without a current track there is no next one.
    _playlist->setNextTrack();

    QCOMPARE(_playlist->currentIndex(), -1);

    QVERIFY(_playlist->hasNextTrack    () == false);
    QVERIFY(_playlist->hasPreviousTrack() == false);

    _playlist->setCurrentIndex(3);

    QVERIFY(_playlist->hasNextTrack    ());
    QVERIFY(_playlist->hasPreviousTrack());

    _playlist->setNextTrack();
    _playlist->setNextTrack();

    QCOMPARE(_playlist->currentIndex(), 4);

    QVERIFY(_playlist->hasNextTrack() == false);

    _playlist->setNextTrack(true);

    QCOMPARE(_playlist->currentIndex(), 0);

    QVERIFY(_playlist->hasPreviousTrack() == false);

    _playlist->setPreviousTrack();

    QCOMPARE(_playlist->currentIndex(), 0);

    _playlist->setPreviousTrack(true);

    QCOMPARE(_playlist->currentIndex(), 4);

    _playlist->setPreviousTrack();
    _playlist->setPreviousTrack(true);

    QCOMPARE(_playlist->currentIndex(), 2);

    _playlist->setNextTrack(true);

    QCOMPARE(_playlist->currentIndex(), 3);
}

void TestPlaylist::currentFeed()
{
    // NOTE: A feed goes from the bottom to the top.
    WPlaylistFeed playlist;

    playlist.addSources("a\nb\nc");

    playlist.setCurrentIndex(2);

    QVERIFY(playlist.hasNextTrack());

    QVERIFY(playlist.hasPreviousTrack() == false);

    playlist.setNextTrack();

    QCOMPARE(playlist.currentIndex(), 1);

    playlist.setPreviousTrack();

    QCOMPARE(playlist.currentIndex(), 2);

    QVERIFY(playlist.hasPreviousIndex(0));

    QVERIFY(playlist.hasNextIndex(0) == false);
}

//-------------------------------------------------------------------------------------------------

void TestPlaylist::select()
{
    PlaylistWatcher watcher(_playlist);

    QCOMPARE(_playlist->firstSelected  (), -1);
    QCOMPARE(_playlist->lastSelected   (), -1);
    QCOMPARE(_playlist->closestSelected(0), -1);

    QVERIFY(_playlist->selectedAligned() == false);

    _playlist->selectTrack(1);
    _playlist->selectTrack(1);
    _playlist->selectTrack(5);

    QCOMPARE(_playlist->selectedTracks(), QList<int>() << 1);

    QVERIFY(_playlist->indexSelected(1));

    QVERIFY(_playlist->indexSelected(0)  == false);
    QVERIFY(_playlist->indexSelected(-1) == false);

    QVERIFY(_playlist->selectedAligned());

    _playlist->selectTracks(3, 4);

    QCOMPARE(_playlist->selectedTracks(), QList<int>() << 1 << 3 << 4);

    QCOMPARE(watcher.selected, QList<int>() << 3 << 4);

    QCOMPARE(_playlist->firstSelected(), 1);
    QCOMPARE(_playlist->lastSelected (), 4);
    QCOMPARE(_playlist->selectedCount(), 3);

    QCOMPARE(_playlist->closestSelected(0), 1);
    QCOMPARE(_playlist->closestSelected(4), 3);

    QVERIFY(_playlist->selectedAligned() == false);

    _playlist->unselectTrack(1);
    _playlist->unselectTrack(1);
    _playlist->unselectTrack(5);

    QCOMPARE(_playlist->selectedTracks(), QList<int>() << 3 << 4);

    _playlist->selectSingleTrack(2);
    _playlist->selectSingleTrack(2);
    _playlist->selectSingleTrack(5);

    QCOMPARE(_playlist->selectedTracks(), QList<int>() << 2);

    _playlist->selectTrack(0);

    _playlist->selectSingleTrack(2);

    QCOMPARE(_playlist->selectedTracks(), QList<int>() << 2);

    // NOTE: We can select a range from the bottom.
    _playlist->selectTracks(2, 0);

    QCOMPARE(_playlist->selectedTracks(), QList<int>() << 0 << 1 << 2);

    QCOMPARE(_playlist->firstSelected(), 0);

    _playlist->selectTracks(0, 5);

    QCOMPARE(_playlist->selectedCount(), 3);

    _playlist->unselectTracks();
    _playlist->unselectTracks();

    QCOMPARE(_playlist->selectedCount(), 0);

    QCOMPARE(watcher.selected, QList<int>() << 0 << 1 << 2);

    _playlist->setCurrentIndex(3);

    _playlist->selectCurrentTrack();

    QCOMPARE(_playlist->selectedTracks(), QList<int>() << 3);
}

void TestPlaylist::selectOrder()
{
    _playlist->selectTrack(2);

    _playlist->selectAll();

    QCOMPARE(_playlist->selectedTracks(), QList<int>() << 0 << 1 << 2 << 3 << 4);

    // FIXME: The tracks before the selected one are in the wrong order. When we move the selection
    //        they get reversed.
    QEXPECT_FAIL("", "Selection order", Continue);

    QCOMPARE(_playlist->selectedSources(), QString("a\nb\nc\nd\ne\n"));
}

void TestPlaylist::selectSetter()
{
    _playlist->setSelectedTracks(QList<int>());

    QCOMPARE(_playlist->selectedCount(), 0);

    _playlist->setSelectedTracks(QList<int>() << 2 << 3);

    // FIXME: This selects the first tracks instead of the given ones.
    QEXPECT_FAIL("", "Selected indexes", Continue);

    QCOMPARE(_playlist->selectedTracks(), QList<int>() << 2 << 3);
}

void TestPlaylist::selectSources()
{
    _playlist->selectTracks(1, 2);

    QCOMPARE(_playlist->selectedSources(), QString("b\nc\n"));
}

//-------------------------------------------------------------------------------------------------

void TestPlaylist::moveSelected_data()
{
    QTest::addColumn<int>("from");
    QTest::addColumn<int>("last");
    QTest::addColumn<int>("to");
    QTest::addColumn<QString>("result");

    QTest::newRow("up")      << 3 << 4 << 1  << "adebc";
    QTest::newRow("down")    << 0 << 1 << 4  << "cdabe";
    QTest::newRow("last")    << 0 << 1 << 5  << "cdeab";
    QTest::newRow("inside")  << 1 << 3 << 2  << "abcde";
    QTest::newRow("same")    << 1 << 2 << 1  << "abcde";
    QTest::newRow("invalid") << 1 << 2 << -1 << "abcde";
    QTest::newRow("too far") << 1 << 2 << 6  << "abcde";
}

void TestPlaylist::moveSelected()
{
    QFETCH(int,     from);
    QFETCH(int,     last);
    QFETCH(int,     to);
    QFETCH(QString, result);

    PlaylistWatcher watcher(_playlist);

    _playlist->moveSelectedTo(to);

    QCOMPARE(text(), QString("abcde"));

    _playlist->selectTracks(from, last);

    _playlist->moveSelectedTo(to);

    QCOMPARE(text(), result);

    QCOMPARE(watcher.sources, watcher.getSources());
}

//-------------------------------------------------------------------------------------------------

void TestPlaylist::duplicate()
{
    _playlist->setTitle      ("title");
    _playlist->setCover      ("cover");
    _playlist->setCurrentIndex(2);
    _playlist->setCurrentTime (1000);
    _playlist->setScrollValue (10);

    WPlaylist * playlist = _playlist->duplicate();

    QCOMPARE(playlist->title       (), QString("title"));
    QCOMPARE(playlist->cover       (), QString("cover"));
    QCOMPARE(playlist->currentIndex(), 2);
    QCOMPARE(playlist->currentTime (), 1000);
    QCOMPARE(playlist->scrollValue (), 10.0);

    QCOMPARE(playlist->toVbml(2), _playlist->toVbml(2));

    // NOTE: The tracks are copies.
    playlist->setTrackTitle(0, "a");

    QCOMPARE(_playlist->trackTitle(0), QString());

    QCOMPARE(playlist->trackPointerAt(0)->playlist(), playlist);

    delete playlist;
}

void TestPlaylist::copy()
{
    WPlaylist playlist;

    _playlist->copyTrackTo(1, &playlist);
    _playlist->copyTrackTo(5, &playlist);

    _playlist->copyTracksTo(QList<int>() << 3 << 0, &playlist, 0);

    QCOMPARE(playlist.count(), 3);

    QCOMPARE(playlist.trackSource(0), QString("d"));
    QCOMPARE(playlist.trackSource(1), QString("a"));
    QCOMPARE(playlist.trackSource(2), QString("b"));

    playlist.clearTracks();

    _playlist->selectTrack(4);
    _playlist->selectTrack(2);

    // NOTE: The selected tracks are copied in the order of the playlist.
    _playlist->copySelectedTo(&playlist);

    QCOMPARE(playlist.trackSource(0), QString("c"));
    QCOMPARE(playlist.trackSource(1), QString("e"));

    playlist.clearTracks();

    _playlist->copyAllTo(&playlist);

    QCOMPARE(playlist.toVbml(), _playlist->toVbml());
}

//-------------------------------------------------------------------------------------------------

void TestPlaylist::track()
{
    _playlist->setCurrentIndex(1);

    QSignalSpy spy       (_playlist, SIGNAL(trackUpdated(int)));
    QSignalSpy spyCurrent(_playlist, SIGNAL(currentTrackUpdated()));

    QDateTime date(QDate(2026, 1, 2), QTime(3, 4, 5));

    // NOTE: Setting the same value does nothing.
    for (int i = 0; i < 2; i++)
    {
        _playlist->setTrackType    (1, WTrack::Live);
        _playlist->setTrackState   (1, WTrack::Loaded);
        _playlist->setTrackSource  (1, "source");
        _playlist->setTrackTitle   (1, "title");
        _playlist->setTrackCover   (1, "cover");
        _playlist->setTrackAuthor  (1, "author");
        _playlist->setTrackFeed    (1, "feed");
        _playlist->setTrackDuration(1, 1000);
        _playlist->setTrackDate    (1, date);
    }

    QCOMPARE(spy       .count(), 9);
    QCOMPARE(spyCurrent.count(), 9);

    QCOMPARE(spy.first().first().toInt(), 1);

    QVERIFY(_playlist->trackIsValid(1));

    QCOMPARE(_playlist->trackType    (1), WTrack::Live);
    QCOMPARE(_playlist->trackState   (1), WTrack::Loaded);
    QCOMPARE(_playlist->trackSource  (1), QString("source"));
    QCOMPARE(_playlist->trackTitle   (1), QString("title"));
    QCOMPARE(_playlist->trackCover   (1), QString("cover"));
    QCOMPARE(_playlist->trackAuthor  (1), QString("author"));
    QCOMPARE(_playlist->trackFeed    (1), QString("feed"));
    QCOMPARE(_playlist->trackDuration(1), 1000);
    QCOMPARE(_playlist->trackDate    (1), date);

    QCOMPARE(_playlist->trackData(1), _playlist->trackPointerAt(1)->toMap ());
    QCOMPARE(_playlist->trackVbml(1), _playlist->trackPointerAt(1)->toVbml());
}

void TestPlaylist::trackNone()
{
    _playlist->setTrackTitle(5, "title");

    QVERIFY(_playlist->trackIsValid(5) == false);

    QCOMPARE(_playlist->trackData    (5), QVariantMap());
    QCOMPARE(_playlist->trackVbml    (5), QString());
    QCOMPARE(_playlist->trackType    (5), WTrack::Track);
    QCOMPARE(_playlist->trackState   (5), WTrack::Default);
    QCOMPARE(_playlist->trackSource  (5), QString());
    QCOMPARE(_playlist->trackTitle   (5), QString());
    QCOMPARE(_playlist->trackCover   (5), QString());
    QCOMPARE(_playlist->trackAuthor  (5), QString());
    QCOMPARE(_playlist->trackFeed    (5), QString());
    QCOMPARE(_playlist->trackDuration(5), -1);
    QCOMPARE(_playlist->trackDate    (5), QDateTime());

    QVERIFY(_playlist->trackIsLive       (5) == false);
    QVERIFY(_playlist->trackIsHub        (5) == false);
    QVERIFY(_playlist->trackIsChannel    (5) == false);
    QVERIFY(_playlist->trackIsInteractive(5) == false);
    QVERIFY(_playlist->trackIsLite       (5) == false);
    QVERIFY(_playlist->trackIsDefault    (5) == false);
    QVERIFY(_playlist->trackIsLoading    (5) == false);
    QVERIFY(_playlist->trackIsLoaded     (5) == false);

    // NOTE: These do nothing.
    _playlist->loadTrack   (5);
    _playlist->reloadTrack (5);
    _playlist->loadTracks  (5, 1);
    _playlist->reloadTracks(5, 1);
}

void TestPlaylist::trackType()
{
    // NOTE: The QML types are the same as the ones of a track.
    QCOMPARE(static_cast<int> (WPlaylist::TrackUnknown),     static_cast<int> (WTrack::Unknown));
    QCOMPARE(static_cast<int> (WPlaylist::TrackMedia),       static_cast<int> (WTrack::Track));
    QCOMPARE(static_cast<int> (WPlaylist::TrackLive),        static_cast<int> (WTrack::Live));
    QCOMPARE(static_cast<int> (WPlaylist::TrackHub),         static_cast<int> (WTrack::Hub));
    QCOMPARE(static_cast<int> (WPlaylist::TrackChannel),     static_cast<int> (WTrack::Channel));
    QCOMPARE(static_cast<int> (WPlaylist::TrackInteractive),
             static_cast<int> (WTrack::Interactive));
    QCOMPARE(static_cast<int> (WPlaylist::TrackLite),        static_cast<int> (WTrack::Lite));

    _playlist->setTrackType(0, WTrack::Live);
    _playlist->setTrackType(1, WTrack::Hub);
    _playlist->setTrackType(2, WTrack::Channel);
    _playlist->setTrackType(3, WTrack::Interactive);
    _playlist->setTrackType(4, WTrack::Lite);

    QVERIFY(_playlist->trackIsLive       (0));
    QVERIFY(_playlist->trackIsHub        (1));
    QVERIFY(_playlist->trackIsChannel    (2));
    QVERIFY(_playlist->trackIsInteractive(3));
    QVERIFY(_playlist->trackIsLite       (4));

    QCOMPARE(_playlist->trackTypeInt(1), static_cast<int> (WPlaylist::TrackHub));
}

void TestPlaylist::trackState()
{
    QCOMPARE(static_cast<int> (WPlaylist::TrackDefault),   static_cast<int> (WTrack::Default));
    QCOMPARE(static_cast<int> (WPlaylist::TrackLoading),   static_cast<int> (WTrack::Loading));
    QCOMPARE(static_cast<int> (WPlaylist::TrackLoaded),    static_cast<int> (WTrack::Loaded));
    QCOMPARE(static_cast<int> (WPlaylist::TrackLoadCover), static_cast<int> (WTrack::LoadCover));

    _playlist->setTrackState(1, WTrack::Loading);
    _playlist->setTrackState(2, WTrack::Loaded);

    QVERIFY(_playlist->trackIsDefault(0));
    QVERIFY(_playlist->trackIsLoading(1));
    QVERIFY(_playlist->trackIsLoaded (2));

    QCOMPARE(_playlist->trackStateInt(2), static_cast<int> (WPlaylist::TrackLoaded));
}

//-------------------------------------------------------------------------------------------------

void TestPlaylist::toVbml()
{
    QString text = WControllerPlaylist::vbml();

    WPlaylistFeed playlist;

    QCOMPARE(playlist.toVbml(), text + "type: feed\n");

    playlist.setTitle("title");
    playlist.setCover("cover");

    WTrack track("http://a.gg");

    track.setType    (WTrack::Live);
    track.setTitle   ("a");
    track.setAuthor  ("author");
    track.setFeed    ("feed");
    track.setDuration(1000);
    track.setDate    (QDateTime(QDate(2026, 1, 2), QTime(3, 4, 5)));

    playlist.addTrack(track);

    playlist.addSource("http://b.gg");

    text.append("type: feed\n\ntitle: title\n\ncover: cover\n\n");

    QCOMPARE(playlist.toVbml(), text + "tracks: |\n"
                                       "    http://a.gg\n"
                                       "    http://b.gg\n");

    QCOMPARE(playlist.toVbml(1, 1), text + "tracks: |\n"
                                           "    http://a.gg\n");

    QString full = text + "tracks:\n"
                          "    live:\n"
                          "        source: http://a.gg\n"
                          "        title: a\n"
                          "        author: author\n"
                          "        feed: feed\n"
                          "        duration: 1000\n"
                          "        date: 2026-01-02T03:04:05\n";

    QCOMPARE(playlist.toVbml(2, 1), full);

    // NOTE: We never share the path of a file.
    playlist.setTrackSource(1, "file:///b.mp4");
    playlist.setTrackTitle (1, "b");

    QCOMPARE(playlist.toVbml(), text + "tracks:\n"
                                       "    live:\n"
                                       "        source: http://a.gg\n"
                                       "    track:\n"
                                       "        title: b\n");

    QCOMPARE(playlist.toVbml(2), full + "    track:\n"
                                        "        title: b\n");

    // NOTE: With a source we don't need the tracks.
    playlist.applySource("http://c.gg");

    QVERIFY(playlist.toVbml().contains("origin: http://c.gg\n"));

    QVERIFY(playlist.toVbml().contains("tracks") == false);
}

//-------------------------------------------------------------------------------------------------

void TestPlaylist::save()
{
    WTrack track("http://a.gg?b&c");

    track.setId      (9);
    track.setType    (WTrack::Hub);
    track.setState   (WTrack::LoadCover);
    track.setTitle   ("<title>");
    track.setCover   ("cover");
    track.setAuthor  (QString::fromUtf8("é"));
    track.setFeed    ("feed");
    track.setDuration(1000);
    track.setDate    (QDateTime(QDate(2026, 1, 2), QTime(3, 4, 5)));

    _playlist->addTrack(track);

    _playlist->setTitle       ("title");
    _playlist->setLabel       ("label");
    _playlist->setCurrentIndex(5);
    _playlist->setCurrentTime (2000);
    _playlist->setScrollValue (10.5);

    _playlist->setId         (20);
    _playlist->setSaveEnabled(true);

    QVERIFY(_playlist->save(true));

    QCOMPARE(_playlist->getFilePath(), wControllerPlaylist->pathStorage() + "/20.xml");

    WPlaylist playlist;

    playlist.setId(20);

    QVERIFY(playlist.load(true));

    QVERIFY(playlist.isLoaded());

    QCOMPARE(playlist.title       (), QString("title"));
    QCOMPARE(playlist.cover       (), QString("cover"));
    QCOMPARE(playlist.currentIndex(), 5);
    QCOMPARE(playlist.currentTime (), 2000);
    QCOMPARE(playlist.scrollValue (), 10.5);

    QCOMPARE(playlist.count(), 6);

    for (int i = 0; i < 6; i++)
    {
        QCOMPARE(playlist.trackData(i), _playlist->trackData(i));
    }

    // FIXME: The label is only loaded for the playlist of a folder.
    QEXPECT_FAIL("", "Label", Continue);

    QCOMPARE(playlist.label(), QString("label"));
}

void TestPlaylist::saveInvalid()
{
    QString path = wControllerPlaylist->pathStorage() + "/21.xml";

    WControllerFile::createFolder(wControllerPlaylist->pathStorage());

    WControllerFile::writeFile(path, "<Test><version>" + Sk::versionSky().toUtf8()
                                     + "</version><playlist><source></source></playlist></Test>");

    _playlist->setId(21);

    QTest::ignoreMessage(QtWarningMsg,
                         qPrintable("WPlaylistRead::extract: Invalid file " + path + '.'));

    QVERIFY(_playlist->load(true));

    QVERIFY(_playlist->isDefault());

    WPlaylist playlist;

    playlist.setId(22);

    QVERIFY(playlist.load(true) == false);
}

void TestPlaylist::savePatch()
{
    WControllerFile::createFolder(wControllerPlaylist->pathStorage());

    WControllerFile::writeFile(wControllerPlaylist->pathStorage() + "/23.xml",
                               "<Test>\n"
                               "    <version>2.0.0-5</version>\n"
                               "    <playlist>\n"
                               "        <source></source>\n"
                               "        <title>title</title>\n"
                               "        <cover></cover>\n"
                               "        <label></label>\n"
                               "        <currentIndex>0</currentIndex>\n"
                               "        <currentTime>-1</currentTime>\n"
                               "        <scrollValue>0</scrollValue>\n"
                               "        <tracks>\n"
                               "            <track>\n"
                               "                <id>1</id>\n"
                               "                <state>2</state>\n"
                               "                <source>http://a.gg</source>\n"
                               "                <title>a</title>\n"
                               "                <cover></cover>\n"
                               "                <author></author>\n"
                               "                <feed></feed>\n"
                               "                <duration>1000</duration>\n"
                               "                <date></date>\n"
                               "                <quality>1</quality>\n"
                               "            </track>\n"
                               "        </tracks>\n"
                               "    </playlist>\n"
                               "</Test>\n");

    QTest::ignoreMessage(QtWarningMsg, "WBackendPlaylist_patch: Patching.");

    WPlaylist playlist;

    playlist.setId(23);

    QVERIFY(playlist.load(true));

    QCOMPARE(playlist.title(), QString("title"));

    QCOMPARE(playlist.count(), 1);

    QCOMPARE(playlist.trackSource  (0), QString("http://a.gg"));
    QCOMPARE(playlist.trackDuration(0), 1000);
}

//-------------------------------------------------------------------------------------------------

void TestPlaylist::watcher()
{
    WPlaylist * playlist = new WPlaylist;

    PlaylistWatcher watcher(playlist);

    playlist->addSources("a\nb");

    playlist->setTrackSource(1, "c");

    QCOMPARE(watcher.sources, QStringList() << "a" << "c");

    // NOTE: The default watcher does nothing.
    WPlaylistWatcher empty;

    playlist->registerWatcher(&empty);

    playlist->selectAll();

    playlist->insertSource(0, "d");

    playlist->moveTrack  (0, 3);
    playlist->removeTrack(0);

    playlist->setCurrentIndex(0);

    playlist->clearTracks();

    QVERIFY(watcher.sources.isEmpty());

    delete playlist;

    QVERIFY(watcher.playlist == NULL);
}

//-------------------------------------------------------------------------------------------------
// Benchmarks
//-------------------------------------------------------------------------------------------------

void TestPlaylist::benchInsert()
{
    QList<WTrack> tracks;

    for (int i = 0; i < 100; i++)
    {
        tracks.append(WTrack("http://a.gg/" + QString::number(i)));
    }

    QBENCHMARK
    {
        WPlaylist playlist;

        playlist.addTracks(tracks);

        playlist.clearDuplicates();
    }
}

W_TEST(TestPlaylist)

#include "TestPlaylist.moc"
