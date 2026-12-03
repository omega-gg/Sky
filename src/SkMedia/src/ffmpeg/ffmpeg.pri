# FFmpeg module

HEADERS += src/ffmpeg/WFfmpegPlayer.h \
           src/ffmpeg/WFfmpegPlayer_p.h \
           src/ffmpeg/WFfmpegGraph.h \
           src/ffmpeg/WFfmpegGraph_p.h \
           src/ffmpeg/WFfmpegEncoder.h \
           src/ffmpeg/WFfmpegEncoder_p.h \
           src/ffmpeg/WFfmpegRelay.h \
           src/ffmpeg/WFfmpegRelay_p.h \
           src/ffmpeg/WFfmpegDownload.h \
           src/ffmpeg/WFfmpegDownload_p.h \
           src/media/WMediaDownload.h \
           src/media/WMediaDownload_p.h \
           src/media/WBackendFfmpeg.h \
           src/media/WBackendFfmpeg_p.h \
           src/media/WChromecastScanner.h \
           src/media/WChromecastScanner_p.h \
           src/media/WChromecast.h \
           src/media/WChromecast_p.h \

SOURCES += src/ffmpeg/WFfmpegPlayer.cpp \
           src/ffmpeg/WFfmpegGraph.cpp \
           src/ffmpeg/WFfmpegEncoder.cpp \
           src/ffmpeg/WFfmpegRelay.cpp \
           src/ffmpeg/WFfmpegDownload.cpp \
           src/media/WMediaDownload.cpp \
           src/media/WBackendFfmpeg.cpp \
           src/media/WChromecastScanner.cpp \
           src/media/WChromecast.cpp \
