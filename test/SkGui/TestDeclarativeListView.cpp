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
#include <QIdentityProxyModel>
#include <QPointer>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QStringListModel>

// Sk includes
#include <WDeclarativeListView>

// Test includes
#include <Test.h>

//-------------------------------------------------------------------------------------------------
// TestDeclarativeListView
//-------------------------------------------------------------------------------------------------

class TestDeclarativeListView : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void init   ();
    void cleanup();

    void create    ();
    void horizontal();

    void range      ();
    void rangeSignal();

    void itemSize  ();
    void itemHeight();

    void insert();
    void remove();

    void move_data();
    void move     ();

    void data  ();
    void layout();
    void reset ();

    void model        ();
    void delegate     ();
    void delegateError();

    void clearDelay  ();
    void clearDelayed();

    void benchRange();

private: // Functions
    QString text(WDeclarativeListView * list) const;

private: // Variables
    QQmlEngine _engine;

    QQmlComponent * _delegate;

    QStringListModel * _model;

    WDeclarativeListVertical * _list;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

// NOTE: This returns the index and the text of each item that is created.
QString TestDeclarativeListView::text(WDeclarativeListView * list) const
{
    QStringList items;

    for (int i = 0; i < list->count(); i++)
    {
        QQuickItem * item = list->itemAt(i);

        if (item) items.append(item->property("text").toString());
    }

    return items.join(' ');
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestDeclarativeListView::initTestCase()
{
    // NOTE: We don't need the QtQuick module for a simple item.
    qmlRegisterType<QQuickItem>("TestList", 1, 0, "Item");

    _delegate = new QQmlComponent(&_engine, this);

    _delegate->setData("import TestList 1.0\n"
                       "Item { width: 10; height: 10; property string text: index + display }",
                       QUrl());

    QVERIFY2(_delegate->isReady(), qPrintable(_delegate->errorString()));
}

void TestDeclarativeListView::init()
{
    _model = new QStringListModel(QString("a b c d e").split(' '));

    _list = new WDeclarativeListVertical;

    QQmlEngine::setContextForObject(_list, _engine.rootContext());

    _list->setItemSize(10);

    // FIXME: A model with rows crashes when we set it before the delegate.
    _list->setDelegate(_delegate);

    _list->setModel(_model);
}

void TestDeclarativeListView::cleanup()
{
    delete _list;
    delete _model;
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeListView::create()
{
    WDeclarativeListVertical list;

    QCOMPARE(list.count     (), 0);
    QCOMPARE(list.itemSize  (), 33.0);
    QCOMPARE(list.start     (), 0.0);
    QCOMPARE(list.end       (), -1.0);
    QCOMPARE(list.clearDelay(), 1000);

    QVERIFY(list.model   () == NULL);
    QVERIFY(list.delegate() == NULL);

    QVERIFY(list.clearDelayed());

    QCOMPARE(_list->count(), 5);

    QVERIFY(_list->model   () == _model);
    QVERIFY(_list->delegate() == _delegate);

    QCOMPARE(text(_list), QString("0a 1b 2c 3d 4e"));

    QCOMPARE(_list->height(), 50.0);

    QCOMPARE(_list->itemAt(3)->position(), QPointF(0, 30));

    QCOMPARE(_list->itemY( 3), 30.0);
    QCOMPARE(_list->itemY(-1), -1.0);
    QCOMPARE(_list->itemY( 5), -1.0);

    QVERIFY(_list->itemAt(-1) == NULL);
    QVERIFY(_list->itemAt( 5) == NULL);
}

void TestDeclarativeListView::horizontal()
{
    WDeclarativeListHorizontal list;

    QQmlEngine::setContextForObject(&list, _engine.rootContext());

    list.setItemSize(10);

    list.setDelegate(_delegate);
    list.setModel   (_model);

    QCOMPARE(list.width(), 50.0);

    QCOMPARE(list.itemAt(3)->position(), QPointF(30, 0));

    list.itemAt(1)->setWidth(25);

    QCOMPARE(list.width(), 65.0);

    QCOMPARE(list.itemAt(3)->position(), QPointF(45, 0));

    list.setRange(10, 20);

    QCOMPARE(text(&list), QString("1b"));

    list.setModel(NULL);
    list.setModel(_model);

    QCOMPARE(text(&list), QString("1b"));
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeListView::range()
{
    _list->setRange(10, 30);

    QCOMPARE(text(_list), QString("1b 2c"));

    // NOTE: The items that are hidden are used again.
    int count = _list->childItems().count();

    _list->setRange(15, 45);

    QCOMPARE(text(_list), QString("1b 2c 3d 4e"));

    QCOMPARE(_list->childItems().count(), count);

    QCOMPARE(_list->itemAt(4)->position(), QPointF(0, 40));

    QVERIFY(_list->itemAt(4)->isVisible());

    _list->setEnd(20);

    QCOMPARE(text(_list), QString("1b"));

    _list->setStart(0);

    QCOMPARE(text(_list), QString("0a 1b"));

    _list->setStart(30);
    _list->resetEnd();

    QCOMPARE(text(_list), QString("3d 4e"));

    _list->resetStart();

    QCOMPARE(text(_list), QString("0a 1b 2c 3d 4e"));

    QCOMPARE(_list->height(), 50.0);
}

void TestDeclarativeListView::rangeSignal()
{
    QSignalSpy start(_list, SIGNAL(startChanged()));
    QSignalSpy end  (_list, SIGNAL(endChanged  ()));

    _list->resetStart();
    _list->resetEnd  ();

    // NOTE: These are out of the list.
    _list->setStart(-1);
    _list->setStart(51);
    _list->setEnd  (-2);
    _list->setEnd  (51);
    _list->setRange(-1, 10);
    _list->setRange(10, 51);

    QCOMPARE(start.count(), 0);
    QCOMPARE(end  .count(), 0);

    for (int i = 0; i < 2; i++)
    {
        _list->setRange(10, 20);
    }

    QCOMPARE(start.count(), 1);
    QCOMPARE(end  .count(), 1);

    _list->setRange(0, 20);

    QCOMPARE(start.count(), 2);
    QCOMPARE(end  .count(), 1);

    _list->setStart(10);
    _list->setEnd  (30);

    _list->resetStart();
    _list->resetEnd  ();

    QCOMPARE(start.count(), 4);
    QCOMPARE(end  .count(), 3);
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeListView::itemSize()
{
    QSignalSpy spy(_list, SIGNAL(itemSizeChanged()));

    _list->setRange(0, 20);

    for (int i = 0; i < 2; i++)
    {
        _list->setItemSize(20);
    }

    QCOMPARE(spy.count(), 1);

    QCOMPARE(_list->itemY(2), 40.0);

    // NOTE: The two items that are created have a height of 10.
    QCOMPARE(text(_list), QString("0a 1b"));

    QCOMPARE(_list->height(), 80.0);
}

void TestDeclarativeListView::itemHeight()
{
    _list->itemAt(1)->setHeight(25);

    QCOMPARE(_list->height(), 65.0);

    QCOMPARE(_list->itemAt(1)->y(), 10.0);
    QCOMPARE(_list->itemAt(2)->y(), 35.0);
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeListView::insert()
{
    QSignalSpy spy(_list, SIGNAL(countChanged()));

    _model->insertRows(1, 2);

    _model->setData(_model->index(1), "x");
    _model->setData(_model->index(2), "y");

    QCOMPARE(spy.count(), 1);

    QCOMPARE(text(_list), QString("0a 1x 2y 3b 4c 5d 6e"));

    QCOMPARE(_list->height(), 70.0);

    QCOMPARE(_list->itemAt(3)->y(), 30.0);
}

void TestDeclarativeListView::remove()
{
    QSignalSpy spy(_list, SIGNAL(countChanged()));

    QPointer<QQuickItem> item = _list->itemAt(1);

    _model->removeRows(1, 2);

    QCOMPARE(spy.count(), 1);

    QCOMPARE(text(_list), QString("0a 1d 2e"));

    QCOMPARE(_list->height(), 30.0);

    QCOMPARE(_list->itemAt(1)->y(), 10.0);

    QCoreApplication::sendPostedEvents(NULL, QEvent::DeferredDelete);

    QVERIFY(item == NULL);

    _model->removeRows(0, 3);

    QCOMPARE(_list->count (), 0);
    QCOMPARE(_list->height(), 0.0);
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeListView::move_data()
{
    QTest::addColumn<int>    ("from");
    QTest::addColumn<int>    ("count");
    QTest::addColumn<int>    ("to");
    QTest::addColumn<QString>("result");

    QTest::newRow("up")           << 3 << 1 << 1 << "0a 1d 2b 3c 4e";
    QTest::newRow("up first")     << 4 << 1 << 0 << "0e 1a 2b 3c 4d";
    QTest::newRow("up several")   << 3 << 2 << 1 << "0a 1d 2e 3b 4c";
    QTest::newRow("down")         << 1 << 1 << 4 << "0a 1c 2d 3b 4e";
    QTest::newRow("down last")    << 0 << 1 << 5 << "0b 1c 2d 3e 4a";
    QTest::newRow("down several") << 0 << 2 << 4 << "0c 1d 2a 3b 4e";
}

void TestDeclarativeListView::move()
{
    QFETCH(int,     from);
    QFETCH(int,     count);
    QFETCH(int,     to);
    QFETCH(QString, result);

    QVERIFY(_model->moveRows(QModelIndex(), from, count, QModelIndex(), to));

    // FIXME: We don't subtract the rows that we move. Our playlists move one row at a time.
    QEXPECT_FAIL("down several", "The rows are too far", Abort);

    QCOMPARE(text(_list), result);

    for (int i = 0; i < 5; i++)
    {
        QCOMPARE(_list->itemAt(i)->y(), i * 10.0);
    }
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeListView::data()
{
    _list->setRange(0, 20);

    QQuickItem * item = _list->itemAt(1);

    _model->setData(_model->index(1), "x");

    // NOTE: This row has no item.
    _model->setData(_model->index(4), "y");

    QCOMPARE(text(_list), QString("0a 1x"));

    QVERIFY(_list->itemAt(1) == item);

    _list->resetEnd();

    QCOMPARE(text(_list), QString("0a 1x 2c 3d 4y"));
}

void TestDeclarativeListView::layout()
{
    QIdentityProxyModel proxy;

    proxy.setSourceModel(_model);

    _list->setModel(&proxy);

    QCOMPARE(text(_list), QString("0a 1b 2c 3d 4e"));

    _model->sort(0, Qt::DescendingOrder);

    QCOMPARE(text(_list), QString("0e 1d 2c 3b 4a"));

    _list->setModel(NULL);
}

void TestDeclarativeListView::reset()
{
    QSignalSpy spy(_list, SIGNAL(countChanged()));

    _model->setStringList(QStringList() << "x" << "y");

    QCOMPARE(spy.count(), 1);

    QCOMPARE(text(_list), QString("0x 1y"));

    QCOMPARE(_list->height(), 20.0);

    _model->setStringList(QStringList() << "a" << "b");

    QCOMPARE(spy.count(), 1);

    QCOMPARE(text(_list), QString("0a 1b"));
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeListView::model()
{
    QStringListModel model(QStringList() << "x");

    QSignalSpy spy(_list, SIGNAL(modelChanged()));

    for (int i = 0; i < 2; i++)
    {
        _list->setModel(&model);
    }

    QCOMPARE(spy.count(), 1);

    QCOMPARE(text(_list), QString("0x"));

    // NOTE: We left this one.
    _model->removeRows(0, 5);

    QCOMPARE(_list->count(), 1);

    _list->setModel(NULL);

    QVERIFY(_list->model () == NULL);
    QVERIFY(_list->itemAt(0) == NULL);
}

void TestDeclarativeListView::delegate()
{
    QSignalSpy spy(_list, SIGNAL(delegateChanged()));

    for (int i = 0; i < 2; i++)
    {
        _list->setDelegate(NULL);
    }

    QCOMPARE(spy.count(), 1);

    QVERIFY(_list->itemAt(0) == NULL);

    _list->setRange(0, 20);

    _model->setStringList(QStringList() << "x" << "y");

    _list->setDelegate(_delegate);

    QCOMPARE(spy.count(), 2);

    QCOMPARE(text(_list), QString("0x 1y"));
}

void TestDeclarativeListView::delegateError()
{
    QQmlComponent component(&_engine);

    component.setData("import TestList 1.0\nItem { unknown: 1 }", QUrl());

    for (int i = 0; i < 5; i++)
    {
        QTest::ignoreMessage(QtWarningMsg, "QQmlComponent: Component is not ready");
    }

    _list->setDelegate(&component);

    QCOMPARE(_list->count(), 5);

    QVERIFY(_list->itemAt(0) == NULL);

    _list->setDelegate(NULL);
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeListView::clearDelay()
{
    QSignalSpy spy(_list, SIGNAL(clearDelayChanged()));

    for (int i = 0; i < 2; i++)
    {
        _list->setClearDelay(20);
    }

    QCOMPARE(spy.count(), 1);

    QCOMPARE(_list->clearDelay(), 20);

    QPointer<QQuickItem> item = _list->itemAt(4);

    _list->setRange(0, 20);

    QVERIFY(item && item->isVisible() == false);

    QTRY_VERIFY(item == NULL);

    QCOMPARE(_list->childItems().count(), 2);
}

void TestDeclarativeListView::clearDelayed()
{
    QSignalSpy spy(_list, SIGNAL(clearDelayedChanged()));

    QPointer<QQuickItem> itemA = _list->itemAt(4);
    QPointer<QQuickItem> itemB = _list->itemAt(1);

    _list->setRange(0, 20);

    for (int i = 0; i < 2; i++)
    {
        _list->setClearDelayed(false);
    }

    QCOMPARE(spy.count(), 1);

    QVERIFY(_list->clearDelayed() == false);

    QCoreApplication::sendPostedEvents(NULL, QEvent::DeferredDelete);

    QVERIFY(itemA == NULL);
    QVERIFY(itemB);

    _list->setRange(0, 10);

    QCoreApplication::sendPostedEvents(NULL, QEvent::DeferredDelete);

    QVERIFY(itemB == NULL);
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeListView::benchRange()
{
    QStringList list;

    for (int i = 0; i < 1000; i++)
    {
        list.append(QString::number(i));
    }

    _model->setStringList(QStringList());

    _list->setItemSize(10);

    _list->setRange(0, 0);

    _model->setStringList(list);

    QBENCHMARK
    {
        for (int i = 0; i < 100; i++)
        {
            _list->setRange(i * 10, i * 10 + 200);
        }

        _list->setRange(0, 200);
    }

    QCOMPARE(_list->itemAt(19)->property("text").toString(), QString("1919"));
}

W_TEST(TestDeclarativeListView)

#include "TestDeclarativeListView.moc"
