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
#ifndef TESTBACKEND_H
#define TESTBACKEND_H

// Sk includes
#include <WBackendLoader>
#include <WBackendNet>

//-------------------------------------------------------------------------------------------------
// TestBackend
//-------------------------------------------------------------------------------------------------

// NOTE: This backend supports the 'http://<id>.gg/<type>/<name>' urls. A reply is a list of
//       'key: value' lines.
class TestBackend : public WBackendNet
{
public:
    TestBackend(const QString & id, const QString & server = QString())
        : WBackendNet(new WBackendNetPrivate(this))
    {
        _id     = id;
        _server = server;
    }

public: // Interface
    void setLoaded(bool loaded)
    {
        static_cast<WBackendNetPrivate *> (sk_d)->loaded = loaded;

        if (loaded) emit loadedChanged();
    }

    WBackendNetQuery createQuery(const QString & path) const
    {
        if (path.isEmpty()) return WBackendNetQuery();

        WBackendNetQuery query(_server + '/' + path);

        query.backend = _id;

        return query;
    }

public: // Static functions
    static QStringList values(const QByteArray & data, const QString & key)
    {
        QStringList list;

        foreach (const QString & line, QString::fromUtf8(data).split('\n'))
        {
            if (line.startsWith(key + ": ")) list.append(line.mid(key.length() + 2));
        }

        return list;
    }

    static QString value(const QByteArray & data, const QString & key)
    {
        return values(data, key).value(0);
    }

public: // WBackendNet implementation
    /* virtual */ QString getId   () const { return _id;           }
    /* virtual */ QString getTitle() const { return _id.toUpper(); }

public: // WBackendNet reimplementation
    /* virtual */ void reload()
    {
        calls.append("reload");
    }

    /* virtual */ bool checkCover(const QString & label, const QString &) const
    {
        return (label == "cover");
    }

    /* virtual */ QList<WLibraryFolderItem> getLibraryItems() const
    {
        QList<WLibraryFolderItem> items;

        items.append(getLibraryItem("tracks"));
        items.append(getLibraryItem("playlists"));

        return items;
    }

    /* virtual */ WLibraryFolderItem getLibraryItem(const QString & id) const
    {
        WLibraryFolderItem item;

        if      (id == "tracks")    item.type = WLibraryItem::PlaylistSearch;
        else if (id == "playlists") item.type = WLibraryItem::FolderSearch;

        item.title = id;

        return item;
    }

    /* virtual */ QVariantMap getAccount() const
    {
        QVariantMap account;

        // NOTE: Only this backend has an account.
        if (_id != "test") return account;

        account.insert("login", true);

        account.insert("feeds",     QStringList("Feed"));
        account.insert("playlists", QStringList("List"));

        return account;
    }

    /* virtual */ QString getTrackId(const QString & url) const
    {
        return getName(url, "track");
    }

    /* virtual */ WAbstractBackend::Output getTrackOutput(const QString & url) const
    {
        if (getTrackId(url) == "audio")
        {
            return WAbstractBackend::OutputAudio;
        }
        else return WAbstractBackend::OutputMedia;
    }

    /* virtual */ WBackendNetPlaylistInfo getPlaylistInfo(const QString & url) const
    {
        QString id = getName(url, "playlist");

        if (id.isEmpty() == false) return WBackendNetPlaylistInfo(WLibraryItem::Playlist, id);

        id = getName(url, "feed");

        if (id.isEmpty() == false) return WBackendNetPlaylistInfo(WLibraryItem::PlaylistFeed, id);

        return WBackendNetPlaylistInfo(WLibraryItem::Folder, getName(url, "folder"));
    }

    /* virtual */ QString getUrlTrack(const QString & id) const
    {
        return "http://" + _id + ".gg/track/" + id;
    }

    /* virtual */ QString getUrlPlaylist(const WBackendNetPlaylistInfo & info) const
    {
        QString type;

        if      (info.type == WLibraryItem::PlaylistFeed) type = "feed";
        else if (info.type == WLibraryItem::Playlist)     type = "playlist";
        else                                              type = "folder";

        return "http://" + _id + ".gg/" + type + '/' + info.id;
    }

    /* virtual */ WBackendNetQuery getQuerySource(const QString              & url,
                                                  WAbstractBackend::SourceMode mode) const
    {
        QString path = getPath(url, "source");

        if (mode == WAbstractBackend::SourceSafe)
        {
            return createQuery(path + "/safe");
        }
        else return createQuery(path);
    }

    /* virtual */ WBackendNetQuery getQueryTrack(const QString & url) const
    {
        return createQuery(getPath(url, "track"));
    }

    /* virtual */ WBackendNetQuery getQueryPlaylist(const QString & url) const
    {
        QString path = getPath(url, "playlist");

        if (path.isEmpty())
        {
            return createQuery(getPath(url, "feed"));
        }
        else return createQuery(path);
    }

    /* virtual */ WBackendNetQuery getQueryFolder(const QString & url) const
    {
        return createQuery(getPath(url, "folder"));
    }

    /* virtual */ WBackendNetQuery getQueryItem(const QString & url) const
    {
        return createQuery(getPath(url, "item"));
    }

    /* virtual */ WBackendNetQuery createQuery(const QString & method,
                                               const QString & label,
                                               const QString & q, const QString & t) const
    {
        // NOTE: Only the search engine supports every label.
        if (label == "none" && _id != "search") return WBackendNetQuery();

        // NOTE: The queries without a label are for the account.
        if (label.isEmpty() && _id != "test") return WBackendNetQuery();

        return createQuery(method + '/' + label + '/' + q + t);
    }

    /* virtual */ WBackendNetSource extractSource(const QByteArray       & data,
                                                  const WBackendNetQuery & query) const
    {
        WBackendNetSource reply;

        apply(&reply, data, query);

        reply.medias.insert(WAbstractBackend::QualityDefault, value(data, "media"));

        if (data.contains("audio"))
        {
            reply.audios.insert(WAbstractBackend::QualityDefault, value(data, "audio"));
        }

        return reply;
    }

    /* virtual */ WBackendNetTrack extractTrack(const QByteArray       & data,
                                                const WBackendNetQuery & query) const
    {
        WBackendNetTrack reply;

        apply(&reply, data, query);

        reply.track.setTitle(value(data, "title"));
        reply.track.setCover(value(data, "cover"));

        return reply;
    }

    /* virtual */ WBackendNetPlaylist extractPlaylist(const QByteArray       & data,
                                                      const WBackendNetQuery & query) const
    {
        WBackendNetPlaylist reply;

        apply(&reply, data, query);

        reply.title = value(data, "title");
        reply.cover = value(data, "cover");

        reply.clearDuplicate = data.contains("duplicate");

        foreach (const QString & source, values(data, "track"))
        {
            reply.tracks.append(WTrack(source));
        }

        if (data.contains("current")) reply.currentIndex = value(data, "current").toInt();

        return reply;
    }

    /* virtual */ WBackendNetFolder extractFolder(const QByteArray       & data,
                                                  const WBackendNetQuery & query) const
    {
        WBackendNetFolder reply;

        apply(&reply, data, query);

        reply.title = value(data, "title");
        reply.cover = value(data, "cover");

        reply.clearDuplicate = data.contains("duplicate");
        reply.scanItems      = data.contains("scan");

        foreach (const QString & source, values(data, "playlist"))
        {
            WLibraryFolderItem item(WLibraryItem::Playlist, WLocalObject::Default);

            item.source = source;

            reply.items.append(item);
        }

        if (data.contains("current")) reply.currentIndex = value(data, "current").toInt();

        return reply;
    }

    /* virtual */ WBackendNetItem extractItem(const QByteArray       & data,
                                              const WBackendNetQuery & query) const
    {
        WBackendNetItem reply;

        apply(&reply, data, query);

        reply.data = value(data, "data").toUtf8();

        reply.extension = "txt";

        return reply;
    }

    /* virtual */ WBackendNetAccount extractAccount(const QByteArray & data,
                                                    const WBackendNetQuery &) const
    {
        WBackendNetAccount reply;

        QVariantHash account;

        foreach (const QString & key, QStringList() << "name" << "code" << "link")
        {
            if (data.contains(key.toUtf8() + ": ")) account.insert(key, value(data, key));
        }

        reply.account = account;

        reply.error = value(data, "error");
        reply.next  = value(data, "next");

        if (data.contains("expiry")) reply.expiry = QDateTime::currentDateTime();

        return reply;
    }

    /* virtual */ void queryFailed(const WBackendNetQuery & query)
    {
        calls.append("failed " + getPath(query));
    }

    /* virtual */ void applyTrack(const WBackendNetQuery & query, const WBackendNetTrack &)
    {
        calls.append("track " + getPath(query));
    }

    /* virtual */ void applyPlaylist(const WBackendNetQuery & query, const WBackendNetPlaylist &)
    {
        calls.append("playlist " + getPath(query));
    }

    /* virtual */ void applyFolder(const WBackendNetQuery & query, const WBackendNetFolder &)
    {
        calls.append("folder " + getPath(query));
    }

    /* virtual */ void applyItem(const WBackendNetQuery & query, const WBackendNetItem &)
    {
        calls.append("item " + getPath(query));
    }

    /* virtual */ void applyAccount(const WBackendNetAccount & account)
    {
        calls.append("account " + account.account.toHash().value("name").toString());
    }

private: // Functions
    void apply(WBackendNetBase * reply, const QByteArray & data,
                                        const WBackendNetQuery &) const
    {
        reply->valid  = (data.contains("invalid") == false);
        reply->reload = data.contains("reload");

        foreach (const QString & path, values(data, "next"))
        {
            reply->nextQueries.append(createQuery(path));
        }
    }

    QString getPath(const WBackendNetQuery & query) const
    {
        return query.url.mid(_server.length());
    }

    QString getPath(const QString & url, const QString & type) const
    {
        QString name = getName(url, type);

        if (name.isEmpty())
        {
            return QString();
        }
        else return type + '/' + name;
    }

    QString getName(const QString & url, const QString & type) const
    {
        QString prefix = "http://" + _id + ".gg/" + type + '/';

        if (url.startsWith(prefix))
        {
            return url.mid(prefix.length()).section('#', 0, 0);
        }
        else return QString();
    }

public: // Variables
    QStringList calls;

private:
    QString _id;
    QString _server;
};

//-------------------------------------------------------------------------------------------------
// TestLoader
//-------------------------------------------------------------------------------------------------

// NOTE: The 'test' backend, the 'search' one and the 'late' one that takes time to load.
class TestLoader : public WBackendLoader
{
public:
    TestLoader(const QString & server = QString())
    {
        _server = server;
    }

    /* virtual */ ~TestLoader()
    {
        // NOTE: The cache is shared between the loaders, so we wait for the backends in use.
        for (int i = 0; i < 1000 && findChild<WBackendNet *>(); i++)
        {
            clearCache();

            QCoreApplication::sendPostedEvents(NULL, QEvent::DeferredDelete);

            QTest::qWait(1);
        }
    }

public: // Interface
    TestBackend * get(const QString & id)
    {
        WBackendNet * backend = create(id);

        backend->tryDelete();

        return static_cast<TestBackend *> (backend);
    }

public: // WBackendLoader reimplementation
    /* virtual */ bool checkId(const QString & id) const
    {
        return (id == "test" || id == "search" || id == "late");
    }

    /* virtual */ QString searchId() const
    {
        return "search";
    }

    /* virtual */ QString coverFromId(const QString & id) const
    {
        if (id == "test")
        {
            return "cover";
        }
        else return QString();
    }

    /* virtual */ QString hubFromId(const QString & id) const
    {
        if (id == "test")
        {
            return "hub";
        }
        else return QString();
    }

protected: // WBackendLoader reimplementation
    /* virtual */ WBackendNet * createBackend(const QString & id) const
    {
        TestBackend * backend = new TestBackend(id, _server);

        if (id == "late")
        {
            backend->setLoaded(false);

            QTimer::singleShot(0, backend, [backend]() { backend->setLoaded(true); });
        }

        return backend;
    }

    /* virtual */ QString getId(const QString & url) const
    {
        QString id = url.section('.', 0, 0);

        if (url.startsWith(id + ".gg") && checkId(id))
        {
            return id;
        }
        else return QString();
    }

    /* virtual */ QStringList getCoverIds() const
    {
        return QStringList() << "none" << "search" << "test";
    }

private: // Variables
    QString _server;
};

#endif // TESTBACKEND_H
