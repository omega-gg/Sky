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
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>

// Sk includes
#include <WControllerDeclarative>

// Test includes
#include <Test.h>

class TestControllerDeclarative : public QObject
{
    Q_OBJECT

private slots:
    void controller();

    void contextProperty();

    void componentCache();
};

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestControllerDeclarative::controller()
{
    QVERIFY(wControllerDeclarative->isCreated());

    QTest::ignoreMessage(QtWarningMsg,
                         "WController::initController: Controller is already initialized.");

    QQmlEngine * engine = wControllerDeclarative->engine();

    wControllerDeclarative->initController();

    QCOMPARE(wControllerDeclarative->engine(), engine);
}

void TestControllerDeclarative::contextProperty()
{
    QObject object;

    wControllerDeclarative->setContextProperty("testValue",  2);
    wControllerDeclarative->setContextProperty("testObject", &object);

    QQmlContext * context = wControllerDeclarative->engine()->rootContext();

    QCOMPARE(context->contextProperty("testValue").toInt(), 2);

    QCOMPARE(context->contextProperty("testObject").value<QObject *>(), &object);
}

void TestControllerDeclarative::componentCache()
{
    QQmlEngine * engine = wControllerDeclarative->engine();

    QTemporaryDir dir;

    QString fileName = dir.path() + "/Test.qml";

    QFile file(fileName);

    for (int i = 0; i < 2; i++)
    {
        QVERIFY(file.open(QIODevice::WriteOnly));

        file.write("import QtQml 2.0\nQtObject { property int value: " + QByteArray::number(i)
                   + " }");

        file.close();

        // NOTE: Without this we would get the first version again.
        wControllerDeclarative->clearComponentCache();

        QQmlComponent component(engine, QUrl::fromLocalFile(fileName));

        QScopedPointer<QObject> object(component.create());

        QVERIFY2(object, component.errorString().C_STR);

        QCOMPARE(object->property("value").toInt(), i);
    }
}

W_TEST(TestControllerDeclarative)

#include "TestControllerDeclarative.moc"
