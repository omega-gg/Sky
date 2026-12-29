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
#include <WModelTabs>
#include <WTabTrack>
#include <WTabsTrack>

// Test includes
#include <Test.h>
#include "TestModel.h"

//-------------------------------------------------------------------------------------------------
// TestModelTabs
//-------------------------------------------------------------------------------------------------

class TestModelTabs : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void init   ();
    void cleanup();

    void create();

    void move_data();
    void move     ();

    void remove   ();
    void destroyed();

private: // Functions
    QString text() const;

private: // Variables
    WTabsTrack * _tabs;

    WModelTabs * _model;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

// NOTE: These are the ids of the tabs that we get from the model.
QString TestModelTabs::text() const
{
    QStringList list;

    for (int i = 0; i < _model->rowCount(); i++)
    {
        QVariant variant = _model->data(_model->index(i), WModelTabs::RoleItem);

        list.append(QString::number(qobject_cast<WAbstractTab *>
                                    (variant.value<QObject *>())->id()));
    }

    return list.join(' ');
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestModelTabs::initTestCase()
{
    if (WControllerPlaylist::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER(WControllerPlaylist);
    }
}

void TestModelTabs::init()
{
    _tabs = new WTabsTrack;

    _model = new WModelTabs;

    new QAbstractItemModelTester(_model, _model);
}

void TestModelTabs::cleanup()
{
    // NOTE: The model leaves the tabs.
    delete _model;

    if (_tabs) _tabs->addTab();

    delete _tabs;
}

//-------------------------------------------------------------------------------------------------

void TestModelTabs::create()
{
    QVERIFY(_model->tabs() == NULL);

    QCOMPARE(_model->count   (), 0);
    QCOMPARE(_model->rowCount(), 0);

    QVERIFY(_model->data(QModelIndex(), WModelTabs::RoleItem).isValid() == false);

    QCOMPARE(_model->roleNames().value(WModelTabs::RoleItem), QByteArray("item"));

    QSignalSpy spyTabs (_model, SIGNAL(tabsChanged ()));
    QSignalSpy spyCount(_model, SIGNAL(countChanged()));

    for (int i = 0; i < 3; i++) _tabs->addTab();

    for (int i = 0; i < 2; i++) _model->setTabs(_tabs);

    QVERIFY(_model->tabs() == _tabs);

    QCOMPARE(_model->count(), 3);

    QCOMPARE(spyTabs .count(), 1);
    QCOMPARE(spyCount.count(), 1);

    QCOMPARE(text(), QString("1 2 3"));

    QVERIFY(_model->data(_model->index(0), Qt::DisplayRole)     .isValid() == false);
    QVERIFY(_model->data(QModelIndex(),    WModelTabs::RoleItem).isValid() == false);

    _tabs->insertTab(1);

    QCOMPARE(text(), QString("1 4 2 3"));

    QCOMPARE(spyCount.count(), 2);

    // NOTE: The model leaves the previous tabs.
    _model->setTabs(NULL);

    _tabs->addTab();

    QCOMPARE(_model->count(), 0);

    QCOMPARE(spyCount.count(), 3);
}

//-------------------------------------------------------------------------------------------------

void TestModelTabs::move_data()
{
    QTest::addColumn<int>("from");
    QTest::addColumn<int>("to");
    QTest::addColumn<QString>("result");

    QTest::newRow("next")  << 1 << 2 << "1 3 2 4";
    QTest::newRow("down")  << 0 << 3 << "2 3 4 1";
    QTest::newRow("up")    << 3 << 1 << "1 4 2 3";
    QTest::newRow("first") << 1 << 0 << "2 1 3 4";

    // FIXME: Moving a tab to the same place crashes the model. The applications check it before.
}

void TestModelTabs::move()
{
    QFETCH(int,     from);
    QFETCH(int,     to);
    QFETCH(QString, result);

    for (int i = 0; i < 4; i++) _tabs->addTab();

    _model->setTabs(_tabs);

    _tabs->moveTab(from, to);

    QCOMPARE(text(), result);
}

//-------------------------------------------------------------------------------------------------

void TestModelTabs::remove()
{
    for (int i = 0; i < 3; i++) _tabs->addTab();

    _model->setTabs(_tabs);

    _tabs->deleteTab(_tabs->tabAt(1));

    QCOMPARE(text(), QString("1 3"));

    _tabs->clearTabs();

    QCOMPARE(_model->rowCount(), _tabs->count());
}

void TestModelTabs::destroyed()
{
    _tabs->addTab();

    _model->setTabs(_tabs);

    delete _tabs;

    _tabs = NULL;

    QVERIFY(_model->tabs() == NULL);

    QCOMPARE(_model->count(), 0);
}

W_TEST(TestModelTabs)

#include "TestModelTabs.moc"
