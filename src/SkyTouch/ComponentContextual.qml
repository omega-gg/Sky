//=================================================================================================
/*
    Copyright (C) 2015-2026 Sky kit authors. <http://omega.gg/Sky>

    Author: Benjamin Arnaud. <http://bunjee.me> <bunjee@omega.gg>

    This file is part of SkyTouch.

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

import QtQuick 1.0
import Sky     1.0

ButtonWideFull
{
    //---------------------------------------------------------------------------------------------
    // Properties
    //---------------------------------------------------------------------------------------------

    /* read */ property bool isActive: (activeIndex == index)

    //---------------------------------------------------------------------------------------------
    // Settings
    //---------------------------------------------------------------------------------------------

    checked: (currentIndex == index)

    iconWidth: (isSourceDefault) ? itemIcon.implicitWidth
                                 : itemIcon.filter.width

    iconHeight: (isSourceDefault) ? itemIcon.implicitHeight
                                  : itemIcon.filter.height

    // NOTE: We have to provide the width and height otherwise we might have incorrect sizes
    //       for cropped portrait covers.
    iconSourceSize:
    {
        var mask = getFilterMask();

        return Qt.size(mask.width, mask.height);
    }

    iconDefaultSize.height: getSourceHeight()

    icon: cover

    // NOTE: Our 'icon' property hides the 'icon' role.
    iconDefault: model.icon

    iconFillMode: (isSourceDefault) ? SkyImage.PreserveAspectFit
                                    : SkyImage.PreserveAspectCrop

    iconAsynchronous: gui.asynchronous

    text: title

    // NOTE: A cover row reads like a ComponentBackendFull row, aligned left after the cover.
    spacing: (isSourceDefault) ? 0 : st.buttonTouch_spacing

    itemText.horizontalAlignment: (isSourceDefault) ? Text.AlignHCenter
                                                    : Text.AlignLeft

    itemText.color: st.getTextColor(isHighlighted, checked, isActive)

    //---------------------------------------------------------------------------------------------
    // Functions
    //---------------------------------------------------------------------------------------------
    // ButtonTouchFull reimplementation

    /* virtual */ function getFilter()
    {
        if (isSourceDefault)
        {
             return getFilterDefault();
        }
        else return getFilterMask();
    }

    //---------------------------------------------------------------------------------------------
    // Virtual

    /* virtual */ function getFilterMask()
    {
        return st.icon_filterRound;
    }
}
