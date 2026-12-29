TEMPLATE = subdirs

SUBDIRS = SkCore \
          SkBackend \
          SkGui \
          SkBarcode

greaterThan(QT_MAJOR_VERSION, 5): SUBDIRS += SkMultimedia
