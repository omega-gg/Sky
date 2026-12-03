//=================================================================================================
/*
    Copyright (C) 2015-2026 Sky kit authors. <http://omega.gg/Sky>

    Author: Benjamin Arnaud. <http://bunjee.me> <bunjee@omega.gg>

    This file is part of SkMedia.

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

#ifndef WFFMPEGGRAPH_H
#define WFFMPEGGRAPH_H

// Sk includes
#include <Sk>

#ifndef SK_NO_FFMPEGGRAPH

// Forward declarations
class WFfmpegGraphPrivate;
struct AVFrame;
struct AVBufferRef;

//-------------------------------------------------------------------------------------------------
// WFfmpegGraph
//-------------------------------------------------------------------------------------------------

// NOTE: A video filter, one frame in and one frame out. The frames of a device stay on it, and a
//       memory frame goes to 'device' through an 'hwupload' filter.
class SK_MEDIA_EXPORT WFfmpegGraph : public WPrivatable
{
public:
    WFfmpegGraph();

public: // Interface
    // NOTE: The graph takes the size and the format of this frame.
    bool create(const AVFrame * frame, const char * filter, AVBufferRef * device = NULL);

    void clear();

    // NOTE: The frame stays with the caller, 'output' gets the filtered one.
    bool apply(AVFrame * frame, AVFrame * output);

public: // Properties
    bool isValid() const;

private:
    W_DECLARE_PRIVATE(WFfmpegGraph)
};

#include <private/WFfmpegGraph_p>

#endif // SK_NO_FFMPEGGRAPH
#endif // WFFMPEGGRAPH_H
