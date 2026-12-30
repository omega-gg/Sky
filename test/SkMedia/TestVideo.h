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

#ifndef TESTVIDEO_H
#define TESTVIDEO_H

// Sk includes
#include <Sk>

#ifndef SK_VLC

// Qt includes
#include <QStringList>

// FFmpeg includes
extern "C"
{
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/opt.h>
#include <libavutil/pixdesc.h>
}

//-------------------------------------------------------------------------------------------------
// TestVideo
//-------------------------------------------------------------------------------------------------

// NOTE: The settings of a video. Each frame is a single gray, lighter every 5 frames, so we
//       recognize them. The audio is a silence.
struct TestVideo
{
    TestVideo()
    {
        codec = "mpeg4";

        width  = 64;
        height = 48;

        count = 50;
        rate  = 25;

        audios = 1;
    }

    // NOTE: The codec of the video, empty for none.
    QByteArray codec;

    int width;
    int height;

    // NOTE: The frames and the frames per second.
    int count;
    int rate;

    int audios;
};

//-------------------------------------------------------------------------------------------------
// Static functions

// NOTE: The luma of a gray, from 0 to 10.
static inline int getLuma(int gray)
{
    return 16 + gray * 20;
}

// NOTE: The gray of a luma, the codecs are not exact.
static inline int getGray(int luma)
{
    return qRound((luma - 16) / 20.0);
}

static inline AVFrame * createFrame(int width, int height, int gray,
                                    AVPixelFormat format = AV_PIX_FMT_YUV420P)
{
    AVFrame * frame = sk_av_frame_alloc();

    frame->format = format;

    frame->width  = width;
    frame->height = height;

    sk_av_frame_get_buffer(frame, 0);

    int lines = (height + 1) / 2;

    memset(frame->data[0], getLuma(gray), frame->linesize[0] * height);

    for (int i = 1; i < 3 && frame->data[i]; i++)
    {
        memset(frame->data[i], 128, frame->linesize[i] * lines);
    }

    return frame;
}

//-------------------------------------------------------------------------------------------------

static inline AVCodecContext * openEncoder(AVFormatContext * format, const QByteArray & codec,
                                           const TestVideo & video)
{
    const AVCodec * encoder = sk_avcodec_find_encoder_by_name(codec.constData());

    if (encoder == NULL) return NULL;

    AVCodecContext * context = sk_avcodec_alloc_context3(encoder);

    if (encoder->type == AVMEDIA_TYPE_VIDEO)
    {
        context->width  = video.width;
        context->height = video.height;

        context->pix_fmt = AV_PIX_FMT_YUV420P;

        context->time_base = av_make_q(1, video.rate);
        context->framerate = av_make_q(video.rate, 1);

        // NOTE: A keyframe every second, and none when the gray changes.
        context->gop_size = video.rate;

        sk_av_opt_set_int(context, "sc_threshold", 1000000000, AV_OPT_SEARCH_CHILDREN);

        context->bit_rate = 2000000;

        context->qmin = 1;
        context->qmax = 2;
    }
    else
    {
        context->sample_fmt  = AV_SAMPLE_FMT_FLTP;
        context->sample_rate = 48000;

        sk_av_channel_layout_default(&(context->ch_layout), 2);

        context->time_base = av_make_q(1, 48000);
    }

    if (format->oformat->flags & AVFMT_GLOBALHEADER)
    {
        context->flags |= AV_CODEC_FLAG_GLOBAL_HEADER;
    }

    if (sk_avcodec_open2(context, encoder, NULL) < 0)
    {
        sk_avcodec_free_context(&context);

        return NULL;
    }

    AVStream * stream = sk_avformat_new_stream(format, NULL);

    stream->time_base = context->time_base;

    if (encoder->type == AVMEDIA_TYPE_VIDEO) stream->avg_frame_rate = context->framerate;

    sk_avcodec_parameters_from_context(stream->codecpar, context);

    return context;
}

// NOTE: A NULL frame drains the encoder.
static inline void encodeFrame(AVFormatContext * format, AVCodecContext * context, int index,
                               AVFrame * frame)
{
    AVPacket * packet = sk_av_packet_alloc();

    sk_avcodec_send_frame(context, frame);

    while (sk_avcodec_receive_packet(context, packet) == 0)
    {
        packet->stream_index = index;

        sk_av_packet_rescale_ts(packet, context->time_base, format->streams[index]->time_base);

        sk_av_interleaved_write_frame(format, packet);
    }

    sk_av_packet_free(&packet);
}

// NOTE: The extension gives the container. The second audio has a title, the first a language.
static inline bool createVideo(const QString & path, const TestVideo & video = TestVideo())
{
    QByteArray name = path.toUtf8();

    AVFormatContext * format = NULL;

    if (sk_avformat_alloc_output_context2(&format, NULL, NULL, name.constData()) < 0) return false;

    AVCodecContext * empty = NULL;

    QList<AVCodecContext *> contexts;

    if (video.codec.isEmpty() == false) contexts.append(openEncoder(format, video.codec, video));

    for (int i = 0; i < video.audios; i++)
    {
        contexts.append(openEncoder(format, "aac", video));

        if (contexts.last() == NULL) break;

        if (i) sk_av_dict_set(&(format->streams[contexts.count() - 1]->metadata), "title",
                              "Second", 0);
        else   sk_av_dict_set(&(format->streams[contexts.count() - 1]->metadata), "language",
                              "eng", 0);
    }

    bool result = (contexts.contains(empty) == false
                   &&
                   sk_avio_open(&(format->pb), name.constData(), AVIO_FLAG_WRITE) >= 0
                   &&
                   sk_avformat_write_header(format, NULL) >= 0);

    if (result)
    {
        for (int i = 0; i < contexts.count(); i++)
        {
            AVCodecContext * context = contexts.at(i);

            if (context->codec_type == AVMEDIA_TYPE_VIDEO)
            {
                for (int j = 0; j < video.count; j++)
                {
                    AVFrame * frame = createFrame(video.width, video.height, j / 5);

                    frame->pts = j;

                    encodeFrame(format, context, i, frame);

                    sk_av_frame_free(&frame);
                }
            }
            else
            {
                AVFrame * frame = sk_av_frame_alloc();

                frame->format      = context->sample_fmt;
                frame->sample_rate = context->sample_rate;
                frame->nb_samples  = context->frame_size;

                sk_av_channel_layout_copy(&(frame->ch_layout), &(context->ch_layout));

                sk_av_frame_get_buffer(frame, 0);

                memset(frame->data[0], 0, frame->linesize[0]);
                memset(frame->data[1], 0, frame->linesize[0]);

                int size = video.count * 48000 / video.rate;

                for (int j = 0; j < size; j += context->frame_size)
                {
                    frame->pts = j;

                    encodeFrame(format, context, i, frame);
                }

                sk_av_frame_free(&frame);
            }

            encodeFrame(format, context, i, NULL);
        }

        result = (sk_av_write_trailer(format) >= 0);
    }

    foreach (AVCodecContext * context, contexts)
    {
        sk_avcodec_free_context(&context);
    }

    sk_avio_closep(&(format->pb));

    sk_avformat_free_context(format);

    return result;
}

//-------------------------------------------------------------------------------------------------

// NOTE: The streams of a file with their size or rate, and the frames of the video: the first
//       gray, the last one and the count.
static inline QStringList readVideo(const QString & path)
{
    QStringList list;

    AVFormatContext * format = NULL;

    if (sk_avformat_open_input(&format, path.toUtf8().constData(), NULL, NULL) < 0) return list;

    sk_avformat_find_stream_info(format, NULL);

    for (unsigned int i = 0; i < format->nb_streams; i++)
    {
        const AVCodecParameters * parameters = format->streams[i]->codecpar;

        QString name = sk_avcodec_get_name(parameters->codec_id);

        if (parameters->codec_type != AVMEDIA_TYPE_VIDEO)
        {
            list.append(name + ' ' + QString::number(parameters->sample_rate));

            continue;
        }

        name += ' ' + QString::number(parameters->width)
                + 'x' + QString::number(parameters->height);

        AVCodecContext * context
            = sk_avcodec_alloc_context3(sk_avcodec_find_decoder(parameters->codec_id));

        sk_avcodec_parameters_to_context(context, parameters);

        sk_avcodec_open2(context, NULL, NULL);

        AVPacket * packet = sk_av_packet_alloc();
        AVFrame  * frame  = sk_av_frame_alloc();

        QList<int> grays;

        bool end = false;

        while (end == false)
        {
            end = (sk_av_read_frame(format, packet) < 0);

            if (end || packet->stream_index == (int) i)
            {
                sk_avcodec_send_packet(context, (end) ? NULL : packet);
            }

            sk_av_packet_unref(packet);

            while (sk_avcodec_receive_frame(context, frame) == 0)
            {
                grays.append(getGray(frame->data[0][0]));
            }
        }

        sk_av_frame_free (&frame);
        sk_av_packet_free(&packet);

        sk_avcodec_free_context(&context);

        if (grays.isEmpty()) list.append(name);
        else                  list.append(name + ' ' + QString::number(grays.first())
                                               + '-' + QString::number(grays.last())
                                               + ' ' + QString::number(grays.count()));
    }

    sk_avformat_close_input(&format);

    return list;
}

#endif // SK_VLC
#endif // TESTVIDEO_H
