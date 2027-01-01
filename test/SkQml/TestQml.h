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

#ifndef TESTQML_H
#define TESTQML_H

// Qt includes
#include <QQuickItem>

// Sk includes
#include <WView>

// Test includes
#include <Test.h>

//-------------------------------------------------------------------------------------------------
// TestQml
//-------------------------------------------------------------------------------------------------

// NOTE: The base of the QML tests. This creates the components in a window with a style, like an
//       application. The set is the folder that we get from all.sh: 'components' or 'touch'.
class TestQml : public QObject
{
    Q_OBJECT

protected:
    TestQml(const QString & set);

private slots:
    void initTestCase   ();
    void cleanupTestCase();

    void cleanup();

protected: // Functions
    // NOTE: This returns NULL and fills _error when the component is broken.
    QObject * createObject(const QString & content);

    // NOTE: This creates the item that we test. After that any QML warning is a failure.
    void load(const QString & content);

    // NOTE: This runs a script on the item and returns the last value.
    QVariant run(const QString & script);

    // NOTE: Qt Test only has it for the widgets.
    void keyClicks(const QString & text);

protected: // Variables
    QString _path;

    WView      * _view;
    QQuickItem * _item;

    QString _error;
};

#endif // TESTQML_H
