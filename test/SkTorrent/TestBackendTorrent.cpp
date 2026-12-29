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
#include <WAbstractHook>
#include <WBackendTorrent>
#include <WControllerFile>
#include <WControllerMedia>
#include <WControllerPlaylist>
#include <WControllerTorrent>

// Test includes
#include <Test.h>

//-------------------------------------------------------------------------------------------------
// BackendHook
//-------------------------------------------------------------------------------------------------

class BackendHook : public WBackendTorrent
{
public: // Protected functions
    using WBackendTorrent::createHook;
};

//-------------------------------------------------------------------------------------------------
// TestBackendTorrent
//-------------------------------------------------------------------------------------------------

class TestBackendTorrent : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void createHook();
};

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestBackendTorrent::initTestCase()
{
    if (WControllerPlaylist::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER(WControllerPlaylist);
    }

    if (WControllerMedia::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER(WControllerMedia);
    }

    if (WControllerTorrent::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER_1(WControllerTorrent, wControllerFile->pathStorage() + "/torrents");
    }
}

//-------------------------------------------------------------------------------------------------

void TestBackendTorrent::createHook()
{
    BackendHook backend;

    WAbstractHook * hook = backend.createHook(&backend);

    QCOMPARE(hook->backend(), &backend);

    QVERIFY(hook->check("http://a.gg/a.torrent"));
    QVERIFY(hook->check("magnet:?a"));

    QVERIFY(hook->check("http://a.gg/a.mp4") == false);
}

W_TEST(TestBackendTorrent)

#include "TestBackendTorrent.moc"
