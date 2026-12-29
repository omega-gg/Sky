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
#include <WTabTrack>
#include <WTabsTrack>

// Test includes
#include <Test.h>
#include <TestServer.h>
#include "TestBackend.h"

//-------------------------------------------------------------------------------------------------
// TestTabTrack
//-------------------------------------------------------------------------------------------------

class TestTabTrack : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void init   ();
    void cleanup();

    void create();

    void push     ();
    void pushMax  ();
    void clear    ();
    void bookmarks();

    void playlist         ();
    void playlistStack    ();
    void playlistFocus    ();
    void playlistRemove   ();
    void playlistDestroyed();
    void playlistFolder   ();
    void playlistFiles    ();

    void nextTrack_data();
    void nextTrack     ();

    void trackPointer();
    void copyTrack   ();

    void source   ();
    void duration ();
    void time     ();
    void subtitle ();
    void coverShot();
    void type     ();

    void loadTrack();

    void toVbml();

    void save       ();
    void saveInvalid();
    void savePatch  ();

private: // Functions
    QString text() const;

private: // Variables
    WTabsTrack * _tabs;
    WTabTrack  * _tab;

    WPlaylist * _playlist;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

QString TestTabTrack::text() const
{
    QString string;

    foreach (const WBookmarkTrack & bookmark, _tab->bookmarks())
    {
        string.append(bookmark.source());
    }

    return string;
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestTabTrack::initTestCase()
{
    if (WControllerPlaylist::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER(WControllerPlaylist);
    }

    // NOTE: The name is the root element of the file.
    sk->setName("Test");

    // NOTE: Every url is a query when this is empty.
    sk->setApplicationUrl("http://app.gg");
}

void TestTabTrack::init()
{
    _tabs = new WTabsTrack;

    _tab = _tabs->addTab()->toTabTrack();

    _playlist = new WPlaylist;

    _playlist->addSources("a\nb\nc\nd");
}

void TestTabTrack::cleanup()
{
    // NOTE: The tabs use the playlist.
    delete _tabs;

    delete _playlist;
}

//-------------------------------------------------------------------------------------------------

void TestTabTrack::create()
{
    QCOMPARE(_tab->count       (), 0);
    QCOMPARE(_tab->currentIndex(), -1);
    QCOMPARE(_tab->trackIndex  (), -1);
    QCOMPARE(_tab->idTrack     (), -1);
    QCOMPARE(_tab->idFolderRoot(), -1);
    QCOMPARE(_tab->duration    (), -1);
    QCOMPARE(_tab->currentTime (), -1);

    QCOMPARE(_tab->type (), WTrack::Track);
    QCOMPARE(_tab->state(), WTrack::Default);

    QVERIFY(_tab->isDefault() == false);
    QVERIFY(_tab->isLoading() == false);
    QVERIFY(_tab->isLoaded () == false);
    QVERIFY(_tab->isValid  () == false);

    QVERIFY(_tab->stackEnabled       () == false);
    QVERIFY(_tab->hasPreviousBookmark() == false);
    QVERIFY(_tab->hasNextBookmark    () == false);
    QVERIFY(_tab->hasPreviousTrack   () == false);
    QVERIFY(_tab->hasNextTrack       () == false);

    QVERIFY(_tab->currentBookmark    () == NULL);
    QVERIFY(_tab->currentTrackPointer() == NULL);
    QVERIFY(_tab->playlist           () == NULL);
    QVERIFY(_tab->player             () == NULL);

    QVERIFY(_tab->folderIds ().isEmpty());
    QVERIFY(_tab->idPlaylist().isEmpty());
    QVERIFY(_tab->trackData ().isEmpty());
    QVERIFY(_tab->source    ().isEmpty());
    QVERIFY(_tab->title     ().isEmpty());
    QVERIFY(_tab->cover     ().isEmpty());
    QVERIFY(_tab->author    ().isEmpty());
    QVERIFY(_tab->feed      ().isEmpty());
    QVERIFY(_tab->videoShot ().isEmpty());
    QVERIFY(_tab->coverShot ().isEmpty());
    QVERIFY(_tab->subtitle  ().isEmpty());
    QVERIFY(_tab->toVbml    ().isEmpty());

    QVERIFY(_tab->date().isValid() == false);

    // NOTE: These do nothing without a bookmark.
    _tab->setPreviousBookmark();
    _tab->setNextBookmark    ();
    _tab->setPreviousTrack   ();
    _tab->setNextTrack       ();

    _tab->setSource     ("a");
    _tab->setSubtitle   ("a");
    _tab->setTrackIndex (0);
    _tab->setDuration   (1);
    _tab->setCurrentTime(1);

    QCOMPARE(_tab->count(), 0);
}

//-------------------------------------------------------------------------------------------------

void TestTabTrack::push()
{
    QSignalSpy spy     (_tab, SIGNAL(currentBookmarkChanged()));
    QSignalSpy spyCount(_tab, SIGNAL(countChanged()));

    _tab->pushBookmark(WBookmarkTrack(WTrack("a")));
    _tab->pushBookmark(WBookmarkTrack(WTrack("b")));
    _tab->pushBookmark(WBookmarkTrack(WTrack("c")));

    QCOMPARE(text(), QString("abc"));

    QCOMPARE(spy.count(), 3);

    // FIXME: The signal is only sent when a bookmark is removed.
    QEXPECT_FAIL("", "Count signal", Continue);

    QCOMPARE(spyCount.count(), 3);

    QCOMPARE(_tab->currentIndex(), 2);

    QCOMPARE(_tab->currentBookmark()->parentTab(), _tab);

    QVERIFY(_tab->currentBookmark()->isCurrent());

    QVERIFY(_tab->hasPreviousBookmark());

    QVERIFY(_tab->hasNextBookmark() == false);

    _tab->setNextBookmark();

    QCOMPARE(_tab->source(), QString("c"));

    _tab->setPreviousBookmark();
    _tab->setPreviousBookmark();
    _tab->setPreviousBookmark();

    QCOMPARE(_tab->source(), QString("a"));

    QVERIFY(_tab->hasNextBookmark());

    QVERIFY(_tab->hasPreviousBookmark() == false);

    _tab->setNextBookmark();

    QCOMPARE(_tab->source(), QString("b"));

    // NOTE: The next bookmarks are removed.
    _tab->pushBookmark(WBookmarkTrack(WTrack("d")));

    QCOMPARE(text(), QString("abd"));

    QCOMPARE(_tab->currentIndex(), 2);

    WBookmarkTrack bookmark(*_tab->currentBookmark());

    QTest::ignoreMessage(QtWarningMsg, "WTabTrack::pushBookmark: Bookmark already has an id.");

    _tab->pushBookmark(bookmark);

    QCOMPARE(_tab->count(), 3);
}

void TestTabTrack::pushMax()
{
    for (int i = 0; i < 10; i++)
    {
        _tab->pushBookmark(WBookmarkTrack(WTrack(QString::number(i))));
    }

    QCOMPARE(text(), QString("23456789"));

    QCOMPARE(_tab->currentIndex(), 7);

    QCOMPARE(_tab->source(), QString("9"));

    _tab->setCurrentIndex(0);

    QCOMPARE(_tab->source(), QString("2"));
}

void TestTabTrack::clear()
{
    _tab->clearBookmarks();

    _tab->setPlaylist  (_playlist);
    _tab->setTrackIndex(1);

    _playlist->selectTrack(1);

    QSignalSpy spy(_tab, SIGNAL(countChanged()));

    _tab->clearBookmarks();

    QCOMPARE(spy.count(), 1);

    QCOMPARE(_tab->count       (), 0);
    QCOMPARE(_tab->currentIndex(), -1);

    QVERIFY(_tab->currentBookmark() == NULL);
    QVERIFY(_tab->playlist       () == NULL);

    QCOMPARE(_playlist->selectedCount(), 0);

    // NOTE: The tab does not follow the playlist anymore.
    _playlist->setCurrentIndex(2);

    QCOMPARE(_tab->count(), 0);
}

void TestTabTrack::bookmarks()
{
    _tab->pushBookmark(WBookmarkTrack(WTrack("a")));
    _tab->pushBookmark(WBookmarkTrack(WTrack("b")));

    // NOTE: The list we get doesn't change with the tab.
    QList<WBookmarkTrack> bookmarks = _tab->bookmarks();

    _tab->setCurrentIndex(0);

    QCOMPARE(_tab->currentIndex(), 0);

    _tab->setSource("c");

    QCOMPARE(text(), QString("cb"));

    _tab->pushBookmark(WBookmarkTrack(WTrack("d")));

    QCOMPARE(text(), QString("cd"));

    QCOMPARE(bookmarks.count(), 2);

    QCOMPARE(bookmarks.at(0).source(), QString("a"));
}

//-------------------------------------------------------------------------------------------------

void TestTabTrack::playlist()
{
    QSignalSpy spy(_tab, SIGNAL(playlistChanged()));

    _tab->setPlaylist(_playlist);
    _tab->setPlaylist(_playlist);

    QCOMPARE(spy.count(), 1);

    QCOMPARE(_tab->playlist(), _playlist);

    QCOMPARE(_tab->count(), 0);

    // NOTE: The tab follows the current track.
    _playlist->setCurrentIndex(0);

    QCOMPARE(text(), QString("a"));

    QCOMPARE(_tab->trackIndex(), 0);

    QCOMPARE(_tab->currentTrackPointer(), _playlist->trackPointerAt(0));

    QCOMPARE(_tab->idTrack(), _playlist->idAt(0));

    // NOTE: We replace a track that was not played.
    _playlist->setCurrentIndex(1);

    QCOMPARE(text(), QString("b"));

    _tab->setCurrentTime(1000);

    _playlist->setCurrentIndex(3);

    QCOMPARE(text(), QString("bd"));

    // NOTE: The playlist follows the current bookmark.
    _tab->setPreviousBookmark();

    QCOMPARE(_playlist->currentIndex(), 1);

    QCOMPARE(text(), QString("bd"));

    _tab->setTrackIndex(2);
    _tab->setTrackIndex(9);

    QCOMPARE(_playlist->currentIndex(), 2);

    QCOMPARE(text(), QString("bc"));

    _playlist->setTrackTitle(2, "title");

    QCOMPARE(_tab->title(), QString("title"));

    // NOTE: A track from another playlist.
    WPlaylist playlist;

    playlist.addSource("e");

    playlist.setCurrentIndex(0);

    _tab->setPlaylist(&playlist);

    QCOMPARE(_tab->source(), QString("e"));

    _tab->setPlaylist(NULL);

    QVERIFY(_tab->playlist() == NULL);
}

void TestTabTrack::playlistStack()
{
    QSignalSpy spy(_tab, SIGNAL(stackEnabledChanged()));

    _tab->setStackEnabled(true);
    _tab->setStackEnabled(true);

    QCOMPARE(spy.count(), 1);

    _tab->setPlaylist(_playlist);

    _playlist->setCurrentIndex(0);
    _playlist->setCurrentIndex(1);
    _playlist->setCurrentIndex(2);

    QCOMPARE(text(), QString("abc"));

    // NOTE: Changing the track from the tab replaces the current bookmark.
    _tab->setNextTrack();

    QCOMPARE(text(), QString("abd"));

    QVERIFY(_tab->stackEnabled());
}

void TestTabTrack::playlistFocus()
{
    _tab->setPlaylist  (_playlist);
    _tab->setTrackIndex(0);

    WTabTrack * tab = _tabs->addTab()->toTabTrack();

    tab->setPlaylist(_playlist);

    // NOTE: Only the current tab follows the playlist.
    _playlist->setCurrentIndex(2);

    QCOMPARE(tab ->source(), QString("c"));
    QCOMPARE(_tab->source(), QString("a"));

    _tabs->setCurrentIndex(0);

    QCOMPARE(_playlist->currentIndex(), 0);

    _playlist->setCurrentIndex(1);

    QCOMPARE(tab ->source(), QString("c"));
    QCOMPARE(_tab->source(), QString("b"));

    // NOTE: We can change the track without the focus.
    tab->setTrackIndex(3);

    QCOMPARE(tab->source(), QString("d"));

    QCOMPARE(_playlist->currentIndex(), 1);
}

void TestTabTrack::playlistRemove()
{
    _tab->setPlaylist  (_playlist);
    _tab->setTrackIndex(1);

    _playlist->removeTrack(0);

    QCOMPARE(_tab->trackIndex(), 0);

    _playlist->removeTrack(0);

    // NOTE: We keep the content of the track.
    QCOMPARE(_tab->source(), QString("b"));

    QCOMPARE(_tab->trackIndex(), -1);

    QVERIFY(_tab->currentTrackPointer() == NULL);
    QVERIFY(_tab->playlist           () == NULL);
}

void TestTabTrack::playlistDestroyed()
{
    _tab->setPlaylist  (_playlist);
    _tab->setTrackIndex(1);

    QSignalSpy spy(_tab, SIGNAL(playlistChanged()));

    delete _playlist;

    _playlist = NULL;

    QCOMPARE(spy.count(), 1);

    QVERIFY(_tab->playlist() == NULL);

    QCOMPARE(_tab->source(), QString("b"));
}

void TestTabTrack::playlistFolder()
{
    WLibraryFolder folder;

    folder.setId(71);

    folder.addNewItem(WLibraryItem::Playlist);

    WPlaylist * playlist = folder.createLibraryItemAt(0)->toPlaylist();

    playlist->addSources("a\nb");

    _tab->setPlaylist  (playlist);
    _tab->setTrackIndex(1);

    int id = playlist->idAt(1);

    QCOMPARE(_tab->idFolderRoot(), 71);

    QCOMPARE(_tab->idPlaylist(), playlist->idFull());

    QCOMPARE(_tab->folderIds(), QList<int>() << playlist->id() << id);

    delete playlist;

    QVERIFY(_tab->playlist() == NULL);

    // NOTE: The tab finds its track when the playlist is back.
    playlist = folder.createLibraryItemAt(0)->toPlaylist();

    QCOMPARE(_tab->playlist(), playlist);

    QCOMPARE(_tab->trackIndex(), -1);

    WTrack track("c");

    track.setId(id);

    playlist->addTrack(track);

    QCOMPARE(_tab->trackIndex(), 0);

    QCOMPARE(playlist->currentIndex(), 0);

    _tab->clearBookmarks();
}

void TestTabTrack::playlistFiles()
{
    WLibraryFolder folder;

    folder.setId(72);

    folder.addNewItem(WLibraryItem::Playlist);

    WPlaylist * playlist = folder.createLibraryItemAt(0)->toPlaylist();

    playlist->addSource("a");

    _tab->setPlaylist  (playlist);
    _tab->setTrackIndex(0);

    emit wControllerPlaylist->filesDeleted(QList<int>() << 73);

    QCOMPARE(_tab->playlist(), playlist);

    // NOTE: The files of the folder are the ones of its playlists too.
    emit wControllerPlaylist->filesDeleted(QList<int>() << 72);

    QVERIFY(_tab->playlist() == NULL);

    QVERIFY(_tab->idPlaylist().isEmpty());

    QCOMPARE(_tab->source(), QString("a"));
}

//-------------------------------------------------------------------------------------------------

void TestTabTrack::nextTrack_data()
{
    QTest::addColumn<bool>("feed");
    QTest::addColumn<bool>("cycle");
    QTest::addColumn<int> ("index");
    QTest::addColumn<int> ("previous");
    QTest::addColumn<int> ("next");

    QTest::newRow("first")            << false << false << 0 << 0 << 1;
    QTest::newRow("middle")           << false << false << 1 << 0 << 2;
    QTest::newRow("last")             << false << false << 2 << 1 << 2;
    QTest::newRow("cycle first")      << false << true  << 0 << 2 << 1;
    QTest::newRow("cycle middle")     << false << true  << 1 << 0 << 2;
    QTest::newRow("cycle last")       << false << true  << 2 << 1 << 0;
    QTest::newRow("feed first")       << true  << false << 0 << 1 << 0;
    QTest::newRow("feed middle")      << true  << false << 1 << 2 << 0;
    QTest::newRow("feed last")        << true  << false << 2 << 2 << 1;
    QTest::newRow("feed cycle first") << true  << true  << 0 << 1 << 2;
    QTest::newRow("feed cycle last")  << true  << true  << 2 << 0 << 1;
}

void TestTabTrack::nextTrack()
{
    QFETCH(bool, feed);
    QFETCH(bool, cycle);
    QFETCH(int,  index);
    QFETCH(int,  previous);
    QFETCH(int,  next);

    // NOTE: A feed plays from the last track to the first one.
    WPlaylist * playlist = WPlaylist::create((feed) ? WLibraryItem::PlaylistFeed
                                                    : WLibraryItem::Playlist);

    playlist->addSources("a\nb\nc");

    _tab->setPlaylist  (playlist);
    _tab->setTrackIndex(index);

    if (cycle == false)
    {
        QCOMPARE(_tab->hasPreviousTrack(), (previous != index));
        QCOMPARE(_tab->hasNextTrack    (), (next     != index));
    }

    _tab->setPreviousTrack(cycle);

    QCOMPARE(_tab->trackIndex(), previous);

    _tab->setTrackIndex(index);

    _tab->setNextTrack(cycle);

    QCOMPARE(_tab->trackIndex(), next);

    QCOMPARE(_tab->count(), 1);

    _tab->clearBookmarks();

    delete playlist;
}

//-------------------------------------------------------------------------------------------------

void TestTabTrack::trackPointer()
{
    _tab->setCurrentTrackPointer(NULL);

    QCOMPARE(_tab->count(), 0);

    // NOTE: The tab takes the playlist of the track.
    _tab->setCurrentTrackPointer(_playlist->trackPointerAt(2));

    QCOMPARE(_tab->source(), QString("c"));

    QCOMPARE(_tab->playlist(), _playlist);

    QCOMPARE(_playlist->currentIndex(), 2);
}

void TestTabTrack::copyTrack()
{
    WPlaylist playlist;

    playlist.addSource("e");

    _tab->copyTrackTo(&playlist);

    QCOMPARE(playlist.count(), 1);

    _tab->pushBookmark(WBookmarkTrack(WTrack("f")));

    _tab->copyTrackTo(&playlist);
    _tab->copyTrackTo(&playlist, 0);

    QCOMPARE(playlist.trackSource(0), QString("f"));
    QCOMPARE(playlist.trackSource(1), QString("e"));
    QCOMPARE(playlist.trackSource(2), QString("f"));

    _tab->setSource("");

    _tab->copyTrackTo(&playlist);

    QCOMPARE(playlist.count(), 3);
}

//-------------------------------------------------------------------------------------------------

void TestTabTrack::source()
{
    _tab->pushBookmark(WBookmarkTrack(WTrack("e")));

    QSignalSpy spy(_tab, SIGNAL(currentBookmarkUpdated()));

    _tab->setSource("f");
    _tab->setSource("f");

    QCOMPARE(_tab->source(), QString("f"));

    QCOMPARE(spy.count(), 1);

    _tab->updateBookmark();

    QCOMPARE(spy.count(), 2);

    // NOTE: With a playlist we change its track.
    _tab->setPlaylist  (_playlist);
    _tab->setTrackIndex(1);

    _tab->setSource("g");

    QCOMPARE(_playlist->trackSource(1), QString("g"));

    QCOMPARE(_tab->source(), QString("g"));
}

void TestTabTrack::duration()
{
    _tab->setPlaylist  (_playlist);
    _tab->setTrackIndex(1);

    _tab->setDuration(1000);
    _tab->setDuration(1000);

    QCOMPARE(_tab->duration(), 1000);

    QCOMPARE(_playlist->trackDuration(1), 1000);

    _tab->setDuration(-1);

    QCOMPARE(_tab->duration(), -1);

    QCOMPARE(_playlist->trackDuration(1), 1000);
}

void TestTabTrack::time()
{
    _tab->pushBookmark(WBookmarkTrack(WTrack("a")));

    QSignalSpy spy(_tab, SIGNAL(currentBookmarkUpdated()));

    _tab->setCurrentTime(1000);
    _tab->setCurrentTime(1000);

    QCOMPARE(spy.count(), 1);

    QCOMPARE(_tab->currentTime(), 1000);

    // NOTE: Each bookmark has its own time.
    _tab->pushBookmark(WBookmarkTrack(WTrack("b")));

    QCOMPARE(_tab->currentTime(), -1);

    _tab->setPreviousBookmark();

    QCOMPARE(_tab->currentTime(), 1000);
}

void TestTabTrack::subtitle()
{
    _tab->pushBookmark(WBookmarkTrack(WTrack("a")));

    QSignalSpy spy(_tab, SIGNAL(currentBookmarkUpdated()));

    _tab->setSubtitle("subtitle");
    _tab->setSubtitle("subtitle");

    QCOMPARE(spy.count(), 1);

    QCOMPARE(_tab->subtitle(), QString("subtitle"));
}

void TestTabTrack::coverShot()
{
    WTrack track("a");

    track.setCover("cover");

    _tab->pushBookmark(WBookmarkTrack(track));

    QCOMPARE(_tab->coverShot(), QString("cover"));

    // NOTE: We have no shot without a player.
    _tab->setCurrentTime(1000);

    QCOMPARE(_tab->coverShot(), QString("cover"));

    QVERIFY(_tab->videoShot().isEmpty());
}

void TestTabTrack::type()
{
    QList<WTrack::Type> types = QList<WTrack::Type>() << WTrack::Live << WTrack::Hub
                                                      << WTrack::Channel << WTrack::Interactive
                                                      << WTrack::Lite;

    foreach (WTrack::Type type, types)
    {
        WTrack track("a");

        track.setType(type);

        _tab->pushBookmark(WBookmarkTrack(track));

        QCOMPARE(_tab->type(), type);

        QCOMPARE(_tab->isLive       (), (type == WTrack::Live));
        QCOMPARE(_tab->isHub        (), (type == WTrack::Hub));
        QCOMPARE(_tab->isChannel    (), (type == WTrack::Channel));
        QCOMPARE(_tab->isInteractive(), (type == WTrack::Interactive));
        QCOMPARE(_tab->isLite       (), (type == WTrack::Lite));
    }
}

//-------------------------------------------------------------------------------------------------

void TestTabTrack::loadTrack()
{
    TestServer server;
    TestLoader loader(server.url(""));

    server.add("/track/a", "title: title\ncover: cover\n");

    _tab->pushBookmark(WBookmarkTrack(WTrack("http://test.gg/track/a", WTrack::Default)));

    QVERIFY(_tab->isDefault());

    // NOTE: Without a playlist the tab loads the track by itself.
    _tab->loadTrack();

    QTRY_COMPARE(_tab->title(), QString("title"));

    QCOMPARE(_tab->cover(), QString("cover"));

    QVERIFY(_tab->isLoaded());

    server.add("/track/a", "title: other\n");

    _tab->reloadTrack();

    QTRY_COMPARE(_tab->title(), QString("other"));

    // NOTE: A media has nothing to load.
    _tab->pushBookmark(WBookmarkTrack(WTrack("http://a.gg/a.mp4")));

    _tab->loadTrack();

    QCOMPARE(_tab->source(), QString("http://a.gg/a.mp4"));

    QCOMPARE(server.requests.count(), 2);

    // NOTE: With a playlist we load its track.
    _playlist->addTrack(WTrack("http://test.gg/track/a", WTrack::Default));

    _tab->setPlaylist  (_playlist);
    _tab->setTrackIndex(4);

    _tab->loadTrack();

    QTRY_COMPARE(_playlist->trackTitle(4), QString("other"));

    QCOMPARE(_tab->title(), QString("other"));
}

//-------------------------------------------------------------------------------------------------

void TestTabTrack::toVbml()
{
    WTrack track("http://a.gg");

    track.setTitle("title");

    _tab->pushBookmark(WBookmarkTrack(track));

    _tab->setCurrentTime(1000);

    QString text = WControllerPlaylist::vbml() + "type: track\n\norigin: http://a.gg\n\n"
                                                 "title: title\n";

    QCOMPARE(_tab->toVbml(), text + "\ncurrentTime: 1000\n");

    QCOMPARE(_tab->toVbml(QString(), -2), text);
}

//-------------------------------------------------------------------------------------------------

void TestTabTrack::save()
{
    WLibraryFolder folder;

    folder.setId(74);

    folder.addNewItem(WLibraryItem::Playlist);

    WPlaylist * playlist = folder.createLibraryItemAt(0)->toPlaylist();

    playlist->addSource("c");

    WTrack track("http://a.gg?b&c");

    track.setType    (WTrack::Live);
    track.setTitle   ("<title>");
    track.setCover   ("cover");
    track.setAuthor  (QString::fromUtf8("é"));
    track.setFeed    ("feed");
    track.setDuration(1000);
    track.setDate    (QDateTime(QDate(2026, 1, 2), QTime(3, 4, 5)));

    _tab->pushBookmark(WBookmarkTrack(track));

    _tab->setCurrentTime(500);
    _tab->setSubtitle   ("subtitle");

    _tab->pushBookmark(WBookmarkTrack(*playlist->trackPointerAt(0)));

    _tab->setPreviousBookmark();

    _tabs->setId(10);

    _tab->setSaveEnabled(true);

    QVERIFY(_tab->save(true));

    WTabsTrack tabs;

    tabs.setId(10);

    WTabTrack * tab = tabs.addTab()->toTabTrack();

    QCOMPARE(tab->id(), _tab->id());

    QVERIFY(tab->load(true));

    QCOMPARE(tab->count       (), 2);
    QCOMPARE(tab->currentIndex(), 0);
    QCOMPARE(tab->currentTime (), 500);
    QCOMPARE(tab->subtitle    (), QString("subtitle"));

    QCOMPARE(tab->trackData(), _tab->trackData());

    // NOTE: The tab finds its playlist.
    tab->setNextBookmark();

    QCOMPARE(tab->playlist(), playlist);

    QCOMPARE(tab->currentTrackPointer(), playlist->trackPointerAt(0));

    // NOTE: The folder deletes its playlist.
    _tab->clearBookmarks();
    tab ->clearBookmarks();
}

void TestTabTrack::saveInvalid()
{
    QString path = wControllerPlaylist->pathStorageTabs() + "/11";

    WControllerFile::createFolder(path);

    path += "/1.xml";

    WControllerFile::writeFile(path, "<Test><version>" + Sk::versionSky().toUtf8()
                                     + "</version><tabTrack></tabTrack></Test>");

    _tabs->setId(11);

    QTest::ignoreMessage(QtWarningMsg,
                         qPrintable("WTabTrackRead::extract: Invalid file " + path + '.'));

    QVERIFY(_tab->load(true));

    QCOMPARE(_tab->count(), 0);

    WControllerFile::writeFile(path, "");

    QVERIFY(_tab->load(true));

    QCOMPARE(_tab->count(), 0);
}

void TestTabTrack::savePatch()
{
    QString path = wControllerPlaylist->pathStorageTabs() + "/12";

    WControllerFile::createFolder(path);

    WControllerFile::writeFile(path + "/1.xml",
                               "<Test>\n"
                               "    <version>2.0.0-5</version>\n"
                               "    <tabTrack>\n"
                               "        <currentIndex>0</currentIndex>\n"
                               "        <bookmarks>\n"
                               "            <bookmark>\n"
                               "                <id>1</id>\n"
                               "                <idPlaylist/>\n"
                               "                <idTrack>-1</idTrack>\n"
                               "                <state>2</state>\n"
                               "                <source>http://a.gg</source>\n"
                               "                <title>a</title>\n"
                               "                <cover></cover>\n"
                               "                <author></author>\n"
                               "                <feed></feed>\n"
                               "                <duration>1000</duration>\n"
                               "                <date></date>\n"
                               "                <quality>1</quality>\n"
                               "                <videoShot></videoShot>\n"
                               "                <currentTime>-1</currentTime>\n"
                               "                <subtitle></subtitle>\n"
                               "            </bookmark>\n"
                               "        </bookmarks>\n"
                               "    </tabTrack>\n"
                               "</Test>\n");

    _tabs->setId(12);

    QTest::ignoreMessage(QtWarningMsg, "WTabTrack_patch: Patching.");

    QTest::ignoreMessage(QtWarningMsg,
                         qPrintable("WTabTrackRead::extract: Invalid file " + path + "/1.xml."));

    QVERIFY(_tab->load(true));

    // FIXME: The patch looks for a '<tabs>' element that is not in this file, so the type is
    //        missing and the tab is empty.
    QEXPECT_FAIL("", "Patch", Continue);

    QCOMPARE(_tab->source(), QString("http://a.gg"));
}

W_TEST(TestTabTrack)

#include "TestTabTrack.moc"
