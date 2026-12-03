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

#ifndef WFFMPEGENCODER_H
#define WFFMPEGENCODER_H

// Sk includes
#include <Sk>

#ifndef SK_NO_FFMPEGENCODER

// Forward declarations
class WFfmpegEncoderPrivate;
struct AVCodecContext;
struct AVCodecParameters;
struct AVBufferRef;
struct AVFrame;

//-------------------------------------------------------------------------------------------------
// WFfmpegEncoder
//-------------------------------------------------------------------------------------------------

// NOTE: An H264 encoder for the frames of a video, the first one that opens, hardware ones first.
//       The frames of a device go to a hardware encoder as they are, resized on the GPU. Otherwise
//       they come to memory.
class SK_MEDIA_EXPORT WFfmpegEncoder : public WPrivatable
{
public:
    WFfmpegEncoder();

public: // Interface
    // NOTE: The device the frames are decoded on, NULL for none, and the parameters of their
    //       source, for the format of their memory and their colors.
    bool open(AVBufferRef * device, const AVCodecParameters * parameters, int width, int height,
              qreal frameRate, int bitRate, bool header);

    void close();

    // NOTE: The frame stays with the caller, with its time in milliseconds. NULL drains the
    //       encoder, its packets come from avcodec_receive_packet on the context.
    int send(AVFrame * frame);

public: // Properties
    AVCodecContext * context() const;

private:
    W_DECLARE_PRIVATE(WFfmpegEncoder)
};

#include <private/WFfmpegEncoder_p>

#endif // SK_NO_FFMPEGENCODER
#endif // WFFMPEGENCODER_H
