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
#include <WFfmpegEncoder>

// Test includes
#include <Test.h>
#include <TestVideo.h>

#ifndef SK_NO_FFMPEGENCODER

// FFmpeg includes
extern "C"
{
#include <libavutil/hwcontext.h>
}

//-------------------------------------------------------------------------------------------------
// TestFfmpegEncoder
//-------------------------------------------------------------------------------------------------

class TestFfmpegEncoder : public QObject
{
    Q_OBJECT

private slots:
    void init   ();
    void cleanup();

    void open       ();
    void openAgain  ();
    void openInvalid();

    void colors_data();
    void colors     ();

    void send_data();
    void send     ();

    void sendChange();
    void sendRange ();

    void device();

    void close();

private: // Functions
    bool open(int width, int height, AVBufferRef * device = NULL);

    // NOTE: This sends frames of this size, then drains the encoder.
    void send(int width, int height, int count, AVPixelFormat format = AV_PIX_FMT_YUV420P);

    void receive();

    // NOTE: This returns the frames of the packets.
    QList<int> decode() const;

private: // Variables
    WFfmpegEncoder * _encoder;

    AVCodecParameters * _parameters;

    QList<AVPacket *> _packets;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

bool TestFfmpegEncoder::open(int width, int height, AVBufferRef * device)
{
    return _encoder->open(device, _parameters, width, height, 25, 2000000, false);
}

void TestFfmpegEncoder::send(int width, int height, int count, AVPixelFormat format)
{
    for (int i = 0; i < count; i++)
    {
        AVFrame * frame = createFrame(width, height, i, format);

        frame->pts = i * 40;

        int result = _encoder->send(frame);

        sk_av_frame_free(&frame);

        QVERIFY(result >= 0);

        receive();
    }

    QVERIFY(_encoder->send(NULL) >= 0);

    receive();
}

void TestFfmpegEncoder::receive()
{
    AVPacket * packet = sk_av_packet_alloc();

    while (sk_avcodec_receive_packet(_encoder->context(), packet) == 0)
    {
        _packets.append(packet);

        packet = sk_av_packet_alloc();
    }

    sk_av_packet_free(&packet);
}

QList<int> TestFfmpegEncoder::decode() const
{
    QList<int> list;

    const AVCodec * decoder = sk_avcodec_find_decoder(AV_CODEC_ID_H264);

    AVCodecContext * context = sk_avcodec_alloc_context3(decoder);

    sk_avcodec_open2(context, decoder, NULL);

    AVFrame * frame = sk_av_frame_alloc();

    for (int i = 0; i <= _packets.count(); i++)
    {
        sk_avcodec_send_packet(context, _packets.value(i));

        while (sk_avcodec_receive_frame(context, frame) == 0)
        {
            list.append(getGray(frame->data[0][0]));
        }
    }

    sk_av_frame_free(&frame);

    sk_avcodec_free_context(&context);

    return list;
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestFfmpegEncoder::init()
{
    _encoder = new WFfmpegEncoder;

    _parameters = sk_avcodec_parameters_alloc();
}

void TestFfmpegEncoder::cleanup()
{
    foreach (AVPacket * packet, _packets)
    {
        sk_av_packet_free(&packet);
    }

    _packets.clear();

    sk_avcodec_parameters_free(&_parameters);

    delete _encoder;
}

//-------------------------------------------------------------------------------------------------

void TestFfmpegEncoder::open()
{
    QVERIFY(_encoder->context() == NULL);

    QVERIFY(_encoder->open(NULL, _parameters, 320, 240, 25, 2000000, true));

    AVCodecContext * context = _encoder->context();

    QCOMPARE(context->codec_id, AV_CODEC_ID_H264);

    QCOMPARE(context->width,  320);
    QCOMPARE(context->height, 240);

    QCOMPARE(av_q2d(context->framerate), 25.0);

    QCOMPARE(context->gop_size, 50);

    QCOMPARE(context->max_b_frames, 0);

    QCOMPARE(context->time_base.den, 1000);

    // NOTE: The header is apart from the stream.
    QVERIFY(context->flags & AV_CODEC_FLAG_GLOBAL_HEADER);

    QVERIFY(context->extradata_size > 0);
}

void TestFfmpegEncoder::openAgain()
{
    QVERIFY(open(320, 240));

    send(320, 240, 3);

    QVERIFY(open(640, 480));

    QCOMPARE(_encoder->context()->width, 640);

    foreach (AVPacket * packet, _packets)
    {
        sk_av_packet_free(&packet);
    }

    _packets.clear();

    send(640, 480, 3);

    QCOMPARE(decode(), QList<int>() << 0 << 1 << 2);
}

void TestFfmpegEncoder::openInvalid()
{
    QCOMPARE(open(0, 0), false);

    QVERIFY(_encoder->context() == NULL);

    QVERIFY(open(320, 240));

    QCOMPARE(open(0, 0), false);

    QVERIFY(_encoder->context() == NULL);
}

//-------------------------------------------------------------------------------------------------

void TestFfmpegEncoder::colors_data()
{
    QTest::addColumn<int>("space");
    QTest::addColumn<int>("result");

    QTest::newRow("709")     << int(AVCOL_SPC_BT709)       << int(AVCOL_SPC_BT709);
    QTest::newRow("unknown") << int(AVCOL_SPC_UNSPECIFIED) << int(AVCOL_SPC_UNSPECIFIED);

    // NOTE: An RGB source becomes YUV.
    QTest::newRow("rgb") << int(AVCOL_SPC_RGB) << int(AVCOL_SPC_UNSPECIFIED);
}

void TestFfmpegEncoder::colors()
{
    QFETCH(int, space);
    QFETCH(int, result);

    _parameters->color_space = static_cast<AVColorSpace> (space);
    _parameters->color_range = AVCOL_RANGE_MPEG;

    QVERIFY(open(320, 240));

    QCOMPARE(int(_encoder->context()->colorspace), result);

    QCOMPARE(_encoder->context()->color_range, AVCOL_RANGE_MPEG);
}

//-------------------------------------------------------------------------------------------------

void TestFfmpegEncoder::send_data()
{
    QTest::addColumn<QSize>("size");
    QTest::addColumn<int>  ("format");

    QTest::newRow("same")   << QSize(320, 240) << int(AV_PIX_FMT_YUV420P);
    QTest::newRow("scale")  << QSize(160, 120) << int(AV_PIX_FMT_YUV420P);
    QTest::newRow("format") << QSize(320, 240) << int(AV_PIX_FMT_YUV422P);
}

void TestFfmpegEncoder::send()
{
    QFETCH(QSize, size);
    QFETCH(int,   format);

    QVERIFY(open(320, 240));

    int count = 10;

    // NOTE: Our frames have the lines of the 4:2:0 format.
    if (format != AV_PIX_FMT_YUV420P) count = 1;

    send(size.width(), size.height(), count, static_cast<AVPixelFormat> (format));

    QCOMPARE(_packets.count(), count);

    QVERIFY(_packets.first()->flags & AV_PKT_FLAG_KEY);

    QList<int> list;

    for (int i = 0; i < count; i++)
    {
        QCOMPARE(_packets.at(i)->pts, qint64(i * 40));

        list.append(i);
    }

    QCOMPARE(decode(), list);
}

// NOTE: A live stream can change its size.
void TestFfmpegEncoder::sendChange()
{
    QVERIFY(open(320, 240));

    for (int i = 0; i < 4; i++)
    {
        AVFrame * frame = createFrame(160 + i * 80, 240, i);

        frame->pts = i * 40;

        int result = _encoder->send(frame);

        sk_av_frame_free(&frame);

        QVERIFY(result >= 0);

        receive();
    }

    QVERIFY(_encoder->send(NULL) >= 0);

    receive();

    QCOMPARE(decode(), QList<int>() << 0 << 1 << 2 << 3);
}

// NOTE: The frames stay in their range, we only tell it.
void TestFfmpegEncoder::sendRange()
{
    _parameters->color_range = AVCOL_RANGE_JPEG;

    QVERIFY(open(320, 240));

    QCOMPARE(_encoder->context()->color_range, AVCOL_RANGE_JPEG);

    AVFrame * frame = createFrame(160, 120, 10);

    frame->color_range = AVCOL_RANGE_JPEG;

    frame->pts = 0;

    int result = _encoder->send(frame);

    sk_av_frame_free(&frame);

    QVERIFY(result >= 0);

    QVERIFY(_encoder->send(NULL) >= 0);

    receive();

    QCOMPARE(decode(), QList<int>() << 10);
}

//-------------------------------------------------------------------------------------------------

// NOTE: The frames go to the GPU when the computer has one.
void TestFfmpegEncoder::device()
{
#ifdef Q_OS_WIN
    AVHWDeviceType type = AV_HWDEVICE_TYPE_D3D11VA;
#elif defined(Q_OS_MACOS) || defined(Q_OS_IOS)
    AVHWDeviceType type = AV_HWDEVICE_TYPE_VIDEOTOOLBOX;
#else
    AVHWDeviceType type = AV_HWDEVICE_TYPE_VAAPI;
#endif

    AVBufferRef * device = NULL;

    if (sk_av_hwdevice_ctx_create(&device, type, NULL, NULL, 0) < 0)
    {
        QSKIP("This computer has no video device");
    }

    bool result = open(320, 240, device);

    sk_av_buffer_unref(&device);

    QVERIFY(result);

    send(160, 120, 10);

    QCOMPARE(_packets.count(), 10);

    QCOMPARE(decode(), QList<int>() << 0 << 1 << 2 << 3 << 4 << 5 << 6 << 7 << 8 << 9);
}

//-------------------------------------------------------------------------------------------------

void TestFfmpegEncoder::close()
{
    _encoder->close();

    QVERIFY(open(320, 240));

    _encoder->close();

    QVERIFY(_encoder->context() == NULL);

    QVERIFY(open(320, 240));

    send(320, 240, 1);

    QCOMPARE(decode(), QList<int>() << 0);
}

W_TEST(TestFfmpegEncoder)
#include "TestFfmpegEncoder.moc"

#endif // SK_NO_FFMPEGENCODER
