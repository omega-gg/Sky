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

// Test includes
#include "TestQml.h"

//-------------------------------------------------------------------------------------------------
// TestLoad
//-------------------------------------------------------------------------------------------------

// NOTE: We create every component of the set. Many of them warn because they are alone.
class TestLoad : public TestQml
{
    Q_OBJECT

public:
    TestLoad(const QString & set = "components") : TestQml(set) {}

private slots:
    void component_data();
    void component     ();
};

class TestLoadTouch : public TestLoad
{
    Q_OBJECT

public:
    TestLoadTouch() : TestLoad("touch") {}
};

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestLoad::component_data()
{
    QTest::addColumn<QString>("name");

    foreach (const QFileInfo & info, QDir(_path).entryInfoList(QStringList("*.qml")))
    {
        QString name = info.baseName();

        if (name != "Main") QTest::newRow(name.C_STR) << name;
    }
}

void TestLoad::component()
{
    QFETCH(QString, name);

    QScopedPointer<QObject> object(createObject(name + " {}"));

    QVERIFY2(object, _error.C_STR);
}

W_TEST(TestLoad)
W_TEST(TestLoadTouch)

#include "TestLoad.moc"
