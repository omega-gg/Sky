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

import QtQuick 2.0

// NOTE: This replaces the WebView of Qt, the tests load the pages and answer the scripts.
Item
{
    //---------------------------------------------------------------------------------------------
    // Properties
    //---------------------------------------------------------------------------------------------

    property url url

    property string script

    property variant callback

    //---------------------------------------------------------------------------------------------
    // Enums
    //---------------------------------------------------------------------------------------------

    enum LoadStatus
    {
        LoadStartedStatus, LoadStoppedStatus, LoadSucceededStatus, LoadFailedStatus
    }

    //---------------------------------------------------------------------------------------------
    // Signals
    //---------------------------------------------------------------------------------------------

    signal loadingChanged(variant request)

    //---------------------------------------------------------------------------------------------
    // Functions
    //---------------------------------------------------------------------------------------------

    function runJavaScript(script, callback)
    {
        this.script   = script;
        this.callback = callback;
    }

    function load(status)
    {
        loadingChanged({ "status": status });
    }

    function answer(value)
    {
        callback(value);
    }
}
