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

#ifndef WFFMPEGRELAY_P_H
#define WFFMPEGRELAY_P_H

/*  W A R N I N G
    -------------

    This file is not part of the Sk API. It exists purely as an
    implementation detail. This header file may change from version to
    version without notice, or even be removed.

    We mean it.
*/

// Qt includes
#include <QMutex>
#include <QWaitCondition>

// Sk includes
#include <WFfmpegPlayer>
#include <WFfmpegEncoder>

// Private includes
#include <private/Sk_p>

#ifndef SK_NO_FFMPEGRELAY

// Forward declarations
class QThread;
class QTcpServer;
class QTcpSocket;
struct AVFormatContext;
struct AVIOContext;
struct AVStream;
struct AVCodecParameters;
struct AVCodecContext;
struct AVBufferRef;
struct AVPacket;
struct AVFrame;
struct AVAudioFifo;
struct SwrContext;
struct WFfmpegDownloadInput;
struct WFfmpegBase;

//-------------------------------------------------------------------------------------------------
// WFfmpegRelaySource
//-------------------------------------------------------------------------------------------------

// NOTE: The settings of a stream, copied when it starts so its thread reads them alone.
struct WFfmpegRelaySource
{
    QString url;
    QString audio;

    QByteArray header;
    QByteArray proxy;

    bool loop;
    bool image;

    WAbstractBackend::Output output;

    int quality;

    int idVideo;
    int idAudio;

    QStringList codecs;

    bool transcodeVideo;
    bool transcodeAudio;
};

//-------------------------------------------------------------------------------------------------
// WFfmpegRelayCodec
//-------------------------------------------------------------------------------------------------

// NOTE: A stream of the output, copied from its source or transcoded when it has an encoder.
struct WFfmpegRelayCodec
{
    AVStream * source;
    AVStream * stream;

    AVCodecContext * decoder;
    AVCodecContext * encoder;
};

//-------------------------------------------------------------------------------------------------
// WFfmpegRelayPrivate
//-------------------------------------------------------------------------------------------------

class SK_MEDIA_EXPORT WFfmpegRelayPrivate : public WPrivate
{
public:
    WFfmpegRelayPrivate(WFfmpegRelay * p);

    /* virtual */ ~WFfmpegRelayPrivate();

    void init();

public: // Functions
    void clear();

    void runServe();
    void runMux(int session, int at);

    bool readImage(int session);

    bool openInput(QList<WFfmpegDownloadInput> * inputs, const QString & url, bool video,
                                                                                bool audio);

    bool mux(QList<WFfmpegDownloadInput> * inputs, int session, int at);

    bool openVideo(AVStream * source, qreal frameRate);
    bool openAudio(AVStream * source);

    AVStream * copyStream(AVStream * source);

    int writePacket(WFfmpegRelayCodec * codec, AVPacket * packet);

    int encodeVideo(AVFrame * frame);
    int encodeAudio(AVFrame * frame);

    int encode(WFfmpegRelayCodec * codec, AVFrame * frame);

    int writeOutput(AVPacket * packet);

    void clearKeyframes();

    void clearSession();

    AVFrame * getPeek(int time);

    void clearCodec(WFfmpegRelayCodec * codec);

    void clearOutput();

    void applyRequest(QTcpSocket * socket);

    void applyClient();

    void wakeClient();

    void post(int session, WFfmpegPlayer::EventType type, const QVariant & value = QVariant());

public: // Static functions
    static AVCodecContext * openDecoder(const AVCodecParameters * parameters,
                                        const WFfmpegBase        & base, int threads,
                                        AVBufferRef ** device);

    static int interrupt(void * data);

    static int write(void * opaque, const uint8_t * buffer, int size);

public: // Variables
    WFfmpegRelaySource source;
    WFfmpegRelaySource current;

    QByteArray token;

    QThread * threadServe;
    QThread * threadMux;

    // NOTE: The mutex guards what the threads share, from here to 'hasVariants'.
    QMutex         mutex;
    QWaitCondition condition;

    int session;

    QTcpServer * server;

    QAtomicInt abort;

    int port;

    QByteArray subtitle;

    QByteArray type;

    // NOTE: The header of the stream, or the whole image.
    QByteArray body;

    // NOTE: The stream after its header, from its absolute 'offset' on.
    QByteArray data;

    qint64 offset;

    // NOTE: The end of what we sent, the stream stays ahead of it by FFMPEGRELAY_AHEAD at most.
    qint64 sent;

    bool written;
    bool end;

    // NOTE: The client waits for more data.
    bool waiting;

    // NOTE: The video keyframes of the stream, and the parameters of their codec.
    QList<AVPacket *> keyframes;

    qint64 keyframesSize;

    AVCodecParameters * parameters;

    int parametersId;

    bool hasVariants;

    // NOTE: The client of the stream and its position, for the serve thread alone.
    QTcpSocket * client;

    int clientSession;

    qint64 position;

    // NOTE: The output of the mux thread.
    AVFormatContext * output;

    AVIOContext * io;

    WFfmpegRelayCodec video;
    WFfmpegRelayCodec audio;

    WFfmpegEncoder encoder;

    // NOTE: The device of the video decoder, it stays from a stream to the next one.
    AVBufferRef * device;

    // NOTE: The keyframes decoder of getFrame, in its thread, for the parameters 'decoderId'.
    AVCodecContext * decoderPeek;
    AVBufferRef    * devicePeek;

    int decoderId;

    AVPacket * packet;

    AVFrame * frame;
    AVFrame * frameResample;
    AVFrame * frameAudio;

    SwrContext  * resample;
    AVAudioFifo * fifo;

    // NOTE: The milliseconds added to the source timestamps.
    qint64 shift;

    // NOTE: The time of the next video frame we keep, and of the next audio sample.
    qint64 timeVideo;
    qint64 timeAudio;

protected:
    W_DECLARE_PUBLIC(WFfmpegRelay)
};

#endif // SK_NO_FFMPEGRELAY
#endif // WFFMPEGRELAY_P_H
