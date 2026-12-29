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
#include <WDeclarativeBorderImage>

// Test includes
#include <Test.h>
#include "TestItem.h"

//-------------------------------------------------------------------------------------------------
// TestDeclarativeBorderImage
//-------------------------------------------------------------------------------------------------

class TestDeclarativeBorderImage : public QObject
{
    Q_OBJECT

private slots:
    void init   ();
    void cleanup();

    void grid();

    void draw    ();
    void tileMode();

private: // Variables
    TestItem * _view;

    WDeclarativeBorderImage * _image;
};

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestDeclarativeBorderImage::init()
{
    _view = new TestItem(32, 32);

    _image = new WDeclarativeBorderImage;

    _image->setSmooth(false);

    _view->add(_image, 32, 32);

    // NOTE: A red image with a blue border of 2 pixels.
    QImage image(8, 8, QImage::Format_RGB32);

    image.fill(Qt::blue);

    for (int y = 2; y < 6; y++)
    {
        for (int x = 2; x < 6; x++) image.setPixelColor(x, y, Qt::red);
    }

    _image->applyImage(image);
}

void TestDeclarativeBorderImage::cleanup()
{
    delete _image;
    delete _view;
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeBorderImage::grid()
{
    WDeclarativeBorderGrid * border = _image->border();

    QCOMPARE(_image->border(), border);

    QCOMPARE(border->left  (), 0);
    QCOMPARE(border->right (), 0);
    QCOMPARE(border->top   (), 0);
    QCOMPARE(border->bottom(), 0);

    QSignalSpy spy(border, SIGNAL(borderChanged()));

    for (int i = 0; i < 2; i++)
    {
        border->setLeft  (1);
        border->setRight (2);
        border->setTop   (3);
        border->setBottom(4);
    }

    QCOMPARE(border->left  (), 1);
    QCOMPARE(border->right (), 2);
    QCOMPARE(border->top   (), 3);
    QCOMPARE(border->bottom(), 4);

    QCOMPARE(spy.count(), 4);
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeBorderImage::draw()
{
    // NOTE: Without a border the whole image is stretched.
    QCOMPARE(_view->pixel(5, 16), QColor(Qt::blue));

    WDeclarativeBorderGrid * border = _image->border();

    border->setLeft  (2);
    border->setRight (2);
    border->setTop   (2);
    border->setBottom(2);

    QImage image = _view->grabWindow();

    QCOMPARE(image.pixelColor( 1, 16), QColor(Qt::blue));
    QCOMPARE(image.pixelColor(30, 16), QColor(Qt::blue));
    QCOMPARE(image.pixelColor(16,  1), QColor(Qt::blue));
    QCOMPARE(image.pixelColor(16, 30), QColor(Qt::blue));

    QCOMPARE(image.pixelColor( 3, 16), QColor(Qt::red));
    QCOMPARE(image.pixelColor(28, 16), QColor(Qt::red));
    QCOMPARE(image.pixelColor(16,  3), QColor(Qt::red));
    QCOMPARE(image.pixelColor(16, 28), QColor(Qt::red));
}

void TestDeclarativeBorderImage::tileMode()
{
    QCOMPARE(_image->horizontalTileMode(), WDeclarativeBorderImage::Stretch);
    QCOMPARE(_image->verticalTileMode  (), WDeclarativeBorderImage::Stretch);

    QSignalSpy spyHorizontal(_image, SIGNAL(horizontalTileModeChanged()));
    QSignalSpy spyVertical  (_image, SIGNAL(verticalTileModeChanged  ()));

    for (int i = 0; i < 2; i++)
    {
        _image->setHorizontalTileMode(WDeclarativeBorderImage::Repeat);
        _image->setVerticalTileMode  (WDeclarativeBorderImage::Repeat);
    }

    QCOMPARE(_image->horizontalTileMode(), WDeclarativeBorderImage::Repeat);
    QCOMPARE(_image->verticalTileMode  (), WDeclarativeBorderImage::Repeat);

    QCOMPARE(spyHorizontal.count(), 1);
    QCOMPARE(spyVertical  .count(), 1);

    WDeclarativeBorderGrid * border = _image->border();

    border->setLeft  (1);
    border->setRight (1);
    border->setTop   (1);
    border->setBottom(1);

    // NOTE: The 6 pixels in the border are repeated five times on each side.
    QImage image = _view->grabWindow();

    for (int i = 1; i < 31; i += 6)
    {
        QCOMPARE(image.pixelColor(i,     i),     QColor(Qt::blue));
        QCOMPARE(image.pixelColor(i + 3, i + 3), QColor(Qt::red));
    }
}

W_TEST(TestDeclarativeBorderImage)

#include "TestDeclarativeBorderImage.moc"
