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
#include <QTemporaryDir>

// Sk includes
#ifdef TEST_GUI
#include <WApplication>
#else
#include <WCoreApplication>
#endif
#include <WControllerFile>

// Test includes
#include <Test.h>

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

int main(int argc, char * argv[])
{
#ifdef TEST_GUI
    QCoreApplication * application = WApplication::create(argc, argv, Sk::Multiple);
#else
    QCoreApplication * application = WCoreApplication::create(argc, argv);
#endif

    // NOTE: We never touch the files of the user.
    QTemporaryDir dir;

    wControllerFile->setPathStorage(dir.path());

    // NOTE: This runs a single class. We can't use an argument because Qt Test rewrites them when
    //       it restarts the application with callgrind.
    QByteArray name = qgetenv("SK_TEST");

    int count  = 0;
    int result = 0;

    foreach (TestCreate create, tests)
    {
        QObject * test = create();

        if (name.isEmpty() || name == test->metaObject()->className())
        {
            count++;

            result |= QTest::qExec(test, argc, argv);
        }

        delete test;
    }

    delete application;

    // NOTE: Running nothing is a failure.
    if (count) return result;
    else       return 1;
}
