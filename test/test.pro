TEMPLATE = subdirs

SUBDIRS = SkCore \
          SkBackend \
          SkGui \
          SkBarcode \
          SkTorrent \
          SkMedia

greaterThan(QT_MAJOR_VERSION, 5): SUBDIRS += SkMultimedia \
                                             SkQml
