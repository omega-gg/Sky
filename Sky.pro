TEMPLATE = subdirs

CONFIG += ordered

isEmpty(TOOLS) {
    SUBDIRS = src/SkCore \
              src/SkGui \
              src/SkBarcode \
              src/SkBackend \
              src/SkMedia \

    greaterThan(QT_MAJOR_VERSION, 4) {
        SUBDIRS += src/SkMultimedia
    }

    # NOTE iOS: Torrents are not available.
    !ios: SUBDIRS += src/SkTorrent

    !ios:!android:SUBDIRS += tools
} else {
    !ios:!android:SUBDIRS = tools
}

# NOTE MinGW: Qt builds its WebView2 backend with MSVC only. The tools deploy ships it too.
win32-g++:greaterThan(QT_MAJOR_VERSION, 5): SUBDIRS += src/3rdparty/qtwebview2

# NOTE: The tests are only built by the 'test' and 'coverage' options of build.sh.
!isEmpty(TEST): SUBDIRS += test

OTHER_FILES += 3rdparty.sh \
               configure.sh \
               build.sh \
               deploy.sh \
               environment.sh \
               README.md \
               LICENSE.md \
               AUTHORS.md \
               .azure-pipelines.yml \
               .github/workflows/build.yml \
               .appveyor.yml \
               include/generate.sh \
               test/all.sh \
               test/benchmark.tsv \
               test/coverage.tsv \
               src/SkyBase/qmldir \
               src/SkyBase/*.qml \
               src/SkyComponents/icons.sh \
               src/SkyComponents/qmldir \
               src/SkyComponents/*.qml \
               src/SkyTouch/icons.sh \
               src/SkyTouch/qmldir \
               src/SkyTouch/*.qml \
               src/SkyPresentation/qmldir \
               src/SkyPresentation/*.qml \
               dist/cloneZxing.sh \
               dist/shaders/generate.sh \
               dist/shaders/video.vert \
               dist/shaders/video.frag \
               dist/iOS/WorkspaceSettings.xcsettings \
               dist/android/src/gg/omega/WActivity.java \
               dist/android/src/gg/omega/WFile.java \
               dist/android/src/gg/omega/WServiceDownload.java \
               dist/android/src/gg/omega/WServicePlayback.java \
               dist/changes/1.0.1.md \
               dist/changes/1.1.0.md \
               dist/changes/1.1.1.md \
               dist/changes/1.1.2.md \
               dist/changes/1.2.0.md \
               dist/changes/1.3.0.md \
               dist/changes/1.4.0.md \
               dist/changes/1.5.0.md \
               dist/changes/1.6.0.md \
               dist/changes/1.7.0.md \
               dist/changes/1.8.0.md \
               dist/changes/2.0.0.md \
               dist/changes/3.0.0.md \
               dist/changes/3.1.0.md \
               dist/changes/3.1.1.md \
