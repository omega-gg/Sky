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

#include "WFfmpegRelay.h"

#ifndef SK_NO_FFMPEGRELAY

// Qt includes
#include <QCoreApplication>
#include <QtMath>
#include <QThread>
#include <QEventLoop>
#include <QTcpServer>
#include <QTcpSocket>
#include <QHostAddress>
#include <QMimeDatabase>
#include <QRandomGenerator>
#include <QUrl>

// Sk includes
#include <WControllerFile>
#include <WFfmpegDownload>

// FFmpeg includes
extern "C"
{
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libavutil/hwcontext.h>
#include <libavutil/pixdesc.h>
#include <libavutil/audio_fifo.h>
#include <libswscale/swscale.h>
#include <libswresample/swresample.h>
}

//-------------------------------------------------------------------------------------------------
// Static variables

// NOTE: The chunk the stream is written and sent with.
static const int FFMPEGRELAY_CHUNK = 65536;

// NOTE: As VLC's, the stream goes 2 MB ahead of what we sent, and keeps the last 10 MB we sent for
//       a device that connects again.
static const qint64 FFMPEGRELAY_AHEAD =  2 * 1024 * 1024;
static const qint64 FFMPEGRELAY_KEEP  = 10 * 1024 * 1024;

// NOTE: A transcoded video goes up to 30 frames per second.
static const int FFMPEGRELAY_RATE  = 30;
static const int FFMPEGRELAY_FRAME = 1000 / FFMPEGRELAY_RATE;

// NOTE: A transcoded video fits a 16:9 frame, the most an H264 decoder takes at its level.
#if defined(Q_OS_IOS) || defined(Q_OS_ANDROID)
static const int FFMPEGRELAY_WIDTH  = 1280;
static const int FFMPEGRELAY_HEIGHT = 720;
#else
static const int FFMPEGRELAY_WIDTH  = 1920;
static const int FFMPEGRELAY_HEIGHT = 1080;
#endif

// NOTE: The video keyframes we keep for getFrame, the device may be far behind what we send.
static const qint64 FFMPEGRELAY_KEYFRAMES = 16 * 1024 * 1024;

static const int FFMPEGRELAY_SAMPLE_RATE = 48000;
static const int FFMPEGRELAY_AUDIO_RATE  = 192000;

static const AVRational FFMPEGRELAY_MSEC = { 1, 1000 };

//-------------------------------------------------------------------------------------------------
// Static functions

// NOTE: A stream is copied when the device decodes its codec: a video of 8 bits, an audio of 2
//       channels at most.
static bool checkCodec(const QStringList & codecs, const AVCodecParameters * parameters)
{
    if (codecs.contains(sk_avcodec_get_name(parameters->codec_id)) == false) return false;

    if (parameters->codec_type == AVMEDIA_TYPE_AUDIO)
    {
        // NOTE: A live Matroska needs the AAC config in its header: an ADTS stream (MPEG-TS, HLS)
        //       has none, so it's transcoded.
        if (parameters->codec_id == AV_CODEC_ID_AAC && parameters->extradata_size == 0)
        {
            return false;
        }

        return (parameters->ch_layout.nb_channels <= 2);
    }

    // NOTE: The devices decode 8-bit 4:2:0, and H264 up to its High profile. VLC copies any H264,
    //       but a High 4:4:4 stream plays broken frames instead of failing the LOAD.
    const AVPixFmtDescriptor * descriptor
        = sk_av_pix_fmt_desc_get(static_cast<AVPixelFormat> (parameters->format));

    if (descriptor && (descriptor->comp[0].depth > 8 || descriptor->log2_chroma_w != 1
                                                     || descriptor->log2_chroma_h != 1))
    {
        return false;
    }

    if (parameters->codec_id != AV_CODEC_ID_H264) return true;

    return ((parameters->profile & ~AV_PROFILE_H264_CONSTRAINED) <= AV_PROFILE_H264_HIGH);
}

static bool checkWebm(const AVStream * video, const AVStream * audio)
{
    AVCodecID idVideo = video->codecpar->codec_id;
    AVCodecID idAudio = audio->codecpar->codec_id;

    return ((idVideo == AV_CODEC_ID_VP8  || idVideo == AV_CODEC_ID_VP9)
            &&
            (idAudio == AV_CODEC_ID_OPUS || idAudio == AV_CODEC_ID_VORBIS));
}

// NOTE: A memory frame becomes an RGB32 image. This takes the frame over.
static QImage getImage(AVFrame * frame)
{
    if (frame == NULL) return QImage();

    int width  = frame->width;
    int height = frame->height;

    SwsContext * context = sk_sws_getContext(width, height,
                                             static_cast<AVPixelFormat> (frame->format),
                                             width, height, AV_PIX_FMT_RGB32, SWS_BILINEAR, NULL,
                                             NULL, NULL);

    QImage image;

    if (context)
    {
        // NOTE: As the local frame, with the BT.709 video range.
        const int * coefficients = sk_sws_getCoefficients(SWS_CS_ITU709);

        sk_sws_setColorspaceDetails(context, coefficients, 0, coefficients, 1, 0,
                                    1 << 16, 1 << 16);

        image = QImage(width, height, QImage::Format_RGB32);

        uint8_t * data[1] = { image.bits() };

        int linesize[1] = { static_cast<int> (image.bytesPerLine()) };

        sk_sws_scale(context, frame->data, frame->linesize, 0, height, data, linesize);

        sk_sws_freeContext(context);
    }

    sk_av_frame_free(&frame);

    return image;
}

// NOTE: An audio frame of the encoder, with room for this many samples.
static AVFrame * getFrameAudio(const AVCodecContext * context, int samples)
{
    AVFrame * frame = sk_av_frame_alloc();

    sk_av_channel_layout_copy(&(frame->ch_layout), &(context->ch_layout));

    frame->format      = context->sample_fmt;
    frame->sample_rate = context->sample_rate;
    frame->nb_samples  = samples;

    if (sk_av_frame_get_buffer(frame, 0) < 0) sk_av_frame_free(&frame);

    return frame;
}

static QByteArray getReply(const QByteArray & type)
{
    return "HTTP/1.0 200 OK\r\n"
           "Content-Type: " + type + "\r\n"
           "Cache-Control: no-cache\r\n"
           "Access-Control-Allow-Origin: *\r\n"
           "Connection: close\r\n\r\n";
}

//=================================================================================================
// WFfmpegRelayPrivate
//=================================================================================================

WFfmpegRelayPrivate::WFfmpegRelayPrivate(WFfmpegRelay * p) : WPrivate(p) {}

/* virtual */ WFfmpegRelayPrivate::~WFfmpegRelayPrivate()
{
    clear();

    clearKeyframes();

    sk_avcodec_parameters_free(&parameters);

    sk_avcodec_free_context(&decoderPeek);

    sk_av_buffer_unref(&device);
    sk_av_buffer_unref(&devicePeek);

    if (threadServe == NULL) return;

    threadServe->quit();
    threadServe->wait();

    delete threadServe;
}

//-------------------------------------------------------------------------------------------------

void WFfmpegRelayPrivate::init()
{
    source.loop  = false;
    source.image = false;

    source.output = WAbstractBackend::OutputMedia;

    source.quality = 0;

    source.idVideo = -1;
    source.idAudio = -1;

    source.transcodeVideo = false;
    source.transcodeAudio = false;

    token = QByteArray::number(QRandomGenerator::global()->generate64(), 16);

    session = 0;

    threadServe = NULL;
    threadMux   = NULL;

    server = NULL;

    port = 0;

    offset = 0;
    sent   = 0;

    written = false;
    end     = false;
    waiting = false;

    client = NULL;

    clientSession = -1;

    position = 0;

    output = NULL;

    io = NULL;

    clearCodec(&video);
    clearCodec(&audio);

    device = NULL;

    packet = NULL;

    frame         = NULL;
    frameResample = NULL;
    frameAudio    = NULL;

    resample = NULL;
    fifo     = NULL;

    keyframesSize = 0;

    parameters = sk_avcodec_parameters_alloc();

    parametersId = 0;

    hasVariants = false;

    decoderPeek = NULL;
    devicePeek  = NULL;

    decoderId = 0;
}

//-------------------------------------------------------------------------------------------------
// Private functions
//-------------------------------------------------------------------------------------------------

// NOTE: The interrupt callback makes FFmpeg give up at once, so the thread ends quickly.
void WFfmpegRelayPrivate::clear()
{
    if (threadMux == NULL) return;

    mutex.lock();

    abort.storeRelaxed(1);

    condition.wakeAll();

    mutex.unlock();

    threadMux->wait();

    delete threadMux;

    threadMux = NULL;
}

//-------------------------------------------------------------------------------------------------

// NOTE: A small HTTP server, its sockets live in this thread.
void WFfmpegRelayPrivate::runServe()
{
    QTcpServer tcp;

    if (tcp.listen(QHostAddress::AnyIPv4) == false)
    {
        qWarning("WFfmpegRelayPrivate::runServe: Cannot listen: %s.", tcp.errorString().C_STR);
    }

    QObject::connect(&tcp, &QTcpServer::newConnection, [this, &tcp]
    {
        while (QTcpSocket * socket = tcp.nextPendingConnection())
        {
            QObject::connect(socket, &QTcpSocket::readyRead, [this, socket]
            {
                applyRequest(socket);
            });

            QObject::connect(socket, &QTcpSocket::disconnected, [this, socket]
            {
                if (client == socket) client = NULL;

                socket->deleteLater();
            });
        }
    });

    mutex.lock();

    server = &tcp;

    port = tcp.serverPort();

    condition.wakeAll();

    mutex.unlock();

    // NOTE: The loop runs until the thread quits.
    QEventLoop loop;

    loop.exec();
}

void WFfmpegRelayPrivate::runMux(int session, int at)
{
    if (current.image)
    {
        if (readImage(session) == false && abort.loadRelaxed() == 0)
        {
            post(session, WFfmpegPlayer::EventError);
        }

        return;
    }

    QList<WFfmpegDownloadInput> inputs;

    bool result;

    // NOTE: The inputs follow the output, as the player's.
    if (current.output == WAbstractBackend::OutputAudio)
    {
        const QString & url = (current.audio.isEmpty()) ? current.url : current.audio;

        result = openInput(&inputs, url, false, true);
    }
    else if (current.output == WAbstractBackend::OutputVideo || current.audio.isEmpty())
    {
        result = openInput(&inputs, current.url, true,
                           (current.output != WAbstractBackend::OutputVideo));
    }
    // NOTE: Without its audio source, the video plays alone.
    else if (openInput(&inputs, current.url, true, false))
    {
        result = true;

        if (openInput(&inputs, current.audio, false, true) == false
            &&
            abort.loadRelaxed() == 0)
        {
            qWarning("WFfmpegRelayPrivate::runMux: Cannot open the audio.");
        }
    }
    else result = false;

    if (result)
    {
        packet = sk_av_packet_alloc();

        frame = sk_av_frame_alloc();

        result = mux(&inputs, session, at);
    }

    if (result == false && abort.loadRelaxed() == 0)
    {
        post(session, WFfmpegPlayer::EventError);
    }

    clearOutput();

    WFfmpegDownloadPrivate::closeInputs(&inputs);
}

//-------------------------------------------------------------------------------------------------

// NOTE: An image goes as it is.
bool WFfmpegRelayPrivate::readImage(int session)
{
    AVIOInterruptCB callback = { interrupt, this };

    AVDictionary * options = WFfmpegPlayerPrivate::getOptions(current.proxy, current.header);

    AVIOContext * context = NULL;

    int result = sk_avio_open2(&context, WFfmpegDownloadPrivate::getUrl(current.url).constData(),
                               AVIO_FLAG_READ, &callback, &options);

    sk_av_dict_free(&options);

    if (result < 0) return false;

    QByteArray image;

    QByteArray buffer(FFMPEGRELAY_CHUNK, Qt::Uninitialized);

    uchar * bits = reinterpret_cast<uchar *> (buffer.data());

    while ((result = sk_avio_read(context, bits, FFMPEGRELAY_CHUNK)) > 0)
    {
        image.append(buffer.constData(), result);
    }

    sk_avio_closep(&context);

    if (result != AVERROR_EOF) return false;

    QMimeDatabase database;

    QString name = database.mimeTypeForFile(QUrl(current.url).path(),
                                            QMimeDatabase::MatchExtension).name();

    mutex.lock();

    type = name.toUtf8();

    body = image;

    written = true;
    end     = true;

    mutex.unlock();

    post(session, WFfmpegPlayer::EventPlaying, QVariantList() << name << 0 << -1);

    return true;
}

//-------------------------------------------------------------------------------------------------

bool WFfmpegRelayPrivate::openInput(QList<WFfmpegDownloadInput> * inputs,
                                    const QString               & url, bool video, bool audio)
{
    AVIOInterruptCB callback = { interrupt, this };

    AVFormatContext * format = WFfmpegDownloadPrivate::openFormat(url, callback, current.proxy,
                                                                  current.header, true);

    if (format == NULL) return false;

    int indexVideo = -1;
    int indexAudio = -1;

    if (video)
    {
        // NOTE: A variant list (HLS) has a program per variant.
        mutex.lock();

        hasVariants = (format->nb_programs > 1);

        mutex.unlock();

        indexVideo = qMax(-1, WFfmpegPlayerPrivate::getStream(format, AVMEDIA_TYPE_VIDEO,
                                                              current.idVideo, -1,
                                                              current.quality));

        // NOTE: A cover is a video stream to FFmpeg.
        if (indexVideo != -1
            &&
            (format->streams[indexVideo]->disposition & AV_DISPOSITION_ATTACHED_PIC))
        {
            indexVideo = -1;
        }
    }

    if (audio)
    {
        indexAudio = qMax(-1, WFfmpegPlayerPrivate::getStream(format, AVMEDIA_TYPE_AUDIO,
                                                              current.idAudio, indexVideo, 0));
    }

    if (indexVideo == -1 && indexAudio == -1)
    {
        sk_avformat_close_input(&format);

        return false;
    }

    for (unsigned int i = 0; i < format->nb_streams; i++)
    {
        if ((int) i != indexVideo && (int) i != indexAudio)
        {
            format->streams[i]->discard = AVDISCARD_ALL;
        }
    }

    WFfmpegDownloadPrivate::appendInput(inputs, format, indexVideo, indexAudio);

    return true;
}

//-------------------------------------------------------------------------------------------------

// NOTE: The download's interleave loop, from the first video keyframe at or before the time.
bool WFfmpegRelayPrivate::mux(QList<WFfmpegDownloadInput> * inputs, int session, int at)
{
    AVStream * sourceVideo = NULL;
    AVStream * sourceAudio = NULL;

    QList<WBackendTrack> tracks;

    int trackVideo = -1;
    int trackAudio = -1;

    qreal frameRate = 0;

    for (int i = 0; i < inputs->count(); i++)
    {
        WFfmpegDownloadInput & input = (*inputs)[i];

        AVFormatContext * format = input.format;

        WFfmpegPlayerPrivate::getTracks(&tracks, format, (input.video != -1),
                                                         (input.audio != -1));

        if (input.video != -1)
        {
            sourceVideo = format->streams[input.video];

            trackVideo = input.video;

            frameRate = av_q2d(sk_av_guess_frame_rate(format, sourceVideo, NULL));
        }

        if (input.audio != -1)
        {
            sourceAudio = format->streams[input.audio];

            trackAudio = input.audio;
        }

        if (at <= 0) continue;

        AVStream * stream = format->streams[(input.video != -1) ? input.video : input.audio];

        WFfmpegBase base = WFfmpegPlayerPrivate::getBase(stream);

        sk_av_seek_frame(format, stream->index, WFfmpegPlayerPrivate::getTimestamp(base, at),
                         AVSEEK_FLAG_BACKWARD);
    }

    QCoreApplication::postEvent(q_func(), new WFfmpegTracksEvent(session, tracks, trackVideo,
                                                                 trackAudio, frameRate));

    bool copyVideo = (sourceVideo && current.transcodeVideo == false
                      &&
                      checkCodec(current.codecs, sourceVideo->codecpar));

    bool copyAudio = (sourceAudio && current.transcodeAudio == false
                      &&
                      checkCodec(current.codecs, sourceAudio->codecpar));

    // NOTE: As VLC's, WebM when the device takes these codecs, otherwise Matroska.
    bool webm = (copyVideo && copyAudio && checkWebm(sourceVideo, sourceAudio));

    if (sk_avformat_alloc_output_context2(&output, NULL, (webm) ? "webm" : "matroska", NULL) < 0)
    {
        return false;
    }

    output->interrupt_callback.callback = interrupt;
    output->interrupt_callback.opaque   = this;

    output->flags |= AVFMT_FLAG_FLUSH_PACKETS;

    io = sk_avio_alloc_context(static_cast<uchar *> (sk_av_malloc(FFMPEGRELAY_CHUNK)),
                               FFMPEGRELAY_CHUNK, 1, this, NULL, write, NULL);

    output->pb = io;

    video.source = sourceVideo;
    audio.source = sourceAudio;

    if (sourceVideo)
    {
        if (copyVideo)
        {
            video.stream = copyStream(sourceVideo);
        }
        else if (openVideo(sourceVideo, frameRate) == false) return false;
    }

    if (sourceAudio)
    {
        if (copyAudio)
        {
            audio.stream = copyStream(sourceAudio);
        }
        else if (openAudio(sourceAudio) == false) return false;
    }

    AVDictionary * options = NULL;

    sk_av_dict_set(&options, "live", "1", 0);

    int result = sk_avformat_write_header(output, &options);

    sk_av_dict_free(&options);

    if (result < 0) return false;

    sk_avio_flush(io);

    QByteArray name = QByteArray((sourceVideo) ? "video/" : "audio/")
                      +
                      ((webm) ? "webm" : "x-matroska");

    mutex.lock();

    if (video.stream)
    {
        sk_avcodec_parameters_copy(parameters, video.stream->codecpar);

        parametersId++;
    }

    type = name;

    written = true;

    mutex.unlock();

    result = WFfmpegDownloadPrivate::readInputs(inputs);

    qint64 duration = (*inputs)[0].format->duration;

    // NOTE: The start of this pass, -1 until its first keyframe. A loop goes on from the last
    //       time we wrote.
    qint64 start = -1;
    qint64 base  =  0;
    qint64 last  =  0;

    // NOTE: Where the output begins, after the keyframe for a transcoded video.
    qint64 begin = -1;

    bool ready = false;

    shift = 0;

    timeVideo = 0;
    timeAudio = AV_NOPTS_VALUE;

    while (result >= 0)
    {
        WFfmpegDownloadInput * input = WFfmpegDownloadPrivate::getInput(inputs);

        if (input == NULL)
        {
            // NOTE: A hub plays again from its start.
            if (current.loop == false || start == -1) break;

            start = -1;
            base  = last + FFMPEGRELAY_FRAME;

            for (int i = 0; i < inputs->count(); i++)
            {
                sk_av_seek_frame((*inputs)[i].format, -1, 0, AVSEEK_FLAG_BACKWARD);
            }

            result = WFfmpegDownloadPrivate::readInputs(inputs);

            // NOTE: The decoders give their last frames before the next pass.
            if (video.encoder)
            {
                writePacket(&video, NULL);

                sk_avcodec_flush_buffers(video.decoder);
            }

            if (audio.encoder)
            {
                writePacket(&audio, NULL);

                sk_avcodec_flush_buffers(audio.decoder);
            }

            timeAudio = AV_NOPTS_VALUE;

            continue;
        }

        AVPacket * packetInput = input->packet;

        bool isVideo = (packetInput->stream_index == input->video);

        qint64 time = WFfmpegDownloadPrivate::getPacketTime(*input) / 1000;

        // NOTE: The stream starts on a video keyframe, the audio before it is dropped.
        if (start == -1)
        {
            if (isVideo)
            {
                if (packetInput->flags & AV_PKT_FLAG_KEY) start = time;
            }
            else if (sourceVideo == NULL) start = time;

            if (start != -1)
            {
                begin = start;

                if (ready == false)
                {
                    ready = true;

                    AVStream * stream = input->format->streams[packetInput->stream_index];

                    // NOTE: The time of the packet we shift by, so the device time and the cues
                    //       follow the source to the millisecond, with B frames too.
                    qint64 timestamp = packetInput->dts;

                    if (timestamp == AV_NOPTS_VALUE) timestamp = packetInput->pts;

                    int timeStart = WFfmpegPlayerPrivate::getTime(
                                        WFfmpegPlayerPrivate::getBase(stream), timestamp);

                    // NOTE: A transcoded video begins at the time we asked: the frames from the
                    //       keyframe are decoded and dropped, the audio before is dropped.
                    if (video.encoder && at > timeStart)
                    {
                        begin += at - timeStart;

                        timeStart = at;
                    }
                    // NOTE: A copied video begins on its keyframe, a separate audio goes back to
                    //       it.
                    else if (video.encoder == NULL && sourceVideo && at > 0)
                    {
                        for (int i = 0; i < inputs->count(); i++)
                        {
                            WFfmpegDownloadInput * other = &((*inputs)[i]);

                            if (other->video != -1) continue;

                            WFfmpegBase baseAudio = WFfmpegPlayerPrivate::getBase(
                                                        other->format->streams[other->audio]);

                            sk_av_seek_frame(other->format, other->audio,
                                             WFfmpegPlayerPrivate::getTimestamp(baseAudio,
                                                                                timeStart),
                                             AVSEEK_FLAG_BACKWARD);

                            sk_av_packet_unref(other->packet);

                            WFfmpegDownloadPrivate::readInput(other);
                        }
                    }

                    int length;

                    if (current.loop || duration == AV_NOPTS_VALUE)
                    {
                         length = -1;
                    }
                    else length = qMax(0, (int) (duration / 1000) - timeStart);

                    post(session, WFfmpegPlayer::EventPlaying,
                         QVariantList() << name << timeStart << length);
                }

                shift = base - begin;
            }
        }

        if (start == -1 || time < ((isVideo) ? start : begin))
        {
            sk_av_packet_unref(packetInput);
        }
        else
        {
            last = qMax(last, time + shift);

            result = writePacket((isVideo) ? &video : &audio, packetInput);

            if (result < 0) break;
        }

        result = WFfmpegDownloadPrivate::readInput(input);

        if (result == AVERROR_EOF) result = 0;

        if (abort.loadRelaxed()) result = AVERROR_EXIT;
    }

    // NOTE: An input that ends before its first keyframe has nothing to play.
    if (result < 0 || ready == false) return false;

    // NOTE: The decoders give their last frames, then the encoders their last packets.
    if (video.encoder)
    {
        writePacket(&video, NULL);

        encode(&video, NULL);
    }

    if (audio.encoder)
    {
        writePacket(&audio, NULL);

        encode(&audio, NULL);
    }

    sk_av_write_trailer(output);

    sk_avio_flush(io);

    mutex.lock();

    end = true;

    wakeClient();

    mutex.unlock();

    return true;
}

//-------------------------------------------------------------------------------------------------

// NOTE: The video decodes on the platform's 'device' when it takes the codec, as the player's,
//       otherwise, or without a 'device', in software with 'threads'. Android decodes with
//       MediaCodec when given a 'device'.
/* static */ AVCodecContext *
WFfmpegRelayPrivate::openDecoder(const AVCodecParameters * parameters, const AVRational & base,
                                 int threads, AVBufferRef ** device)
{
    AVCodecID id = parameters->codec_id;

    const AVCodec * decoder = sk_avcodec_find_decoder(id);

    bool hardware = false;

    if (parameters->codec_type == AVMEDIA_TYPE_VIDEO)
    {
        const AVCodec * decoderHardware = WFfmpegPlayerPrivate::getDecoderHardware(id);

#ifdef Q_OS_ANDROID
        if (decoderHardware && device) decoder = decoderHardware;
#else
        hardware = (device && WFfmpegPlayerPrivate::createDevice(decoderHardware, device));

        if (hardware) decoder = decoderHardware;
#endif
    }

    if (decoder == NULL) return NULL;

    AVCodecContext * context = sk_avcodec_alloc_context3(decoder);

    sk_avcodec_parameters_to_context(context, parameters);

    context->pkt_timebase = base;

    // NOTE: FFmpeg picks the hardware format of the device.
    if (hardware)
    {
         context->hw_device_ctx = sk_av_buffer_ref(*device);
    }
    else context->thread_count = threads;

    if (sk_avcodec_open2(context, decoder, NULL) >= 0) return context;

    sk_avcodec_free_context(&context);

    // NOTE: A hardware decoder can fail to open. Like MediaCodec without the codec on the device:
    //       we decode in software.
    if (device && decoder != sk_avcodec_find_decoder(id))
    {
        return openDecoder(parameters, base, threads, NULL);
    }

    return NULL;
}

// NOTE: The video goes to H264, at the maximum height and 30 frames per second at most. The
//       frames of a device stay on the GPU when the encoder takes them.
bool WFfmpegRelayPrivate::openVideo(AVStream * source, qreal frameRate)
{
    video.decoder = openDecoder(source->codecpar, source->time_base, 0, &device);

    if (video.decoder == NULL) return false;

    AVCodecParameters * sourceParameters = source->codecpar;

    AVBufferRef * deviceDecoder = video.decoder->hw_device_ctx;

    // NOTE: The size fits the maximum width and height with square pixels, in even numbers.
    int width  = sourceParameters->width;
    int height = sourceParameters->height;

    AVRational ratio = sourceParameters->sample_aspect_ratio;

    if (ratio.num > 0 && ratio.den > 0) width = sk_av_rescale(width, ratio.num, ratio.den);

    if (height > FFMPEGRELAY_HEIGHT)
    {
        width = sk_av_rescale(width, FFMPEGRELAY_HEIGHT, height);

        height = FFMPEGRELAY_HEIGHT;
    }

    if (width > FFMPEGRELAY_WIDTH)
    {
        height = sk_av_rescale(height, FFMPEGRELAY_WIDTH, width);

        width = FFMPEGRELAY_WIDTH;
    }

    width  &= ~1;
    height &= ~1;

    // NOTE: Above 31 frames per second one frame in 2 or more goes, so the rate stays even: 60
    //       gives 30, 50 gives 25. A guessed 30.02 stays.
    qreal rate = frameRate;

    if (rate > 0)
    {
        rate /= qCeil(rate / (FFMPEGRELAY_RATE + 1));
    }
    else rate = FFMPEGRELAY_RATE;

    int bitRate;

    if      (height > 720) bitRate = 8000000;
    else if (height > 480) bitRate = 4000000;
    else                   bitRate = 2000000;

    if (encoder.open(deviceDecoder, sourceParameters, width, height, rate, bitRate,
                     (output->oformat->flags & AVFMT_GLOBALHEADER)) == false) return false;

    video.encoder = encoder.context();

    video.stream = sk_avformat_new_stream(output, NULL);

    sk_avcodec_parameters_from_context(video.stream->codecpar, video.encoder);

    video.stream->time_base = video.encoder->time_base;

    return true;
}

// NOTE: The audio goes to AAC, in stereo at 48 kHz.
bool WFfmpegRelayPrivate::openAudio(AVStream * source)
{
    audio.decoder = openDecoder(source->codecpar, source->time_base, 0, NULL);

    const AVCodec * encoder = sk_avcodec_find_encoder(AV_CODEC_ID_AAC);

    if (audio.decoder == NULL || encoder == NULL) return false;

    AVCodecContext * context = sk_avcodec_alloc_context3(encoder);

    audio.encoder = context;

    context->sample_fmt  = AV_SAMPLE_FMT_FLTP;
    context->sample_rate = FFMPEGRELAY_SAMPLE_RATE;

    sk_av_channel_layout_default(&(context->ch_layout), 2);

    context->bit_rate = FFMPEGRELAY_AUDIO_RATE;

    context->time_base = av_make_q(1, FFMPEGRELAY_SAMPLE_RATE);

    if (output->oformat->flags & AVFMT_GLOBALHEADER)
    {
        context->flags |= AV_CODEC_FLAG_GLOBAL_HEADER;
    }

    if (sk_avcodec_open2(context, encoder, NULL) < 0) return false;

    audio.stream = sk_avformat_new_stream(output, NULL);

    sk_avcodec_parameters_from_context(audio.stream->codecpar, context);

    audio.stream->time_base = context->time_base;

    // NOTE: The resampler sets itself up on the first frame, it writes up to a second at a time.
    //       The encoder takes its frames from the FIFO.
    resample = sk_swr_alloc();

    fifo = sk_av_audio_fifo_alloc(context->sample_fmt, context->ch_layout.nb_channels,
                                  context->frame_size);

    frameResample = getFrameAudio(context, FFMPEGRELAY_SAMPLE_RATE);
    frameAudio    = getFrameAudio(context, context->frame_size);

    return (resample && fifo && frameResample && frameAudio);
}

AVStream * WFfmpegRelayPrivate::copyStream(AVStream * source)
{
    AVStream * stream = sk_avformat_new_stream(output, NULL);

    sk_avcodec_parameters_copy(stream->codecpar, source->codecpar);

    // NOTE: A tag from the source may mean nothing in the new container.
    stream->codecpar->codec_tag = 0;

    return stream;
}

//-------------------------------------------------------------------------------------------------

// NOTE: This takes the packet over, a NULL one drains the decoder.
int WFfmpegRelayPrivate::writePacket(WFfmpegRelayCodec * codec, AVPacket * packet)
{
    if (codec->encoder == NULL)
    {
        AVRational base = codec->stream->time_base;

        sk_av_packet_rescale_ts(packet, codec->source->time_base, base);

        qint64 offset = sk_av_rescale_q(shift, FFMPEGRELAY_MSEC, base);

        if (packet->pts != AV_NOPTS_VALUE) packet->pts += offset;
        if (packet->dts != AV_NOPTS_VALUE) packet->dts += offset;

        packet->stream_index = codec->stream->index;

        packet->pos = -1;

        return writeOutput(packet);
    }

    int result = sk_avcodec_send_packet(codec->decoder, packet);

    // NOTE: When the GPU can't decode a stream its first packet fails, as the player's, the
    //       stream decodes in software then. The device may be the one failing, after a GPU
    //       reset, the next stream gets a new one.
    if (result < 0 && codec->decoder->hw_device_ctx && codec->decoder->frame_num == 0)
    {
        sk_av_buffer_unref(&device);

        AVCodecContext * decoder = openDecoder(codec->source->codecpar, codec->source->time_base,
                                               0, NULL);

        if (decoder)
        {
            sk_avcodec_free_context(&(codec->decoder));

            codec->decoder = decoder;

            result = sk_avcodec_send_packet(decoder, packet);
        }
    }

    if (packet) sk_av_packet_unref(packet);

    // NOTE: A broken packet is skipped.
    if (result < 0) return 0;

    while (sk_avcodec_receive_frame(codec->decoder, frame) == 0)
    {
        if (codec == &video)
        {
             result = encodeVideo(frame);
        }
        else result = encodeAudio(frame);

        sk_av_frame_unref(frame);

        if (result < 0) return result;
    }

    return 0;
}

//-------------------------------------------------------------------------------------------------

int WFfmpegRelayPrivate::encodeVideo(AVFrame * frame)
{
    qint64 timestamp = frame->best_effort_timestamp;

    if (timestamp == AV_NOPTS_VALUE) return 0;

    qint64 time = sk_av_rescale_q(timestamp, video.source->time_base, FFMPEGRELAY_MSEC) + shift;

    // NOTE: The frames beyond the rate of the encoder are dropped, a millisecond early for the
    //       rounding.
    if (time < timeVideo) return 0;

    AVRational rate = video.encoder->framerate;

    timeVideo = time + sk_av_rescale(1000, rate.den, rate.num) - 1;

    frame->pts = time;

    return encode(&video, frame);
}

int WFfmpegRelayPrivate::encodeAudio(AVFrame * frame)
{
    AVCodecContext * encoder = audio.encoder;

    // NOTE: The samples count from the first frame of a pass.
    if (timeAudio == AV_NOPTS_VALUE)
    {
        qint64 timestamp = frame->best_effort_timestamp;

        if (timestamp == AV_NOPTS_VALUE) return 0;

        qint64 time = sk_av_rescale_q(timestamp, audio.source->time_base,
                                      FFMPEGRELAY_MSEC) + shift;

        timeAudio = sk_av_rescale(time, FFMPEGRELAY_SAMPLE_RATE, 1000);
    }

    frameResample->nb_samples = FFMPEGRELAY_SAMPLE_RATE;

    int result = sk_swr_convert_frame(resample, frameResample, frame);

    // NOTE: The resampler takes a new layout or rate once closed, a live stream may switch.
    if (result == AVERROR_INPUT_CHANGED)
    {
        sk_swr_close(resample);

        result = sk_swr_convert_frame(resample, frameResample, frame);
    }

    // NOTE: A frame the resampler refuses is skipped.
    if (result < 0) return 0;

    sk_av_audio_fifo_write(fifo, reinterpret_cast<void **> (frameResample->data),
                           frameResample->nb_samples);

    int size = encoder->frame_size;

    while (sk_av_audio_fifo_size(fifo) >= size)
    {
        // NOTE: The encoder may still hold the previous frame.
        if (sk_av_frame_make_writable(frameAudio) < 0) return AVERROR(ENOMEM);

        sk_av_audio_fifo_read(fifo, reinterpret_cast<void **> (frameAudio->data), size);

        frameAudio->pts = timeAudio;

        timeAudio += size;

        result = encode(&audio, frameAudio);

        if (result < 0) return result;
    }

    return 0;
}

// NOTE: A NULL frame drains the encoder.
int WFfmpegRelayPrivate::encode(WFfmpegRelayCodec * codec, AVFrame * frame)
{
    int result;

    if (codec == &video)
    {
         result = encoder.send(frame);

         // NOTE: The encoder may open again for memory frames.
         codec->encoder = encoder.context();
    }
    else result = sk_avcodec_send_frame(codec->encoder, frame);

    if (result < 0) return result;

    while ((result = sk_avcodec_receive_packet(codec->encoder, packet)) == 0)
    {
        sk_av_packet_rescale_ts(packet, codec->encoder->time_base, codec->stream->time_base);

        packet->stream_index = codec->stream->index;

        // NOTE: This takes the packet over.
        result = writeOutput(packet);

        if (result < 0) return result;
    }

    if (result == AVERROR(EAGAIN) || result == AVERROR_EOF) return 0;

    return result;
}

// NOTE: The video keyframes stay for getFrame, with their time in milliseconds. This takes the
//       packet over.
int WFfmpegRelayPrivate::writeOutput(AVPacket * packet)
{
    if (video.stream && packet->stream_index == video.stream->index
        &&
        (packet->flags & AV_PKT_FLAG_KEY))
    {
        AVPacket * keyframe = sk_av_packet_clone(packet);

        if (keyframe)
        {
            keyframe->pts = sk_av_rescale_q(packet->pts, video.stream->time_base,
                                            FFMPEGRELAY_MSEC);

            QMutexLocker locker(&mutex);

            keyframes.append(keyframe);

            keyframesSize += keyframe->size;

            while (keyframesSize > FFMPEGRELAY_KEYFRAMES && keyframes.count() > 1)
            {
                keyframe = keyframes.takeFirst();

                keyframesSize -= keyframe->size;

                sk_av_packet_free(&keyframe);
            }
        }
    }

    return sk_av_interleaved_write_frame(output, packet);
}

// NOTE: This is called with the mutex locked.
void WFfmpegRelayPrivate::clearKeyframes()
{
    foreach (AVPacket * keyframe, keyframes)
    {
        sk_av_packet_free(&keyframe);
    }

    keyframes.clear();

    keyframesSize = 0;
}

// NOTE: This is called with the mutex locked. The client of the previous stream goes.
void WFfmpegRelayPrivate::clearSession()
{
    session++;

    type.clear();
    body.clear();
    data.clear();

    clearKeyframes();

    offset = 0;
    sent   = 0;

    written = false;
    end     = false;

    waiting = true;

    wakeClient();
}

// NOTE: The keyframe at this time of the stream, decoded alone in the calling thread, on the
//       device when it decodes the codec.
AVFrame * WFfmpegRelayPrivate::getPeek(int time)
{
    AVPacket * packet = NULL;

    AVCodecParameters * copy = NULL;

    mutex.lock();

    foreach (AVPacket * keyframe, keyframes)
    {
        if (packet && keyframe->pts > time) break;

        packet = keyframe;
    }

    if (packet)
    {
        packet = sk_av_packet_clone(packet);

        if (decoderId != parametersId)
        {
            decoderId = parametersId;

            copy = sk_avcodec_parameters_alloc();

            sk_avcodec_parameters_copy(copy, parameters);
        }
    }

    mutex.unlock();

    if (copy)
    {
        sk_avcodec_free_context(&decoderPeek);

        decoderPeek = openDecoder(copy, FFMPEGRELAY_MSEC, 1, &devicePeek);

        sk_avcodec_parameters_free(&copy);
    }

    if (packet == NULL || decoderPeek == NULL)
    {
        sk_av_packet_free(&packet);

        return NULL;
    }

    sk_avcodec_flush_buffers(decoderPeek);

    AVFrame * frame = sk_av_frame_alloc();

    int result = sk_avcodec_send_packet(decoderPeek, packet);

    sk_av_packet_free(&packet);

    // NOTE: A device that fails goes, as the stream's, the next call opens a new one.
    if (result < 0 && decoderPeek->hw_device_ctx)
    {
        sk_av_buffer_unref(&devicePeek);

        decoderId = -1;
    }

    // NOTE: The decoder gives its frame once drained.
    if (result >= 0)
    {
        sk_avcodec_send_packet(decoderPeek, NULL);

        result = sk_avcodec_receive_frame(decoderPeek, frame);
    }

    if (result >= 0 && frame->hw_frames_ctx)
    {
        AVFrame * frameSoftware = sk_av_frame_alloc();

        result = sk_av_hwframe_transfer_data(frameSoftware, frame, 0);

        sk_av_frame_free(&frame);

        frame = frameSoftware;
    }

    if (result < 0) sk_av_frame_free(&frame);

    return frame;
}

//-------------------------------------------------------------------------------------------------

void WFfmpegRelayPrivate::clearCodec(WFfmpegRelayCodec * codec)
{
    codec->source = NULL;
    codec->stream = NULL;

    codec->decoder = NULL;
    codec->encoder = NULL;
}

void WFfmpegRelayPrivate::clearOutput()
{
    sk_avcodec_free_context(&(video.decoder));
    sk_avcodec_free_context(&(audio.decoder));
    sk_avcodec_free_context(&(audio.encoder));

    encoder.close();

    clearCodec(&video);
    clearCodec(&audio);

    sk_av_packet_free(&packet);

    sk_av_frame_free(&frame);
    sk_av_frame_free(&frameResample);
    sk_av_frame_free(&frameAudio);

    sk_swr_free(&resample);

    sk_av_audio_fifo_free(fifo);

    fifo = NULL;

    sk_avformat_free_context(output);

    output = NULL;

    if (io == NULL) return;

    sk_av_freep(&(io->buffer));

    sk_avio_context_free(&io);
}

//-------------------------------------------------------------------------------------------------

// NOTE: The request line is all we need. A new client of the stream replaces the previous one
//       and gets the data we kept, as VLC's.
void WFfmpegRelayPrivate::applyRequest(QTcpSocket * socket)
{
    if (socket->canReadLine() == false) return;

    QObject::disconnect(socket, &QTcpSocket::readyRead, NULL, NULL);

    QList<QByteArray> list = socket->readLine().split(' ');

    QByteArray method = list.first();

    QByteArray path;

    if (list.count() > 1) path = list.at(1);

    QMutexLocker locker(&mutex);

    QByteArray url = '/' + token + '/' + QByteArray::number(session);

    if (path == url && written)
    {
        if (method == "HEAD")
        {
            socket->write(getReply(type));

            socket->disconnectFromHost();

            return;
        }

        if (client) client->disconnectFromHost();

        client = socket;

        clientSession = session;

        position = offset;

        socket->write(getReply(type) + body);

        QObject::connect(socket, &QTcpSocket::bytesWritten, [this] { applyClient(); });

        locker.unlock();

        applyClient();
    }
    else if (path == url + ".vtt" && subtitle.isEmpty() == false)
    {
        if (method == "HEAD")
        {
             socket->write(getReply("text/vtt"));
        }
        else socket->write(getReply("text/vtt") + subtitle);

        socket->disconnectFromHost();
    }
    else
    {
        socket->write("HTTP/1.0 404 Not Found\r\nConnection: close\r\n\r\n");

        socket->disconnectFromHost();
    }
}

// NOTE: The client gets a chunk at a time as its socket empties.
void WFfmpegRelayPrivate::applyClient()
{
    if (client == NULL) return;

    QMutexLocker locker(&mutex);

    if (clientSession != session)
    {
        locker.unlock();

        client->disconnectFromHost();

        return;
    }

    while (client->bytesToWrite() < FFMPEGRELAY_CHUNK)
    {
        if (position < offset) position = offset;

        qint64 index = position - offset;

        int size = qMin(data.size() - index, (qint64) FFMPEGRELAY_CHUNK);

        if (size <= 0)
        {
            if (end)
            {
                locker.unlock();

                client->disconnectFromHost();
            }
            else waiting = true;

            return;
        }

        client->write(data.constData() + index, size);

        position += size;

        if (position <= sent) continue;

        sent = position;

        condition.wakeAll();
    }
}

// NOTE: This is called with the mutex locked.
void WFfmpegRelayPrivate::wakeClient()
{
    if (waiting == false || server == NULL) return;

    waiting = false;

    QMetaObject::invokeMethod(server, [this] { applyClient(); }, Qt::QueuedConnection);
}

//-------------------------------------------------------------------------------------------------

void WFfmpegRelayPrivate::post(int session, WFfmpegPlayer::EventType type,
                               const QVariant & value)
{
    QCoreApplication::postEvent(q_func(), new WFfmpegPlayerEvent(type, session, value));
}

//-------------------------------------------------------------------------------------------------
// Private static functions
//-------------------------------------------------------------------------------------------------

/* static */ int WFfmpegRelayPrivate::interrupt(void * data)
{
    return static_cast<WFfmpegRelayPrivate *> (data)->abort.loadRelaxed();
}

// NOTE: The header goes to the body, then the stream waits while it's too far ahead.
/* static */ int WFfmpegRelayPrivate::write(void * opaque, const uint8_t * buffer, int size)
{
    WFfmpegRelayPrivate * d = static_cast<WFfmpegRelayPrivate *> (opaque);

    QMutexLocker locker(&(d->mutex));

    if (d->written == false)
    {
        d->body.append(reinterpret_cast<const char *> (buffer), size);

        return size;
    }

    while (d->abort.loadRelaxed() == 0
           &&
           d->offset + d->data.size() - d->sent >= FFMPEGRELAY_AHEAD)
    {
        d->condition.wait(&(d->mutex));
    }

    if (d->abort.loadRelaxed()) return AVERROR_EXIT;

    // NOTE: We drop what we sent beyond the data we keep, 2 MB at a time.
    qint64 drop = d->sent - d->offset - FFMPEGRELAY_KEEP;

    if (drop >= FFMPEGRELAY_AHEAD)
    {
        d->data.remove(0, drop);

        d->offset += drop;
    }

    d->data.append(reinterpret_cast<const char *> (buffer), size);

    d->wakeClient();

    return size;
}

//=================================================================================================
// WFfmpegRelay
//=================================================================================================

WFfmpegRelay::WFfmpegRelay(QObject * parent)
    : QObject(parent), WPrivatable(new WFfmpegRelayPrivate(this))
{
    Q_D(WFfmpegRelay); d->init();
}

//-------------------------------------------------------------------------------------------------
// Interface
//-------------------------------------------------------------------------------------------------

void WFfmpegRelay::setSource(const QString & url, const QString     & audio,
                                                  const QStringList & options, bool loop)
{
    Q_D(WFfmpegRelay);

    WFfmpegRelaySource & source = d->source;

    // NOTE: The tracks picked are the ones of a source, they stay when it plays again.
    if (source.url != url || source.audio != audio)
    {
        source.idVideo = -1;
        source.idAudio = -1;

        QMutexLocker locker(&d->mutex);

        d->hasVariants = false;
    }

    source.url   = url;
    source.audio = audio;

    source.header = WFfmpegPlayerPrivate::getHeader(options);

    source.loop = loop;

    source.image = WControllerFile::urlIsImage(url);
}

void WFfmpegRelay::start(int at)
{
    Q_D(WFfmpegRelay);

    d->clear();

    if (d->threadServe == NULL)
    {
        d->threadServe = QThread::create([d] { d->runServe(); });

        d->threadServe->start();
    }

    d->current = d->source;

    QMutexLocker locker(&d->mutex);

    while (d->server == NULL) d->condition.wait(&d->mutex);

    d->abort.storeRelaxed(0);

    d->clearSession();

    int session = d->session;

    // NOTE: Without a port the device cannot reach the stream.
    if (d->port == 0)
    {
        d->post(session, WFfmpegPlayer::EventError);

        return;
    }

    d->threadMux = QThread::create([d, session, at] { d->runMux(session, at); });

    d->threadMux->start();
}

void WFfmpegRelay::stop()
{
    Q_D(WFfmpegRelay);

    d->clear();

    QMutexLocker locker(&d->mutex);

    d->clearSession();
}

//-------------------------------------------------------------------------------------------------

void WFfmpegRelay::setOutput(WAbstractBackend::Output output)
{
    Q_D(WFfmpegRelay);

    d->source.output = output;
}

// NOTE: The host is 'address:port'.
void WFfmpegRelay::setProxy(const QString & host, const QString & password)
{
    Q_D(WFfmpegRelay);

    d->source.proxy = WFfmpegPlayerPrivate::getProxy(host, password).toUtf8();
}

void WFfmpegRelay::clearProxy()
{
    Q_D(WFfmpegRelay);

    d->source.proxy = QByteArray();
}

// NOTE: The tracks of a variant list follow the quality, as the player's.
bool WFfmpegRelay::setQuality(int height)
{
    Q_D(WFfmpegRelay);

    d->source.quality = height;

    QMutexLocker locker(&d->mutex);

    if (d->hasVariants == false) return false;

    d->source.idVideo = -1;
    d->source.idAudio = -1;

    return true;
}

// NOTE: As the player's, it applies from the next start on.
bool WFfmpegRelay::setTracks(int idVideo, int idAudio)
{
    Q_D(WFfmpegRelay);

    WFfmpegRelaySource & source = d->source;

    if (source.idVideo == idVideo && source.idAudio == idAudio) return false;

    source.idVideo = idVideo;
    source.idAudio = idAudio;

    return true;
}

void WFfmpegRelay::setCodecs(const QStringList & codecs)
{
    Q_D(WFfmpegRelay);

    d->source.codecs = codecs;
}

void WFfmpegRelay::setTranscode(bool video, bool audio)
{
    Q_D(WFfmpegRelay);

    d->source.transcodeVideo = video;
    d->source.transcodeAudio = audio;
}

void WFfmpegRelay::setSubtitle(const QByteArray & data)
{
    Q_D(WFfmpegRelay);

    QMutexLocker locker(&d->mutex);

    d->subtitle = data;
}

//-------------------------------------------------------------------------------------------------

QString WFfmpegRelay::url(const QHostAddress & address) const
{
    Q_D(const WFfmpegRelay);

    return "http://" + address.toString() + ':' + QString::number(d->port) + '/' + d->token
           + '/' + QString::number(d->session);
}

QString WFfmpegRelay::urlSubtitle(const QHostAddress & address) const
{
    return url(address) + ".vtt";
}

//-------------------------------------------------------------------------------------------------

QImage WFfmpegRelay::getFrame(int time)
{
    Q_D(WFfmpegRelay);

    return getImage(d->getPeek(time));
}

QImage WFfmpegRelay::getFrameGray(int time)
{
    Q_D(WFfmpegRelay);

    AVFrame * frame = d->getPeek(time);

    if (frame == NULL) return QImage();

    // NOTE: As the local frame, the Y plane: a frame we send is 8-bit YUV.
    QImage image = QImage(frame->data[0], frame->width, frame->height, frame->linesize[0],
                          QImage::Format_Grayscale8).copy();

    sk_av_frame_free(&frame);

    return image;
}

//-------------------------------------------------------------------------------------------------
// Events
//-------------------------------------------------------------------------------------------------

// NOTE: The events of the thread become signals, unless they come from a previous stream.
/* virtual */ bool WFfmpegRelay::event(QEvent * event)
{
    QEvent::Type type = event->type();

    if (type < static_cast<QEvent::Type> (WFfmpegPlayer::EventPlaying)
        ||
        type > static_cast<QEvent::Type> (WFfmpegPlayer::EventDelete))
    {
        return QObject::event(event);
    }

    Q_D(WFfmpegRelay);

    WFfmpegPlayerEvent * eventPlayer = static_cast<WFfmpegPlayerEvent *> (event);

    if (eventPlayer->session != d->session) return true;

    if (type == static_cast<QEvent::Type> (WFfmpegPlayer::EventPlaying))
    {
        QVariantList list = eventPlayer->value.toList();

        emit ready(list.at(0).toString(), list.at(1).toInt(), list.at(2).toInt());
    }
    else if (type == static_cast<QEvent::Type> (WFfmpegPlayer::EventTracks))
    {
        WFfmpegTracksEvent * eventTracks = static_cast<WFfmpegTracksEvent *> (event);

        emit tracks(eventTracks->tracks, eventTracks->trackVideo, eventTracks->trackAudio,
                    eventTracks->frameRate);
    }
    else if (type == static_cast<QEvent::Type> (WFfmpegPlayer::EventError))
    {
        emit error();
    }

    return true;
}

#endif // SK_NO_FFMPEGRELAY
