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

// Test includes
#include "TestQml.h"

//-------------------------------------------------------------------------------------------------
// TestBaseLineEdit
//-------------------------------------------------------------------------------------------------

class TestBaseLineEdit : public TestQml
{
    Q_OBJECT

public:
    TestBaseLineEdit() : TestQml("components") {}

private slots:
    void init();

    void create();

    void moveCursor();

    void select   ();
    void selectAll();
    void clear    ();

    void focus          ();
    void focusAutoSelect();

    void click     ();
    void clickRight();

    void type         ();
    void typeMaximum  ();
    void typeDisabled ();

    void keys    ();
    void keysEdge();
};

//-------------------------------------------------------------------------------------------------
// Private slots
//-------------------------------------------------------------------------------------------------

void TestBaseLineEdit::init()
{
    load("BaseLineEdit"
         "{"
         "    property string keys;"

         "    width: 200;"

         "    function onKeyPressed (event) { keys += 'P' + event.text }"
         "    function onKeyReleased(event) { keys += 'R' + event.text }"
         "}");
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestBaseLineEdit::create()
{
    QCOMPARE(run("text").toString(), QString());

    QCOMPARE(run("isFocused").toBool(), false);
    QCOMPARE(run("isHovered").toBool(), false);

    // NOTE: The default text is only visible when the line is empty.
    QCOMPARE(run("itemTextDefault.visible").toBool(), true);

    run("text = 'Hello'");

    QCOMPARE(run("itemTextDefault.visible").toBool(), false);
}

void TestBaseLineEdit::moveCursor()
{
    run("text = 'Hello'");

    run("moveCursorAt(2)");

    QCOMPARE(run("cursorPosition").toInt(), 2);

    run("moveCursorAtEnd()");

    QCOMPARE(run("cursorPosition").toInt(), 5);

    run("moveCursorAtStart()");

    QCOMPARE(run("cursorPosition").toInt(), 0);
}

void TestBaseLineEdit::select()
{
    run("text = 'Hello world'");

    run("select(6, 11)");

    QCOMPARE(run("selectedText").toString(), QString("world"));

    QCOMPARE(run("selectionStart").toInt(), 6);
    QCOMPARE(run("selectionEnd")  .toInt(), 11);

    run("deselect()");

    QCOMPARE(run("selectedText").toString(), QString());

    QCOMPARE(run("text").toString(), QString("Hello world"));
}

void TestBaseLineEdit::selectAll()
{
    run("text = 'Hello world'");

    run("selectAll()");

    QCOMPARE(run("selectedText").toString(), QString("Hello world"));
}

void TestBaseLineEdit::clear()
{
    run("text = 'Hello'");

    QSignalSpy spy(_item, SIGNAL(textChanged()));

    run("clear()");

    QCOMPARE(run("text").toString(), QString());

    QCOMPARE(spy.count(), 1);
}

void TestBaseLineEdit::focus()
{
    run("autoSelect = false; text = 'Hello'");

    run("setFocus()");

    QCOMPARE(run("isFocused")   .toBool  (), true);
    QCOMPARE(run("selectedText").toString(), QString());

    run("select(0, 2)");

    // NOTE: The selection is cleared when we lose the focus.
    run("window.clearFocus()");

    QCOMPARE(run("isFocused")   .toBool  (), false);
    QCOMPARE(run("selectedText").toString(), QString());
}

void TestBaseLineEdit::focusAutoSelect()
{
    run("text = 'Hello'");

    run("setFocus()");

    QTRY_COMPARE(run("selectedText").toString(), QString("Hello"));
}

void TestBaseLineEdit::click()
{
    QTest::mouseClick(_view, Qt::LeftButton, Qt::NoModifier, QPoint(10, 5));

    QCOMPARE(run("isFocused").toBool(), true);
}

void TestBaseLineEdit::clickRight()
{
    QTest::mouseClick(_view, Qt::RightButton, Qt::NoModifier, QPoint(10, 5));

    QCOMPARE(run("isFocused").toBool(), false);
}

void TestBaseLineEdit::type()
{
    run("autoSelect = false; setFocus()");

    keyClicks("abc");

    QCOMPARE(run("text").toString(), QString("abc"));

    QTest::keyClick(_view, Qt::Key_Backspace);

    QCOMPARE(run("text").toString(), QString("ab"));
}

void TestBaseLineEdit::typeMaximum()
{
    run("autoSelect = false; maximumLength = 2; setFocus()");

    keyClicks("abc");

    QCOMPARE(run("text").toString(), QString("ab"));
}

void TestBaseLineEdit::typeDisabled()
{
    run("enabled = false; setFocus()");

    keyClicks("abc");

    QCOMPARE(run("text").toString(), QString());
}

void TestBaseLineEdit::keys()
{
    run("autoSelect = false; setFocus()");

    keyClicks("ab");

    QCOMPARE(run("keys").toString(), QString("PaRaPbRb"));
}

void TestBaseLineEdit::keysEdge()
{
    run("autoSelect = false; text = 'ab'; setFocus(); moveCursorAtStart()");

    // NOTE: The line keeps the arrows on its edges, otherwise they would move the focus.
    QKeyEvent left(QEvent::KeyPress, Qt::Key_Left, Qt::NoModifier);

    QCoreApplication::sendEvent(_view, &left);

    QVERIFY(left.isAccepted());

    run("moveCursorAtEnd()");

    QKeyEvent right(QEvent::KeyPress, Qt::Key_Right, Qt::NoModifier);

    QCoreApplication::sendEvent(_view, &right);

    QVERIFY(right.isAccepted());
}

W_TEST(TestBaseLineEdit)

#include "TestBaseLineEdit.moc"
