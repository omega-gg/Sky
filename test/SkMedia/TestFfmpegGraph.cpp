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
#include <WFfmpegGraph>

// Test includes
#include <Test.h>
#include <TestVideo.h>

#ifndef SK_NO_FFMPEGGRAPH

//-------------------------------------------------------------------------------------------------
// TestFfmpegGraph
//-------------------------------------------------------------------------------------------------

class TestFfmpegGraph : public QObject
{
    Q_OBJECT

private slots:
    void init   ();
    void cleanup();

    void apply_data();
    void apply     ();

    void applyAgain();
    void applyEmpty();

    void create        ();
    void createError_data();
    void createError     ();

    void clear();

private: // Variables
    AVFrame * _frame;
    AVFrame * _output;
};

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestFfmpegGraph::init()
{
    _frame = createFrame(64, 48, 10);

    _output = sk_av_frame_alloc();
}

void TestFfmpegGraph::cleanup()
{
    sk_av_frame_free(&_frame);
    sk_av_frame_free(&_output);
}

//-------------------------------------------------------------------------------------------------

void TestFfmpegGraph::apply_data()
{
    QTest::addColumn<QByteArray>("filter");
    QTest::addColumn<QSize>     ("size");
    QTest::addColumn<QByteArray>("format");

    QSize size(64, 48);
    QSize half(32, 24);

    QTest::newRow("null")   << QByteArray("null")        << size << QByteArray("yuv420p");
    QTest::newRow("scale")  << QByteArray("scale=32:24") << half << QByteArray("yuv420p");
    QTest::newRow("format") << QByteArray("format=nv12") << size << QByteArray("nv12");

    QTest::newRow("chain") << QByteArray("scale=32:24,format=gray") << half << QByteArray("gray");
}

void TestFfmpegGraph::apply()
{
    QFETCH(QByteArray, filter);
    QFETCH(QSize,      size);
    QFETCH(QByteArray, format);

    WFfmpegGraph graph;

    _frame->pts = 40;

    QVERIFY(graph.create(_frame, filter.constData()));

    QVERIFY(graph.apply(_frame, _output));

    QCOMPARE(QSize(_output->width, _output->height), size);

    QCOMPARE(QByteArray(sk_av_get_pix_fmt_name(static_cast<AVPixelFormat> (_output->format))),
             format);

    QCOMPARE(_output->pts, qint64(40));

    // NOTE: The gray format has the full range.
    if (format != "gray") QCOMPARE(getGray(_output->data[0][0]), 10);

    // NOTE: The frame stays with us.
    QCOMPARE(_frame->width, 64);

    QCOMPARE(getGray(_frame->data[0][0]), 10);
}

// NOTE: The output is replaced each time.
void TestFfmpegGraph::applyAgain()
{
    WFfmpegGraph graph;

    QVERIFY(graph.create(_frame, "scale=32:24"));

    for (int i = 0; i < 5; i++)
    {
        AVFrame * frame = createFrame(64, 48, i);

        frame->pts = i;

        bool result = graph.apply(frame, _output);

        sk_av_frame_free(&frame);

        QVERIFY(result);

        QCOMPARE(_output->pts, qint64(i));

        QCOMPARE(getGray(_output->data[0][0]), i);
    }
}

void TestFfmpegGraph::applyEmpty()
{
    WFfmpegGraph graph;

    QCOMPARE(graph.apply(_frame, _output), false);
}

//-------------------------------------------------------------------------------------------------

// NOTE: A new filter replaces the current one.
void TestFfmpegGraph::create()
{
    WFfmpegGraph graph;

    QVERIFY(graph.create(_frame, "scale=32:24"));

    AVFrame * frame = createFrame(128, 96, 5);

    bool result = (graph.create(frame, "scale=16:12") && graph.apply(frame, _output));

    sk_av_frame_free(&frame);

    QVERIFY(result);

    QCOMPARE(QSize(_output->width, _output->height), QSize(16, 12));

    QCOMPARE(getGray(_output->data[0][0]), 5);
}

void TestFfmpegGraph::createError_data()
{
    QTest::addColumn<QByteArray>("filter");

    QTest::newRow("empty")   << QByteArray("");
    QTest::newRow("unknown") << QByteArray("unknown");
    QTest::newRow("option")  << QByteArray("scale=unknown=1");
    QTest::newRow("size")    << QByteArray("scale=a:b");
    QTest::newRow("outputs") << QByteArray("split");
    QTest::newRow("inputs")  << QByteArray("overlay");
    QTest::newRow("source")  << QByteArray("testsrc");
}

// NOTE: After an error there is no filter.
void TestFfmpegGraph::createError()
{
    QFETCH(QByteArray, filter);

    WFfmpegGraph graph;

    QVERIFY(graph.create(_frame, "null"));

    QCOMPARE(graph.create(_frame, filter.constData()), false);

    QCOMPARE(graph.apply(_frame, _output), false);
}

//-------------------------------------------------------------------------------------------------

void TestFfmpegGraph::clear()
{
    WFfmpegGraph graph;

    graph.clear();

    QVERIFY(graph.create(_frame, "null"));

    graph.clear();

    QCOMPARE(graph.apply(_frame, _output), false);

    QVERIFY(graph.create(_frame, "null"));

    QVERIFY(graph.apply(_frame, _output));
}

W_TEST(TestFfmpegGraph)
#include "TestFfmpegGraph.moc"

#endif // SK_NO_FFMPEGGRAPH
