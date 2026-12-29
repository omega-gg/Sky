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
#include <WDeclarativeAnimated>

// Test includes
#include <Test.h>
#include "TestItem.h"

//-------------------------------------------------------------------------------------------------
// TestDeclarativeAnimated
//-------------------------------------------------------------------------------------------------

class TestDeclarativeAnimated : public QObject
{
    Q_OBJECT

private slots:
    void init   ();
    void cleanup();

    void create();

    void play    ();
    void backward();
    void loops   ();
    void infinite();
    void startEnd();

    void pause ();
    void manual();
    void stepTo();

    void visible  ();
    void component();

public slots:
    void onStep();

private: // Variables
    TestItem * _view;

    WDeclarativeAnimated * _item;

    QList<int> _steps;
};

//-------------------------------------------------------------------------------------------------
// Slots
//-------------------------------------------------------------------------------------------------

void TestDeclarativeAnimated::onStep()
{
    _steps.append(_item->step());
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestDeclarativeAnimated::init()
{
    _view = new TestItem;

    _item = new WDeclarativeAnimated;

    _view->add(_item);

    _item->setInterval(5);

    _steps.clear();

    connect(_item, SIGNAL(stepChanged()), this, SLOT(onStep()));
}

void TestDeclarativeAnimated::cleanup()
{
    delete _item;
    delete _view;
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeAnimated::create()
{
    QVERIFY(_item->running());

    QVERIFY(_item->isForward());

    QCOMPARE(_item->isBackward(), false);

    QCOMPARE(_item->stepMode(), WDeclarativeAnimated::StepAuto);

    QCOMPARE(_item->stepCount(),  0);
    QCOMPARE(_item->step     (), -1);
    QCOMPARE(_item->loopCount(),  1);
    QCOMPARE(_item->loop     (),  0);

    QSignalSpy spyInterval (_item, SIGNAL(intervalChanged     ()));
    QSignalSpy spyDirection(_item, SIGNAL(stepDirectionChanged()));
    QSignalSpy spyMode     (_item, SIGNAL(stepModeChanged     ()));
    QSignalSpy spyLoops    (_item, SIGNAL(loopCountChanged    ()));

    for (int i = 0; i < 2; i++)
    {
        _item->setInterval     (10);
        _item->setStepDirection(WDeclarativeAnimated::StepBackward);
        _item->setStepMode     (WDeclarativeAnimated::StepManual);
        _item->setLoopCount    (2);
    }

    QCOMPARE(_item->interval     (), 10);
    QCOMPARE(_item->stepDirection(), WDeclarativeAnimated::StepBackward);
    QCOMPARE(_item->stepMode     (), WDeclarativeAnimated::StepManual);
    QCOMPARE(_item->loopCount    (), 2);

    QCOMPARE(spyInterval .count(), 1);
    QCOMPARE(spyDirection.count(), 1);
    QCOMPARE(spyMode     .count(), 1);
    QCOMPARE(spyLoops    .count(), 1);
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeAnimated::play()
{
    QSignalSpy spy(_item, SIGNAL(stepCountChanged()));

    for (int i = 0; i < 2; i++) _item->setStepCount(3);

    QCOMPARE(_item->stepCount(), 3);

    QCOMPARE(spy.count(), 1);

    QTRY_COMPARE(_item->running(), false);

    // NOTE: We stay on the last step.
    QCOMPARE(_steps, QList<int>() << 0 << 1 << 2);

    QCOMPARE(_item->loop(), 1);

    _steps.clear();

    _item->restart();

    QTRY_COMPARE(_item->running(), false);

    QCOMPARE(_steps, QList<int>() << -1 << 0 << 1 << 2);

    // NOTE: Removing the current step stops the animation.
    _item->setStepCount(2);

    QCOMPARE(_item->step(), -1);
    QCOMPARE(_item->loop(),  0);
}

void TestDeclarativeAnimated::backward()
{
    _item->setStepDirection(WDeclarativeAnimated::StepBackward);

    _item->setStepCount(3);

    QTRY_COMPARE(_item->running(), false);

    QCOMPARE(_steps, QList<int>() << 2 << 1 << 0);
}

void TestDeclarativeAnimated::loops()
{
    _item->setLoopCount(2);
    _item->setStepCount(2);

    QTRY_COMPARE(_item->running(), false);

    QCOMPARE(_steps, QList<int>() << 0 << 1 << 0 << 1);

    QCOMPARE(_item->loop(), 2);

    _steps.clear();

    _item->setStepDirection(WDeclarativeAnimated::StepBackward);

    _item->restart();

    QTRY_COMPARE(_item->running(), false);

    QCOMPARE(_steps, QList<int>() << -1 << 1 << 0 << 1 << 0);
}

void TestDeclarativeAnimated::infinite()
{
    _item->setInterval(0);

    // NOTE: An infinite animation needs an interval.
    _item->setLoopCount(-2);

    QCOMPARE(_item->loopCount(), -1);
    QCOMPARE(_item->interval (),  1);

    _item->setInterval(0);

    QCOMPARE(_item->interval(), 1);

    _item->setStepCount(2);

    QTRY_VERIFY(_steps.count() > 6);

    QCOMPARE(_steps.mid(0, 5), QList<int>() << 0 << 1 << 0 << 1 << 0);

    QVERIFY(_item->running());

    QCOMPARE(_item->loop(), 0);

    _item->stop();

    QCOMPARE(_item->running(), false);

    QCOMPARE(_item->step(), -1);
}

void TestDeclarativeAnimated::startEnd()
{
    _item->setStepCount(2);

    QTRY_COMPARE(_item->running(), false);

    _steps.clear();

    // NOTE: We start again from the end.
    _item->start();

    QTRY_VERIFY(_steps.count() > 1);

    QTest::qWait(50);

    // FIXME: The loop is already past the count.
    QEXPECT_FAIL("", "The animation never stops", Continue);

    QCOMPARE(_item->running(), false);
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeAnimated::pause()
{
    _item->setInterval(1000);

    _item->setStepCount(3);

    QSignalSpy spy(_item, SIGNAL(runningChanged()));

    for (int i = 0; i < 2; i++) _item->pause();

    QCOMPARE(_item->running(), false);

    QCOMPARE(spy.count(), 1);

    QCOMPARE(_item->step(), 0);

    // NOTE: Starting goes to the next step.
    _item->start();

    QCOMPARE(_item->step(), 1);

    // NOTE: The first call only changes the direction.
    _item->stepBackward();

    QVERIFY(_item->isBackward());

    QCOMPARE(_item->running(), false);

    _item->stepBackward();

    QCOMPARE(_item->step(), 0);

    _item->pause();

    _item->stepForward();
    _item->stepForward();

    QCOMPARE(_item->step(), 1);
}

void TestDeclarativeAnimated::manual()
{
    _item->setStepMode(WDeclarativeAnimated::StepManual);

    _item->setStepCount(2);

    QCOMPARE(_item->running(), false);

    QCOMPARE(_item->step(), 0);

    _item->start();

    QCOMPARE(_item->running(), false);

    QCOMPARE(_item->step(), 1);

    // NOTE: This is the last step.
    _item->start();

    QCOMPARE(_item->step(), 1);
}

void TestDeclarativeAnimated::stepTo()
{
    _item->setInterval(1000);

    _item->setStepCount(3);

    for (int i = 0; i < 2; i++) _item->setStep(10);

    QCOMPARE(_item->step(), 2);

    _item->setStep(-2);

    QCOMPARE(_item->step(), 0);

    QCOMPARE(_steps, QList<int>() << 0 << 2 << 0);
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeAnimated::visible()
{
    _item->setInterval(1000);

    _item->setStepCount(3);

    QCOMPARE(_item->step(), 0);

    _item->setVisible(false);

    QVERIFY(_item->running());

    QCOMPARE(_item->step(), -1);

    _item->setRunning(false);
    _item->setRunning(true);

    QCOMPARE(_item->step(), -1);

    _item->setVisible(true);

    QCOMPARE(_item->step(), 0);

    _item->setLoopCount(0);

    QCOMPARE(_item->step(), -1);

    _item->pause();

    _item->start();

    QCOMPARE(_item->running(), false);
}

void TestDeclarativeAnimated::component()
{
    WDeclarativeAnimated item;

    static_cast<QQmlParserStatus *> (&item)->classBegin();

    item.setInterval (1000);
    item.setStepCount(3);

    QCOMPARE(item.step(), -1);

    item.componentComplete();

    QCOMPARE(item.step(), 0);
}

W_TEST(TestDeclarativeAnimated)

#include "TestDeclarativeAnimated.moc"
