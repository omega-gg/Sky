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

#include "WFfmpegEncoder.h"

#ifndef SK_NO_FFMPEGENCODER

// Qt includes
#include <QString>

// FFmpeg includes
extern "C"
{
#include <libavcodec/avcodec.h>
#include <libavutil/hwcontext.h>
#include <libavutil/pixdesc.h>
#include <libswscale/swscale.h>
}

//-------------------------------------------------------------------------------------------------
// Static variables

// NOTE: The H264 encoders, the hardware ones first. h264_vaapi only takes the frames of a device.
static const char * FFMPEGENCODER_NAMES[] =
{
#ifdef Q_OS_WIN
    "h264_nvenc", "h264_amf", "h264_mf",
#elif defined(Q_OS_MACOS) || defined(Q_OS_IOS)
    "h264_videotoolbox",
#elif defined(Q_OS_ANDROID)
    "h264_mediacodec",
#else
    "h264_vaapi", "h264_nvenc", "h264_amf",
#endif
    "libopenh264"
};

static const int FFMPEGENCODER_COUNT = sizeof(FFMPEGENCODER_NAMES) / sizeof(const char *);

// NOTE: We start from the last encoder that opened, for memory frames and for the device ones,
//       and try the ones before it last.
static QAtomicInt FFMPEGENCODER_INDEX[2];

static const AVRational FFMPEGENCODER_MSEC = { 1, 1000 };

//-------------------------------------------------------------------------------------------------
// Static functions

// NOTE: The GPU filter resizing the frames of a device to NV12, and the format of these frames.
static QString getScale(AVHWDeviceType type, AVPixelFormat * format)
{
    if (type == AV_HWDEVICE_TYPE_D3D11VA)
    {
        *format = AV_PIX_FMT_D3D11;

        return "scale_d3d11=width=%1:height=%2:format=nv12";
    }
    else if (type == AV_HWDEVICE_TYPE_VAAPI)
    {
        *format = AV_PIX_FMT_VAAPI;

        return "scale_vaapi=w=%1:h=%2:format=nv12";
    }
    else if (type == AV_HWDEVICE_TYPE_VIDEOTOOLBOX)
    {
        *format = AV_PIX_FMT_VIDEOTOOLBOX;

        return "scale_vt=w=%1:h=%2";
    }

    *format = AV_PIX_FMT_NONE;

    return QString();
}

// NOTE: A frame keeps its buffer, unless its size or format changes or the encoder still holds it:
//       a new buffer costs less than copying the old one to write over it.
static bool getBuffer(AVFrame * frame, int format, int width, int height)
{
    if (frame->format == format && frame->width == width && frame->height == height
        &&
        sk_av_frame_is_writable(frame)) return true;

    sk_av_frame_unref(frame);

    frame->format = format;

    frame->width  = width;
    frame->height = height;

    return (sk_av_frame_get_buffer(frame, 0) >= 0);
}

// NOTE: The format of the frames when the encoder takes it, so they skip the scaler, otherwise its
//       first memory format.
static AVPixelFormat getFormat(const AVCodec * encoder, AVPixelFormat format)
{
    const AVPixelFormat * formats = NULL;

    if (sk_avcodec_get_supported_config(NULL, encoder, AV_CODEC_CONFIG_PIX_FORMAT, 0,
                                        (const void **) &formats, NULL) < 0 || formats == NULL)
    {
        return AV_PIX_FMT_YUV420P;
    }

    AVPixelFormat formatMemory = AV_PIX_FMT_NONE;

    for (int i = 0; formats[i] != AV_PIX_FMT_NONE; i++)
    {
        if (formats[i] == format) return format;

        if (formatMemory == AV_PIX_FMT_NONE
            &&
            (sk_av_pix_fmt_desc_get(formats[i])->flags & AV_PIX_FMT_FLAG_HWACCEL) == 0)
        {
            formatMemory = formats[i];
        }
    }

    if (formatMemory == AV_PIX_FMT_NONE) return AV_PIX_FMT_YUV420P;

    return formatMemory;
}

//=================================================================================================
// WFfmpegEncoderPrivate
//=================================================================================================

WFfmpegEncoderPrivate::WFfmpegEncoderPrivate(WFfmpegEncoder * p) : WPrivate(p) {}

/* virtual */ WFfmpegEncoderPrivate::~WFfmpegEncoderPrivate()
{
    sk_avcodec_free_context(&context);

    sk_av_buffer_unref(&device);

    sk_sws_freeContext(scale);

    sk_av_frame_free(&frameSoftware);
    sk_av_frame_free(&frameScaled);
}

//-------------------------------------------------------------------------------------------------

void WFfmpegEncoderPrivate::init()
{
    context = NULL;
    device  = NULL;

    format     = AV_PIX_FMT_NONE;
    colorSpace = AVCOL_SPC_UNSPECIFIED;
    colorRange = AVCOL_RANGE_UNSPECIFIED;
    frameRate  = 0;
    bitRate    = 0;
    header     = false;

    graphFormat = AV_PIX_FMT_NONE;
    graphWidth  = 0;
    graphHeight = 0;

    sent = false;

    scale = NULL;

    frameSoftware = sk_av_frame_alloc();
    frameScaled   = sk_av_frame_alloc();
}

//-------------------------------------------------------------------------------------------------
// Private functions
//-------------------------------------------------------------------------------------------------

AVCodecContext * WFfmpegEncoderPrivate::openContext(const AVCodec * encoder, AVBufferRef * device,
                                                    int formatDevice, int width, int height)
{
    AVPixelFormat formatHardware = static_cast<AVPixelFormat> (formatDevice);

    AVCodecContext * context = sk_avcodec_alloc_context3(encoder);

    context->width  = width;
    context->height = height;

    context->sample_aspect_ratio = av_make_q(1, 1);

    // NOTE: The stream tells the colors of its source, the conversions keep them.
    context->colorspace  = static_cast<AVColorSpace> (colorSpace);
    context->color_range = static_cast<AVColorRange> (colorRange);

    context->time_base = FFMPEGENCODER_MSEC;
    context->framerate = sk_av_d2q(frameRate, 1000);

    // NOTE: A keyframe every 2 seconds and no B frames, for a live stream.
    context->gop_size     = qRound(frameRate * 2);
    context->max_b_frames = 0;

    // NOTE: A live stream keeps its peaks at its bit rate over a second, so a link that takes
    //       the bit rate takes the stream.
    context->bit_rate       = bitRate;
    context->rc_max_rate    = bitRate;
    context->rc_buffer_size = bitRate;

    if (header) context->flags |= AV_CODEC_FLAG_GLOBAL_HEADER;

    if (formatHardware != AV_PIX_FMT_NONE && getFormat(encoder, formatHardware) == formatHardware)
    {
        // NOTE: The context tells the device and the size, the frames come from the filter.
        AVBufferRef * frames = sk_av_hwframe_ctx_alloc(device);

        AVHWFramesContext * data = reinterpret_cast<AVHWFramesContext *> (frames->data);

        data->format    = formatHardware;
        data->sw_format = AV_PIX_FMT_NV12;

        data->width  = width;
        data->height = height;

        if (sk_av_hwframe_ctx_init(frames) < 0)
        {
            sk_av_buffer_unref(&frames);

            sk_avcodec_free_context(&context);

            return NULL;
        }

        context->pix_fmt    = formatHardware;
        context->sw_pix_fmt = AV_PIX_FMT_NV12;

        context->hw_frames_ctx = frames;
    }
    else context->pix_fmt = getFormat(encoder, static_cast<AVPixelFormat> (format));

    if (sk_avcodec_open2(context, encoder, NULL) < 0)
    {
        sk_avcodec_free_context(&context);

        return NULL;
    }

    return context;
}

bool WFfmpegEncoderPrivate::openMemory()
{
    AVCodecContext * context = openContext(this->context->codec, NULL, AV_PIX_FMT_NONE,
                                           this->context->width, this->context->height);

    if (context == NULL) return false;

    qWarning("WFfmpegEncoderPrivate::openMemory: %s takes memory frames.", context->codec->name);

    sk_avcodec_free_context(&(this->context));

    this->context = context;

    sk_av_buffer_unref(&device);

    graph.clear();

    graphFormat = AV_PIX_FMT_NONE;

    return true;
}

int WFfmpegEncoderPrivate::sendFrame(AVFrame * frame)
{
    AVFrame * input = (device) ? applyGraph(frame) : applyScale(frame);

    if (input == NULL) return AVERROR_UNKNOWN;

    input->pts = frame->pts;

    // NOTE: The encoder makes a keyframe of each I frame it gets, the GOP is its own.
    input->pict_type = AV_PICTURE_TYPE_NONE;

    return sk_avcodec_send_frame(context, input);
}

// NOTE: A memory frame, when the GPU could not decode its stream, goes to the device first: a
//       copy costs less than a resize on the CPU.
AVFrame * WFfmpegEncoderPrivate::applyGraph(AVFrame * frame)
{
    if (graphFormat != frame->format
        ||
        graphWidth != frame->width || graphHeight != frame->height)
    {
        graphFormat = frame->format;
        graphWidth  = frame->width;
        graphHeight = frame->height;

        QByteArray string = filter;

        if (frame->hw_frames_ctx == NULL) string.prepend("format=nv12,hwupload,");

        if (graph.create(frame, string.constData(), device) == false)
        {
            qWarning("WFfmpegEncoderPrivate::applyGraph: Cannot create the filter %s.",
                     string.constData());
        }
    }

    if (graph.apply(frame, frameScaled) == false) return NULL;

    return frameScaled;
}

// NOTE: A device frame comes to memory then to the size and format of the encoder when they
//       differ.
AVFrame * WFfmpegEncoderPrivate::applyScale(AVFrame * frame)
{
    if (frame->hw_frames_ctx)
    {
        AVHWFramesContext * frames = reinterpret_cast<AVHWFramesContext *>
                                     (frame->hw_frames_ctx->data);

        if (getBuffer(frameSoftware, frames->sw_format, frame->width, frame->height) == false
            ||
            sk_av_hwframe_transfer_data(frameSoftware, frame, 0) < 0) return NULL;

        frame = frameSoftware;
    }

    if (frame->format == context->pix_fmt
        &&
        frame->width == context->width && frame->height == context->height) return frame;

    SwsContext * contextScale = sk_sws_getCachedContext(scale, frame->width, frame->height,
                                                        static_cast<AVPixelFormat> (frame->format),
                                                        context->width, context->height,
                                                        context->pix_fmt, SWS_BILINEAR, NULL, NULL,
                                                        NULL);

    // NOTE: The frame stays in its range, as the stream tells. A new context keeps the range of
    //       the previous one.
    int range = (frame->color_range == AVCOL_RANGE_JPEG);

    if (contextScale && contextScale->src_range != range)
    {
        const int * coefficients = sk_sws_getCoefficients(SWS_CS_DEFAULT);

        sk_sws_setColorspaceDetails(contextScale, coefficients, range, coefficients, range, 0,
                                    1 << 16, 1 << 16);
    }

    scale = contextScale;

    if (scale == NULL
        ||
        getBuffer(frameScaled, context->pix_fmt, context->width, context->height) == false)
    {
        return NULL;
    }

    sk_sws_scale(scale, frame->data, frame->linesize, 0, frame->height, frameScaled->data,
                 frameScaled->linesize);

    return frameScaled;
}

//=================================================================================================
// WFfmpegEncoder
//=================================================================================================

WFfmpegEncoder::WFfmpegEncoder() : WPrivatable(new WFfmpegEncoderPrivate(this))
{
    Q_D(WFfmpegEncoder); d->init();
}

//-------------------------------------------------------------------------------------------------
// Interface
//-------------------------------------------------------------------------------------------------

bool WFfmpegEncoder::open(AVBufferRef * device, const AVCodecParameters * parameters, int width,
                          int height, qreal frameRate, int bitRate, bool header)
{
    Q_D(WFfmpegEncoder);

    close();

    // NOTE: The frames of a device come to memory in NV12, the others go to 8-bit 4:2:0 as the
    //       device decodes it: an encoder that takes 4:4:4 would keep it.
    d->format = (device) ? AV_PIX_FMT_NV12 : AV_PIX_FMT_YUV420P;

    // NOTE: An RGB source becomes YUV, its color space is left to the receiver.
    if (parameters->color_space == AVCOL_SPC_RGB)
    {
         d->colorSpace = AVCOL_SPC_UNSPECIFIED;
    }
    else d->colorSpace = parameters->color_space;

    d->colorRange = parameters->color_range;

    d->frameRate = frameRate;
    d->bitRate   = bitRate;
    d->header    = header;

    AVPixelFormat formatDevice = AV_PIX_FMT_NONE;

    QString filter;

    if (device)
    {
        AVHWDeviceType type = reinterpret_cast<AVHWDeviceContext *> (device->data)->type;

        filter = getScale(type, &formatDevice);

        if (formatDevice != AV_PIX_FMT_NONE) filter = filter.arg(width).arg(height);
    }

    QAtomicInt & index = FFMPEGENCODER_INDEX[(formatDevice != AV_PIX_FMT_NONE)];

    int start = index.loadRelaxed();

    for (int n = 0; n < FFMPEGENCODER_COUNT; n++)
    {
        int i = (start + n) % FFMPEGENCODER_COUNT;

        const char * name = FFMPEGENCODER_NAMES[i];

        const AVCodec * encoder = sk_avcodec_find_encoder_by_name(name);

        if (encoder == NULL) continue;

        AVCodecContext * context = d->openContext(encoder, device, formatDevice, width, height);

        if (context == NULL) continue;

        if (context->hw_frames_ctx)
        {
            qDebug("WFfmpegEncoder::open: Encoding with %s on the GPU.", name);

            d->device = sk_av_buffer_ref(device);

            d->filter = filter.toLatin1();
        }
        else qDebug("WFfmpegEncoder::open: Encoding with %s.", name);

        index.storeRelaxed(i);

        d->context = context;

        return true;
    }

    return false;
}

void WFfmpegEncoder::close()
{
    Q_D(WFfmpegEncoder);

    sk_avcodec_free_context(&(d->context));

    sk_av_buffer_unref(&(d->device));

    d->graph.clear();

    d->graphFormat = AV_PIX_FMT_NONE;

    d->sent = false;

    sk_sws_freeContext(d->scale);

    d->scale = NULL;

    sk_av_frame_unref(d->frameSoftware);
    sk_av_frame_unref(d->frameScaled);
}

int WFfmpegEncoder::send(AVFrame * frame)
{
    Q_D(WFfmpegEncoder);

    if (frame == NULL) return sk_avcodec_send_frame(d->context, NULL);

    int result = d->sendFrame(frame);

    // NOTE: An encoder can fail on its first device frame (h264_mf with no D3D manager): the same
    //       encoder takes memory frames then, so the header we gave stays valid.
    if (result < 0 && d->sent == false && d->device && d->openMemory())
    {
        result = d->sendFrame(frame);
    }

    if (result >= 0) d->sent = true;

    return result;
}

//-------------------------------------------------------------------------------------------------
// Properties
//-------------------------------------------------------------------------------------------------

AVCodecContext * WFfmpegEncoder::context() const
{
    Q_D(const WFfmpegEncoder); return d->context;
}

#endif // SK_NO_FFMPEGENCODER
