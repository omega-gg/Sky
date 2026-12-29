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
#include <WDeclarativeContextualPage>
#include <WModelContextual>

// Test includes
#include <Test.h>
#include "TestModel.h"

//-------------------------------------------------------------------------------------------------
// TestModelContextual
//-------------------------------------------------------------------------------------------------

class TestModelContextual : public QObject
{
    Q_OBJECT

private slots:
    void init   ();
    void cleanup();

    void create   ();
    void data     ();
    void items    ();
    void visible  ();
    void selected ();
    void current  ();
    void pages    ();
    void destroyed();

private: // Functions
    QString text() const;

private: // Variables
    WDeclarativeContextualPage * _page;

    WModelContextual * _model;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

QString TestModelContextual::text() const
{
    return modelText(*_model, WModelContextual::RoleTitle);
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestModelContextual::init()
{
    _page = new WDeclarativeContextualPage;

    _page->addItem(WDeclarativeContextualPage::Category, -1, "a");

    _page->addItem(WDeclarativeContextualPage::Item, 1, "b");
    _page->addItem(WDeclarativeContextualPage::Item, 2, "c");

    _model = new WModelContextual;

    new QAbstractItemModelTester(_model, _model);
}

void TestModelContextual::cleanup()
{
    // NOTE: The model leaves the page.
    delete _model;

    if (_page) _page->clearItems();

    delete _page;
}

//-------------------------------------------------------------------------------------------------

void TestModelContextual::create()
{
    QVERIFY(_model->currentPage() == NULL);

    QCOMPARE(_model->rowCount(), 0);

    QHash<int, QByteArray> roles = _model->roleNames();

    QCOMPARE(roles.count(), 8);

    QCOMPARE(roles.value(WModelContextual::RoleType),     QByteArray("type"));
    QCOMPARE(roles.value(WModelContextual::RoleId),       QByteArray("id"));
    QCOMPARE(roles.value(WModelContextual::RoleTitle),    QByteArray("title"));
    QCOMPARE(roles.value(WModelContextual::RoleIcon),     QByteArray("icon"));
    QCOMPARE(roles.value(WModelContextual::RoleIconSize), QByteArray("iconSize"));
    QCOMPARE(roles.value(WModelContextual::RoleEnabled),  QByteArray("isEnabled"));
    QCOMPARE(roles.value(WModelContextual::RoleSelected), QByteArray("isSelected"));
    QCOMPARE(roles.value(WModelContextual::RoleCurrent),  QByteArray("isCurrent"));

    QSignalSpy spy(_model, SIGNAL(currentPageChanged()));

    for (int i = 0; i < 2; i++) _model->setCurrentPage(_page);

    QVERIFY(_model->currentPage() == _page);

    QCOMPARE(spy.count(), 1);

    QCOMPARE(text(), QString("a b c"));
}

void TestModelContextual::data()
{
    _page->addItem(WDeclarativeContextualPage::ItemCover, 3, "d", "icon", QSizeF(2, 1), true,
                   false);

    _model->setCurrentPage(_page);

    QModelIndex index = _model->index(3, 0);

    QCOMPARE(_model->data(index, WModelContextual::RoleType).toInt(),
             static_cast<int> (WDeclarativeContextualPage::ItemCover));

    QCOMPARE(_model->data(index, WModelContextual::RoleId)   .toInt   (), 3);
    QCOMPARE(_model->data(index, WModelContextual::RoleTitle).toString(), QString("d"));
    QCOMPARE(_model->data(index, WModelContextual::RoleIcon) .toString(), QString("icon"));

    QCOMPARE(_model->data(index, WModelContextual::RoleIconSize).toSizeF(), QSizeF(2, 1));

    QVERIFY(_model->data(index, WModelContextual::RoleEnabled) == false);

    QVERIFY(_model->data(index,         Qt::DisplayRole)            .isValid() == false);
    QVERIFY(_model->data(QModelIndex(), WModelContextual::RoleTitle).isValid() == false);
}

//-------------------------------------------------------------------------------------------------

void TestModelContextual::items()
{
    _model->setCurrentPage(_page);

    _page->insertItem(1, WDeclarativeContextualPage::Item, 3, "d");

    QCOMPARE(text(), QString("a d b c"));

    QSignalSpy spy(_model, &QAbstractItemModel::dataChanged);

    QVariantMap map;

    map.insert("title", "e");

    _page->set(1, map);

    QCOMPARE(text(), QString("a e b c"));

    QCOMPARE(modelChanges(&spy), QString("1-1"));

    _page->setItemEnabled(2, false);

    QCOMPARE(modelText(*_model, WModelContextual::RoleEnabled), QString("true true false true"));

    QCOMPARE(modelChanges(&spy), QString("2-2"));

    _page->clearItems();

    QCOMPARE(_model->rowCount(), 0);
}

void TestModelContextual::visible()
{
    _page->addItem(WDeclarativeContextualPage::Item, 3, "d", QString(), QSizeF(), false);

    _model->setCurrentPage(_page);

    QCOMPARE(text(), QString("a b c"));

    _page->setItemVisible(3, true);
    _page->setItemVisible(1, false);

    QCOMPARE(text(), QString("a c d"));

    QVariantMap map;

    map.insert("visible", true);

    _page->set(1, map);

    QCOMPARE(text(), QString("a b c d"));
}

void TestModelContextual::selected()
{
    _model->setCurrentPage(_page);

    // NOTE: Without a selection we get the first item that has no id, like a category.
    QCOMPARE(modelText(*_model, WModelContextual::RoleSelected), QString("true false false"));

    QSignalSpy spy(_model, &QAbstractItemModel::dataChanged);

    _page->setSelectedId(1);

    QCOMPARE(modelText(*_model, WModelContextual::RoleSelected), QString("false true false"));

    QCOMPARE(modelChanges(&spy), QString("0-0 1-1"));

    _page->setSelectedId(2);

    QCOMPARE(modelText(*_model, WModelContextual::RoleSelected), QString("false false true"));

    QCOMPARE(modelChanges(&spy), QString("1-1 2-2"));

    _page->setSelectedId(-1);

    QCOMPARE(modelChanges(&spy), QString("2-2 0-0"));
}

void TestModelContextual::current()
{
    _model->setCurrentPage(_page);

    QSignalSpy spy(_model, &QAbstractItemModel::dataChanged);

    _page->setCurrentId(1);

    QCOMPARE(modelText(*_model, WModelContextual::RoleCurrent), QString("false true false"));

    QCOMPARE(modelChanges(&spy), QString("0-0 1-1"));

    _page->setCurrentId(2);

    QCOMPARE(modelChanges(&spy), QString("1-1 2-2"));

    _page->setCurrentId(-1);

    QCOMPARE(modelChanges(&spy), QString("2-2 0-0"));
}

//-------------------------------------------------------------------------------------------------

void TestModelContextual::pages()
{
    WDeclarativeContextualPage page;

    page.addItem(WDeclarativeContextualPage::Item, 1, "x");

    _model->setCurrentPage(_page);

    QCOMPARE(text(), QString("a b c"));

    // NOTE: The menus go from a page to another.
    _model->setCurrentPage(&page);

    QCOMPARE(text(), QString("x"));

    page.addItem(WDeclarativeContextualPage::Item, 2, "y");

    QCOMPARE(text(), QString("x y"));

    _model->setCurrentPage(_page);

    QCOMPARE(text(), QString("a b c"));

    _model->setCurrentPage(NULL);

    QCOMPARE(_model->rowCount(), 0);
}

void TestModelContextual::destroyed()
{
    _model->setCurrentPage(_page);

    QCOMPARE(text(), QString("a b c"));

    delete _page;

    _page = NULL;

    QVERIFY(_model->currentPage() == NULL);

    QCOMPARE(_model->rowCount(), 0);
}

W_TEST(TestModelContextual)

#include "TestModelContextual.moc"
