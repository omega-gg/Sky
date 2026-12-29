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
#include <WBarcodeWriter>
#include <WBookmarkTrack>
#include <WControllerPlaylist>
#include <WHookOutputBarcode>
#include <WPlayer>
#include <WTabTrack>
#include <WTabsTrack>

// Test includes
#include <Test.h>
#include <TestPlayerBackend.h>

//-------------------------------------------------------------------------------------------------
// TestHookBarcode
//-------------------------------------------------------------------------------------------------

class TestHookBarcode : public WHookOutputBarcode
{
public:
    TestHookBarcode(WAbstractBackend * backend) : WHookOutputBarcode(backend) {}

public: // Protected functions
    using WHookOutputBarcode::getSource;
};

//-------------------------------------------------------------------------------------------------
// TestHookOutputBarcode
//-------------------------------------------------------------------------------------------------

class TestHookOutputBarcode : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void init   ();
    void cleanup();

    void getSource      ();
    void getSourcePlayer();

private: // Variables
    TestPlayerBackend * _backend;

    TestHookBarcode * _hook;
};

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestHookOutputBarcode::initTestCase()
{
    if (WControllerPlaylist::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER(WControllerPlaylist);
    }
}

void TestHookOutputBarcode::init()
{
    _backend = new TestPlayerBackend;

    _hook = new TestHookBarcode(_backend);
}

void TestHookOutputBarcode::cleanup()
{
    delete _backend;
}

//-------------------------------------------------------------------------------------------------

void TestHookOutputBarcode::getSource()
{
    // NOTE: We have no player.
    QCOMPARE(_hook->getSource("https://a.gg"), QString("https://a.gg"));
}

void TestHookOutputBarcode::getSourcePlayer()
{
    WTabsTrack tabs;

    WTabTrack * tab = tabs.addTab()->toTabTrack();

    WPlayer * player = new WPlayer;

    player->setBackend(_backend);
    player->setTabs   (&tabs);

    // NOTE: We have no track.
    QCOMPARE(_hook->getSource("https://a.gg"), QString("https://a.gg"));

    WTrack track("https://a.gg");

    track.setTitle("title");

    tab->pushBookmark(WBookmarkTrack(track));

    QVERIFY(player->toVbml().contains("title: title"));

    QCOMPARE(_hook->getSource("https://a.gg"),
             WBarcodeWriter::encode(player->toVbml(), WBarcodeWriter::Vbml));

    // NOTE: The player deletes its backend.
    delete player;

    _backend = NULL;
}

W_TEST(TestHookOutputBarcode)

#include "TestHookOutputBarcode.moc"
