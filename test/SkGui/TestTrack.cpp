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
#include <WTrack>

// Test includes
#include <Test.h>

Q_DECLARE_METATYPE(WTrack::Type)

class TestTrack : public QObject
{
    Q_OBJECT

private slots:
    void properties();

    void state();

    void type_data();
    void type();

    void compare();

    void applyDataTo();

    void toMap ();
    void toVbml();

private: // Functions
    WTrack create() const;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

WTrack TestTrack::create() const
{
    WTrack track("http://a.gg", WTrack::Default);

    track.setId      (1);
    track.setType    (WTrack::Live);
    track.setTitle   (" a  b ");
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

void TestTrack::properties()
{
    WTrack track;

    QVERIFY(track.isValid() == false);

    QCOMPARE(track.id      (), -1);
    QCOMPARE(track.type    (), WTrack::Track);
    QCOMPARE(track.state   (), WTrack::Loaded);
    QCOMPARE(track.duration(), -1);

    QVERIFY(track.date().isValid() == false);

    QVERIFY(track.playlist() == NULL);

    track = create();

    QVERIFY(track.isValid());

    // NOTE: The title is always simplified.
    QCOMPARE(track.id      (), 1);
    QCOMPARE(track.type    (), WTrack::Live);
    QCOMPARE(track.state   (), WTrack::Default);
    QCOMPARE(track.source  (), QString("http://a.gg"));
    QCOMPARE(track.title   (), QString("a b"));
    QCOMPARE(track.cover   (), QString("cover"));
    QCOMPARE(track.author  (), QString("author"));
    QCOMPARE(track.feed    (), QString("feed"));
    QCOMPARE(track.duration(), 1000);
    QCOMPARE(track.date    (), QDateTime(QDate(2026, 1, 2), QTime(3, 4, 5)));

    track.setSource("");

    QVERIFY(track.isValid() == false);
}

void TestTrack::state()
{
    WTrack track;

    track.setState(WTrack::Default);

    QVERIFY(track.isDefault());

    QVERIFY(track.isLoading() == false);
    QVERIFY(track.isLoaded () == false);

    track.setState(WTrack::Loading);

    QVERIFY(track.isLoading());

    QVERIFY(track.isLoaded() == false);

    // NOTE: The track is loaded when we only miss the cover.
    track.setState(WTrack::LoadCover);

    QVERIFY(track.isLoaded());
}

//-------------------------------------------------------------------------------------------------

void TestTrack::type_data()
{
    QTest::addColumn<WTrack::Type>("type");
    QTest::addColumn<QString>("string");

    QTest::newRow("track")       << WTrack::Track       << "track";
    QTest::newRow("live")        << WTrack::Live        << "live";
    QTest::newRow("hub")         << WTrack::Hub         << "hub";
    QTest::newRow("channel")     << WTrack::Channel     << "channel";
    QTest::newRow("interactive") << WTrack::Interactive << "interactive";
}

void TestTrack::type()
{
    QFETCH(WTrack::Type, type);
    QFETCH(QString,      string);

    QCOMPARE(WTrack::typeToString  (type),   string);
    QCOMPARE(WTrack::typeFromString(string), type);

    QCOMPARE(WTrack::typeFromString("none"), WTrack::Unknown);

    WTrack track;

    track.setType(type);

    QCOMPARE(track.isLive       (), type == WTrack::Live);
    QCOMPARE(track.isHub        (), type == WTrack::Hub);
    QCOMPARE(track.isChannel    (), type == WTrack::Channel);
    QCOMPARE(track.isInteractive(), type == WTrack::Interactive);

    QVERIFY(track.isLite() == false);

    track.setType(WTrack::Lite);

    QVERIFY(track.isLite());
}

//-------------------------------------------------------------------------------------------------

void TestTrack::compare()
{
    WTrack track = create();
    WTrack other = track;

    QVERIFY(other == track);

    other.setTitle("other");

    QVERIFY((other == track) == false);

    QCOMPARE(track.title(), QString("a b"));

    other = track;

    QVERIFY(other == track);
}

void TestTrack::applyDataTo()
{
    WTrack track = create();

    WTrack other("other");

    track.applyDataTo(&other);

    // NOTE: The id, the state and the source don't change.
    QCOMPARE(other.id    (), -1);
    QCOMPARE(other.state (), WTrack::Loaded);
    QCOMPARE(other.source(), QString("other"));

    QCOMPARE(other.type    (), WTrack::Live);
    QCOMPARE(other.title   (), QString("a b"));
    QCOMPARE(other.cover   (), QString("cover"));
    QCOMPARE(other.author  (), QString("author"));
    QCOMPARE(other.feed    (), QString("feed"));
    QCOMPARE(other.duration(), 1000);
    QCOMPARE(other.date    (), track.date());

    // NOTE: The empty values are not applied.
    WTrack empty;

    empty.setType(WTrack::Unknown);

    empty.applyDataTo(&track);

    QVERIFY(track == create());
}

//-------------------------------------------------------------------------------------------------

void TestTrack::toMap()
{
    QVariantMap map = create().toMap();

    QCOMPARE(map.count(), 10);

    QCOMPARE(map.value("id")      .toInt     (), 1);
    QCOMPARE(map.value("type")    .toInt     (), static_cast<int> (WTrack::Live));
    QCOMPARE(map.value("state")   .toInt     (), static_cast<int> (WTrack::Default));
    QCOMPARE(map.value("source")  .toString  (), QString("http://a.gg"));
    QCOMPARE(map.value("title")   .toString  (), QString("a b"));
    QCOMPARE(map.value("cover")   .toString  (), QString("cover"));
    QCOMPARE(map.value("author")  .toString  (), QString("author"));
    QCOMPARE(map.value("feed")    .toString  (), QString("feed"));
    QCOMPARE(map.value("duration").toInt     (), 1000);
    QCOMPARE(map.value("date")    .toDateTime(), create().date());
}

void TestTrack::toVbml()
{
    QString text = WControllerPlaylist::vbml();

    QCOMPARE(create().toVbml(), text + "type: live\n"
                                       "\n"
                                       "origin: http://a.gg\n"
                                       "\n"
                                       "title: a b\n"
                                       "\n"
                                       "cover: cover\n"
                                       "\n"
                                       "author: author\n"
                                       "\n"
                                       "feed: feed\n"
                                       "\n"
                                       "duration: 1000\n"
                                       "\n"
                                       "date: 2026-01-02T03:04:05\n");

    // NOTE: We never share the path of a file.
    QCOMPARE(WTrack("file:///a.mp4").toVbml(), text + "type: track\n");
}

W_TEST(TestTrack)

#include "TestTrack.moc"
