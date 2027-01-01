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
#include <QDir>
#include <QQmlComponent>
#include <QQmlEngine>

// Sk includes
#include <WControllerDeclarative>

// Test includes
#include "TestQml.h"

//-------------------------------------------------------------------------------------------------
// TestPerformance
//-------------------------------------------------------------------------------------------------

class TestPerformance : public TestQml
{
    Q_OBJECT

public:
    TestPerformance() : TestQml("components") {}

private slots:
    void benchLoad();

    void benchCreate_data();
    void benchCreate     ();
};

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

// NOTE: This compiles every component, it's a part of the startup time of an application.
void TestPerformance::benchLoad()
{
    QQmlEngine * engine = wControllerDeclarative->engine();

    QFileInfoList list = QDir(_path).entryInfoList(QStringList("*.qml"));

    engine->clearComponentCache();

    QBENCHMARK
    {
        foreach (const QFileInfo & info, list)
        {
            QQmlComponent component(engine, QUrl::fromLocalFile(info.filePath()));

            QVERIFY(component.isReady());
        }
    }
}

void TestPerformance::benchCreate_data()
{
    QTest::addColumn<QString>("name");

    QTest::newRow("StyleComponents") << "StyleComponents";
    QTest::newRow("TabsBrowser")     << "TabsBrowser";
    QTest::newRow("WallVideo")       << "WallVideo";
}

void TestPerformance::benchCreate()
{
    QFETCH(QString, name);

    QQmlComponent component(wControllerDeclarative->engine(),
                            QUrl::fromLocalFile(_path + name + ".qml"));

    QVERIFY(component.isReady());

    QBENCHMARK
    {
        delete component.create(qmlContext(_view));
    }
}

W_TEST(TestPerformance)

#include "TestPerformance.moc"
