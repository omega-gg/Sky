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

#ifndef TESTITEM_H
#define TESTITEM_H

// Sk includes
#include <WView>

//-------------------------------------------------------------------------------------------------
// TestItem
//-------------------------------------------------------------------------------------------------

// NOTE: A white view that renders its items in an image. We never show it.
class TestItem : public WView
{
public:
    TestItem(int width = 16, int height = 16)
    {
        resize(width, height);

        setColor(Qt::white);
    }

public: // Interface
    void add(QQuickItem * item, int width = 16, int height = 16)
    {
        item->setParentItem(contentItem());

        item->setSize(QSizeF(width, height));
    }

    QColor pixel(int x, int y)
    {
        return grabWindow().pixelColor(x, y);
    }

    // NOTE: A move with the left button down. The position is on the screen.
    void mouseDrag(int x, int y)
    {
        QPoint global(x, y);

        QCursor::setPos(global);

        QMouseEvent event(QEvent::MouseMove, mapFromGlobal(global), global, Qt::NoButton,
                          Qt::LeftButton, Qt::NoModifier);

        QCoreApplication::sendEvent(this, &event);
    }
};

#endif // TESTITEM_H
