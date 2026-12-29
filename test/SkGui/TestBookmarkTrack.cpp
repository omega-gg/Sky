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
#include <WPlaylist>
#include <WTabTrack>

// Test includes
#include <Test.h>

//-------------------------------------------------------------------------------------------------
// TestBookmarkTrack
//-------------------------------------------------------------------------------------------------

class TestBookmarkTrack : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void properties();
    void playlist  ();
    void update    ();
    void remove    ();
    void clear     ();
    void destroyed ();
    void copy      ();

    void toVbml();

private: // Functions
    WTrack create() const;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

WTrack TestBookmarkTrack::create() const
{
    WTrack track("http://a.gg", WTrack::Loaded);

    track.setType    (WTrack::Live);
    track.setTitle   ("title");
    track.setCover   ("cover");
    track.setAuthor  ("author");
    track.setFeed    ("feed");
    track.setDuration(1000);
    track.setDate    (QDateTime(QDate(2026, 1, 2), QTime(3, 4, 5)));

    return track;
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestBookmarkTrack::initTestCase()
{
    if (WControllerPlaylist::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER(WControllerPlaylist);
    }
}

void TestBookmarkTrack::properties()
{
    WBookmarkTrack bookmark;

    QCOMPARE(bookmark.id          (), -1);
    QCOMPARE(bookmark.idTrack     (), -1);
    QCOMPARE(bookmark.idFolderRoot(), -1);
    QCOMPARE(bookmark.duration    (), -1);
    QCOMPARE(bookmark.currentTime (), -1);

    QCOMPARE(bookmark.type(), WTrack::Track);

    QVERIFY(bookmark.isDefault());

    QVERIFY(bookmark.isValid  () == false);
    QVERIFY(bookmark.isCurrent() == false);

    QVERIFY(bookmark.parentTab() == NULL);
    QVERIFY(bookmark.playlist () == NULL);
    QVERIFY(bookmark.track    () == NULL);

    bookmark.setTrack(create());

    QCOMPARE(bookmark.type    (), WTrack::Live);
    QCOMPARE(bookmark.state   (), WTrack::Loaded);
    QCOMPARE(bookmark.source  (), QString("http://a.gg"));
    QCOMPARE(bookmark.title   (), QString("title"));
    QCOMPARE(bookmark.cover   (), QString("cover"));
    QCOMPARE(bookmark.author  (), QString("author"));
    QCOMPARE(bookmark.feed    (), QString("feed"));
    QCOMPARE(bookmark.duration(), 1000);
    QCOMPARE(bookmark.date    (), create().date());

    QVERIFY(bookmark.videoShot().isEmpty());
    QVERIFY(bookmark.subtitle ().isEmpty());

    QVERIFY(bookmark.isValid ());
    QVERIFY(bookmark.isLoaded());

    QVERIFY(bookmark.isLoading() == false);

    QCOMPARE(bookmark.toTrackData(), create().toMap());
}

void TestBookmarkTrack::playlist()
{
    WLibraryFolder folder;

    folder.setId(70);

    folder.addNewItem(WLibraryItem::Playlist);

    WPlaylist * playlist = folder.createLibraryItemAt(0)->toPlaylist();

    playlist->addSources("http://a.gg\nhttp://b.gg");

    WBookmarkTrack bookmark(*playlist->trackPointerAt(1));

    QCOMPARE(bookmark.playlist(), playlist);

    QCOMPARE(bookmark.track(), playlist->trackPointerAt(1));

    QCOMPARE(bookmark.idTrack     (), playlist->idAt(1));
    QCOMPARE(bookmark.idFolderRoot(), 70);

    QCOMPARE(bookmark.idPlaylist(), playlist->idFull());

    // NOTE: This is the path of the track from the root folder.
    QCOMPARE(bookmark.folderIds(), QList<int>() << playlist->id() << playlist->idAt(1));
}

void TestBookmarkTrack::update()
{
    WPlaylist playlist;

    playlist.addSources("http://a.gg\nhttp://b.gg");

    WBookmarkTrack bookmark(*playlist.trackPointerAt(1));

    playlist.setTrackTitle(0, "a");

    QVERIFY(bookmark.title().isEmpty());

    playlist.setTrackTitle   (1, "b");
    playlist.setTrackCover   (1, "cover");
    playlist.setTrackDuration(1, 1000);

    QCOMPARE(bookmark.title   (), QString("b"));
    QCOMPARE(bookmark.cover   (), QString("cover"));
    QCOMPARE(bookmark.duration(), 1000);

    playlist.moveTrack(1, 0);

    playlist.setTrackTitle(0, "c");

    QCOMPARE(bookmark.title(), QString("c"));
}

void TestBookmarkTrack::remove()
{
    WPlaylist playlist;

    playlist.addSources("http://a.gg\nhttp://b.gg\nhttp://c.gg");

    WBookmarkTrack bookmark(*playlist.trackPointerAt(1));

    playlist.removeTrack(0);
    playlist.removeTrack(1);

    QCOMPARE(bookmark.playlist(), &playlist);

    // NOTE: We keep the content when the track is removed.
    playlist.removeTrack(0);

    QVERIFY(bookmark.playlist() == NULL);
    QVERIFY(bookmark.track   () == NULL);

    QCOMPARE(bookmark.idTrack(), -1);

    QCOMPARE(bookmark.source(), QString("http://b.gg"));
}

void TestBookmarkTrack::clear()
{
    WPlaylist playlist;

    playlist.addSource("http://a.gg");

    WBookmarkTrack bookmark(*playlist.trackPointerAt(0));

    playlist.clearTracks();

    QVERIFY(bookmark.playlist() == NULL);
    QVERIFY(bookmark.track   () == NULL);

    QCOMPARE(bookmark.source(), QString("http://a.gg"));
}

void TestBookmarkTrack::destroyed()
{
    WPlaylist * playlist = new WPlaylist;

    playlist->addSource("http://a.gg");

    WBookmarkTrack bookmark(*playlist->trackPointerAt(0));

    int id = playlist->idAt(0);

    delete playlist;

    QVERIFY(bookmark.playlist() == NULL);
    QVERIFY(bookmark.track   () == NULL);

    // NOTE: We keep the id to find the track later.
    QCOMPARE(bookmark.idTrack(), id);

    QCOMPARE(bookmark.source(), QString("http://a.gg"));
}

void TestBookmarkTrack::copy()
{
    WPlaylist playlist;

    playlist.addSources("http://a.gg\nhttp://b.gg");

    WBookmarkTrack bookmark(*playlist.trackPointerAt(0));

    WBookmarkTrack other(bookmark);

    QVERIFY(other == bookmark);

    playlist.setTrackTitle(0, "a");

    QCOMPARE(other.title(), QString("a"));

    QVERIFY(other == bookmark);

    other.setTrack(*playlist.trackPointerAt(1));

    QCOMPARE(other.source(), QString("http://b.gg"));

    QVERIFY((other == bookmark) == false);

    {
        WBookmarkTrack temporary(bookmark);

        other = temporary;
    }

    playlist.setTrackTitle(0, "b");

    QCOMPARE(other.title(), QString("b"));
}

//-------------------------------------------------------------------------------------------------

void TestBookmarkTrack::toVbml()
{
    WBookmarkTrack bookmark(create());

    QString text = WControllerPlaylist::vbml() + "type: live\n\n";

    QString content = "title: title\n\n"
                      "cover: cover\n\n"
                      "author: author\n\n"
                      "feed: feed\n\n"
                      "duration: 1000\n\n";

    QString date = "date: 2026-01-02T03:04:05\n";

    QCOMPARE(bookmark.toVbml(), text + "origin: http://a.gg\n\n" + content + date);

    QCOMPARE(bookmark.toVbml("http://b.gg", 500), text + "origin: http://b.gg\n\n" + content
                                                  + "currentTime: 500\n\n" + date);

    // NOTE: We never share the path of a file.
    QCOMPARE(bookmark.toVbml("file:///a.mp4", -2), text + content + date);

    WBookmarkTrack file(WTrack("file:///a.mp4"));

    QCOMPARE(file.toVbml(), WControllerPlaylist::vbml() + "type: track\n");
}

W_TEST(TestBookmarkTrack)

#include "TestBookmarkTrack.moc"
