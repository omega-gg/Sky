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
#include <WActionCue>

// Test includes
#include <Test.h>

//-------------------------------------------------------------------------------------------------
// TestActionCue
//-------------------------------------------------------------------------------------------------

class TestActionCue : public QObject
{
    Q_OBJECT

private slots:
    void init   ();
    void cleanup();

    void start    ();
    void startZero();
    void push     ();
    void chain    ();
    void clear    ();
    void enabled  ();
    void maxCued  ();

public slots:
    void onAction(int id);

private: // Variables
    WActionCue * _cue;

    QList<int> _ids;

    // NOTE: The duration of each action, they don't start the cue with -1.
    int _duration;
};

//-------------------------------------------------------------------------------------------------
// Slots
//-------------------------------------------------------------------------------------------------

void TestActionCue::onAction(int id)
{
    _ids.append(id);

    if (_duration != -1) _cue->start(_duration);
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestActionCue::init()
{
    _cue = new WActionCue;

    _ids.clear();

    _duration = -1;

    connect(_cue, SIGNAL(processAction(int)), this, SLOT(onAction(int)));
}

void TestActionCue::cleanup()
{
    delete _cue;
}

//-------------------------------------------------------------------------------------------------

void TestActionCue::start()
{
    QSignalSpy spy(_cue, SIGNAL(activeChanged()));

    // NOTE: The action can run right away.
    QCOMPARE(_cue->tryPush(1), false);

    QCOMPARE(_cue->isActive(), false);

    QVERIFY(_cue->start(10));

    QVERIFY(_cue->isActive());

    QCOMPARE(_cue->start(10), false);

    QTRY_COMPARE(_cue->isActive(), false);

    QCOMPARE(spy.count(), 2);

    QVERIFY(_ids.isEmpty());
}

void TestActionCue::startZero()
{
    QVERIFY(_cue->start(0));

    QCOMPARE(_cue->tryPush(1), false);

    // FIXME: The pause is already finished when we set the cue active.
    QEXPECT_FAIL("", "The cue stays active", Continue);

    QCOMPARE(_cue->isActive(), false);
}

void TestActionCue::push()
{
    _cue->start(10);

    for (int i = 1; i < 4; i++) QVERIFY(_cue->tryPush(i));

    QTRY_COMPARE(_cue->isActive(), false);

    // NOTE: The first action doesn't start the cue so we skip the next one.
    QCOMPARE(_ids, QList<int>() << 1);
}

void TestActionCue::chain()
{
    _duration = 10;

    _cue->start(10);

    for (int i = 1; i < 4; i++) QVERIFY(_cue->tryPush(i));

    QTRY_COMPARE(_cue->isActive(), false);

    // NOTE: We keep two actions by default.
    QCOMPARE(_ids, QList<int>() << 1 << 2);
}

void TestActionCue::clear()
{
    QSignalSpy spy(_cue, SIGNAL(activeChanged()));

    _cue->clear();

    QCOMPARE(spy.count(), 0);

    _cue->start(10);

    _cue->tryPush(1);

    _cue->clear();

    QCOMPARE(_cue->isActive(), false);

    QCOMPARE(spy.count(), 2);

    QCOMPARE(_cue->tryPush(1), false);

    QTest::qWait(30);

    QVERIFY(_ids.isEmpty());
}

void TestActionCue::enabled()
{
    QSignalSpy spy(_cue, SIGNAL(enabledChanged()));

    QVERIFY(_cue->isEnabled());

    _cue->start(10);

    for (int i = 0; i < 2; i++) _cue->setEnabled(false);

    QCOMPARE(_cue->isEnabled(), false);
    QCOMPARE(_cue->isActive (), false);

    QCOMPARE(spy.count(), 1);

    QCOMPARE(_cue->start  (10), false);
    QCOMPARE(_cue->tryPush(1),  false);

    _cue->setEnabled(true);

    QVERIFY(_cue->start(10));
}

void TestActionCue::maxCued()
{
    QSignalSpy spy(_cue, SIGNAL(maxCuedChanged()));

    QCOMPARE(_cue->maxCued(), 2);

    for (int i = 0; i < 2; i++) _cue->setMaxCued(1);

    QCOMPARE(_cue->maxCued(), 1);

    QCOMPARE(spy.count(), 1);

    _duration = 10;

    _cue->start(10);

    // NOTE: The action is skipped, not run.
    for (int i = 1; i < 3; i++) QVERIFY(_cue->tryPush(i));

    QTRY_COMPARE(_cue->isActive(), false);

    QCOMPARE(_ids, QList<int>() << 1);
}

W_TEST(TestActionCue)

#include "TestActionCue.moc"
