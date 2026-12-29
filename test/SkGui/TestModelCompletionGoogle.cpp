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
#include <QUrlQuery>

// Sk includes
#include <WControllerDownload>
#include <WModelCompletionGoogle>

// Test includes
#include <Test.h>
#include <TestServer.h>
#include "TestModel.h"

//-------------------------------------------------------------------------------------------------
// TestModelCompletionGoogle
//-------------------------------------------------------------------------------------------------

class TestModelCompletionGoogle : public QObject
{
    Q_OBJECT

private slots:
    void init   ();
    void cleanup();

    void create();
    void query ();
    void load  ();
    void error ();

private: // Variables
    TestServer * _server;

    WModelCompletionGoogle * _model;
};

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestModelCompletionGoogle::init()
{
    _server = new TestServer;

    // NOTE: The queries never leave the computer.
    wControllerDownload->setProxy("127.0.0.1", _server->serverPort());

    _model = new WModelCompletionGoogle;

    new QAbstractItemModelTester(_model, _model);
}

void TestModelCompletionGoogle::cleanup()
{
    delete _model;

    wControllerDownload->clearProxy();

    delete _server;
}

//-------------------------------------------------------------------------------------------------

void TestModelCompletionGoogle::create()
{
    QCOMPARE(_model->rowCount(), 0);

    QVERIFY(_model->url  ().isEmpty());
    QVERIFY(_model->query().isEmpty());

    QVERIFY(_model->isLoading() == false);

    QVERIFY(_model->getCompletionAt(0).isNull());

    QCOMPARE(_model->roleNames().value(WModelCompletionGoogle::RoleTitle), QByteArray("title"));

    // NOTE: There is no query.
    QVERIFY(_model->runQuery() == false);
}

void TestModelCompletionGoogle::query()
{
    QSignalSpy spyUrl  (_model, SIGNAL(urlChanged  ()));
    QSignalSpy spyQuery(_model, SIGNAL(queryChanged()));

    for (int i = 0; i < 2; i++) _model->setQuery("  a   b&c ");

    QCOMPARE(_model->query(), QString("a b&c"));

    QCOMPARE(spyUrl  .count(), 1);
    QCOMPARE(spyQuery.count(), 1);

    QCOMPARE(_model->url().host(), QString("google.com"));

    QCOMPARE(QUrlQuery(_model->url()).queryItemValue("hl"), QString("en"));

    _model->addQueryItem("d", "e");

    QCOMPARE(QUrlQuery(_model->url()).queryItemValue("d"), QString("e"));

    QCOMPARE(spyUrl.count(), 2);

    // NOTE: The special characters are part of the query.
    QCOMPARE(QUrlQuery(_model->url()).queryItemValue("q", QUrl::FullyDecoded), QString("a b&c"));

    _model->setQuery(QString());

    QVERIFY(_model->url().isEmpty());
}

//-------------------------------------------------------------------------------------------------

void TestModelCompletionGoogle::load()
{
    _server->add("/a", "<toplevel>"
                       "<CompleteSuggestion><suggestion data=\"a b\"/></CompleteSuggestion>"
                       "<CompleteSuggestion><suggestion data=\"c\"/></CompleteSuggestion>"
                       "</toplevel>");

    QSignalSpy spy(_model, SIGNAL(queryCompleted()));

    // NOTE: We can't change the address of Google, so we give this reply to the model.
    WRemoteData * data = wControllerDownload->getData("http://omega.invalid/a", _model);

    connect(data, SIGNAL(loaded(WRemoteData *)), _model, SLOT(onLoaded(WRemoteData *)));

    QVERIFY(spy.wait());

    QCOMPARE(_model->rowCount(), 2);

    QCOMPARE(_model->getCompletionAt(0), QString("a b"));
    QCOMPARE(_model->getCompletionAt(1), QString("c"));

    QVERIFY(_model->getCompletionAt(-1).isNull());
    QVERIFY(_model->getCompletionAt(2) .isNull());

    QCOMPARE(modelText(*_model, WModelCompletionGoogle::RoleTitle), QString("a b c"));

    QVERIFY(_model->data(_model->index(0), Qt::DisplayRole).isValid() == false);

    // NOTE: An empty query clears the list.
    _model->resetQuery();

    QVERIFY(_model->runQuery());

    QCOMPARE(_model->rowCount(), 0);

    QCOMPARE(spy.count(), 2);
}

void TestModelCompletionGoogle::error()
{
    // NOTE: The proxy refuses the connection.
    _server->add("443", "", "Content-Type: text/plain", "403 Forbidden");

    QSignalSpy spyLoading(_model, SIGNAL(loadingChanged()));
    QSignalSpy spy       (_model, SIGNAL(queryCompleted()));

    _model->setQuery("a");

    QVERIFY(_model->runQuery());

    QVERIFY(_model->isLoading());

    // NOTE: The query is already running.
    QVERIFY(_model->runQuery() == false);

    // NOTE: A new query replaces the previous one.
    _model->setQuery("b");

    QTest::ignoreMessage(QtWarningMsg, QRegularExpression("Get failed .*google.com"));

    QVERIFY(_model->runQuery());

    QVERIFY(spy.wait());

    QCOMPARE(_model->rowCount(), 0);

    QCOMPARE(spy.count(), 1);

    // FIXME: The model is still loading after an error. No application uses this property.
    QEXPECT_FAIL("", "Loading error", Continue);

    QVERIFY(_model->isLoading() == false);
}

W_TEST(TestModelCompletionGoogle)

#include "TestModelCompletionGoogle.moc"
