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
#include <WModelOutput>

// Test includes
#include <Test.h>
#include "TestModel.h"
#include "TestPlayerBackend.h"

//-------------------------------------------------------------------------------------------------
// TestModelOutput
//-------------------------------------------------------------------------------------------------

class TestModelOutput : public QObject
{
    Q_OBJECT

private slots:
    void init   ();
    void cleanup();

    void create ();
    void data   ();
    void outputs();
    void current();

private: // Variables
    TestPlayerBackend * _backend;

    WModelOutput * _model;
};

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestModelOutput::init()
{
    _backend = new TestPlayerBackend;

    _model = new WModelOutput;

    new QAbstractItemModelTester(_model, _model);
}

void TestModelOutput::cleanup()
{
    // FIXME: The backend doesn't tell the model that it's destroyed, so we delete the model first.
    //        In our applications the backend stays until the end.
    delete _model;

    _backend->addOutput(WBackendOutput("last"));

    delete _backend;
}

//-------------------------------------------------------------------------------------------------

void TestModelOutput::create()
{
    QVERIFY(_model->backend() == NULL);

    QCOMPARE(_model->rowCount(), 0);

    QVERIFY(_model->data(QModelIndex(), WModelOutput::RoleName).isValid() == false);

    QHash<int, QByteArray> roles = _model->roleNames();

    QCOMPARE(roles.count(), 4);

    QCOMPARE(roles.value(WModelOutput::RoleName),    QByteArray("name"));
    QCOMPARE(roles.value(WModelOutput::RoleLabel),   QByteArray("label"));
    QCOMPARE(roles.value(WModelOutput::RoleType),    QByteArray("type"));
    QCOMPARE(roles.value(WModelOutput::RoleCurrent), QByteArray("current"));

    QSignalSpy spy(_model, SIGNAL(backendChanged()));

    for (int i = 0; i < 2; i++) _model->setBackend(_backend);

    QVERIFY(_model->backend() == _backend);

    QCOMPARE(spy.count(), 1);

    // NOTE: The first output is this computer.
    QCOMPARE(modelText(*_model, WModelOutput::RoleName), QString("Default"));

    TestPlayerBackend backend;

    backend.addOutput(WBackendOutput("a"));

    _model->setBackend(&backend);

    QCOMPARE(modelText(*_model, WModelOutput::RoleName), QString("Default a"));

    _model->setBackend(NULL);

    QCOMPARE(_model->rowCount(), 0);
}

void TestModelOutput::data()
{
    _model->setBackend(_backend);

    _backend->addOutput(WBackendOutput("a", "label", WAbstractBackend::OutputChromecast));

    QModelIndex index = _model->index(1);

    QCOMPARE(_model->data(index, WModelOutput::RoleName) .toString(), QString("a"));
    QCOMPARE(_model->data(index, WModelOutput::RoleLabel).toString(), QString("label"));

    QCOMPARE(_model->data(index, WModelOutput::RoleType).toInt(),
             static_cast<int> (WAbstractBackend::OutputChromecast));

    QCOMPARE(modelText(*_model, WModelOutput::RoleCurrent), QString("true false"));

    QVERIFY(_model->data(index,         Qt::DisplayRole)       .isValid() == false);
    QVERIFY(_model->data(QModelIndex(), WModelOutput::RoleName).isValid() == false);
}

void TestModelOutput::outputs()
{
    _model->setBackend(_backend);

    const WBackendOutput * output = _backend->addOutput(WBackendOutput("a"));

    _backend->addOutput(WBackendOutput("b"));

    QCOMPARE(modelText(*_model, WModelOutput::RoleName), QString("Default a b"));

    _backend->removeOutput(output);

    QCOMPARE(modelText(*_model, WModelOutput::RoleName), QString("Default b"));
}

void TestModelOutput::current()
{
    _model->setBackend(_backend);

    _backend->addOutput(WBackendOutput("a"));

    const WBackendOutput * output = _backend->addOutput(WBackendOutput("b"));

    QSignalSpy spy(_model, &QAbstractItemModel::dataChanged);

    _backend->setCurrentOutput(2);

    QCOMPARE(modelText(*_model, WModelOutput::RoleCurrent), QString("false false true"));

    QCOMPARE(modelChanges(&spy), QString("0-0 2-2"));

    _backend->setCurrentOutput(1);

    QCOMPARE(modelChanges(&spy), QString("2-2 1-1"));

    // NOTE: The output that we lose is the current one.
    _backend->setCurrentOutput(2);

    spy.clear();

    _backend->removeOutput(output);

    QCOMPARE(modelText(*_model, WModelOutput::RoleCurrent), QString("false false"));

    QCOMPARE(modelChanges(&spy), QString());

    // NOTE: It's restored when it comes back.
    _backend->addOutput(WBackendOutput("b"));

    QCOMPARE(modelText(*_model, WModelOutput::RoleCurrent), QString("false false true"));

    QCOMPARE(modelChanges(&spy), QString("2-2"));
}

W_TEST(TestModelOutput)

#include "TestModelOutput.moc"
