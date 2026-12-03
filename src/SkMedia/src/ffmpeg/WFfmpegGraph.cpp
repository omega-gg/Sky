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

#include "WFfmpegGraph.h"

#ifndef SK_NO_FFMPEGGRAPH

// FFmpeg includes
extern "C"
{
#include <libavfilter/avfilter.h>
#include <libavfilter/buffersrc.h>
#include <libavfilter/buffersink.h>
}

//=================================================================================================
// WFfmpegGraphPrivate
//=================================================================================================

WFfmpegGraphPrivate::WFfmpegGraphPrivate(WFfmpegGraph * p) : WPrivate(p) {}

/* virtual */ WFfmpegGraphPrivate::~WFfmpegGraphPrivate()
{
    avfilter_graph_free(&graph);
}

//-------------------------------------------------------------------------------------------------

void WFfmpegGraphPrivate::init()
{
    graph     = NULL;
    filterIn  = NULL;
    filterOut = NULL;
}

//=================================================================================================
// WFfmpegGraph
//=================================================================================================

WFfmpegGraph::WFfmpegGraph() : WPrivatable(new WFfmpegGraphPrivate(this))
{
    Q_D(WFfmpegGraph); d->init();
}

//-------------------------------------------------------------------------------------------------
// Interface
//-------------------------------------------------------------------------------------------------

bool WFfmpegGraph::create(const AVFrame * frame, const char * filter, AVBufferRef * device)
{
    Q_D(WFfmpegGraph);

    avfilter_graph_free(&(d->graph));

    d->graph = avfilter_graph_alloc();

    d->filterIn = avfilter_graph_alloc_filter(d->graph, avfilter_get_by_name("buffer"), "in");

    AVBufferSrcParameters * source = av_buffersrc_parameters_alloc();

    source->format = frame->format;

    source->width  = frame->width;
    source->height = frame->height;

    // NOTE: The filters keep the timestamps, any base does.
    source->time_base = av_make_q(1, 1000);

    source->hw_frames_ctx = frame->hw_frames_ctx;

    int result = av_buffersrc_parameters_set(d->filterIn, source);

    av_free(source);

    if (result >= 0) result = avfilter_init_dict(d->filterIn, NULL);

    if (result >= 0)
    {
        result = avfilter_graph_create_filter(&(d->filterOut),
                                              avfilter_get_by_name("buffersink"), "out", NULL,
                                              NULL, d->graph);
    }

    AVFilterGraphSegment * segment = NULL;

    if (result >= 0) result = avfilter_graph_segment_parse(d->graph, filter, 0, &segment);

    if (result >= 0) result = avfilter_graph_segment_create_filters(segment, 0);

    // NOTE: A filter creating device frames, like hwupload, takes the device before its init.
    if (result >= 0 && device)
    {
        for (unsigned int i = 0; i < d->graph->nb_filters; i++)
        {
            AVFilterContext * context = d->graph->filters[i];

            if (context->filter->flags & AVFILTER_FLAG_HWDEVICE)
            {
                context->hw_device_ctx = av_buffer_ref(device);
            }
        }
    }

    if (result >= 0) result = avfilter_graph_segment_apply_opts(segment, 0);
    if (result >= 0) result = avfilter_graph_segment_init      (segment, 0);

    // NOTE: The open pads of the filter go between the source and the sink.
    AVFilterInOut * inputs  = NULL;
    AVFilterInOut * outputs = NULL;

    if (result >= 0) result = avfilter_graph_segment_link(segment, 0, &inputs, &outputs);

    avfilter_graph_segment_free(&segment);

    if (result >= 0 && inputs && outputs
        &&
        avfilter_link(d->filterIn, 0, inputs->filter_ctx, inputs->pad_idx) >= 0
        &&
        avfilter_link(outputs->filter_ctx, outputs->pad_idx, d->filterOut, 0) >= 0
        &&
        avfilter_graph_config(d->graph, NULL) >= 0)
    {
        avfilter_inout_free(&inputs);
        avfilter_inout_free(&outputs);

        return true;
    }

    avfilter_inout_free(&inputs);
    avfilter_inout_free(&outputs);

    avfilter_graph_free(&(d->graph));

    return false;
}

void WFfmpegGraph::clear()
{
    Q_D(WFfmpegGraph);

    avfilter_graph_free(&(d->graph));
}

bool WFfmpegGraph::apply(AVFrame * frame, AVFrame * output)
{
    Q_D(WFfmpegGraph);

    if (d->graph == NULL) return false;

    av_frame_unref(output);

    return (av_buffersrc_add_frame_flags(d->filterIn, frame, AV_BUFFERSRC_FLAG_KEEP_REF) >= 0
            &&
            av_buffersink_get_frame(d->filterOut, output) >= 0);
}

//-------------------------------------------------------------------------------------------------
// Properties
//-------------------------------------------------------------------------------------------------

bool WFfmpegGraph::isValid() const
{
    Q_D(const WFfmpegGraph);

    return (d->graph != NULL);
}

#endif // SK_NO_FFMPEGGRAPH
