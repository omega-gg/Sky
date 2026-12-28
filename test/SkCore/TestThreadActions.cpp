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
#include <QSemaphore>

// Sk includes
#include <WThreadActions>
#include <WAbstractThreadAction>
#include <WAbstractThreadReply>

// Test includes
#include <Test.h>

//-------------------------------------------------------------------------------------------------
// Reply
//-------------------------------------------------------------------------------------------------

class Reply : public WAbstractThreadReply
{
    Q_OBJECT

protected: // WAbstractThreadReply reimplementation
    /* virtual */ void onCompleted(bool ok)
    {
        emit complete(ok);
    }

signals:
    void complete(bool ok);
};

//-------------------------------------------------------------------------------------------------
// Action
//-------------------------------------------------------------------------------------------------

class Action : public WAbstractThreadAction
{
    Q_OBJECT

public:
    Action(QList<QThread *> * threads, bool ok = true, QSemaphore * semaphore = NULL)
    {
        this->threads   = threads;
        this->ok        = ok;
        this->semaphore = semaphore;
    }

protected: // WAbstractThreadAction implementation
    /* virtual */ bool run()
    {
        if (semaphore) semaphore->acquire();

        threads->append(QThread::currentThread());

        return ok;
    }

protected: // WAbstractThreadAction reimplementation
    /* virtual */ WAbstractThreadReply * createReply() const
    {
        return new Reply;
    }

private: // Variables
    QList<QThread *> * threads;

    bool ok;

    QSemaphore * semaphore;
};

//-------------------------------------------------------------------------------------------------
// TestThreadActions
//-------------------------------------------------------------------------------------------------

class TestThreadActions : public QObject
{
    Q_OBJECT

private slots:
    void pushAction_data();
    void pushAction();

    void pushTwice();

    void abortAndDelete();

    void start();
};

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestThreadActions::pushAction_data()
{
    QTest::addColumn<bool>("ok");

    QTest::newRow("success") << true;
    QTest::newRow("failure") << false;
}

void TestThreadActions::pushAction()
{
    QFETCH(bool, ok);

    QList<QThread *> threads;

    WThreadActions actions;

    Action * action = new Action(&threads, ok);

    WAbstractThreadReply * reply = actions.pushAction(action);

    QCOMPARE(action->reply(), reply);

    QSignalSpy spy      (reply,  SIGNAL(complete(bool)));
    QSignalSpy destroyed(action, SIGNAL(destroyed()));

    QVERIFY(spy.wait());

    QCOMPARE(spy.first().first().toBool(), ok);

    QCOMPARE(threads.count(), 1);

    QVERIFY(threads.first() != QThread::currentThread());

    QCOMPARE(destroyed.count(), 1);
}

void TestThreadActions::pushTwice()
{
    QList<QThread *> threads;

    WThreadActions actions;

    Action * action = new Action(&threads);

    QSignalSpy spy(actions.pushAction(action), SIGNAL(complete(bool)));

    QVERIFY(actions.pushAction(action) == NULL);

    QVERIFY(spy.wait());

    QCOMPARE(threads.count(), 1);
}

void TestThreadActions::abortAndDelete()
{
    QList<QThread *> threads;

    QSemaphore semaphore;

    WThreadActions actions;

    // NOTE: The first action keeps the thread busy while we abort the second one.
    actions.pushAction(new Action(&threads, true, &semaphore));

    Action * action = new Action(&threads);

    QSignalSpy spy      (actions.pushAction(action), SIGNAL(complete(bool)));
    QSignalSpy destroyed(action,                     SIGNAL(destroyed()));

    action->abortAndDelete();

    semaphore.release();

    QVERIFY(destroyed.wait());

    QCOMPARE(spy.count(), 0);

    QCOMPARE(threads.count(), 1);

    // NOTE: An action that is not in a thread is deleted right away.
    QPointer<Action> pointer = new Action(&threads);

    pointer->abortAndDelete();

    QVERIFY(pointer.isNull());
}

void TestThreadActions::start()
{
    QList<QThread *> threads;

    QPointer<Action> action = new Action(&threads);

    action->start();

    QCOMPARE(threads, QList<QThread *>() << QThread::currentThread());

    QVERIFY(action->reply() == NULL);

    action->abortAndDelete();
}

W_TEST(TestThreadActions)

#include "TestThreadActions.moc"
