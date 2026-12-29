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

// Qt includes
#include <QPainter>

// Sk includes
#include <WBarcodeWriter>
#include <WControllerPlaylist>
#include <WDeclarativeImage>
#include <WDeclarativePlayer>
#include <WDeclarativeScanner>

// Test includes
#include <Test.h>
#include <TestItem.h>
#include <TestPlayerBackend.h>

//-------------------------------------------------------------------------------------------------
// TestDeclarativeScanner
//-------------------------------------------------------------------------------------------------

class TestDeclarativeScanner : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void init   ();
    void cleanup();

    void properties();

    void scanPlayer();
    void scanCover ();
    void scanSize  ();
    void scanFalse ();

    void scanCount   ();
    void scanNone    ();
    void scanDuration();
    void scanHide    ();

    void clear       ();
    void deletePlayer();
    void deleteCover ();

private: // Functions
    // NOTE: A white image with a code, or without when we have no text.
    QImage create(const QString & text);

    bool compare(const QPointF & pointA, const QPointF & pointB);

private: // Variables
    TestItem * _view;

    WDeclarativePlayer * _player;
    WDeclarativeImage  * _cover;

    WDeclarativeScanner * _scanner;

    TestPlayerBackend * _backend;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

QImage TestDeclarativeScanner::create(const QString & text)
{
    QImage image(400, 300, QImage::Format_RGB32);

    image.fill(Qt::white);

    if (text.isEmpty()) return image;

    // NOTE: This one is 25x25 with its margins.
    QImage code = WBarcodeWriter::write(text, WBarcodeWriter::Text, QString(), 2).image;

    QPainter painter(&image);

    painter.drawImage(QRect(150, 100, 100, 100), code);

    return image;
}

// NOTE: The position can be off by a few pixels.
bool TestDeclarativeScanner::compare(const QPointF & pointA, const QPointF & pointB)
{
    return ((pointA - pointB).manhattanLength() < 7);
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestDeclarativeScanner::initTestCase()
{
    if (WControllerPlaylist::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER(WControllerPlaylist);
    }
}

void TestDeclarativeScanner::init()
{
    _view = new TestItem(200, 150);

    _player  = new WDeclarativePlayer;
    _cover   = new WDeclarativeImage;
    _scanner = new WDeclarativeScanner;

    _view->add(_player,  200, 150);
    _view->add(_cover,   200, 150);
    _view->add(_scanner, 200, 150);

    _backend = new TestPlayerBackend;

    _backend->image = create("a");

    _player->setBackend(_backend);
}

void TestDeclarativeScanner::cleanup()
{
    delete _scanner;
    delete _cover;
    delete _player;
    delete _view;
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeScanner::properties()
{
    QCOMPARE(_scanner->interval(),  20);
    QCOMPARE(_scanner->duration(), 300);

    QSignalSpy spyPlayer  (_scanner, SIGNAL(playerChanged  ()));
    QSignalSpy spyCover   (_scanner, SIGNAL(coverChanged   ()));
    QSignalSpy spyInterval(_scanner, SIGNAL(intervalChanged()));
    QSignalSpy spyDuration(_scanner, SIGNAL(durationChanged()));

    for (int i = 0; i < 2; i++)
    {
        _scanner->setPlayer(_player);
        _scanner->setCover (_cover);

        _scanner->setInterval(10);
        _scanner->setDuration(100);
    }

    QCOMPARE(_scanner->player(), _player);
    QCOMPARE(_scanner->cover (), _cover);

    QCOMPARE(_scanner->interval(), 10);
    QCOMPARE(_scanner->duration(), 100);

    QCOMPARE(spyPlayer  .count(), 1);
    QCOMPARE(spyCover   .count(), 1);
    QCOMPARE(spyInterval.count(), 1);
    QCOMPARE(spyDuration.count(), 1);
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeScanner::scanPlayer()
{
    QSignalSpy spy(_scanner, SIGNAL(loaded()));

    _scanner->setPlayer(_player);

    QVERIFY(_scanner->scanFrame(200, 150));

    QTRY_COMPARE(spy.count(), 1);

    QCOMPARE(_scanner->text(), QString("a"));

    QVERIFY(compare(_scanner->rect().topLeft    (), QPointF(158, 108)));
    QVERIFY(compare(_scanner->rect().bottomRight(), QPointF(242, 192)));

    QVERIFY(compare(_scanner->topLeft    (), QPointF(158, 108)));
    QVERIFY(compare(_scanner->topRight   (), QPointF(242, 108)));
    QVERIFY(compare(_scanner->bottomLeft (), QPointF(158, 192)));
    QVERIFY(compare(_scanner->bottomRight(), QPointF(242, 192)));
}

// NOTE: The image is twice smaller in the item, and we scan it before the player.
void TestDeclarativeScanner::scanCover()
{
    QSignalSpy spy(_scanner, SIGNAL(loaded()));

    _cover->applyImage(create("b"));

    // NOTE: This updates the rectangle.
    _view->grabWindow();

    _scanner->setPlayer(_player);
    _scanner->setCover (_cover);

    QVERIFY(_scanner->scanFrame(100, 75));

    QTRY_COMPARE(spy.count(), 1);

    QCOMPARE(_scanner->text(), QString("b"));

    QVERIFY(compare(_scanner->topLeft    (), QPointF( 79, 54)));
    QVERIFY(compare(_scanner->bottomRight(), QPointF(121, 96)));

    // NOTE: We scan the player when the cover is hidden.
    _cover->setVisible(false);

    QVERIFY(_scanner->scanFrame(200, 150));

    QTRY_COMPARE(spy.count(), 2);

    QCOMPARE(_scanner->text(), QString("a"));
}

void TestDeclarativeScanner::scanSize()
{
    QSignalSpy spy(_scanner, SIGNAL(loaded()));

    _scanner->setPlayer(_player);

    // NOTE: This is next to the code.
    QVERIFY(_scanner->scanFrame(140, 150));

    QTRY_COMPARE(spy.count(), 1);

    QVERIFY(_scanner->text().isEmpty());

    QVERIFY(_scanner->scanFrame(140, 150, 60));

    QTRY_COMPARE(spy.count(), 2);

    QCOMPARE(_scanner->text(), QString("a"));
}

void TestDeclarativeScanner::scanFalse()
{
    QSignalSpy spy(_scanner, SIGNAL(loaded()));

    QVERIFY(_scanner->scanFrame(200, 150) == false);

    _scanner->setPlayer(_player);

    QVERIFY(_scanner->scanFrame(500, 150)       == false);
    QVERIFY(_scanner->scanFrame(500, 150, 1, 5) == false);

    _player->setVisible(false);

    QVERIFY(_scanner->scanFrame(200, 150) == false);

    _scanner->setCover(_cover);

    // NOTE: The cover is empty.
    QVERIFY(_scanner->scanFrame(100, 75) == false);
}

//-------------------------------------------------------------------------------------------------

// NOTE: The code is not in the first frame.
void TestDeclarativeScanner::scanCount()
{
    QSignalSpy spy(_scanner, SIGNAL(loaded()));

    _backend->image = create(QString());

    _scanner->setPlayer(_player);

    _scanner->setDuration(5000);

    QVERIFY(_scanner->scanFrame(200, 150, 1, 100));

    _backend->image = create("a");

    QTRY_COMPARE(spy.count(), 1);

    QCOMPARE(_scanner->text(), QString("a"));
}

void TestDeclarativeScanner::scanNone()
{
    QSignalSpy spy(_scanner, SIGNAL(loaded()));

    _backend->image = create(QString());

    _scanner->setPlayer(_player);

    _scanner->setInterval(1);
    _scanner->setDuration(5000);

    QVERIFY(_scanner->scanFrame(200, 150, 1, 3));

    QTRY_COMPARE(spy.count(), 1);

    QVERIFY(_scanner->text().isEmpty());

    QCOMPARE(_scanner->rect(), QRectF());
}

void TestDeclarativeScanner::scanDuration()
{
    QSignalSpy spy(_scanner, SIGNAL(loaded()));

    _backend->image = create(QString());

    _scanner->setPlayer(_player);

    _scanner->setInterval(5000);
    _scanner->setDuration(20);

    QVERIFY(_scanner->scanFrame(200, 150, 1, 3));

    QTRY_COMPARE(spy.count(), 1);

    QVERIFY(_scanner->text().isEmpty());
}

void TestDeclarativeScanner::scanHide()
{
    QSignalSpy spy(_scanner, SIGNAL(loaded()));

    _backend->image = create(QString());

    _scanner->setPlayer(_player);

    _scanner->setDuration(5000);

    QVERIFY(_scanner->scanFrame(200, 150, 1, 100));

    _player->setVisible(false);

    QTRY_COMPARE(spy.count(), 1);

    QVERIFY(_scanner->text().isEmpty());
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeScanner::clear()
{
    QSignalSpy spy(_scanner, SIGNAL(loaded()));

    _scanner->setPlayer(_player);

    QVERIFY(_scanner->scanFrame(200, 150, 1, 5));

    _scanner->setPlayer(NULL);

    QCOMPARE(spy.count(), 1);

    QTest::qWait(20);

    // NOTE: We don't get the result.
    QCOMPARE(spy.count(), 1);

    QVERIFY(_scanner->text().isEmpty());
}

void TestDeclarativeScanner::deletePlayer()
{
    _scanner->setPlayer(_player);

    QVERIFY(_scanner->scanFrame(200, 150, 1, 5));

    delete _player;

    _player = NULL;

    QVERIFY(_scanner->player() == NULL);

    QVERIFY(_scanner->scanFrame(200, 150) == false);
}

void TestDeclarativeScanner::deleteCover()
{
    _scanner->setCover(_cover);

    delete _cover;

    _cover = NULL;

    QVERIFY(_scanner->cover() == NULL);
}

W_TEST(TestDeclarativeScanner)

#include "TestDeclarativeScanner.moc"
