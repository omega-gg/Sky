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
#include <WInputCue>
#include <WView>

// Test includes
#include <Test.h>

//-------------------------------------------------------------------------------------------------
// TestInputAction
//-------------------------------------------------------------------------------------------------

class TestInputAction : public WInputCueAction
{
public:
    TestInputAction(int * count, WInputCue * clear = NULL)
    {
        _count = count;
        _clear = clear;

        delay = 10;
    }

public: // WInputCueAction implementation
    /* virtual */ void run()
    {
        (*_count)++;

        if (_clear) _clear->clear();
    }

private: // Variables
    int * _count;

    WInputCue * _clear;
};

//-------------------------------------------------------------------------------------------------
// TestInputCue
//-------------------------------------------------------------------------------------------------

class TestInputCue : public QObject
{
    Q_OBJECT

private slots:
    void push  ();
    void ids   ();
    void remove();
    void clear ();

    void noView();
    void mouse ();
    void wheel ();
    void key   ();

protected: // Events
    /* virtual */ bool eventFilter(QObject * object, QEvent * event);

private: // Functions
    void createView(WView * view, WInputCue * cue);

private: // Variables
    QStringList _events;
};

//-------------------------------------------------------------------------------------------------
// Events
//-------------------------------------------------------------------------------------------------

/* virtual */ bool TestInputCue::eventFilter(QObject * object, QEvent * event)
{
    int type = event->type();

    if (type == QEvent::MouseMove)
    {
        QMouseEvent * mouse = static_cast<QMouseEvent *> (event);

        _events.append(QString("move %1 %2 %3").arg(mouse->pos().x()).arg(mouse->pos().y())
                                               .arg(mouse->button()));
    }
    else if (type == QEvent::MouseButtonPress)
    {
        _events.append(QString("press %1").arg(static_cast<QMouseEvent *> (event)->button()));
    }
    else if (type == QEvent::MouseButtonRelease)
    {
        _events.append(QString("release %1").arg(static_cast<QMouseEvent *> (event)->button()));
    }
    else if (type == QEvent::Wheel)
    {
        QPoint delta = static_cast<QWheelEvent *> (event)->angleDelta();

        _events.append(QString("wheel %1 %2").arg(delta.x()).arg(delta.y()));
    }
    else if (type == QEvent::KeyPress || type == QEvent::KeyRelease)
    {
        QKeyEvent * key = static_cast<QKeyEvent *> (event);

        QString name;

        if (type == QEvent::KeyPress) name = "key";
        else                          name = "keyRelease";

        _events.append(QString("%1 %2 %3").arg(name).arg(key->key())
                                          .arg(key->modifiers() == Qt::ControlModifier));
    }
    else return QObject::eventFilter(object, event);

    // NOTE: The view doesn't get these events.
    return true;
}

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

void TestInputCue::createView(WView * view, WInputCue * cue)
{
    _events.clear();

    view->installEventFilter(this);

    cue->setView(view);
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestInputCue::push()
{
    int count = 0;

    {
        WInputCue cue;

        TestInputAction * action = new TestInputAction(&count);

        for (int i = 0; i < 2; i++) cue.push(action);

        QCOMPARE(count, 0);

        QTRY_COMPARE(count, 1);

        QTest::qWait(30);

        QCOMPARE(count, 1);

        // NOTE: The cue deletes the actions that are left.
        cue.push(new TestInputAction(&count));
    }

    QTest::qWait(30);

    QCOMPARE(count, 1);
}

void TestInputCue::ids()
{
    WInputCue cue;

    QSignalSpy spy(&cue, SIGNAL(run(int)));

    // NOTE: Without a delay the action runs right away.
    cue.pushId(1, 0);

    QCOMPARE(spy.count(), 1);

    QElapsedTimer timer;

    timer.start();

    cue.pushId(2, 10);
    cue.wait  (50);
    cue.pushId(3, 10);

    QCOMPARE(spy.count(), 1);

    QTRY_COMPARE(spy.count(), 3);

    QVERIFY(timer.elapsed() >= 60);

    QCOMPARE(spy.at(0).first().toInt(), 1);
    QCOMPARE(spy.at(1).first().toInt(), 2);
    QCOMPARE(spy.at(2).first().toInt(), 3);
}

void TestInputCue::remove()
{
    WInputCue cue;

    int countA = 0;
    int countB = 0;

    TestInputAction * actionA = new TestInputAction(&countA);
    TestInputAction * actionB = new TestInputAction(&countB);

    cue.push(actionA);
    cue.push(actionB);

    // NOTE: The action belongs to us again.
    for (int i = 0; i < 2; i++) cue.remove(actionA);

    QTRY_COMPARE(countB, 1);

    cue.push  (actionA);
    cue.remove(actionA);

    QTest::qWait(30);

    QCOMPARE(countA, 0);

    cue.push(actionA);

    QTRY_COMPARE(countA, 1);
}

void TestInputCue::clear()
{
    WInputCue cue;

    int count = 0;

    // NOTE: An action can clear the cue.
    cue.push(new TestInputAction(&count, &cue));
    cue.push(new TestInputAction(&count));

    QTRY_COMPARE(count, 1);

    cue.push(new TestInputAction(&count));

    cue.clear();

    QTest::qWait(30);

    QCOMPARE(count, 1);

    cue.push(new TestInputAction(&count));

    QTRY_COMPARE(count, 2);
}

//-------------------------------------------------------------------------------------------------

void TestInputCue::noView()
{
    WInputCue cue;

    QSignalSpy spy(&cue, SIGNAL(run(int)));

    cue.mouseMove (1000, 1, 2);
    cue.mouseClick(1000);
    cue.wheel     (1000);
    cue.keyClick  (1000, Qt::Key_A);

    // NOTE: Nothing was added.
    cue.pushId(1, 0);

    QCOMPARE(spy.count(), 1);
}

void TestInputCue::mouse()
{
    WView     view;
    WInputCue cue;

    QSignalSpy spy(&cue, SIGNAL(viewChanged()));

    for (int i = 0; i < 2; i++) createView(&view, &cue);

    QCOMPARE(cue.view(), &view);

    QCOMPARE(spy.count(), 1);

    cue.mouseMove (0, 10, 20);
    cue.mouseMove (0, 30, 40, static_cast<int> (Qt::LeftButton));
    cue.mouseClick(0, Qt::RightButton,                   0);
    cue.mouseClick(0, static_cast<int> (Qt::LeftButton), 0);

    QCOMPARE(_events, QStringList() << "move 10 20 0" << "move 30 40 1" << "press 2" << "release 2"
                                    << "press 1" << "release 1");

    _events.clear();

    cue.mousePress  (0, static_cast<int> (Qt::RightButton));
    cue.mouseRelease(0, static_cast<int> (Qt::RightButton));

    QCOMPARE(_events, QStringList() << "press 2" << "release 2");

    // NOTE: The delay of a click is between the press and the release.
    cue.mouseClick(0, Qt::LeftButton, 10);

    QCOMPARE(_events.count(), 3);

    QTRY_COMPARE(_events.count(), 4);
}

void TestInputCue::wheel()
{
    WView     view;
    WInputCue cue;

    createView(&view, &cue);

    cue.wheel    (0);
    cue.wheel    (0, static_cast<int> (Qt::Horizontal), 60);
    cue.wheelUp  (0);
    cue.wheelDown(0);

    QCOMPARE(_events, QStringList() << "wheel 0 -120" << "wheel 60 0" << "wheel 0 120"
                                    << "wheel 0 -120");
}

void TestInputCue::key()
{
    WView     view;
    WInputCue cue;

    createView(&view, &cue);

    cue.keyClick(0, Qt::Key_1, Qt::NoModifier,                         0);
    cue.keyClick(0, Qt::Key_2, static_cast<int> (Qt::ControlModifier), 0);

    QCOMPARE(_events, QStringList() << "key 49 0" << "keyRelease 49 0"
                                    << "key 50 1" << "keyRelease 50 1");

    _events.clear();

    cue.keyPress  (0, Qt::Key_3, static_cast<int> (Qt::ControlModifier));
    cue.keyRelease(0, Qt::Key_3, static_cast<int> (Qt::NoModifier));

    QCOMPARE(_events, QStringList() << "key 51 1" << "keyRelease 51 0");
}

W_TEST(TestInputCue)

#include "TestInputCue.moc"
