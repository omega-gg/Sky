//=================================================================================================
/*
    Copyright (C) 2015-2026 Sky kit authors. <http://omega.gg/Sky>

    Author: Benjamin Arnaud. <http://bunjee.me> <bunjee@omega.gg>

    This file is part of SkTorrent.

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

#include "WTorrentEngine.h"

#ifndef SK_NO_TORRENTENGINE

// C++ includes
#include <fstream>

// Qt includes
#include <QCoreApplication>
#ifdef QT_NEW
#include <QDataStream>
#endif

// libtorrent includes
#include <libtorrent/torrent_info.hpp>
#include <libtorrent/alert_types.hpp>
#include <libtorrent/create_torrent.hpp>
#include <libtorrent/magnet_uri.hpp>
#include <libtorrent/extensions/ut_pex.hpp>
#ifdef LIBTORRENT_ABI_2
#include <libtorrent/read_resume_data.hpp>
#include <libtorrent/write_resume_data.hpp>
#endif

#ifdef LIBTORRENT_ABI_1
// Boost includes
#include <boost/bind.hpp>
#endif

// Sk includes
#include <WControllerApplication>
#include <WControllerFile>
#include <WControllerNetwork>

// Metatypes
Q_DECLARE_METATYPE(torrent_handle)

//-------------------------------------------------------------------------------------------------
// Defines

#if LIBTORRENT_VERSION_NUM > 10100
#define LIBTORRENT_LATEST
#endif

#define W_ID(handle) (uintptr_t) handle.native_handle().get()

//-------------------------------------------------------------------------------------------------
// Static variables

static const int TORRENTENGINE_BLOCK = 16 * 1024; // 16 bytes

static const int TORRENTENGINE_PRIORITY_COUNT    = 3;
static const int TORRENTENGINE_PRIORITY_INTERVAL = 1;

static const int TORRENTENGINE_INTERVAL        = 1000;
static const int TORRENTENGINE_INTERVAL_REMOVE =  100;
static const int TORRENTENGINE_INTERVAL_WRITE  =   10;

static const int TORRENTENGINE_INTERVAL_CLEAR = TORRENTENGINE_INTERVAL
                                                +
                                                TORRENTENGINE_INTERVAL_REMOVE;

//-------------------------------------------------------------------------------------------------
// Private
//-------------------------------------------------------------------------------------------------

WTorrentEnginePrivate::WTorrentEnginePrivate(WTorrentEngine * p) : WPrivate(p) {}

//-------------------------------------------------------------------------------------------------

void WTorrentEnginePrivate::init(const QString & path, qint64    sizeMax,
                                                       bool      loadLater,
                                                       QThread * thread)
{
    Q_Q(WTorrentEngine);

    session = NULL;

    this->path = path + '/';

    this->sizeMax = sizeMax;
    _sizeMax      = sizeMax;

    connections = -1;

    if (thread) q->moveToThread(thread);

    if (loadLater) return;

    QCoreApplication::postEvent(q, new QEvent(static_cast<QEvent::Type>
                                              (WTorrentEnginePrivate::EventCreate)),
                                Qt::HighEventPriority * 100);
}

//-------------------------------------------------------------------------------------------------
// Private functions
//-------------------------------------------------------------------------------------------------

void WTorrentEnginePrivate::load()
{
    QFile file(pathIndex);

    if (file.exists() == false) return;

    if (file.open(QIODevice::ReadOnly) == false)
    {
        qWarning("WTorrentEnginePrivate::load: Failed to open index %s.", pathIndex.C_STR);

        return;
    }

    QDataStream stream(&file);

    int count;

    stream >> count;

    while (count)
    {
        WTorrentSource * source = new WTorrentSource;

        QStringList * urls = &(source->urls);

        int id;

        QByteArray hash;

        qint64 size;

        int length;

        stream >> id >> hash >> size >> length;

        while (length)
        {
            QString url;

            stream >> url;

            urls->append(url);

            length--;
        }

        ids.insertId(id);

        source->id   = id;
        source->hash = sha1_hash(hash.constData());
        source->size = size;

        sources.append(source);

        this->size += size;

        count--;
    }
}

void WTorrentEnginePrivate::save() const
{
    if (timerSave->isActive()) return;

    timerSave->start();
}

//-------------------------------------------------------------------------------------------------

void WTorrentEnginePrivate::createSession()
{
    Q_Q(WTorrentEngine);

    settings_pack pack;

    QString name = sk->name() + "/" + sk->versionSky();

    pack.set_str(settings_pack::user_agent, name.toStdString());

#ifdef LIBTORRENT_ABI_1
    pack.set_int(settings_pack::alert_mask, alert::error_notification   |
                                            alert::storage_notification |
                                            alert::status_notification  |
                                            alert::progress_notification);
#else
    pack.set_int(settings_pack::alert_mask, alert::error_notification          |
                                            alert::storage_notification        |
                                            alert::status_notification         |
                                            alert::block_progress_notification |
                                            alert::piece_progress_notification |
                                            alert::file_progress_notification);
#endif

    pack.set_bool(settings_pack::enable_dht, true);
    pack.set_bool(settings_pack::enable_lsd, true);

    pack.set_bool(settings_pack::enable_upnp,   true);
    pack.set_bool(settings_pack::enable_natpmp, true);

    pack.set_bool(settings_pack::smooth_connects, false);

    // NOTE: We want to connect really fast to stream the content early.
    pack.set_int(settings_pack::connection_speed,      200);
    pack.set_int(settings_pack::torrent_connect_boost, 100);

    // NOTE: libtorrent picks the first pieces at random by default.
    pack.set_int(settings_pack::initial_picker_threshold, 0);

    // NOTE: libtorrent queues the torrents past 3 downloads by default.
    pack.set_int(settings_pack::active_downloads, -1);
    pack.set_int(settings_pack::active_limit,     -1);

    //pack.set_int(settings_pack::max_failcount,      1);
    pack.set_int(settings_pack::min_reconnect_time,   1);
    pack.set_int(settings_pack::peer_connect_timeout, 3);

    pack.set_int(settings_pack::piece_timeout,   10);
    pack.set_int(settings_pack::request_timeout, 10);

    pack.set_int(settings_pack::whole_pieces_threshold, 10);

    pack.set_int(settings_pack::peer_timeout,    10);
    pack.set_int(settings_pack::urlseed_timeout, 10);

    //-----------------------------------------------------------------------------------------
    // FIXME: Workaround to improve writing efficiency.

    //pack.set_int(settings_pack::use_disk_cache_pool, false);

#if LIBTORRENT_VERSION_NUM < 20000
    // NOTE: These are important to avoid issues when redirecting data to a third party, like
    //       avoiding glitchy frames on a video player.
    pack.set_int(settings_pack::cache_size,   0);
    pack.set_int(settings_pack::cache_expiry, 0);
#endif

    //pack.set_int(settings_pack::disk_io_write_mode, settings_pack::disable_os_cache);

    //-----------------------------------------------------------------------------------------

    pack.set_bool(settings_pack::announce_to_all_tiers,    true);
    pack.set_bool(settings_pack::announce_to_all_trackers, true);

    //pack.set_bool(settings_pack::prioritize_partial_pieces, true);

    pack.set_int(settings_pack::stop_tracker_timeout, 1);

#ifdef LIBTORRENT_LATEST
    pack.set_str(settings_pack::dht_bootstrap_nodes, "dht.libtorrent.org:25401,"
                                                     "router.bittorrent.com:6881,"
                                                     "router.utorrent.com:6881,"
                                                     "dht.transmissionbt.com:6881,"
                                                     "dht.aelitis.com:6881");
#endif

    session = new libtorrent::session(pack);

    //-----------------------------------------------------------------------------------------
    // NOTE: This seems to increase magnets loading time. I'm not too sure what I'm doing here
    //       anyway...

    //dht_settings dht;

    //dht.search_branching = 10;

    //dht.max_fail_count = 3;

    ////dht.max_dht_items =  1000;
    ////dht.max_peers     = 10000;

    //d->session->set_dht_settings(dht);

    //-----------------------------------------------------------------------------------------

#ifndef LIBTORRENT_LATEST
    session->add_dht_router(std::make_pair(std::string("dht.libtorrent.org"),    25401));
    session->add_dht_router(std::make_pair(std::string("router.bittorrent.com"),  6881));
    session->add_dht_router(std::make_pair(std::string("router.utorrent.com"),    6881));
    session->add_dht_router(std::make_pair(std::string("dht.transmissionbt.com"), 6881));
    session->add_dht_router(std::make_pair(std::string("dht.aelitis.com"),        6881));
#endif

#ifdef LIBTORRENT_ABI_1
    boost::function<void()> alert(boost::bind(&WTorrentEnginePrivate::events, this));
#else
    std::function<void()> alert(std::bind(&WTorrentEnginePrivate::events, this));
#endif

    session->set_alert_notify(alert);

    session->add_extension(&create_ut_pex_plugin);

    pathIndex   = path + "index";
    pathMagnets = path + "magnets";

    size = 0;

    timerUpdate = new QTimer(q);
    timerSave   = new QTimer(q);

    timerUpdate->setInterval(TORRENTENGINE_INTERVAL);
    timerSave  ->setInterval(TORRENTENGINE_INTERVAL);

    timerSave->setSingleShot(true);

    QObject::connect(timerUpdate, SIGNAL(timeout()), q, SLOT(onUpdate()));
    QObject::connect(timerSave,   SIGNAL(timeout()), q, SLOT(onSave  ()));

    load();
}

void WTorrentEnginePrivate::applyAll()
{
    mutexB.lock();

    _sizeMax = sizeMax;

    bool proxyEmpty = proxyHost.isEmpty();

    if (connections == -1 && proxyEmpty)
    {
        mutexB.unlock();

        return;
    }

    settings_pack pack = session->get_settings();

    if (connections != -1)
    {
        pack.set_int(settings_pack::connection_speed, connections);

        pack.set_int(settings_pack::upload_rate_limit,   upload);
        pack.set_int(settings_pack::download_rate_limit, download);
    }

    if (proxyEmpty == false) setProxy(&pack);

    mutexB.unlock();

    session->apply_settings(pack);
}

void WTorrentEnginePrivate::applyOptions()
{
    settings_pack pack = session->get_settings();

    mutexB.lock();

    pack.set_int(settings_pack::connection_speed, connections);

    pack.set_int(settings_pack::upload_rate_limit,   upload);
    pack.set_int(settings_pack::download_rate_limit, download);

    mutexB.unlock();

    session->apply_settings(pack);
}

void WTorrentEnginePrivate::applyProxy()
{
    settings_pack pack = session->get_settings();

    mutexB.lock();

    setProxy(&pack);

    mutexB.unlock();

    session->apply_settings(pack);
}

void WTorrentEnginePrivate::applySizeMax()
{
    mutexB.lock();

    _sizeMax = sizeMax;

    mutexB.unlock();

    cleanCache();
}

//-------------------------------------------------------------------------------------------------

void WTorrentEnginePrivate::setProxy(settings_pack * pack) const
{
    int type;

    if      (proxyHost.isEmpty()) type = settings_pack::none;
    else if (proxyUser.isEmpty()) type = settings_pack::http;
    else                          type = settings_pack::http_pw;

    pack->set_int(settings_pack::proxy_type, type);

    pack->set_str(settings_pack::proxy_hostname, proxyHost.C_STR);
    pack->set_int(settings_pack::proxy_port,     proxyPort);

    pack->set_str(settings_pack::proxy_username, proxyUser    .C_STR);
    pack->set_str(settings_pack::proxy_password, proxyPassword.C_STR);
}

//-------------------------------------------------------------------------------------------------

torrent_info * WTorrentEnginePrivate::loadInfo(const QByteArray & array) const
{
    const char * data = array.data();

    bdecode_node node;

    error_code error;

    if (bdecode(data, data + array.size(), node, error) == 0)
    {
         return new torrent_info(node);
    }
    else return NULL;
}

bool WTorrentEnginePrivate::loadResume(WTorrentData * data, const QString & fileName) const
{
    QFile file(fileName);

    if (file.open(QIODevice::ReadOnly) == false)
    {
        qWarning("WTorrentEnginePrivate::loadResume: Failed to open file %s.", fileName.C_STR);

        return false;
    }

    QString content = Sk::readAscii(file.readAll());

    int index = WControllerNetwork::indexBencodeAfter(content, "pieces");

    QString finished = WControllerNetwork::extractBencodeString(content, index);

    index = WControllerNetwork::indexBencodeAfter(content, "unfinished");

    QString unfinished = WControllerNetwork::extractBencodeList(content, index);

    int lengthA = finished  .length();
    int lengthB = unfinished.length();

    qDebug("BLOCK COUNT %d %d", lengthA, lengthB);

    if (lengthA == 0 && lengthB == 0) return false;

    QBitArray * pieces = &(data->pieces);

    int count = pieces->count();

    if (count == lengthA)
    {
        QByteArray array = finished.toLatin1();

        const char * bits = array.constData();

        for (int i = 0; i < lengthA; i++)
        {
            if (*bits & 1)
            {
                qDebug("PIECE %d", i);

                pieces->setBit(i);
            }

            bits++;
        }
    }

    if (lengthB == 1) return true;

    QBitArray * blocks = &(data->blocks);

    QStringList list = WControllerNetwork::splitBencodeList(unfinished);

    foreach (const QString & string, list)
    {
        int piece = WControllerNetwork::integerBencodeAfter(string, "piece");

        if (piece >= count) continue;

        int block = piece * data->blockCount;

        QString bitmask = WControllerNetwork::stringBencodeAfter(string, "bitmask");

        QByteArray array = bitmask.toLatin1();

        const char * bits = array.constData();

        for (int i = 0; i < bitmask.length(); i++)
        {
            char character = *bits;

            for (int j = 0; j < 8; j++)
            {
#ifdef LIBTORRENT_ABI_1
                if (character & 1)
#else
                // NOTE libtorrent: The first block is the highest bit.
                if (character & 0x80)
#endif
                {
                    qDebug("BLOCK %d", block);

                    blocks->setBit(block);
                }

#ifdef LIBTORRENT_ABI_1
                character >>= 1;
#else
                character <<= 1;
#endif

                block++;
            }

            bits++;
        }

        //qDebug("ENTRY %d [%s]", block, bitmask.C_STR);
    }

    return true;
}

//-------------------------------------------------------------------------------------------------

WTorrentData * WTorrentEnginePrivate::createTorrent(TorrentInfoPointer info,
                                                    const sha1_hash  & hash,
                                                    const QString    & url, int index)
{
    WTorrentData * data = new WTorrentData;

    data->info = info;

    int count = info->num_pieces();

    int blockCount = info->piece_length() / TORRENTENGINE_BLOCK;

    data->blockCount = blockCount;

    data->pieces = QBitArray(count);
    data->blocks = QBitArray(count * blockCount);

    WTorrentSource * source = getSource(hash);

    QString path;

    add_torrent_params params;

    if (source)
    {
        QString number = QString::number(source->id);

        path = this->path + number;

        QString fileName = path + "/." + number;

        if (loadResume(data, fileName))
        {
            std::ifstream stream(fileName.C_STR, std::ios_base::binary);

            if (stream.is_open())
            {
                stream.unsetf(std::ios_base::skipws);

#ifdef LIBTORRENT_ABI_1
                params.resume_data.assign(std::istream_iterator<char>(stream),
                                          std::istream_iterator<char>());
#else
                std::vector<char> buffer { std::istream_iterator<char>(stream),
                                           std::istream_iterator<char>() };

                // NOTE libtorrent: We must catch exceptions in case the data is corrupted.
                try
                {
                    params = read_resume_data(buffer);
                }
                catch (std::exception & ecception)
                {
                    qWarning("WTorrentEnginePrivate::createTorrent: %s.", ecception.what());

                    params = add_torrent_params();
                }
#endif
            }
            else qWarning("WTorrentEnginePrivate::createTorrent: Failed to open file %s.",
                          fileName.C_STR);
        }

        QStringList * urls = &(source->urls);

        if (urls->contains(url) == false)
        {
            urls->append(url);

            save();
        }
    }
    else
    {
        source = new WTorrentSource;

        int id = ids.generateId();

        source->id   = id;
        source->hash = hash;
        source->size = 0;

        source->urls.append(url);

        sources.append(source);

        path = this->path + QString::number(id);

        save();
    }

    int fileCount = info->num_files();

    data->source = source;

    data->path = path;

    data->fileCount = fileCount;

    data->hash = 0;

#ifdef LIBTORRENT_ABI_1
    data->files = std::vector<int>(fileCount, 0);
#else
    data->files = std::vector<download_priority_t>(fileCount, download_priority_t(0));
#endif

    datas.append(data);

    //---------------------------------------------------------------------------------------------

    params.ti        = info;
    params.save_path = path.toStdString();

#ifdef LIBTORRENT_ABI_1
    params.flags = add_torrent_params::flag_pinned           |
                   add_torrent_params::flag_update_subscribe |
                   add_torrent_params::flag_auto_managed     |
                   add_torrent_params::flag_apply_ip_filter;
#else
    params.flags = torrent_flags::update_subscribe |
                   torrent_flags::auto_managed     |
                   torrent_flags::apply_ip_filter;

    if (index == -1)
    {
        std::fill(data->files.begin(), data->files.end(), download_priority_t(1));
    }
    else if (index < fileCount)
    {
        data->files[index] = download_priority_t(1);
    }

    // NOTE libtorrent: We set the files before adding the torrent because changing them later
    //                  resets the priorities of the pieces.
    params.file_priorities = data->files;

    // NOTE libtorrent: The resume data can have the priorities of another file.
    params.piece_priorities.clear();
#endif

    session->async_add_torrent(params);

    return data;
}

//-------------------------------------------------------------------------------------------------

void WTorrentEnginePrivate::updateTorrent(WTorrentData * data)
{
    QHashIterator<QTimer *, WTorrentData *> i(deleteTorrents);

    while (i.hasNext())
    {
        i.next();

        if (i.value() == data)
        {
            qDebug("TORRENT TIMER REMOVE");

            QTimer * timer = i.key();

            deleteTorrents.remove(timer);

            delete timer;

            qDebug("TORRENT TIMER REMOVED");

            return;
        }
    }
}

void WTorrentEnginePrivate::removeTorrent(WTorrentData * data)
{
    Q_Q(WTorrentEngine);

    QHashIterator<QTimer *, WTorrentData *> i(deleteTorrents);

    while (i.hasNext())
    {
        i.next();

        // NOTE: When the deletion is pending we restart the timer.
        if (i.value() == data)
        {
            i.key()->start();

            return;
        }
    }

    QTimer * timer = new QTimer;

    timer->setInterval(TORRENTENGINE_INTERVAL_REMOVE);

    timer->setSingleShot(true);

    deleteTorrents.insert(timer, data);

    QObject::connect(timer, SIGNAL(timeout()), q, SLOT(onRemove()));

    timer->start();
}

//-------------------------------------------------------------------------------------------------

WTorrentItem * WTorrentEnginePrivate::createItem(TorrentInfo info, WTorrentData * data,
                                                                   WTorrent     * torrent,
                                                                   int            index,
                                                                   WTorrent::Mode mode) const
{
    QString fileName;

    QStringList paths;

    qint64 size;

    int begin;
    int end;

    if (index == -1)
    {
        const file_storage & storage = info->files();

        QString filePath = data->path + '/';

        for (int i = 0; i < data->fileCount; i++)
        {
            QString fileName = extractFileName(storage, i);

            paths.append(filePath + fileName);
        }

        size = info->total_size();

        begin = 0;
        end   = info->num_pieces();
    }
    else if (index < data->fileCount)
    {
        const file_storage & storage = info->files();

        fileName = data->path + '/' + extractFileName(storage, index);

        paths.append(fileName);

        file_index_t file(index);

        size = storage.file_size(file);

        peer_request request = info->map_file(file, 0, 0);

        begin = (int) request.piece;

        int length = (request.start + size - 1) / info->piece_length();

        end = begin + qMax(0, length) + 1;
    }
    else
    {
        size = 0;

        begin = 0;
        end   = 0;
    }

    WTorrentItem * item = new WTorrentItem;

    item->data = data;

    item->torrent = torrent;

    item->index = index;

    item->mode = mode;

    item->fileName = fileName;

    item->paths = paths;

    item->size = size;

    item->begin = begin;
    item->end   = end;

    data->items.append(item);

    //---------------------------------------------------------------------------------------------

    QBitArray * pieces = &(data->pieces);

    int current = begin;

    while (current < end && pieces->at(current))
    {
        current++;
    }

    item->current = current;

    int done = current - begin;

    for (int i = current; i < end; i++)
    {
        if (pieces->at(i)) done++;
    }

    item->done = done;

    if (current == end)
    {
        qDebug("TORRENT ALREADY FINISHED");

        item->finished = true;

        QCoreApplication::postEvent(torrent, new WTorrentEventAdd(paths, size));

        QCoreApplication::postEvent(torrent, new WTorrentEvent(WTorrent::EventFinished));
    }
    else
    {
        qDebug("TORRENT START AT %d", current);

        item->finished = false;

        QCoreApplication::postEvent(torrent, new WTorrentEventAdd(paths, size));

        qint64 buffer = size * done / (end - begin);

        QCoreApplication::postEvent(torrent, new WTorrentEventBuffer(buffer, buffer));
    }

    return item;
}

WTorrentStream * WTorrentEnginePrivate::createStream(TorrentInfo info, WTorrentData * data,
                                                                       WTorrent     * torrent,
                                                                       int            index,
                                                                       WTorrent::Mode mode) const
{
    QString fileName;

    QStringList paths;

    qint64 size;

    int begin;
    int end;

    int sizePiece;

    qint64 start;

    if (index == -1) index = 0;

    if (index < data->fileCount)
    {
        const file_storage & storage = info->files();

        fileName = data->path + '/' + extractFileName(storage, index);

        paths.append(fileName);

        file_index_t file(index);

        size = storage.file_size(file);

        peer_request request = info->map_file(file, 0, 0);

        begin = (int) request.piece;

        sizePiece = info->piece_length();

        start = request.start;

        int length = (start + size - 1) / sizePiece;

        end = begin + qMax(0, length) + 1;
    }
    else
    {
        size = 0;

        begin = 0;
        end   = 0;

        sizePiece = 0;

        start = 0;
    }

    int count = end - begin;

    WTorrentStream * stream = new WTorrentStream;

    stream->data = data;

    stream->torrent = torrent;

    stream->index = index;

    stream->mode = mode;

    stream->fileName = fileName;

    stream->paths = paths;

    stream->size = size;

    stream->begin = begin;
    stream->end   = end;

    //---------------------------------------------------------------------------------------------

    stream->sizePiece = sizePiece;

    stream->count = count;

    stream->start = start;

    stream->position = 0;

    data->items.append(stream);

    //---------------------------------------------------------------------------------------------

    QBitArray * pieces = &(data->pieces);

    int current = begin;

    while (current < end && pieces->at(current))
    {
        current++;
    }

    stream->piece   = current - begin;
    stream->current = current;

    if (current == end)
    {
        qDebug("TORRENT ALREADY FINISHED");

        stream->finished = true;

        stream->block = 0;

        stream->bufferPieces = size;
        stream->bufferBlocks = size;

        QCoreApplication::postEvent(torrent, new WTorrentEventAdd(paths, size));

        QCoreApplication::postEvent(torrent, new WTorrentEventBuffer(size, size));

        QCoreApplication::postEvent(torrent, new WTorrentEvent(WTorrent::EventFinished));
    }
    else
    {
        stream->finished = false;

        QBitArray * blocks = &(data->blocks);

        int block      = 0;
        int blockCount = data->blockCount;

        int blockCurrent = current * blockCount;

        while (block < blockCount && blocks->at(blockCurrent))
        {
            block       ++;
            blockCurrent++;
        }

        stream->block = block;

        qDebug("TORRENT START AT %d %d", stream->piece, block);

        qint64 bufferPieces = (qint64) stream->piece * (qint64) stream->sizePiece - stream->start;

        qint64 bufferBlocks = bufferPieces + (qint64) block * (qint64) TORRENTENGINE_BLOCK;

        if (bufferPieces > 0)
        {
             stream->bufferPieces = bufferPieces;
        }
        else stream->bufferPieces = 0;

        if (bufferBlocks > 0)
        {
             stream->bufferBlocks = bufferBlocks;

             QCoreApplication::postEvent(torrent, new WTorrentEventAdd(paths, size));

             QCoreApplication::postEvent(torrent, new WTorrentEventBuffer(stream->bufferPieces,
                                                                          bufferBlocks));
        }
        else
        {
            stream->bufferBlocks = 0;

            QCoreApplication::postEvent(torrent, new WTorrentEventAdd(paths, size));
        }
    }

    return stream;
}

//-------------------------------------------------------------------------------------------------

void WTorrentEnginePrivate::addItem(const torrent_handle & handle, WTorrentItem * item) const
{
    if (item->finished) return;

    if (item->mode == WTorrent::Sequential)
    {
#ifdef LIBTORRENT_ABI_1
        handle.set_sequential_download(true);
#else
        handle.set_flags(torrent_flags::sequential_download);
#endif
    }
}

void WTorrentEnginePrivate::addStream(const torrent_handle & handle, WTorrentStream * stream)
{
    if (stream->finished) return;

    //---------------------------------------------------------------------------------------------
    // Deadline

    updatePriority(handle, &(stream->data->pieces), stream->begin, stream->end);

    //---------------------------------------------------------------------------------------------
    // Position

    qint64 position = stream->position;

    if (position)
    {
        prioritize(handle, stream, position);
    }
}


//-------------------------------------------------------------------------------------------------

bool WTorrentEnginePrivate::removeSource(WTorrentSource * source)
{
    qDebug("TORRENT REMOVE SOURCE");

    int id = source->id;

    QHashIterator<uintptr_t, WTorrentData *> i(torrents);

    while (i.hasNext())
    {
        i.next();

        WTorrentData * data = i.value();

        if (data->source->id == id) return false;
    }

    Q_Q(WTorrentEngine);

    qDebug("TORRENT REMOVING SOURCE %d", id);

    sources.removeOne(source);

    size -= source->size;

    deleteIds  .append(id);
    deletePaths.append(path + QString::number(id));

    delete source;

    QTimer::singleShot(TORRENTENGINE_INTERVAL, q, SLOT(onFolderDelete()));

    return true;
}

//-------------------------------------------------------------------------------------------------

void WTorrentEnginePrivate::prioritize(const torrent_handle & handle,
                                       WTorrentStream       * stream, qint64 position) const
{
    // NOTE: The file can start inside its first piece.
    position += stream->start;

    int begin = stream->begin;
    int end   = stream->end;

    int current = begin + position / (qint64) stream->sizePiece;

    if (current >= end)
    {
        current = end - 1;
    }

    //---------------------------------------------------------------------------------------------
    // Pieces

    WTorrentData * data = stream->data;

    QBitArray * pieces = &(data->pieces);

    if (stream->current != current)
    {
        while (current < end && pieces->at(current))
        {
            current++;
        }

        stream->piece   = current - begin;
        stream->current = current;
    }

    //---------------------------------------------------------------------------------------------
    // Blocks

    qint64 size = stream->size;

    if (current == end)
    {
        stream->block = 0;

        stream->bufferPieces = size;
        stream->bufferBlocks = size;
    }
    else
    {
        int block;

        qint64 sizePiece = (qint64) stream->piece * (qint64) stream->sizePiece;

        if (position > sizePiece)
        {
             block = (position - sizePiece) / (qint64) TORRENTENGINE_BLOCK;
        }
        else block = 0;

        QBitArray * blocks = &(data->blocks);

        int blockCount = data->blockCount;

        int blockCurrent = current * blockCount + block;

        while (block < blockCount && blocks->at(blockCurrent))
        {
            block       ++;
            blockCurrent++;
        }

        stream->block = block;

        qint64 bufferPieces = sizePiece - stream->start;

        qint64 bufferBlocks = bufferPieces + (qint64) block * (qint64) TORRENTENGINE_BLOCK;

        if (bufferPieces < size)
        {
            if (bufferPieces > 0)
            {
                 stream->bufferPieces = bufferPieces;
            }
            else stream->bufferPieces = 0;
        }
        else stream->bufferPieces = size;

        if (bufferBlocks < size)
        {
            if (bufferBlocks > 0)
            {
                 stream->bufferBlocks = bufferBlocks;
            }
            else stream->bufferBlocks = 0;
        }
        else stream->bufferBlocks = size;
    }

    //---------------------------------------------------------------------------------------------
    // Seek

    QCoreApplication::postEvent(stream->torrent, new WTorrentEventSeek(stream->bufferPieces,
                                                                       stream->bufferBlocks));

    //---------------------------------------------------------------------------------------------
    // Deadline
    //---------------------------------------------------------------------------------------------
    // FIXME: Workaround to clear piece deadlines.

    bool clear = true;

    foreach (WTorrentItem * item, data->items)
    {
        if (stream != item && item->mode == WTorrent::Stream)
        {
            clear = false;
        }
    }

    if (clear) handle.clear_piece_deadlines();

    //---------------------------------------------------------------------------------------------

    updatePriority(handle, pieces, current, end);
}

void WTorrentEnginePrivate::updatePriority(const torrent_handle & handle,
                                           QBitArray * pieces, int current, int end) const
{
    int priority = TORRENTENGINE_PRIORITY_COUNT;
    int deadline = TORRENTENGINE_PRIORITY_INTERVAL;

    while (priority && current < end)
    {
        if (pieces->at(current) == false)
        {
            handle.set_piece_deadline(piece_index_t(current), deadline);

            // NOTE libtorrent: Pieces with the same priority are downloaded in any order, so we go
            //                  from 7 (the highest) to 5.
            handle.piece_priority(piece_index_t(current), download_priority_t(priority + 4));

            deadline += TORRENTENGINE_PRIORITY_INTERVAL;

            priority--;
        }

        current++;
    }
}

//-------------------------------------------------------------------------------------------------

void WTorrentEnginePrivate::applyBlock(const torrent_handle & handle,
                                       WTorrentStream * stream, int block)
{
    WTorrentData * data = stream->data;

    QBitArray * blocks = &(data->blocks);

    int blockCount = data->blockCount;

    // FIXME libtorrent: Sometimes we receive a block event on a completed piece. This might be
    //                   related to a corrupted resume data.
    if (block == blockCount)
    {
        qDebug("PIECE ALREADY LOADED %d", stream->piece);

        applyPiece(handle, stream, stream->piece);

        return;
    }

    int blockCurrent = stream->current * blockCount + block;

    block       ++;
    blockCurrent++;

    while (block < blockCount && blocks->at(blockCurrent))
    {
        block       ++;
        blockCurrent++;
    }

    qDebug("BLOCK COMPLETE %d %d", stream->piece, block);

    if (block < blockCount)
    {
        stream->block = block;

        applyBuffer(stream);
    }
}

void WTorrentEnginePrivate::applyPiece(const torrent_handle & handle,
                                       WTorrentStream       * stream, int current)
{
    qDebug("APPLY PIECE %d", current);

    WTorrentData * data = stream->data;

    //---------------------------------------------------------------------------------------------
    // Pieces

    QBitArray * pieces = &(data->pieces);

    int begin = stream->begin;
    int end   = stream->end;

    if (current == end)
    {
        end--;

        for (int i = begin; i < end; i++)
        {
            if (pieces->at(i) == false) return;
        }

        qDebug("TORRENT STREAM FINISHED A");

        applyFinish(stream);

        return;
    }

    if (stream->current != current)
    {
        qDebug("TORRENT UPDATE PRIORITY ANYWAY %d %d %d", stream->current, current, end);

        // NOTE: We have the wrong piece but we update priorities anyway.
        updatePriority(handle, pieces, stream->current, end);

        return;
    }

    current++;

    while (current < end && pieces->at(current))
    {
        current++;
    }

    stream->piece   = current - begin;
    stream->current = current;

    if (current == end)
    {
        qDebug("FILE AT END");

        qint64 size = stream->size;

        stream->bufferPieces = size;
        stream->bufferBlocks = size;

        QCoreApplication::postEvent(stream->torrent, new WTorrentEventBuffer(size, size));

        end--;

        for (int i = begin; i < end; i++)
        {
            if (pieces->at(i) == false) return;
        }

        qDebug("TORRENT STREAM FINISHED B");

        applyFinish(stream);

        return;
    }

    //---------------------------------------------------------------------------------------------
    // Blocks

    QBitArray * blocks = &(data->blocks);

    int block      = 0;
    int blockCount = data->blockCount;

    int blockCurrent = current * blockCount;

    while (block < blockCount && blocks->at(blockCurrent))
    {
        block       ++;
        blockCurrent++;
    }

    stream->block = block;

    //---------------------------------------------------------------------------------------------
    // Buffer

    applyBuffer(stream);

    //---------------------------------------------------------------------------------------------
    // Deadline

    updatePriority(handle, pieces, current, end);
}

//-------------------------------------------------------------------------------------------------

bool WTorrentEnginePrivate::isWritten(const torrent_handle & handle, int piece) const
{
    std::vector<partial_piece_info> queue;

    handle.get_download_queue(queue);

    foreach (const partial_piece_info & info, queue)
    {
        if (info.piece_index == piece_index_t(piece)) return false;
    }

    return true;
}

//-------------------------------------------------------------------------------------------------

void WTorrentEnginePrivate::applyBuffer(WTorrentStream * stream) const
{
    qint64 size = stream->size;

    qint64 bufferPieces = (qint64) stream->piece * (qint64) stream->sizePiece - stream->start;

    qint64 bufferBlocks = bufferPieces + (qint64) stream->block * (qint64) TORRENTENGINE_BLOCK;

    if (bufferPieces > size)
    {
        bufferPieces = size;
        bufferBlocks = size;
    }
    else if (bufferBlocks > size)
    {
        bufferBlocks = size;
    }

    if (stream->bufferPieces < bufferPieces)
    {
        stream->bufferPieces = bufferPieces;
        stream->bufferBlocks = bufferBlocks;

        QCoreApplication::postEvent(stream->torrent, new WTorrentEventBuffer(bufferPieces,
                                                                             bufferBlocks));
    }
    else if (stream->bufferBlocks < bufferBlocks)
    {
        stream->bufferBlocks = bufferBlocks;

        QCoreApplication::postEvent(stream->torrent, new WTorrentEventBuffer(stream->bufferPieces,
                                                                             bufferBlocks));
    }
}

void WTorrentEnginePrivate::applyFinish(WTorrentItem * item) const
{
    item->finished = true;

    QCoreApplication::postEvent(item->torrent, new WTorrentEvent(WTorrent::EventFinished));
}

//-------------------------------------------------------------------------------------------------

QByteArray WTorrentEnginePrivate::extractMagnet(const torrent_handle & handle) const
{
    create_torrent torrent(*(handle.torrent_file()));

    std::vector<char> vector;

    bencode(back_inserter(vector), torrent.generate());

    return QByteArray(vector.data(), (int) vector.size());
}

void WTorrentEnginePrivate::applyMagnet(WMagnetData * data, const torrent_handle & handle) const
{
    QByteArray bytes = extractMagnet(handle);

    foreach (WMagnet * magnet, data->magnets)
    {
        QCoreApplication::postEvent(magnet, new WTorrentEventMagnet(bytes));
    }
}

//-------------------------------------------------------------------------------------------------

void WTorrentEnginePrivate::updateMagnet(WMagnetData * data)
{
    QHashIterator<QTimer *, WMagnetData *> i(deleteMagnets);

    while (i.hasNext())
    {
        i.next();

        if (i.value() == data)
        {
            qDebug("MAGNET TIMER REMOVE");

            QTimer * timer = i.key();

            deleteMagnets.remove(timer);

            delete timer;

            qDebug("MAGNET TIMER REMOVED");

            return;
        }
    }
}

void WTorrentEnginePrivate::removeMagnet(WMagnetData * data)
{
    Q_Q(WTorrentEngine);

    QHashIterator<QTimer *, WMagnetData *> i(deleteMagnets);

    while (i.hasNext())
    {
        i.next();

        // NOTE: When the deletion is pending we restart the timer.
        if (i.value() == data)
        {
            i.key()->start();

            return;
        }
    }

    QTimer * timer = new QTimer;

    timer->setInterval(TORRENTENGINE_INTERVAL_REMOVE);

    timer->setSingleShot(true);

    deleteMagnets.insert(timer, data);

    QObject::connect(timer, SIGNAL(timeout()), q, SLOT(onRemoveMagnet()));

    timer->start();
}

//-------------------------------------------------------------------------------------------------

WTorrentData * WTorrentEnginePrivate::getData(const QString & url) const
{
    foreach (WTorrentData * data, datas)
    {
        if (data == NULL) continue;

        foreach (const QString & source, data->source->urls)
        {
            if (source == url)
            {
                return data;
            }
        }
    }

    QHashIterator<uintptr_t, WTorrentData *> i(torrents);

    while (i.hasNext())
    {
        i.next();

        WTorrentData * data = i.value();

        foreach (const QString & source, data->source->urls)
        {
            if (source == url)
            {
                return data;
            }
        }
    }

    return NULL;
}

WTorrentData * WTorrentEnginePrivate::getData(const sha1_hash & hash) const
{
    foreach (WTorrentData * data, datas)
    {
        if (data && data->source->hash == hash)
        {
            return data;
        }
    }

    QHashIterator<uintptr_t, WTorrentData *> i(torrents);

    while (i.hasNext())
    {
        i.next();

        WTorrentData * data = i.value();

        if (data->source->hash == hash)
        {
            return data;
        }
    }

    return NULL;
}

//-------------------------------------------------------------------------------------------------

WMagnetData * WTorrentEnginePrivate::getMagnetData(const QString & url) const
{
    foreach (WMagnetData * data, datasMagnets)
    {
        if (data->url == url)
        {
            return data;
        }
    }

    QHashIterator<uintptr_t, WMagnetData *> i(magnets);

    while (i.hasNext())
    {
        i.next();

        WMagnetData * data = i.value();

        if (data->url == url)
        {
            return data;
        }
    }

    return NULL;
}

WMagnetData * WTorrentEnginePrivate::getMagnetData(WMagnet * magnet) const
{
    foreach (WMagnetData * data, datasMagnets)
    {
        if (data->magnets.contains(magnet))
        {
            return data;
        }
    }

    QHashIterator<uintptr_t, WMagnetData *> i(magnets);

    while (i.hasNext())
    {
        i.next();

        WMagnetData * data = i.value();

        if (data->magnets.contains(magnet))
        {
            return data;
        }
    }

    return NULL;
}

//-------------------------------------------------------------------------------------------------

WTorrentSource * WTorrentEnginePrivate::getSource(const sha1_hash & hash) const
{
    foreach (WTorrentSource * source, sources)
    {
        if (source->hash == hash)
        {
            qDebug("TORRENT CACHED");

            return source;
        }
    }

    return NULL;
}

//-------------------------------------------------------------------------------------------------

WTorrentItem * WTorrentEnginePrivate::getItem(WTorrent * torrent) const
{
    foreach (WTorrentData * data, datas)
    {
        if (data == NULL) continue;

        foreach (WTorrentItem * item, data->items)
        {
            if (item->torrent == torrent)
            {
                return item;
            }
        }
    }

    QHashIterator<uintptr_t, WTorrentData *> i(torrents);

    while (i.hasNext())
    {
        i.next();

        WTorrentData * data = i.value();

        foreach (WTorrentItem * item, data->items)
        {
            if (item->torrent == torrent)
            {
                return item;
            }
        }
    }

    return NULL;
}

WTorrentStream * WTorrentEnginePrivate::getStream(WTorrent * torrent) const
{
    WTorrentItem * item = getItem(torrent);

    if (item && item->mode == WTorrent::Stream)
    {
         return static_cast<WTorrentStream *> (item);
    }
    else return NULL;
}

//-------------------------------------------------------------------------------------------------
// Files

void WTorrentEnginePrivate::selectFile(WTorrentItem * item) const
{
    if (item->finished) return;

    WTorrentData * data = item->data;

#ifdef LIBTORRENT_ABI_1
    std::vector<int> & files = data->files;
#else
    std::vector<download_priority_t> & files = data->files;
#endif

    int index = item->index;

    if (index == -1)
    {
        std::fill(files.begin(), files.end(), download_priority_t(1));
    }
    else files[item->index] = download_priority_t(1);

    // FIXME libtorrent: Sometimes we have to pause and resume torrents.
    if (data->items.count() == 1)
    {
        qDebug("TORRENT RESUME");

        torrent_handle * handle = &(data->handle);

        handle->prioritize_files(files);

        handle->pause ();
        handle->resume();
    }
    else data->handle.prioritize_files(files);
}

void WTorrentEnginePrivate::unselectFile(WTorrentItem * item) const
{
    if (item->finished) return;

    WTorrentData * data = item->data;

    int index = item->index;

    if (index == -1)
    {
#ifdef LIBTORRENT_ABI_1
        std::vector<int> & files = data->files;
#else
        std::vector<download_priority_t> & files = data->files;
#endif

        std::fill(files.begin(), files.end(), download_priority_t(0));

        updateFiles(data);
    }
    else
    {
        foreach (WTorrentItem * item, data->items)
        {
            if (item->index == index) return;
        }

#ifdef LIBTORRENT_ABI_1
        std::vector<int> & files = data->files;
#else
        std::vector<download_priority_t> & files = data->files;
#endif

        files[index] = download_priority_t(0);

        data->handle.prioritize_files(files);
    }
}

//-------------------------------------------------------------------------------------------------

void WTorrentEnginePrivate::updateFiles(WTorrentData * data) const
{
    qDebug("TORRENT UPDATE FILES");

#ifdef LIBTORRENT_ABI_1
    std::vector<int> & files = data->files;
#else
    std::vector<download_priority_t> & files = data->files;
#endif

    foreach (WTorrentItem * item, data->items)
    {
        int index = item->index;

        if (index == -1)
        {
            std::fill(files.begin(), files.end(), download_priority_t(1));

            data->handle.prioritize_files(files);

            return;
        }
        else if (item->finished == false)
        {
            files[index] = download_priority_t(1);
        }
    }

    data->handle.prioritize_files(files);
}

//-------------------------------------------------------------------------------------------------

void WTorrentEnginePrivate::renameFiles(WTorrentData * data, const torrent_handle & handle) const
{
    foreach (WTorrentItem * item, data->items)
    {
        renameFile(handle, item);
    }
}

void WTorrentEnginePrivate::renameFile(const torrent_handle & handle, WTorrentItem * item) const
{
    QString fileName = item->fileName;

    if (fileName.isEmpty())
    {
        const QStringList & paths = item->paths;

        for (int i = 0; i < paths.count(); i++)
        {
            qDebug("TORRENT RENAME ALL %d %s", i, paths.at(i).C_STR);

            handle.rename_file(file_index_t(i), paths.at(i).toStdString());
        }
    }
    else
    {
        qDebug("TORRENT RENAME FILE %d %s", item->index, fileName.C_STR);

        handle.rename_file(file_index_t(item->index), fileName.toStdString());
    }
}

//-------------------------------------------------------------------------------------------------

QString WTorrentEnginePrivate::extractFileName(const file_storage & storage, int index) const
{
    QString fileName = QString::fromStdString(storage.file_path(file_index_t(index)));

    QString extension = WControllerNetwork::extractUrlExtension(fileName);

    if (extension.isEmpty())
    {
         return QString::number(index + 1);
    }
    else return QString::number(index + 1) + "." + extension;
}

//-------------------------------------------------------------------------------------------------
// Cache

void WTorrentEnginePrivate::updateCache(WTorrentData * data)
{
    WTorrentSource * source = data->source;

    qint64 sourceSize = source->size;

    qint64 size = data->handle.status(torrent_handle::query_accurate_download_counters).total_done;

    if (sourceSize == size) return;

    this->size -= sourceSize;

    if (size < _sizeMax)
    {
        qDebug("TORRENT RECACHING SOURCE");

        source->size = size;

        this->size += size;

        sources.removeOne(source);
        sources.   append(source);

        int index = 0;

        while (index < sources.count() && this->size >= _sizeMax)
        {
            if (removeSource(sources.at(index)) == false)
            {
                index++;
            }
        }
    }
    else
    {
        Q_Q(WTorrentEngine);

        qWarning("WTorrentEnginePrivate::updateCache: File is too large for cache %s.",
                 source->urls.first().C_STR);

        sources.removeOne(source);

        deleteIds  .append(source->id);
        deletePaths.append(data->path);

        delete source;

        QTimer::singleShot(TORRENTENGINE_INTERVAL, q, SLOT(onFolderDelete()));
    }

    save();
}

//-------------------------------------------------------------------------------------------------

void WTorrentEnginePrivate::cleanCache()
{
    bool update = false;

    int index = 0;

    while (index < sources.count() && size >= _sizeMax)
    {
        if (removeSource(sources.at(index)))
        {
            update = true;
        }
        else index++;
    }

    if (update) save();
}

//-------------------------------------------------------------------------------------------------
// Private events
//-------------------------------------------------------------------------------------------------

void WTorrentEnginePrivate::events()
{
    std::vector<alert *> alerts;

    session->pop_alerts(&alerts);

    std::vector<alert *>::iterator i = alerts.begin();

    while (i != alerts.end())
    {
        alert * alert = *i;

        int type = alert->type();

        if (type == state_update_alert::alert_type)
        {
            state_update_alert * event = alert_cast<state_update_alert>(alert);

            std::vector<torrent_status> & status = event->status;

            if (status.empty())
            {
                i++;

                continue;
            }

            Q_Q(WTorrentEngine);

            QList<WTorrentProgress> list;

            std::vector<torrent_status>::iterator i = status.begin();

            while (i != status.end())
            {
                const torrent_status & status = *i;

                WTorrentProgress progress;

                progress.hash = W_ID(status.handle);

                progress.progress = status.total_done;

                progress.download = status.download_rate;
                progress.upload   = status.upload_rate;

                progress.seeds = status.num_seeds;
                progress.peers = status.num_peers;

                list.append(progress);

                i++;
            }

            QCoreApplication::postEvent(q, new WTorrentEngineProgress(list));
        }
        else if (type == add_torrent_alert::alert_type)
        {
            add_torrent_alert * event = alert_cast<add_torrent_alert>(alert);

            if (event->error)
            {
                i++;

                continue;
            }

            Q_Q(WTorrentEngine);

            QVariant variant;

            variant.setValue(event->handle);

            QCoreApplication::postEvent(q, new WTorrentEngineEvent(EventAdded, variant));
        }
        else if (type == metadata_received_alert::alert_type)
        {
            Q_Q(WTorrentEngine);

            metadata_received_alert * event = alert_cast<metadata_received_alert>(alert);

            QCoreApplication::postEvent(q, new WTorrentEngineHandle(EventMetaData,
                                                                    W_ID(event->handle)));
        }
        else if (type == block_finished_alert::alert_type)
        {
            Q_Q(WTorrentEngine);

            block_finished_alert * event = alert_cast<block_finished_alert>(alert);

            QCoreApplication::postEvent(q, new WTorrentEngineBlock(W_ID(event->handle),
                                                                   (int) event->piece_index,
                                                                   event->block_index));

        }
        else if (type == piece_finished_alert::alert_type)
        {
            Q_Q(WTorrentEngine);

            piece_finished_alert * event = alert_cast<piece_finished_alert>(alert);

            QCoreApplication::postEvent(q, new WTorrentEngineValue(EventPiece,
                                                                   W_ID(event->handle),
                                                                   (int) event->piece_index));
        }
        else if (type == save_resume_data_alert::alert_type)
        {
            Q_Q(WTorrentEngine);

            save_resume_data_alert * event = alert_cast<save_resume_data_alert>(alert);

            uintptr_t hash = W_ID(event->handle);

            QString fileName;

            mutexA.lock();

            fileName = fileNames.take(hash);

            mutexA.unlock();

            std::ofstream stream(fileName.C_STR, std::ios_base::binary);

            stream.unsetf(std::ios_base::skipws);

#ifdef LIBTORRENT_ABI_1
            bencode(std::ostream_iterator<char>(stream), *(event->resume_data));
#else
            entry data = write_resume_data(event->params);

            bencode(std::ostream_iterator<char>(stream), data);
#endif

            QCoreApplication::postEvent(q, new WTorrentEngineHandle(EventSaved, hash));
        }
        else if (type == save_resume_data_failed_alert::alert_type)
        {
            Q_Q(WTorrentEngine);

            save_resume_data_failed_alert * event
                = alert_cast<save_resume_data_failed_alert>(alert);

            QCoreApplication::postEvent(q, new WTorrentEngineHandle(EventSaved,
                                                                    W_ID(event->handle)));
        }
        else if (type == torrent_error_alert::alert_type)
        {
            Q_Q(WTorrentEngine);

            torrent_error_alert * event = alert_cast<torrent_error_alert>(alert);

            QString message = QString::fromStdString(event->message());

            QCoreApplication::postEvent(q, new WTorrentEngineValue(EventError,
                                                                   W_ID(event->handle), message));
        }

        i++;
    }
}

//-------------------------------------------------------------------------------------------------
// Private slots
//-------------------------------------------------------------------------------------------------

void WTorrentEnginePrivate::onUpdate()
{
    session->post_torrent_updates(torrent_handle::query_accurate_download_counters);
}

void WTorrentEnginePrivate::onWrite()
{
    Q_Q(WTorrentEngine);

    foreach (WTorrentData * data, torrents)
    {
        foreach (int piece, data->writes)
        {
            QCoreApplication::postEvent(q, new WTorrentEngineValue(EventPiece, data->hash, piece));
        }

        data->writes.clear();
    }
}

//-------------------------------------------------------------------------------------------------

void WTorrentEnginePrivate::onRemove()
{
    Q_Q(WTorrentEngine);

    qDebug("TORRENT ON REMOVE");

    QTimer * timer = static_cast<QTimer *> (q->sender());

    WTorrentData * data = deleteTorrents.take(timer);

    timer->deleteLater();

    if (data->items.isEmpty() == false)
    {
        qDebug("TORRENT IS NOT EMPTY");

        return;
    }

    const torrent_handle & handle = data->handle;

    uintptr_t hash = data->hash;

    if (hash)
    {
        qDebug("REMOVE TORRENT");

        // FIXME libtorrent: Sometimes torrents get removed before calling 'remove_torrent'.
        if (torrents.remove(hash) == 0)
        {
            qDebug("TORRENT ALREADY REMOVED");
        }

        if (magnets.contains(hash))
        {
            handle.move_storage(pathMagnets.toStdString());
        }
        else session->remove_torrent(handle);

        updateCache(data);
    }

    delete data;
}

void WTorrentEnginePrivate::onRemoveMagnet()
{
    Q_Q(WTorrentEngine);

    qDebug("MAGNET ON REMOVE");

    QTimer * timer = static_cast<QTimer *> (q->sender());

    WMagnetData * data = deleteMagnets.take(timer);

    timer->deleteLater();

    if (data->magnets.isEmpty() == false)
    {
        qDebug("MAGNET IS NOT EMPTY");

        return;
    }

    uintptr_t hash = data->hash;

    if (hash)
    {
        if (magnets.remove(hash) == 0)
        {
            qDebug("TORRENT ALREADY REMOVED");
        }

        QHashIterator<uintptr_t, WTorrentData *> i(torrents);

        while (i.hasNext())
        {
            i.next();

            if (i.value()->hash == hash)
            {
                WControllerFile::deleteFolder(pathMagnets);

                delete data;

                return;
            }
        }

        qDebug("MAGNET REMOVE HANDLE");

        session->remove_torrent(data->handle);
    }

    WControllerFile::deleteFolder(pathMagnets);

    delete data;

    qDebug("MAGNET REMOVED");
}

void WTorrentEnginePrivate::onRemoveSource()
{
    WTorrentSource * source = deleteSources.takeFirst();

    if (sources.contains(source) == false || deleteIds.contains(source->id)) return;

    if (removeSource(source))
    {
        save();

        if (sources.isEmpty())
        {
            Q_Q(WTorrentEngine);

            QTimer::singleShot(TORRENTENGINE_INTERVAL_CLEAR, q, SLOT(onFolderClear()));
        }
    }
}

//-------------------------------------------------------------------------------------------------

void WTorrentEnginePrivate::onFolderDelete()
{
    if (deleteIds.isEmpty()) return;

    int id = deleteIds.takeFirst();

    ids.removeOne(id);

    QString path = deletePaths.takeFirst();

    WControllerFile::deleteFolder(path);
}

void WTorrentEnginePrivate::onFolderClear()
{
    qDebug("TORRENT CACHE CLEARED");

    if (sources.isEmpty() == false) return;

    timerSave->stop();

    WControllerFile::deleteFolder(path);
}

//-------------------------------------------------------------------------------------------------

void WTorrentEnginePrivate::onSave()
{
    qDebug("TORRENT INDEX SAVED");

    if (QFile::exists(path) == false)
    {
        WControllerFile::createFolder(path);
    }

    QFile file(pathIndex);

    if (file.open(QIODevice::WriteOnly) == false)
    {
        qWarning("WTorrentEnginePrivate::onSave: Failed to open index %s.", pathIndex.C_STR);

        return;
    }

    QDataStream stream(&file);

    stream << (int) sources.count();

    foreach (WTorrentSource * source, sources)
    {
        const sha1_hash & hash = source->hash;

#ifdef LIBTORRENT_ABI_1
        QByteArray array = QByteArray(hash.data(), hash.size);
#else
        QByteArray array = QByteArray(hash.data(), hash.size());
#endif

        const QStringList & urls = source->urls;

        stream << source->id << array << (qint64) source->size << (int) urls.count();

        foreach (const QString & url, urls)
        {
            stream << url;
        }
    }
}

//-------------------------------------------------------------------------------------------------
// Ctor / dtor
//-------------------------------------------------------------------------------------------------

WTorrentEngine::WTorrentEngine(const QString & path, qint64    sizeMax,
                                                     bool      loadLater,
                                                     QThread * thread,
                                                     QObject * parent)
    : QObject(parent), WPrivatable(new WTorrentEnginePrivate(this))
{
    Q_D(WTorrentEngine); d->init(path, sizeMax, loadLater, thread);
}

//-------------------------------------------------------------------------------------------------
// Interface
//-------------------------------------------------------------------------------------------------

/* Q_INVOKABLE */ void WTorrentEngine::load(WTorrent * torrent, QIODevice * device)
{
    // NOTE: We get crashes in QNetworkRequest when doing this on Android.
    //device->moveToThread(thread());

    QCoreApplication::postEvent(this, new WTorrentEngineAdd(torrent, device, torrent->url  (),
                                                                             torrent->index(),
                                                                             torrent->mode ()));
}

/* Q_INVOKABLE */ void WTorrentEngine::seek(WTorrent * torrent, qint64 position)
{
    if (position < 0) return;

    QCoreApplication::postEvent(this, new WTorrentEngineAction(WTorrentEnginePrivate::EventSeek,
                                                               torrent, position));
}

/* Q_INVOKABLE */ void WTorrentEngine::remove(WTorrent * torrent)
{
    QCoreApplication::postEvent(this, new WTorrentEngineItem(WTorrentEnginePrivate::EventRemove,
                                                             torrent));
}

//-------------------------------------------------------------------------------------------------

/* Q_INVOKABLE */ void WTorrentEngine::loadMagnet(WMagnet * magnet)
{
    QCoreApplication::postEvent(this,
                                new WTorrentEngineMagnet(WTorrentEnginePrivate::EventAddMagnet,
                                                         magnet));
}

/* Q_INVOKABLE */ void WTorrentEngine::removeMagnet(WMagnet * magnet)
{
    QCoreApplication::postEvent(this,
                                new WTorrentEngineMagnet(WTorrentEnginePrivate::EventRemoveMagnet,
                                                         magnet));
}

//-------------------------------------------------------------------------------------------------

/* Q_INVOKABLE */ void WTorrentEngine::clearSource(const QString & url)
{
    QCoreApplication::postEvent(this,
                                new WTorrentEngineEvent(WTorrentEnginePrivate::EventClearSource,
                                                        url));
}

/* Q_INVOKABLE */ void WTorrentEngine::clearCache()
{
    QCoreApplication::postEvent(this, new QEvent(static_cast<QEvent::Type>
                                                 (WTorrentEnginePrivate::EventClearCache)));
}

//-------------------------------------------------------------------------------------------------

/* Q_INVOKABLE */ void WTorrentEngine::deleteInstance()
{
    QCoreApplication::postEvent(this, new QEvent(static_cast<QEvent::Type>
                                                 (WTorrentEnginePrivate::EventDelete)),
                                Qt::HighEventPriority * 100);
}

//-------------------------------------------------------------------------------------------------

/* Q_INVOKABLE */ void WTorrentEngine::setOptions(int connections, int upload, int download)
{
    Q_D(WTorrentEngine);

    d->mutexB.lock();

    d->connections = connections;

    d->upload   = upload;
    d->download = download;

    d->mutexB.unlock();

    QCoreApplication::postEvent(this, new QEvent(static_cast<QEvent::Type>
                                                 (WTorrentEnginePrivate::EventOptions)));
}

//-------------------------------------------------------------------------------------------------

/* Q_INVOKABLE */ void WTorrentEngine::setProxy(const QString & host,
                                                int             port, const QString & password)
{
    Q_D(WTorrentEngine);

    int index = host.indexOf('@');

    if (index == -1)
    {
        d->mutexB.lock();

        d->proxyHost = host;
        d->proxyUser = QString();
    }
    else
    {
        d->mutexB.lock();

        d->proxyHost = host.mid(index + 1);
        d->proxyUser = host.mid(0, index);
    }

    d->proxyPort     = port;
    d->proxyPassword = password;

    d->mutexB.unlock();

    QCoreApplication::postEvent(this, new QEvent(static_cast<QEvent::Type>
                                                 (WTorrentEnginePrivate::EventProxy)));
}

/* Q_INVOKABLE */ void WTorrentEngine::clearProxy()
{
    Q_D(WTorrentEngine);

    d->mutexB.lock();

    d->proxyHost = QString();
    d->proxyPort = 0;

    d->proxyUser     = QString();
    d->proxyPassword = QString();

    d->mutexB.unlock();

    QCoreApplication::postEvent(this, new QEvent(static_cast<QEvent::Type>
                                                 (WTorrentEnginePrivate::EventProxy)));
}

//-------------------------------------------------------------------------------------------------
// Events
//-------------------------------------------------------------------------------------------------

/* virtual */ bool WTorrentEngine::event(QEvent * event)
{
    Q_D(WTorrentEngine);

    QEvent::Type type = event->type();

    if (type == static_cast<QEvent::Type> (WTorrentEnginePrivate::EventDelete))
    {
        if (d->session == NULL) return true;

        d->timerUpdate->stop();

        qDebug("TORRENT SESSION BEFORE");

        delete d->session;

        qDebug("TORRENT SESSION AFTER");

        d->session = NULL;

        QHashIterator<QTimer *, WTorrentData *> i(d->deleteTorrents);

        while (i.hasNext())
        {
            i.next();

            delete i.key();
        }

        QHashIterator<QTimer *, WMagnetData *> j(d->deleteMagnets);

        while (j.hasNext())
        {
            j.next();

            delete j.key();
        }

        foreach (WTorrentData * data, d->datas)
        {
            if (data) delete data;
        }

        foreach (WMagnetData * data, d->datasMagnets)
        {
            delete data;
        }

        QHashIterator<uintptr_t, WTorrentData *> k(d->torrents);

        while (k.hasNext())
        {
            k.next();

            delete k.value();
        }

        QHashIterator<uintptr_t, WMagnetData *> l(d->magnets);

        while (l.hasNext())
        {
            l.next();

            delete l.value();
        }

        if (d->timerSave->isActive())
        {
            d->onSave();
        }

        foreach (WTorrentSource * source, d->sources)
        {
            delete source;
        }

        return true;
    }

    if (type == static_cast<QEvent::Type> (WTorrentEnginePrivate::EventCreate))
    {
        if (d->session)
        {
            qWarning("WTorrentEngine::event: Session already exists.");

            return true;
        }

        d->createSession();

        return true;
    }

    if (d->session == NULL)
    {
        if (type != static_cast<QEvent::Type> (WTorrentEnginePrivate::EventAdd)
            &&
            type != static_cast<QEvent::Type> (WTorrentEnginePrivate::EventAddMagnet))
        {
            return true;
        }

        d->createSession();

        d->applyAll();
    }

    if (type == static_cast<QEvent::Type> (WTorrentEnginePrivate::EventAdd))
    {
        qDebug("TORRENT ADD");

        WTorrentEngineAdd * eventTorrent = static_cast<WTorrentEngineAdd *> (event);

        WTorrent * torrent = eventTorrent->torrent;

        QIODevice * device = eventTorrent->device;

        QString url   = eventTorrent->url;
        int     index = eventTorrent->index;

        WTorrent::Mode mode = eventTorrent->mode;

        WTorrentData * data = d->getData(url);

        if (mode == WTorrent::Stream)
        {
            if (data == NULL)
            {
                torrent_info * file = d->loadInfo(device->readAll());

                device->deleteLater();

                if (file == NULL)
                {
                    QCoreApplication::postEvent(torrent,
                                                new WTorrentEventValue(WTorrent::EventError,
                                                                       "Failed to load torrent."));

                    return true;
                }

                const sha1_hash & hash = file->info_hash();

                data = d->getData(hash);

                if (data)
                {
                    qDebug("TORRENT HASH EXISTS");

                    data->source->urls.append(url);

                    d->save();
                }
                else
                {
                    TorrentInfoPointer info(file);

                    data = d->createTorrent(info, hash, url, qMax(0, index));

                    d->createStream(info, data, torrent, index, mode);

                    return true;
                }
            }
            else device->deleteLater();

            // NOTE: Maybe the data is pending removal.
            d->updateTorrent(data);

            const torrent_handle & handle = data->handle;

            WTorrentStream * stream = d->createStream(data->info, data, torrent, index, mode);

            if (data->hash)
            {
                d->renameFile(handle, stream);

                d->addStream(handle, stream);

                d->selectFile(stream);
            }
        }
        else
        {
            if (data == NULL)
            {
                torrent_info * file = d->loadInfo(device->readAll());

                device->deleteLater();

                if (file == NULL)
                {
                    QCoreApplication::postEvent(torrent,
                                                new WTorrentEventValue(WTorrent::EventError,
                                                                       "Failed to load torrent."));

                    return true;
                }

                const sha1_hash & hash = file->info_hash();

                data = d->getData(hash);

                if (data)
                {
                    qDebug("TORRENT HASH EXISTS");

                    data->source->urls.append(url);

                    d->save();
                }
                else
                {
                    TorrentInfoPointer info(file);

                    data = d->createTorrent(info, hash, url, index);

                    d->createItem(info, data, torrent, index, mode);

                    return true;
                }
            }
            else device->deleteLater();

            // NOTE: Maybe the data is pending removal.
            d->updateTorrent(data);

            const torrent_handle & handle = data->handle;

            WTorrentItem * item = d->createItem(data->info, data, torrent, index, mode);

            if (data->hash)
            {
                d->renameFile(handle, item);

                d->addItem(handle, item);

                d->selectFile(item);
            }
        }

        return true;
    }
    else if (type == static_cast<QEvent::Type> (WTorrentEnginePrivate::EventAddMagnet))
    {
        qDebug("TORRENT ADD MAGNET");

        WTorrentEngineMagnet * eventTorrent = static_cast<WTorrentEngineMagnet *> (event);

        WMagnet * magnet = eventTorrent->magnet;

        QString url = magnet->url();

        WMagnetData * data = d->getMagnetData(url);

        if (data == NULL)
        {
            qDebug("MAGNET CREATE DATA");

            add_torrent_params params;

            error_code error;

            parse_magnet_uri(url.toStdString(), params, error);

            if (error)
            {
                qDebug("MAGNET ERROR");

                QCoreApplication::postEvent(magnet, new WTorrentEventMagnet(QByteArray()));

                return true;
            }

            params.save_path = d->pathMagnets.toStdString();

#ifdef LIBTORRENT_ABI_1
            params.flags = add_torrent_params::flag_pinned           |
                           add_torrent_params::flag_update_subscribe |
                           add_torrent_params::flag_auto_managed     |
                           add_torrent_params::flag_apply_ip_filter;
#else
            params.flags = torrent_flags::update_subscribe |
                           torrent_flags::auto_managed     |
                           torrent_flags::apply_ip_filter;
#endif

            data = new WMagnetData;

            data->url  = url;
            data->hash = 0;

            data->magnets.append(magnet);

            d->datas       .append(NULL);
            d->datasMagnets.append(data);

            d->session->async_add_torrent(params);
        }
        else if (data->magnets.contains(magnet) == false)
        {
            qDebug("MAGNET ALREADY EXISTS");

            // NOTE: Maybe the data is pending removal.
            d->updateMagnet(data);

            data->magnets.append(magnet);

            if (data->hash)
            {
                const torrent_handle & handle = data->handle;

                if (handle.status().has_metadata)
                {
                    qDebug("METADATA ALREADY DONE");

                    QByteArray bytes = d->extractMagnet(handle);

                    QCoreApplication::postEvent(magnet, new WTorrentEventMagnet(bytes));
                }
            }
        }

        return true;
    }
    else if (type == static_cast<QEvent::Type> (WTorrentEnginePrivate::EventAdded))
    {
        WTorrentEngineEvent * eventTorrent = static_cast<WTorrentEngineEvent *> (event);

        WTorrentData * data = d->datas.takeFirst();

        const torrent_handle & handle = eventTorrent->value.value<torrent_handle>();

        uintptr_t hash = W_ID(handle);

        if (data == NULL)
        {
            qDebug("MAGNET ADDED");

            WMagnetData * data = d->datasMagnets.takeFirst();

            if (d->magnets.contains(hash))
            {
                qDebug("MAGNET HASH ALREADY EXISTS");

                const QList<WMagnet *> & magnets = data->magnets;

                data = d->magnets[hash];

                // NOTE: Maybe the data is pending removal.
                d->updateMagnet(data);

                // NOTE: We append the new magnets to the existing data.
                data->magnets.append(magnets);
            }
            else
            {
                data->handle = handle;
                data->hash   = hash;

                d->magnets.insert(hash, data);

                if (data->magnets.isEmpty())
                {
                    d->removeMagnet(data);

                    return true;
                }
            }

            if (handle.status().has_metadata)
            {
                qDebug("METADATA ALREADY DONE");

                d->applyMagnet(data, handle);
            }

            return true;
        }

        qDebug("TORRENT ADDED");

        if (d->torrents.contains(hash))
        {
            qDebug("TORRENT HASH ALREADY EXISTS");

            const QList<WTorrentItem *> & items = data->items;

            data = d->torrents[hash];

            // NOTE: Maybe the data is pending removal.
            d->updateTorrent(data);

            // NOTE: We append the new items to the existing data.
            data->items.append(items);
        }
        else
        {
            WMagnetData * dataMagnet = d->magnets.value(hash);

            if (dataMagnet)
            {
                qDebug("TORRENT MOVE STORAGE");

                handle.move_storage(data->path.toStdString());
            }

            data->handle = handle;
            data->hash   = hash;

            d->torrents.insert(hash, data);

            if (data->items.isEmpty())
            {
                d->removeTorrent(data);

                return true;
            }

            d->renameFiles(data, handle);

            foreach (WTorrentItem * item, data->items)
            {
                if (item->mode == WTorrent::Stream)
                {
                    WTorrentStream * stream = static_cast<WTorrentStream *> (item);

                    d->addStream(handle, stream);
                }
                else d->addItem(handle, item);
            }
        }

        d->updateFiles(data);

        d->timerUpdate->start();

        return true;
    }
    else if (type == static_cast<QEvent::Type> (WTorrentEnginePrivate::EventMetaData))
    {
        qDebug("TORRENT METADATA");

        WTorrentEngineHandle * eventTorrent = static_cast<WTorrentEngineHandle *> (event);

        WTorrentData * data = d->torrents.value(eventTorrent->hash);

        if (data) d->renameFiles(data, data->handle);

        WMagnetData * dataMagnet = d->magnets.value(eventTorrent->hash);

        if (dataMagnet) d->applyMagnet(dataMagnet, dataMagnet->handle);

        return true;
    }
    else if (type == static_cast<QEvent::Type> (WTorrentEnginePrivate::EventSeek))
    {
        WTorrentEngineAction * eventTorrent = static_cast<WTorrentEngineAction *> (event);

        WTorrentStream * stream = d->getStream(eventTorrent->torrent);

        if (stream == NULL) return true;

        if (stream->finished)
        {
            qint64 size = stream->size;

            QCoreApplication::postEvent(stream->torrent, new WTorrentEventSeek(size, size));
        }
        else
        {
            WTorrentData * data = stream->data;

            if (data->hash)
            {
                d->prioritize(data->handle, stream, eventTorrent->value.toLongLong());
            }
            else stream->position = eventTorrent->value.toLongLong();
        }

        return true;
    }
    else if (type == static_cast<QEvent::Type> (WTorrentEnginePrivate::EventRemove))
    {
        WTorrentEngineItem * eventTorrent = static_cast<WTorrentEngineItem *> (event);

        WTorrent * torrent = eventTorrent->torrent;

        WTorrentItem * item = d->getItem(torrent);

        if (item == NULL)
        {
            QCoreApplication::postEvent(torrent, new WTorrentEvent(WTorrent::EventRemove));

            return true;
        }

        WTorrentData * data = item->data;

        QList<WTorrentItem *> * items = &(data->items);

        items->removeOne(item);

        QCoreApplication::postEvent(torrent, new WTorrentEvent(WTorrent::EventRemove));

        if (items->isEmpty() == false)
        {
            d->unselectFile(item);

            delete item;

            return true;
        }

        delete item;

        uintptr_t hash = data->hash;

        if (hash == 0) return true;

        QString fileName = data->path + "/." + QString::number(data->source->id);

        d->mutexA.lock();

        d->fileNames.insert(hash, fileName);

        d->mutexA.unlock();

        data->handle.save_resume_data();

        return true;
    }
    else if (type == static_cast<QEvent::Type> (WTorrentEnginePrivate::EventRemoveMagnet))
    {
        qDebug("MAGNET REMOVE");

        WTorrentEngineMagnet * eventTorrent = static_cast<WTorrentEngineMagnet *> (event);

        WMagnet * magnet = eventTorrent->magnet;

        WMagnetData * data = d->getMagnetData(magnet);

        if (data == NULL)
        {
            QCoreApplication::postEvent(magnet, new WTorrentEvent(WTorrent::EventRemove));

            return true;
        }

        QList<WMagnet *> * magnets = &(data->magnets);

        magnets->removeOne(magnet);

        QCoreApplication::postEvent(magnet, new WTorrentEvent(WTorrent::EventRemove));

        if (magnets->isEmpty() && data->hash)
        {
            d->removeMagnet(data);
        }

        return true;
    }
    else if (type == static_cast<QEvent::Type> (WTorrentEnginePrivate::EventSaved))
    {
        WTorrentEngineHandle * eventTorrent = static_cast<WTorrentEngineHandle *> (event);

        WTorrentData * data = d->torrents.value(eventTorrent->hash);

        if (data == NULL)
        {
            qDebug("EventSaved: DATA SHOULD NOT BE NULL");
        }

        qDebug("TORRENT SAVED");

        if (data->items.isEmpty())
        {
            d->removeTorrent(data);
        }

        return true;
    }
    else if (type == static_cast<QEvent::Type> (WTorrentEnginePrivate::EventProgress))
    {
        WTorrentEngineProgress * eventProgress = static_cast<WTorrentEngineProgress *> (event);

        const QList<WTorrentProgress> & list = eventProgress->list;

        foreach (const WTorrentProgress & value, list)
        {
            WTorrentData * data = d->torrents.value(value.hash);

            if (data == NULL) continue;

            foreach (WTorrentItem * item, data->items)
            {
                QCoreApplication::postEvent(item->torrent,
                                            new WTorrentEventProgress(value.progress,
                                                                      value.download, value.upload,
                                                                      value.seeds, value.peers));
            }
        }

        return true;
    }
    else if (type == static_cast<QEvent::Type> (WTorrentEnginePrivate::EventBlock))
    {
        WTorrentEngineBlock * eventTorrent = static_cast<WTorrentEngineBlock *> (event);

        WTorrentData * data = d->torrents.value(eventTorrent->hash);

        if (data == NULL) return true;

        const torrent_handle & handle = data->handle;

        int piece = eventTorrent->piece;
        int block = eventTorrent->block;

        data->blocks.setBit(piece * data->blockCount + block);

        foreach (WTorrentItem * item, data->items)
        {
            if (item->mode == WTorrent::Stream)
            {
                WTorrentStream * stream = static_cast<WTorrentStream *> (item);

                if (stream->finished == false
                    &&
                    stream->current == piece && stream->block == block)
                {
                    d->applyBlock(handle, stream, block);
                }
            }
        }

        return true;
    }
    else if (type == static_cast<QEvent::Type> (WTorrentEnginePrivate::EventPiece))
    {
        WTorrentEngineValue * eventTorrent = static_cast<WTorrentEngineValue *> (event);

        WTorrentData * data = d->torrents.value(eventTorrent->hash);

        if (data == NULL) return true;

        const torrent_handle & handle = data->handle;

        QBitArray * pieces = &(data->pieces);

        int piece = eventTorrent->value.toInt();

        // NOTE libtorrent: A piece leaves the download queue once it's written to the disk.
        if (d->isWritten(handle, piece) == false)
        {
            if (data->writes.isEmpty())
            {
                QTimer::singleShot(TORRENTENGINE_INTERVAL_WRITE, this, SLOT(onWrite()));
            }

            data->writes.append(piece);

            return true;
        }

        // NOTE: A piece we already have can come again when the torrent resumes.
        bool added = (pieces->at(piece) == false);

        pieces->setBit(piece);

        int block      = 0;
        int blockCount = data->blockCount;

        int blockCurrent = piece * blockCount;

        while (block < blockCount)
        {
            data->blocks.setBit(blockCurrent);

            block       ++;
            blockCurrent++;
        }

        foreach (WTorrentItem * item, data->items)
        {
            if (item->mode == WTorrent::Stream)
            {
                WTorrentStream * stream = static_cast<WTorrentStream *> (item);

                if (stream->finished == false)
                {
                    d->applyPiece(handle, stream, piece);
                }

                continue;
            }

            if (item->finished) continue;

            int begin = item->begin;
            int end   = item->end;

            if (piece >= begin && piece < end)
            {
                if (added)
                {
                    item->done++;

                    qint64 buffer = item->size * item->done / (end - begin);

                    QCoreApplication::postEvent(item->torrent,
                                                new WTorrentEventBuffer(buffer, buffer));
                }

                int current = item->current;

                if (current != piece) continue;

                current++;

                while (current < end && pieces->at(current))
                {
                    current++;
                }

                item->current = current;

                if (current == end)
                {
                    d->applyFinish(item);
                }
            }
        }

        return true;
    }
    else if (type == static_cast<QEvent::Type> (WTorrentEnginePrivate::EventError))
    {
        WTorrentEngineValue * eventTorrent = static_cast<WTorrentEngineValue *> (event);

        uintptr_t hash = eventTorrent->hash;

        QVariant value = eventTorrent->value;

        WTorrentData * data = d->torrents.value(hash);

        if (data)
        {
            qDebug("TORRENT ERROR");

            foreach (WTorrentItem * item, data->items)
            {
                QCoreApplication::postEvent(item->torrent,
                                            new WTorrentEventValue(WTorrent::EventError, value));
            }
        }

        WMagnetData * dataMagnet = d->magnets.value(eventTorrent->hash);

        if (dataMagnet)
        {
            qDebug("MAGNET ERROR");

            foreach (WMagnet * magnet, dataMagnet->magnets)
            {
                QCoreApplication::postEvent(magnet,
                                            new WTorrentEventValue(WTorrent::EventError, value));
            }
        }

        return true;
    }
    else if (type == static_cast<QEvent::Type> (WTorrentEnginePrivate::EventOptions))
    {
        qDebug("TORRENT OPTIONS");

        d->applyOptions();

        return true;
    }
    else if (type == static_cast<QEvent::Type> (WTorrentEnginePrivate::EventProxy))
    {
        qDebug("TORRENT PROXY");

        d->applyProxy();

        return true;
    }
    else if (type == static_cast<QEvent::Type> (WTorrentEnginePrivate::EventSizeMax))
    {
        qDebug("TORRENT SIZE MAX");

        d->applySizeMax();

        return true;
    }
    else if (type == static_cast<QEvent::Type> (WTorrentEnginePrivate::EventClearSource))
    {
        WTorrentEngineEvent * eventTorrent = static_cast<WTorrentEngineEvent *> (event);

        QString url = eventTorrent->value.toString();

        foreach (WTorrentSource * source, d->sources)
        {
            foreach (const QString & sourceUrl, source->urls)
            {
                if (sourceUrl != url) continue;

                qDebug("TORRENT CLEAR SOURCE");

                d->deleteSources.append(source);

                QTimer::singleShot(TORRENTENGINE_INTERVAL_CLEAR, this, SLOT(onRemoveSource()));
            }
        }

        return true;
    }
    else if (type == static_cast<QEvent::Type> (WTorrentEnginePrivate::EventClearCache))
    {
        qDebug("TORRENT CLEAR CACHE");

        if (d->sources.isEmpty() == false)
        {
            foreach (WTorrentSource * source, d->sources)
            {
                d->deleteSources.append(source);

                QTimer::singleShot(TORRENTENGINE_INTERVAL_CLEAR, this, SLOT(onRemoveSource()));
            }
        }
        else QTimer::singleShot(TORRENTENGINE_INTERVAL_CLEAR, this, SLOT(onFolderClear()));

        return true;
    }
    else return QObject::event(event);
}

//-------------------------------------------------------------------------------------------------
// Properties
//-------------------------------------------------------------------------------------------------

qint64 WTorrentEngine::sizeMax() const
{
    Q_D(const WTorrentEngine); return d->sizeMax;
}

void WTorrentEngine::setSizeMax(qint64 max)
{
    Q_D(WTorrentEngine);

    d->mutexB.lock();

    if (d->sizeMax == max)
    {
        d->mutexB.unlock();

        return;
    }

    d->sizeMax = max;

    d->mutexB.unlock();

    QCoreApplication::postEvent(this, new QEvent(static_cast<QEvent::Type>
                                                 (WTorrentEnginePrivate::EventSizeMax)));
}

#endif // SK_NO_TORRENTENGINE
