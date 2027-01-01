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

#ifndef TEST_H
#define TEST_H

// Qt includes
#include <QtTest>

//-------------------------------------------------------------------------------------------------
// Defines

// NOTE: This adds the class to the tests that we run in main.cpp.
#define W_TEST(Class)                                                                          \
                                                                                               \
static const bool test##Class = (tests.append([]() -> QObject * { return new Class; }), true);

// NOTE: The controllers are shared between the classes, so we create them once.
#define W_TEST_CONTROLLER(Class)                 \
                                                 \
    if (Class::instance()->isCreated() == false) \
    {                                            \
        W_CREATE_CONTROLLER(Class);              \
    }

//-------------------------------------------------------------------------------------------------
// Global variables

typedef QObject * (*TestCreate)();

inline QList<TestCreate> tests;

#endif // TEST_H
