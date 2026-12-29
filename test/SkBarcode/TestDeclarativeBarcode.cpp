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
#include <WBarcodeWriter>
#include <WDeclarativeBarcode>

// Test includes
#include <Test.h>
#include <TestItem.h>

//-------------------------------------------------------------------------------------------------
// TestDeclarativeBarcode
//-------------------------------------------------------------------------------------------------

class TestDeclarativeBarcode : public QObject
{
    Q_OBJECT

private slots:
    void init   ();
    void cleanup();

    void load       ();
    void loadVisible();
    void loadMode   ();
    void complete   ();

private: // Functions
    QImage image();

private: // Variables
    TestItem * _view;

    WDeclarativeBarcode * _item;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

// NOTE: What the item should show.
QImage TestDeclarativeBarcode::image()
{
    return WBarcodeWriter::write(_item->text(),
                                 static_cast<WBarcodeWriter::Type> (_item->barcodeType()),
                                 _item->prefix(), _item->margins()).image;
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestDeclarativeBarcode::init()
{
    _view = new TestItem;
    _item = new WDeclarativeBarcode;

    _view->add(_item);
}

void TestDeclarativeBarcode::cleanup()
{
    delete _item;
    delete _view;
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeBarcode::load()
{
    QCOMPARE(_item->barcodeType(), WDeclarativeBarcode::Text);

    QCOMPARE(_item->margins(), 1);

    QVERIFY(_item->toImage().isNull());

    QSignalSpy spyText   (_item, SIGNAL(textChanged   ()));
    QSignalSpy spyPrefix (_item, SIGNAL(prefixChanged ()));
    QSignalSpy spyType   (_item, SIGNAL(typeChanged   ()));
    QSignalSpy spyMargins(_item, SIGNAL(marginsChanged()));

    for (int i = 0; i < 2; i++) _item->setText("a");

    QCOMPARE(_item->toImage().size(), QSize(23, 23));

    QCOMPARE(_item->toImage().convertToFormat(QImage::Format_Grayscale8), image());

    for (int i = 0; i < 2; i++) _item->setMargins(3);

    QCOMPARE(_item->toImage().size(), QSize(27, 27));

    for (int i = 0; i < 2; i++) _item->setBarcodeType(WDeclarativeBarcode::Vbml);

    QCOMPARE(_item->toImage().convertToFormat(QImage::Format_Grayscale8), image());

    for (int i = 0; i < 2; i++) _item->setPrefix("https://vbml.omega.gg/");

    QCOMPARE(_item->toImage().convertToFormat(QImage::Format_Grayscale8), image());

    _item->setText(QString());

    QVERIFY(_item->toImage().isNull());

    QCOMPARE(spyText   .count(), 2);
    QCOMPARE(spyPrefix .count(), 1);
    QCOMPARE(spyType   .count(), 1);
    QCOMPARE(spyMargins.count(), 1);
}

void TestDeclarativeBarcode::loadVisible()
{
    _item->setLoadMode(WDeclarativeImageBase::LoadVisible);

    _item->setText("a");

    QCOMPARE(_item->toImage().size(), QSize(23, 23));

    _item->setVisible(false);

    _item->setMargins(3);

    QCOMPARE(_item->toImage().size(), QSize(23, 23));

    _item->setVisible(true);

    // FIXME: This calls the loadVisible function of the image instead of ours. Our applications
    //        don't use this item.
    QEXPECT_FAIL("", "The code is not updated", Continue);

    QCOMPARE(_item->toImage().size(), QSize(27, 27));
}

// NOTE: The code loads when we no longer wait for the item to be visible.
void TestDeclarativeBarcode::loadMode()
{
    _item->setVisible(false);

    _item->setLoadMode(WDeclarativeImageBase::LoadVisible);

    _item->setText("a");

    QVERIFY(_item->toImage().isNull());

    _item->setLoadMode(WDeclarativeImageBase::LoadAlways);

    QCOMPARE(_item->toImage().size(), QSize(23, 23));
}

void TestDeclarativeBarcode::complete()
{
    WDeclarativeBarcode item;

    QQmlParserStatus * status = static_cast<QQmlParserStatus *> (&item);

    status->classBegin();

    item.setText   ("a");
    item.setMargins(3);

    QVERIFY(item.toImage().isNull());

    status->componentComplete();

    QCOMPARE(item.toImage().size(), QSize(27, 27));
}

W_TEST(TestDeclarativeBarcode)

#include "TestDeclarativeBarcode.moc"
