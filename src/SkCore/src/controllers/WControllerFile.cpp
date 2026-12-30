//=================================================================================================
/*
    Copyright (C) 2015-2026 Sky kit authors. <http://omega.gg/Sky>

    Author: Benjamin Arnaud. <http://bunjee.me> <bunjee@omega.gg>

    This file is part of SkCore.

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

#include "WControllerFile.h"

#ifndef SK_NO_CONTROLLERFILE

// C++ includes
#include <iostream>

// Qt includes
#include <QCoreApplication>
#include <QDir>
#include <QDirIterator>
#include <qtlockedfile>
#ifndef QT_6
#include <QTextStream>
#endif
#ifdef QT_4
#include <QDesktopServices>
#else
#include <QJsonDocument>
#include <QStandardPaths>
#endif
#if defined(SK_CONSOLE) == false && defined(QT_6)
#include <QQmlEngine>
#include <QQmlContext>
#endif
#if defined(Q_OS_ANDROID) && defined(QT_6)
#include <QJniObject>
#endif

#ifdef Q_OS_ANDROID
// Android includes
#include <android/log.h>
#endif

// Sk includes
#include <WControllerApplication>
#include <WControllerNetwork>
#include <WLocalObject>
#include <WFileWatcher>
#include <WCache>
#include <WThreadActions>
#include <WRegExp>
#include <WZipper>

// Private includes
#include <private/WFileWatcher_p>

// Namespaces
using namespace QtLP_Private;

W_INIT_CONTROLLER(WControllerFile)

//-------------------------------------------------------------------------------------------------
// Static variables

static const int CONTROLLERFILE_LOG_INTERVAL =  1000; // 1 seconds
static const int CONTROLLERFILE_LOG_MAX      = 10000;

static const int CONTROLLERFILE_WATCHER_INTERVAL = 1000; // 1 seconds

static const int CONTROLLERFILE_NAME_MAX = 100;

static const QString CONTROLLERFILE_SKY = "^(sky|skz|zip)$";

static const QString CONTROLLERFILE_SKZ = "^(skz|zip)$";

static const QString CONTROLLERFILE_IMAGE = "^(png|jpg|jpeg|bmp|svg|tga|webp)$";

static const QString CONTROLLERFILE_FILTER
    = "Images (*.png *.jpg *.jpeg *.bmp *.svg *.tga *.webp);;"
      "All files (*)";

//=================================================================================================
// WControllerFileAction
//=================================================================================================

/* virtual */ WAbstractThreadReply * WControllerFileAction::createReply() const
{
    return new WControllerFileReply;
}

//-------------------------------------------------------------------------------------------------

WControllerFileReply * WControllerFileAction::controllerReply()
{
    return qobject_cast<WControllerFileReply *> (reply());
}

//=================================================================================================
// WControllerFileWrite
//=================================================================================================

class WControllerFileWrite : public WControllerFileAction
{
    Q_OBJECT

protected: // WAbstractThreadAction implementation
    /* virtual */ bool run();

public: // Variables
    QStringList fileNames;

    QList<QByteArray> datas;
};

/* virtual */ bool WControllerFileWrite::run()
{
    for (int i = 0; i < fileNames.count(); i++)
    {
        WControllerFile::writeFile(fileNames.at(i), datas.at(i));
    }

    return true;
}

//=================================================================================================
// WControllerFileAppend
//=================================================================================================

class WControllerFileAppend : public WControllerFileAction
{
    Q_OBJECT

protected: // WAbstractThreadAction implementation
    /* virtual */ bool run();

public: // Variables
    QStringList fileNames;

    QList<QByteArray> datas;
};

/* virtual */ bool WControllerFileAppend::run()
{
    for (int i = 0; i < fileNames.count(); i++)
    {
        WControllerFile::appendFile(fileNames.at(i), datas.at(i));
    }

    return true;
}

//=================================================================================================
// WControllerFileRename
//=================================================================================================

class WControllerFileRename : public WControllerFileAction
{
    Q_OBJECT

protected: // WAbstractThreadAction implementation
    /* virtual */ bool run();

public: // Variables
    QStringList oldPaths;
    QStringList newPaths;
};

/* virtual */ bool WControllerFileRename::run()
{
    for (int i = 0; i < oldPaths.count(); i++)
    {
        WControllerFile::renameFile(oldPaths.at(i), newPaths.at(i));
    }

    return true;
}

//=================================================================================================
// WControllerFileCopy
//=================================================================================================

class WControllerFileCopy : public WControllerFileAction
{
    Q_OBJECT

protected: // WAbstractThreadAction implementation
    /* virtual */ bool run();

public: // Variables
    QStringList fileNames;
    QStringList newNames;

    WControllerFile::Permissions permissions;
};

/* virtual */ bool WControllerFileCopy::run()
{
    for (int i = 0; i < fileNames.count(); i++)
    {
        WControllerFile::copyFile(fileNames.at(i), newNames.at(i), permissions);
    }

    return true;
}

//=================================================================================================
// WControllerFileDelete
//=================================================================================================

class WControllerFileDelete : public WControllerFileAction
{
    Q_OBJECT

protected: // WAbstractThreadAction implementation
    /* virtual */ bool run();

public: // Variables
    QStringList paths;
};

/* virtual */ bool WControllerFileDelete::run()
{
    foreach (const QString & path, paths)
    {
        WControllerFile::deleteFile(path);
    }

    return true;
}

//=================================================================================================
// WControllerFileCreateFolders
//=================================================================================================

class WControllerFileCreateFolders : public WControllerFileAction
{
    Q_OBJECT

protected: // WAbstractThreadAction implementation
    /* virtual */ bool run();

public: // Variables
    QStringList paths;
};

/* virtual */ bool WControllerFileCreateFolders::run()
{
    foreach (const QString & path, paths)
    {
        if (WControllerFile::createFolder(path) == false)
        {
            qWarning("WControllerFileCreateFolders::run: Failed to create folder %s.", path.C_STR);
        }
    }

    return true;
}

//=================================================================================================
// WControllerFileDeleteFolders
//=================================================================================================

class WControllerFileDeleteFolders : public WControllerFileAction
{
    Q_OBJECT

protected: // WAbstractThreadAction implementation
    /* virtual */ bool run();

public: // Variables
    QStringList paths;

    bool recursive;
};

/* virtual */ bool WControllerFileDeleteFolders::run()
{
    foreach (const QString & path, paths)
    {
        if (WControllerFile::deleteFolder(path, recursive) == false)
        {
            qWarning("WControllerFileDeleteFolders::run: Failed to delete folder %s.", path.C_STR);
        }
    }

    return true;
}

//=================================================================================================
// WControllerFileDeleteFoldersContent
//=================================================================================================

class WControllerFileDeleteFoldersContent : public WControllerFileAction
{
    Q_OBJECT

protected: // WAbstractThreadAction implementation
    /* virtual */ bool run();

public: // Variables
    QStringList paths;

    bool recursive;
};

/* virtual */ bool WControllerFileDeleteFoldersContent::run()
{
    foreach (const QString & path, paths)
    {
        if (WControllerFile::deleteFolderContent(path, recursive) == false)
        {
            qWarning("WControllerFileDeleteFoldersContent::run: Failed to delete folder content %s"
                     ".", path.C_STR);
        }
    }

    return true;
}

//=================================================================================================
// WControllerFileCreatePaths
//=================================================================================================

class WControllerFileCreatePaths : public WControllerFileAction
{
    Q_OBJECT

protected: // WAbstractThreadAction implementation
    /* virtual */ bool run();

public: // Variables
    QStringList paths;
};

/* virtual */ bool WControllerFileCreatePaths::run()
{
    foreach (const QString & path, paths)
    {
        if (WControllerFile::createPath(path) == false)
        {
            qWarning("WControllerFileCreatePaths::run: Failed to create path %s.", path.C_STR);
        }
    }

    return true;
}

#if defined(SK_CONSOLE) == false && defined(QT_NEW)

//=================================================================================================
// WControllerFileWriteJson and WControllerFileWriteJsonReply
//=================================================================================================

class WControllerFileWriteJson : public WAbstractThreadAction
{
    Q_OBJECT

protected: // WAbstractThreadAction reimplementation
    /* virtual */ WAbstractThreadReply * createReply() const;

protected: // WAbstractThreadAction implementation
    /* virtual */ bool run();

public: // Variables
    int id;

    QString fileName;
    QString text;

    QVariantMap values;
};

class WControllerFileWriteJsonReply : public WAbstractThreadReply
{
    Q_OBJECT

protected: // WAbstractThreadReply reimplementation
    /* virtual */ void onCompleted(bool ok);

signals:
    void complete(int id, bool ok, const QString & text, const QVariantMap & datas);

public: // Variables
    int id;

    QString text;

    QVariantMap datas;
};

/* virtual */ WAbstractThreadReply * WControllerFileWriteJson::createReply() const
{
    return new WControllerFileWriteJsonReply;
}

/* virtual */ bool WControllerFileWriteJson::run()
{
    WControllerFileWriteJsonReply * reply = qobject_cast<WControllerFileWriteJsonReply *>
                                            (this->reply());

    reply->id = id;

    if (values.isEmpty())
    {
        reply->text = text;

        return WControllerFile::writeFile(fileName, text.toUtf8());
    }

    int index = text.lastIndexOf('}');

    if (index < 1)
    {
        qWarning("WControllerFileWriteJson::run: The text is not a JSON object.");

        return false;
    }

    QString string = text.left(index).trimmed();

    QMapIterator<QString, QVariant> i(values);

    while (i.hasNext())
    {
        i.next();

        QByteArray json = QJsonDocument::fromVariant(i.value()).toJson(QJsonDocument::Compact);

        QString data = WZipper::compressBase64(json);

        reply->datas.insert(i.key(), data);

        if (string.endsWith('{') == false) string.append(',');

        string.append("\n    \"" + i.key() + "\": \"" + data + '"');
    }

    string.append("\n}");

    reply->text = string;

    return WControllerFile::writeFile(fileName, string.toUtf8());
}

/* virtual */ void WControllerFileWriteJsonReply::onCompleted(bool ok)
{
    emit complete(id, ok, text, datas);
}

#endif

//=================================================================================================
// WControllerFileReply
//=================================================================================================

/* virtual */ void WControllerFileReply::onCompleted(bool ok)
{
    emit complete(ok);
}

//=================================================================================================
// WControllerFilePrivate
//=================================================================================================

WControllerFilePrivate::WControllerFilePrivate(WControllerFile * p) : WControllerPrivate(p) {}

/* virtual */ WControllerFilePrivate::~WControllerFilePrivate()
{
    W_CLEAR_CONTROLLER(WControllerFile);
}

//-------------------------------------------------------------------------------------------------

void WControllerFilePrivate::init()
{
    threadWrite = NULL;
    threadRead  = NULL;

    verbosity = QtDebugMsg;

    pathLog = "log.txt";

    cache = NULL;

    idJson = 0;

    maxLog = CONTROLLERFILE_LOG_MAX;
}

//-------------------------------------------------------------------------------------------------

void WControllerFilePrivate::createThreadWrite()
{
    if (threadWrite) return;

    Q_Q(WControllerFile);

    threadWrite = new WThreadActions(q);
}

void WControllerFilePrivate::createThreadRead()
{
    if (threadRead) return;

    Q_Q(WControllerFile);

    threadRead = new WThreadActions(q);
}

//-------------------------------------------------------------------------------------------------

void WControllerFilePrivate::registerLocalObject(WLocalObject * object)
{
    objects.append(object);
}

void WControllerFilePrivate::unregisterLocalObject(WLocalObject * object)
{
    objects.removeOne(object);
}

//-------------------------------------------------------------------------------------------------

void WControllerFilePrivate::registerFileWatcher(WFileWatcher * watcher)
{
    watchers.append(watcher);

    if (watchers.count() == 1)
    {
        Q_Q(WControllerFile);

        QObject::connect(&timerWatcher, SIGNAL(timeout()), q, SLOT(onCheckWatchers()));

        if (timerWatcher.interval())
        {
             timerWatcher.start();
        }
        else timerWatcher.start(CONTROLLERFILE_WATCHER_INTERVAL);
    }
}

void WControllerFilePrivate::unregisterFileWatcher(WFileWatcher * watcher)
{
    watchers.removeOne(watcher);

    if (watchers.isEmpty())
    {
        Q_Q(WControllerFile);

        QObject::disconnect(&timerWatcher, 0, q, 0);

        timerWatcher.stop();
    }
}

//-------------------------------------------------------------------------------------------------

void WControllerFilePrivate::clearMessageHandler()
{
    // NOTE: We rely on 'isSingleShot' to detect if the handler is initialized.
    if (timerLog.isSingleShot())
    {
#ifdef QT_4
        qInstallMsgHandler(NULL);
#else
        qInstallMessageHandler(NULL);
#endif
    }
}

//-------------------------------------------------------------------------------------------------

bool WControllerFilePrivate::isLoading() const
{
    foreach (WLocalObject * object, objects)
    {
        if (object->isProcessing()) return true;
    }

    return false;
}

//-------------------------------------------------------------------------------------------------
// Private static functions
//-------------------------------------------------------------------------------------------------

#ifdef QT_4
/* static */ void WControllerFilePrivate::messageHandler(QtMsgType type, const char * message)
#else
/* static */ void WControllerFilePrivate::messageHandler(QtMsgType type,
                                                         const QMessageLogContext &,
                                                         const QString            & message)
#endif
{
    WControllerFilePrivate * p = wControllerFile->d_func();

    p->method.invoke(wControllerFile, Q_ARG(const QString &, message));

    if (p->verbosity > type) return;

#ifdef Q_OS_ANDROID
#ifdef QT_4
    __android_log_write(ANDROID_LOG_DEBUG, "Sky", message);
#else
    __android_log_write(ANDROID_LOG_DEBUG, "Sky", message.C_STR);
#endif
#else
#ifdef QT_4
    std::cout << message << std::endl;
#else
    std::cout << message.C_STR << std::endl;
#endif
#endif
}

//-------------------------------------------------------------------------------------------------

/* static */ bool WControllerFilePrivate::matchStar(const QString     & string,
                                                    const QStringList & defines, bool match)
{
    foreach (const QString & define, defines)
    {
        if (define.startsWith(string) == match)
        {
            return true;
        }
    }

    return false;
}

/* static */ bool WControllerFilePrivate::match(const QString     & string,
                                                const QStringList & defines)
{
    QStringList listA = string.split(':');

    foreach (const QString & name, listA)
    {
        bool result = true;

        QStringList listB = name.split('+');

        foreach (const QString & name, listB)
        {
            bool match = true;

            QString string = name;

            if (string.startsWith('!'))
            {
                string.remove(0, 1);

                match = false;
            }

            if (string.endsWith('*'))
            {
                string.chop(1);

                if (matchStar(string, defines, match) == false)
                {
                    result = false;

                    break;
                }
            }
            else if (defines.contains(string) != match)
            {
                result = false;

                break;
            }
        }

        if (result) return true;
    }

    return false;
}

/* static */ bool WControllerFilePrivate::matchElif(const QString     & string,
                                                    const QStringList & defines)
{
    int index = string.lastIndexOf(' ');

    if (index == -1)
    {
        return false;
    }
    else return match(string.mid(index + 1), defines);
}

//-------------------------------------------------------------------------------------------------

/* static */ bool WControllerFilePrivate::writeNext(QTextStream * stream, QString * content,
                                                                          QString * line)
{
    *line = stream->readLine();

    if (line->isNull()) return false;

    while (line->startsWith("//#") == false)
    {
        content->append(*line);
        content->append('\n');

        *line = stream->readLine();

        if (line->isNull()) return false;
    }

    return true;
}

/* static */ void WControllerFilePrivate::writeLines(QTextStream       * stream,
                                                     QString           * content,
                                                     QString           * line,
                                                     const QStringList & defines)
{
    while (writeNext(stream, content, line))
    {
        if (line->startsWith("//#END")) return;

        if (line->startsWith("//#ELSE") || line->startsWith("//#ELIF"))
        {
            skipElse(stream, line);

            return;
        }

        if (match(line->mid(3), defines))
        {
            writeLines(stream, content, line, defines);
        }
        else skipLines(stream, content, line, defines);
    }
}

//-------------------------------------------------------------------------------------------------

/* static */ bool WControllerFilePrivate::skipNext(QTextStream * stream, QString * line)
{
    *line = stream->readLine();

    if (line->isNull()) return false;

    while (line->startsWith("//#") == false)
    {
        *line = stream->readLine();

        if (line->isNull()) return false;
    }

    return true;
}

/* static */ void WControllerFilePrivate::skipLines(QTextStream       * stream,
                                                    QString           * content,
                                                    QString           * line,
                                                    const QStringList & defines)
{
    int count = 0;

    while (skipNext(stream, line))
    {
        if (line->startsWith("//#ELSE"))
        {
            if (count == 0)
            {
                writeLines(stream, content, line, defines);

                return;
            }
        }
        else if (line->startsWith("//#ELIF"))
        {
            if (count == 0 && matchElif(*line, defines))
            {
                writeLines(stream, content, line, defines);

                return;
            }
        }
        else if (line->startsWith("//#END"))
        {
            if (count == 0) return;

            count--;
        }
        else count++;
    }
}

/* static */ void WControllerFilePrivate::skipElse(QTextStream * stream, QString * line)
{
    int count = 0;

    while (skipNext(stream, line))
    {
        if (line->startsWith("//#ELSE") || line->startsWith("//#ELIF")) continue;

        if (line->startsWith("//#END"))
        {
            if (count == 0) return;

            count--;
        }
        else count++;
    }
}

//-------------------------------------------------------------------------------------------------

/* static */ void WControllerFilePrivate::deleteDir(QDir & dir, bool recursive)
{
    QFileInfoList list;

    if (recursive)
    {
        list = dir.entryInfoList(QDir::NoDotAndDotDot | QDir::Files  | QDir::AllDirs
                                                      | QDir::System | QDir::Hidden);

        foreach (const QFileInfo & info, list)
        {
            if (info.isDir())
            {
                qDebug("Deleting folder %s", info.fileName().C_STR);

                WControllerFile::deleteFolder(info.absoluteFilePath(), true);
            }
            else
            {
                qDebug("Deleting file %s", info.fileName().C_STR);

                dir.remove(info.absoluteFilePath());
            }
        }
    }
    else
    {
        list = dir.entryInfoList(QDir::NoDotAndDotDot | QDir::Files
                                                      | QDir::System | QDir::Hidden);

        foreach (const QFileInfo & info, list)
        {
            qDebug("Deleting file %s", info.fileName().C_STR);

            dir.remove(info.absoluteFilePath());
        }
    }
}

//-------------------------------------------------------------------------------------------------
// Private slots
//-------------------------------------------------------------------------------------------------

void WControllerFilePrivate::onLog(const QString & message)
{
    Q_Q(WControllerFile);

    QString string = message;

    if (log.isEmpty() == false)
    {
        string.prepend('\n');
    }

    log.append(string);

    int length = log.length();

    if (length > maxLog)
    {
        log.remove(0, length - maxLog);
    }

    logBuffer.append(string);

    emit q->logChanged(message);

    if (timerLog.isActive() == false)
    {
        timerLog.start();
    }
}

void WControllerFilePrivate::onWriteLog()
{
    Q_Q(WControllerFile);

    q->startAppendFile(pathLog, logBuffer.toUtf8());

    logBuffer.clear();
}

//-------------------------------------------------------------------------------------------------

void WControllerFilePrivate::onCheckWatchers()
{
    int fileCount = 20;

    foreach (WFileWatcher * watcher, watchers)
    {
        if (watcher->d_func()->checked) continue;

        if (watcher->d_func()->checkChange(fileCount) == false) return;
    }

    foreach (WFileWatcher * watcher, watchers)
    {
        watcher->d_func()->resetCheck();
    }
}

//=================================================================================================
// WControllerFile
//=================================================================================================
// Private

WControllerFile::WControllerFile() : WController(new WControllerFilePrivate(this)) {}

//-------------------------------------------------------------------------------------------------
// Initialize
//-------------------------------------------------------------------------------------------------

/* virtual */ void WControllerFile::init()
{
    Q_D(WControllerFile); d->init();
}

//-------------------------------------------------------------------------------------------------
// Interface
//-------------------------------------------------------------------------------------------------

/* Q_INVOKABLE */ void WControllerFile::initMessageHandler()
{
    Q_D(WControllerFile);

    if (d->timerLog.isSingleShot())
    {
        qWarning("WControllerFile::initMessageHandler: Handler is already initialized.");

        return;
    }

    // NOTE: We clear the log file.
    startWriteFile(d->pathLog, QByteArray());

    const QMetaObject * meta = metaObject();

    d->method = meta->method(meta->indexOfMethod("onLog(QString)"));

    d->timerLog.setInterval(CONTROLLERFILE_LOG_INTERVAL);

    d->timerLog.setSingleShot(true);

    connect(&d->timerLog, SIGNAL(timeout()), this, SLOT(onWriteLog()));

#ifdef QT_4
    // FIXME Qt4.8.7: qInstallMsgHandler breaks QML 'Keys' events.
    qWarning("WControllerFile::initMessageHandler: qInstallMsgHandler breaks QML 'Keys' events on "
             "Qt 4.");

    qInstallMsgHandler(WControllerFilePrivate::messageHandler);
#else
    qInstallMessageHandler(WControllerFilePrivate::messageHandler);
#endif
}

/* Q_INVOKABLE */ void WControllerFile::writeLog(const QString & text)
{
    Q_D(WControllerFile);

    // NOTE: The message handler must be initialized before calling this.
    if (d->timerLog.isSingleShot() == false) return;

    d->method.invoke(this, Q_ARG(const QString &, text));
}

//-------------------------------------------------------------------------------------------------

/* Q_INVOKABLE */ WCacheFile * WControllerFile::getFile(const QString & url, QObject * parent,
                                                                             int       maxHost)
{
    Q_D(WControllerFile);

    if (d->cache)
    {
         return d->cache->getFile(url, parent, maxHost);
    }
    else return NULL;
}

/* Q_INVOKABLE */ void WControllerFile::reloadFile(const QString & url, int delay, int maxHost)
{
    Q_D(WControllerFile);

    if (d->cache) d->cache->reloadFile(url, delay, maxHost);
}

/* Q_INVOKABLE */ WCacheFile * WControllerFile::getHttp(const QString & url, QObject * parent,
                                                                             int       maxHost)
{
    Q_D(WControllerFile);

    if (d->cache && WControllerNetwork::urlIsHttp(url))
    {
         return d->cache->getFile(url, parent, maxHost);
    }
    else return NULL;
}

//-------------------------------------------------------------------------------------------------

/* Q_INVOKABLE */ QString WControllerFile::getFileUrl(const QString & url)
{
    Q_D(WControllerFile);

    if (d->cache)
    {
         return d->cache->getFileUrl(url);
    }
    else return QString();
}

//-------------------------------------------------------------------------------------------------

/* Q_INVOKABLE */ WCacheFile * WControllerFile::writeCache(const QString    & url,
                                                           const QByteArray & array,
                                                           const QString    & extension,
                                                           QObject          * parent)
{
    Q_D(WControllerFile);

    if (d->cache)
    {
         return d->cache->writeFile(url, array, extension, parent);
    }
    else return NULL;
}

/* Q_INVOKABLE */ void WControllerFile::addCache(const QString & url, const QByteArray & array,
                                                                      const QString    & extension)
{
    Q_D(WControllerFile);

    if (d->cache)
    {
        d->cache->addFile(url, array, extension);
    }
    else qWarning("WControllerFile::addFile: Cannot add file %s. No cache.", url.C_STR);
}

/* Q_INVOKABLE */ void WControllerFile::removeCaches(const QStringList & urls)
{
    Q_D(WControllerFile);

    if (d->cache)
    {
        d->cache->removeFiles(urls);
    }
    else qWarning("WControllerFile::removeCaches: Cannot remove files. No cache.");
}

/* Q_INVOKABLE */ void WControllerFile::removeCache(const QString & url)
{
    Q_D(WControllerFile);

    if (d->cache)
    {
        d->cache->removeFile(url);
    }
    else qWarning("WControllerFile::removeCache: Cannot remove file %s. No cache.", url.C_STR);
}

//-------------------------------------------------------------------------------------------------

/* Q_INVOKABLE */ void WControllerFile::waitActions()
{
    Q_D(WControllerFile);

    QTimer timer;

    timer.setSingleShot(true);

    timer.start(10000); // 10 seconds

    while (d->isLoading() && timer.isActive())
    {
        qApp->processEvents();
    }
}

//-------------------------------------------------------------------------------------------------
// Thread actions

WAbstractThreadReply * WControllerFile::startWriteAction(WAbstractThreadAction * action)
{
    Q_D(WControllerFile);

    d->createThreadWrite();

    return d->threadWrite->pushAction(action);
}

WAbstractThreadReply * WControllerFile::startReadAction(WAbstractThreadAction * action)
{
    Q_D(WControllerFile);

    d->createThreadRead();

    return d->threadRead->pushAction(action);
}

//-------------------------------------------------------------------------------------------------
// File actions

WControllerFileReply * WControllerFile::startWriteFile(const QString    & fileName,
                                                       const QByteArray & data)
{
    return startWriteFiles(QStringList() << fileName, QList<QByteArray>() << data);
}

WControllerFileReply * WControllerFile::startAppendFile(const QString    & fileName,
                                                        const QByteArray & data)
{
    return startAppendFiles(QStringList() << fileName, QList<QByteArray>() << data);
}

WControllerFileReply * WControllerFile::startRenameFile(const QString & oldPath,
                                                        const QString & newPath)
{
    return startRenameFiles(QStringList() << oldPath, QStringList() << newPath);
}

WControllerFileReply * WControllerFile::startCopyFile(const QString & fileName,
                                                      const QString & newName,
                                                      Permissions     permissions)
{
    return startCopyFiles(QStringList() << fileName, QStringList() << newName, permissions);
}

WControllerFileReply * WControllerFile::startDeleteFile(const QString & path)
{
    return startDeleteFiles(QStringList() << path);
}

#if defined(SK_CONSOLE) == false && defined(QT_NEW)

/* Q_INVOKABLE */ int WControllerFile::startWriteJson(const QString     & fileName,
                                                      const QString     & text,
                                                      const QVariantMap & values)
{
    Q_D(WControllerFile);

    int id = d->idJson++;

    WControllerFileWriteJson * action = new WControllerFileWriteJson;

    action->id = id;

    action->fileName = fileName;
    action->text     = text;
    action->values   = values;

    WAbstractThreadReply * reply = startWriteAction(action);

    connect(reply, SIGNAL(complete   (int, bool, const QString &, const QVariantMap &)),
            this,  SIGNAL(jsonWritten(int, bool, const QString &, const QVariantMap &)));

    return id;
}

#endif

//-------------------------------------------------------------------------------------------------

WControllerFileReply * WControllerFile::startWriteFiles(const QStringList       & fileNames,
                                                        const QList<QByteArray> & datas)
{
    if (fileNames.isEmpty() || fileNames.count() != datas.count()) return NULL;

    WControllerFileWrite * action = new WControllerFileWrite;

    action->fileNames = fileNames;
    action->datas     = datas;

    startWriteAction(action);

    return action->controllerReply();
}

WControllerFileReply * WControllerFile::startAppendFiles(const QStringList       & fileNames,
                                                         const QList<QByteArray> & datas)
{
    if (fileNames.isEmpty() || fileNames.count() != datas.count()) return NULL;

    WControllerFileAppend * action = new WControllerFileAppend;

    action->fileNames = fileNames;
    action->datas     = datas;

    startWriteAction(action);

    return action->controllerReply();
}

WControllerFileReply * WControllerFile::startRenameFiles(const QStringList & oldPaths,
                                                         const QStringList & newPaths)
{
    if (oldPaths.isEmpty() || oldPaths.count() != newPaths.count()) return NULL;

    WControllerFileRename * action = new WControllerFileRename;

    action->oldPaths = oldPaths;
    action->newPaths = newPaths;

    startWriteAction(action);

    return action->controllerReply();
}

#ifdef QT_4
WControllerFileReply * WControllerFile::startCopyFiles(const QStringList & fileNames,
                                                       const QStringList & newNames,
                                                       Permissions         permissions)
#else
WControllerFileReply * WControllerFile::startCopyFiles(const QStringList & fileNames,
                                                       const QStringList & newNames,
                                                       Permissions         permissions)
#endif
{
    if (fileNames.isEmpty() || fileNames.count() != newNames.count()) return NULL;

    WControllerFileCopy * action = new WControllerFileCopy;

    action->fileNames = fileNames;
    action->newNames  = newNames;

    action->permissions = permissions;

    startWriteAction(action);

    return action->controllerReply();
}

WControllerFileReply * WControllerFile::startDeleteFiles(const QStringList & paths)
{
    if (paths.isEmpty()) return NULL;

    WControllerFileDelete * action = new WControllerFileDelete;

    action->paths = paths;

    startWriteAction(action);

    return action->controllerReply();
}

//-------------------------------------------------------------------------------------------------
// Folder actions

WControllerFileReply * WControllerFile::startCreateFolder(const QString & path)
{
    return startCreateFolders(QStringList() << path);
}

WControllerFileReply * WControllerFile::startDeleteFolder(const QString & path,
                                                          bool            recursive)
{
    return startDeleteFolders(QStringList() << path, recursive);
}

WControllerFileReply * WControllerFile::startDeleteFolderContent(const QString & path,
                                                                 bool            recursive)
{
    return startDeleteFoldersContent(QStringList() << path, recursive);
}

WControllerFileReply * WControllerFile::startCreatePath(const QString & path)
{
    return startCreatePaths(QStringList() << path);
}

//-------------------------------------------------------------------------------------------------

WControllerFileReply * WControllerFile::startCreateFolders(const QStringList & paths)
{
    if (paths.isEmpty()) return NULL;

    WControllerFileCreateFolders * action = new WControllerFileCreateFolders;

    action->paths = paths;

    startWriteAction(action);

    return action->controllerReply();
}

WControllerFileReply * WControllerFile::startDeleteFolders(const QStringList & paths,
                                                           bool                recursive)
{
    if (paths.isEmpty()) return NULL;

    WControllerFileDeleteFolders * action = new WControllerFileDeleteFolders;

    action->paths     = paths;
    action->recursive = recursive;

    startWriteAction(action);

    return action->controllerReply();
}

WControllerFileReply * WControllerFile::startDeleteFoldersContent(const QStringList & paths,
                                                                  bool                recursive)
{
    if (paths.isEmpty()) return NULL;

    WControllerFileDeleteFoldersContent * action = new WControllerFileDeleteFoldersContent;

    action->paths     = paths;
    action->recursive = recursive;

    startWriteAction(action);

    return action->controllerReply();
}

WControllerFileReply * WControllerFile::startCreatePaths(const QStringList & paths)
{
    if (paths.isEmpty()) return NULL;

    WControllerFileCreatePaths * action = new WControllerFileCreatePaths;

    action->paths = paths;

    startWriteAction(action);

    return action->controllerReply();
}

//-------------------------------------------------------------------------------------------------
// Static functions
//-------------------------------------------------------------------------------------------------

/* Q_INVOKABLE static */
WControllerFileReply * WControllerFile::copyFiles(const QString & path,
                                                  const QString & destination,
                                                  const QString & extension,
                                                  bool            asynchronous)
{
    QStringList listInput;
    QStringList listOutput;

    QString output = destination + '/';

    QFileInfoList list = QDir(path).entryInfoList(QDir::Files);

    foreach (const QFileInfo & info, list)
    {
        if (info.suffix().toLower() != extension) continue;

        listInput.append(info.filePath());

        listOutput.append(output + info.fileName());
    }

#ifdef Q_OS_UNIX
    // NOTE Unix: We need to make sure we can write on these files.
    Permissions permissions = ReadOwner | WriteOwner;
#else
    Permissions permissions = Default;
#endif

    if (asynchronous)
    {
        if (QFile::exists(destination) == false)
        {
            wControllerFile->startCreateFolder(destination);
        }

        return wControllerFile->startCopyFiles(listInput, listOutput, permissions);
    }
    else
    {
        if (QFile::exists(destination) == false && createFolder(destination) == false)
        {
            qWarning("WControllerFile::copyFiles: Failed to create folder %s", destination.C_STR);

            return NULL;
        }

        for (int i = 0; i < listInput.count(); i++)
        {
            copyFile(listInput.at(i), listOutput.at(i), permissions);
        }

        return NULL;
    }
}

/* Q_INVOKABLE static */
WControllerFileReply * WControllerFile::copyFolders(const QString & path,
                                                    const QString & destination,
                                                    bool            asynchronous)
{
    QSet<QString> listPath;

    QStringList listInput;
    QStringList listOutput;

    QDir source(path);
    QDir output(destination);

    QDir::Filters filters = QDir::Files | QDir::NoSymLinks | QDir::Hidden | QDir::System;

    QDirIterator iterator(path, filters, QDirIterator::Subdirectories);

    while (iterator.hasNext())
    {
        QString from = iterator.next();

        QString relative = source.relativeFilePath(from);

        QString to = output.filePath(relative);

        QString path = QFileInfo(to).absolutePath();

        listPath.insert(path);

        listInput .append(from);
        listOutput.append(to);
    }

#ifdef Q_OS_UNIX
    // NOTE Unix: We need to make sure we can write on these files.
    Permissions permissions = ReadOwner | WriteOwner;
#else
    Permissions permissions = Default;
#endif

    if (asynchronous)
    {
        if (QFile::exists(destination) == false)
        {
            wControllerFile->startCreateFolder(destination);
        }

        foreach (const QString & path, listPath)
        {
            wControllerFile->startCreatePath(path);
        }

        return wControllerFile->startCopyFiles(listInput, listOutput, permissions);
    }
    else
    {
        if (QFile::exists(destination) == false && createFolder(destination) == false)
        {
            qWarning("WControllerFile::copyFolders: Failed to create folder %s",
                     destination.C_STR);

            return NULL;
        }

        foreach (const QString & path, listPath)
        {
            if (createPath(path)) continue;

            qWarning("WControllerFile::copyFolders: Failed to create path %s", path.C_STR);

            return NULL;
        }

        for (int i = 0; i < listInput.count(); i++)
        {
            copyFile(listInput.at(i), listOutput.at(i), permissions);
        }

        return NULL;
    }
}

/* Q_INVOKABLE static */ QString WControllerFile::absolute(const QUrl & url)
{
    return absolute(url.toString());
}

/* Q_INVOKABLE static */ QString WControllerFile::absolute(const QString & string)
{
    QFileInfo info(string);

    return info.absoluteFilePath();
}

//-------------------------------------------------------------------------------------------------

/* Q_INVOKABLE static */ QString WControllerFile::fileUrl(const QUrl & url)
{
    return QUrl::fromLocalFile(url.toString()).toString();
}

/* Q_INVOKABLE static */ QString WControllerFile::fileUrl(const QString & string)
{
    return QUrl::fromLocalFile(string).toString();
}

//-------------------------------------------------------------------------------------------------

/* Q_INVOKABLE static */ QString WControllerFile::filePath(const QUrl & url)
{
    QString string = url.toString();

    if (string.startsWith("file://"))
    {
         return url.toLocalFile();
    }
    else return string;
}

/* Q_INVOKABLE static */ QString WControllerFile::filePath(const QString & string)
{
    if (string.startsWith("file://"))
    {
         return QUrl(string).toLocalFile();
    }
    else return string;
}

//-------------------------------------------------------------------------------------------------

/* Q_INVOKABLE static */ QString WControllerFile::fileAbsolute(const QUrl & url)
{
    return fileAbsolute(url.toString());
}

/* Q_INVOKABLE static */ QString WControllerFile::fileAbsolute(const QString & string)
{
    return fileUrl(absolute(string));
}

//-------------------------------------------------------------------------------------------------

/* Q_INVOKABLE static */ QString WControllerFile::fileName(const QString & fileName)
{
    int index = fileName.lastIndexOf('/');

    if (index == -1)
    {
         return fileName;
    }
    else return fileName.mid(index + 1);
}

/* Q_INVOKABLE static */ QString WControllerFile::fileBaseName(const QString & fileName)
{
    int index = fileName.lastIndexOf('/');

    if (index == -1)
    {
        return fileName.left(fileName.indexOf('.'));
    }

    QString name = fileName.mid(index + 1);

    return name.left(name.indexOf('.'));
}

/* Q_INVOKABLE static */ QString WControllerFile::fileNameValid(const QString & text)
{
    static const QString invalid = "<>:\"/\\|?*#%";

    QString name;

    foreach (const QChar & character, text.simplified())
    {
        if (character.unicode() < 32 || invalid.contains(character)) continue;

        name.append(character);
    }

    name = name.left(CONTROLLERFILE_NAME_MAX);

    if (name.isEmpty() == false && name.at(name.length() - 1).isHighSurrogate())
    {
        name.chop(1);
    }

    while (name.endsWith('.') || name.endsWith(' '))
    {
        name.chop(1);
    }

    while (name.startsWith('.') || name.startsWith(' '))
    {
        name.remove(0, 1);
    }

    if (name.isEmpty()) return name;

    // NOTE: Windows reserves these names, whatever the extension is.
    QString base = name.section('.', 0, 0).trimmed().toUpper();

    if (base == "CON" || base == "PRN" || base == "AUX" || base == "NUL"
        ||
        (base.length() == 4 && (base.startsWith("COM") || base.startsWith("LPT"))
         &&
         base.at(3).isDigit()))
    {
        name.prepend('_');
    }

    return name;
}

//-------------------------------------------------------------------------------------------------

/* Q_INVOKABLE static */ QString WControllerFile::currentPath(const QString & fileName)
{
    return QDir::currentPath() + '/' + fileName;
}

/* Q_INVOKABLE static */ QString WControllerFile::currentFileUrl(const QString & fileName)
{
    return fileUrl(currentPath(fileName));
}

//-------------------------------------------------------------------------------------------------

/* Q_INVOKABLE static */ QString WControllerFile::applicationName()
{
    return fileBaseName(QCoreApplication::applicationFilePath());
}

/* Q_INVOKABLE static */ QString WControllerFile::applicationPath(const QString & fileName)
{
    return QCoreApplication::applicationDirPath() + '/' + fileName;
}

/* Q_INVOKABLE static */ QString WControllerFile::applicationFileUrl(const QString & fileName)
{
    return fileUrl(applicationPath(fileName));
}

//-------------------------------------------------------------------------------------------------

/* Q_INVOKABLE static */ QString WControllerFile::folderPath(const QString & fileName)
{
    QFileInfo info(filePath(fileName));

    if (info.isDir())
    {
         return info.absoluteFilePath();
    }
    else return info.absolutePath();
}

/* Q_INVOKABLE static */ QString WControllerFile::folderUrl(const QString & fileName)
{
    return fileUrl(folderPath(fileName));
}

//-------------------------------------------------------------------------------------------------

/* Q_INVOKABLE static */ QString WControllerFile::folderName(const QString & fileName)
{
    int index = fileName.lastIndexOf('/');

    if (index == -1)
    {
         return fileName;
    }
    else return fileName.mid(index + 1);
}

//-------------------------------------------------------------------------------------------------

/* Q_INVOKABLE static */ QString WControllerFile::toLocalFile(const QString & url)
{
    if (url.toLower().startsWith("qrc"))
    {
        return url.mid(3);
    }

    QString string = QUrl(url).toLocalFile();

    if (string.isEmpty())
    {
         return url;
    }
    else return string;
}

/* Q_INVOKABLE static */ QString WControllerFile::toString(const QString & url)
{
    if (url.toLower().startsWith("qrc"))
    {
         return url.mid(3);
    }
    else return url;
}

//-------------------------------------------------------------------------------------------------

#ifndef SK_CONSOLE

/* Q_INVOKABLE static */ QString WControllerFile::resolvedUrl(const QObject * object,
                                                              const QString & url)
{
#ifdef QT_6
    if (QDir::isAbsolutePath(url)) return url;

    QQmlContext * context = QQmlEngine::contextForObject(object);

    if (context)
    {
         return context->resolvedUrl(url).toString();
    }
    else return url;
#else
    Q_UNUSED(object);

    return url;
#endif
}

#endif

//-------------------------------------------------------------------------------------------------

/* Q_INVOKABLE static */ QString WControllerFile::pathWritable()
{
#ifdef Q_OS_IOS
    // NOTE iOS: We need to write in the documents location.
    return QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
#elif defined(QT_4)
    return QDesktopServices::storageLocation(QDesktopServices::DataLocation);
#elif defined(QT_5)
    return QStandardPaths::writableLocation(QStandardPaths::DataLocation);
#else
    return QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
#endif
}

/* Q_INVOKABLE static */ QString WControllerFile::pathDesktop()
{
#ifdef QT_4
    return QDesktopServices::storageLocation(QDesktopServices::DesktopLocation);
#else
    return QStandardPaths::writableLocation(QStandardPaths::DesktopLocation);
#endif
}

/* Q_INVOKABLE static */ QString WControllerFile::pathDocuments()
{
#ifdef QT_4
    return QDesktopServices::storageLocation(QDesktopServices::DocumentsLocation);
#else
    return QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
#endif
}

/* Q_INVOKABLE static */ QString WControllerFile::pathDownloads()
{
#ifdef QT_4
    // NOTE Qt4: There's no downloads location.
    return QDesktopServices::storageLocation(QDesktopServices::DocumentsLocation);
#elif defined(Q_OS_ANDROID) && defined(QT_6)
    // NOTE Qt6/android: We want the public download folder.
    static const QString path = []()
    {
        QJniObject name = QJniObject::getStaticObjectField<jstring>("android/os/Environment",
                                                                    "DIRECTORY_DOWNLOADS");

        QJniObject file = QJniObject::callStaticObjectMethod("android/os/Environment",
                                                             "getExternalStoragePublicDirectory",
                                                             "(Ljava/lang/String;)Ljava/io/File;",
                                                             name.object<jstring>());

        return file.callObjectMethod("getAbsolutePath", "()Ljava/lang/String;").toString();
    }();

    return path;
#else
    return QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
#endif
}

/* Q_INVOKABLE static */ QString WControllerFile::pathPictures()
{
#ifdef QT_4
    return QDesktopServices::storageLocation(QDesktopServices::PicturesLocation);
#else
    return QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
#endif
}

/* Q_INVOKABLE static */ QString WControllerFile::pathTemp()
{
#ifdef QT_4
    return QDesktopServices::storageLocation(QDesktopServices::TempLocation);
#else
    return QStandardPaths::writableLocation(QStandardPaths::TempLocation);
#endif
}
//-------------------------------------------------------------------------------------------------

/* Q_INVOKABLE static */ QByteArray WControllerFile::readAll(QIODevice * device)
{
    if (device->isOpen())
    {
        return device->readAll();
    }
    else return QByteArray();
}

/* Q_INVOKABLE static */ QByteArray WControllerFile::readAll(const QString & fileName)
{
    QFile file(toLocalFile(fileName));

    if (file.open(QIODevice::ReadOnly) == false)
    {
        qWarning("WControllerFile::readAll: Failed to open file %s.", fileName.C_STR);

        return QByteArray();
    }

    return file.readAll();
}

//-------------------------------------------------------------------------------------------------

/* Q_INVOKABLE static */ bool WControllerFile::exists(const QString & fileName)
{
    QFile file(toLocalFile(fileName));

    return file.exists();
}

/* Q_INVOKABLE static */ bool WControllerFile::tryAppend(const QString & fileName)
{
    QFile file(toLocalFile(fileName));

    if (file.exists())
    {
         return file.open(QIODevice::Append);
    }
    else return false;
}

//-------------------------------------------------------------------------------------------------
// Filters

/* Q_INVOKABLE static */ QString WControllerFile::getFilterImage()
{
    return CONTROLLERFILE_FILTER;
}

//-------------------------------------------------------------------------------------------------
// Urls

/* Q_INVOKABLE static */ bool WControllerFile::urlIsSky(const QString & url)
{
    QString extension = WControllerNetwork::extractUrlExtension(url);

    return extensionIsSky(extension);
}

/* Q_INVOKABLE static */ bool WControllerFile::urlIsSkz(const QString & url)
{
    QString extension = WControllerNetwork::extractUrlExtension(url);

    return extensionIsSkz(extension);
}

/* Q_INVOKABLE static */ bool WControllerFile::urlIsImage(const QString & url)
{
    if (url.startsWith("image:", Qt::CaseInsensitive)) return true;

    QString extension = WControllerNetwork::extractUrlExtension(url);

    return extensionIsImage(extension);
}

/* Q_INVOKABLE static */ bool WControllerFile::extensionIsSky(const QString & extension)
{
    return (extension.indexOf(WRegExp(CONTROLLERFILE_SKY)) != -1);
}

/* Q_INVOKABLE static */ bool WControllerFile::extensionIsSkz(const QString & extension)
{
    return (extension.indexOf(WRegExp(CONTROLLERFILE_SKZ)) != -1);
}

/* Q_INVOKABLE static */ bool WControllerFile::extensionIsImage(const QString & extension)
{
    return (extension.indexOf(WRegExp(CONTROLLERFILE_IMAGE)) != -1);
}

//-------------------------------------------------------------------------------------------------
// Files

/* Q_INVOKABLE static */ bool WControllerFile::tryUnlock(const QtLockedFile & file, int timeout)
{
    QTimer timer;

    timer.start(timeout);

    while (file.isLocked() && timer.isActive());

    if (file.isLocked())
    {
         return false;
    }
    else return true;
}

/* Q_INVOKABLE static */ QByteArray WControllerFile::readFile(const QString & fileName)
{
    QtLockedFile file(fileName);

    if (WControllerFile::tryUnlock(file) == false)
    {
        qWarning("WControllerFile::readFile: File is locked %s.", fileName.C_STR);

        return QByteArray();
    }

    if (file.open(QIODevice::ReadOnly) == false)
    {
        qWarning("WControllerFile::readFile: Cannot open file %s.", fileName.C_STR);

        return QByteArray();
    }

    return file.readAll();
}

/* Q_INVOKABLE static */ bool WControllerFile::writeFile(const QString    & fileName,
                                                         const QByteArray & data)
{
    QtLockedFile file(fileName);

    if (WControllerFile::tryUnlock(file) == false)
    {
        qWarning("WControllerFile::writeFile: File is locked %s.", fileName.C_STR);

        return false;
    }

    if (file.open(QIODevice::WriteOnly) == false)
    {
        qWarning("WControllerFile::writeFile: Cannot open file %s.", fileName.C_STR);

        return false;
    }

    file.write(data);

    return true;
}

/* Q_INVOKABLE static */ bool WControllerFile::appendFile(const QString    & fileName,
                                                          const QByteArray & data)
{
    QtLockedFile file(fileName);

    if (WControllerFile::tryUnlock(file) == false)
    {
        qWarning("WControllerFile::appendFile: File is locked %s.", fileName.C_STR);

        return false;
    }

    if (file.open(QIODevice::Append) == false)
    {
        qWarning("WControllerFile::appendFile: Cannot open file %s.", fileName.C_STR);

        return false;
    }

    file.write(data);

    return true;
}

/* Q_INVOKABLE static */ bool WControllerFile::renameFile(const QString & oldPath,
                                                          const QString & newPath)
{
    QtLockedFile file(oldPath);

    if (WControllerFile::tryUnlock(file) == false)
    {
        qWarning("WControllerFile::renameFile: File is locked %s.", oldPath.C_STR);

        return false;
    }

    return file.rename(newPath);
}

/* Q_INVOKABLE static */ bool WControllerFile::copyFile(const QString & fileName,
                                                        const QString & newName,
                                                        Permissions permissions)
{
    QtLockedFile file(newName);

    if (file.exists())
    {
        if (WControllerFile::tryUnlock(file) == false)
        {
            qWarning("WControllerFile::copyFile: File is locked %s.", newName.C_STR);

            return false;
        }
    }

    bool result = QFile::copy(fileName, newName);

    if (permissions != Default)
    {
        if (result)
        {
#ifdef QT_4
            return QFile::setPermissions(newName, QFile::Permissions((int) permissions));
#else
            return QFile::setPermissions(newName, QFileDevice::Permissions((int) permissions));
#endif
        }
        else return false;
    }
    else return result;
}

/* Q_INVOKABLE static */ void WControllerFile::setPermissionFiles(const QString     & path,
                                                                  const QStringList & filters,
                                                                  Permissions permissions)
{
    QDirIterator it(path, filters, QDir::Files, QDirIterator::Subdirectories);

    while (it.hasNext())
    {
        const QString & fileName = it.next();

#ifdef QT_4
        QFile::Permissions current = QFile::permissions(fileName);

        QFile::setPermissions(fileName, current | QFile::Permissions((int) permissions));
#else
        QFileDevice::Permissions current = QFile::permissions(fileName);

        QFile::setPermissions(fileName, current | QFileDevice::Permissions((int) permissions));
#endif
    }
}

/* Q_INVOKABLE static */ bool WControllerFile::deleteFile(const QString & fileName)
{
    QtLockedFile file(fileName);

    if (WControllerFile::tryUnlock(file) == false)
    {
        qWarning("WControllerFile::deleteFile: File is locked %s.", fileName.C_STR);

        return false;
    }

    return file.remove();
}

//-------------------------------------------------------------------------------------------------
// Folders

/* Q_INVOKABLE static */ bool WControllerFile::createFolder(const QString & path)
{
    return QDir().mkdir(path);
}

/* Q_INVOKABLE static */ bool WControllerFile::createPath(const QString & path)
{
    return QDir().mkpath(path);
}

/* Q_INVOKABLE static */ bool WControllerFile::moveFolder(const QString & oldPath,
                                                          const QString & newPath)
{
    return QDir().rename(oldPath, newPath);
}

/* Q_INVOKABLE static */ bool WControllerFile::deleteFolder(const QString & path, bool recursive)
{
     QDir dir(path);

     if (dir.exists() == false) return false;

     WControllerFilePrivate::deleteDir(dir, recursive);

     return dir.rmdir(dir.absolutePath());
}

/* Q_INVOKABLE static */ bool WControllerFile::deleteFolderContent(const QString & path,
                                                                   bool recursive)
{
    QDir dir(path);

    if (dir.exists() == false) return false;

    WControllerFilePrivate::deleteDir(dir, recursive);

    return true;
}

//-------------------------------------------------------------------------------------------------

/* Q_INVOKABLE static */
QFileInfoList WControllerFile::recursiveEntryInfoList(const QString & path)
{
     QDir dir(path);

     QFileInfoList list = dir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);

     foreach (const QFileInfo & info, list)
     {
         list.append(recursiveEntryInfoList(info.filePath()));
     }

     return list;
}

//-------------------------------------------------------------------------------------------------
// QML

/* Q_INVOKABLE static */ QString WControllerFile::generateQml(const QString     & input,
                                                              const QStringList & defines)
{
    QString content;

    QFile file(filePath(input));

    if (file.open(QIODevice::ReadOnly) == false)
    {
        return QString();
    }

    content.reserve(qMin(file.size(), qint64(INT_MAX)));

    QTextStream stream(&file);

    QString line = stream.readLine();

    while (line.isNull() == false)
    {
        if (line.startsWith("//#"))
        {
            if (WControllerFilePrivate::match(line.mid(3), defines))
            {
                WControllerFilePrivate::writeLines(&stream, &content, &line, defines);
            }
            else WControllerFilePrivate::skipLines(&stream, &content, &line, defines);

            if (line.startsWith("//#END"))
            {
                line = stream.readLine();
            }
        }
        else
        {
            content.append(line);
            content.append('\n');

            line = stream.readLine();
        }
    }

    return content;
}

/* Q_INVOKABLE static */ bool WControllerFile::writeQml(const QString     & fileName,
                                                        const QString     & fileOutput,
                                                        const QStringList & defines)
{
    QString content = generateQml(fileName, defines);

    if (content.isEmpty()) return false;

    QFile file(fileOutput);

    if (file.open(QIODevice::WriteOnly | QIODevice::Truncate) == false) return false;

    file.write(content.toUtf8());

    return true;
}

//-------------------------------------------------------------------------------------------------
// Properties
//-------------------------------------------------------------------------------------------------

QString WControllerFile::log() const
{
    Q_D(const WControllerFile); return d->log;
}

void WControllerFile::setLog(const QString & log)
{
    Q_D(WControllerFile);

    if (d->log == log) return;

    d->log = log;

    emit logChanged(log);
}

QtMsgType WControllerFile::verbosity() const
{
    Q_D(const WControllerFile); return d->verbosity;
}

void WControllerFile::setVerbosity(QtMsgType verbosity)
{
    Q_D(WControllerFile);

    if (d->verbosity == verbosity) return;

    d->verbosity = verbosity;

    emit verbosityChanged();
}

//-------------------------------------------------------------------------------------------------

QString WControllerFile::pathApplication() const
{
    return QCoreApplication::applicationDirPath();
}

QString WControllerFile::pathStorage() const
{
    Q_D(const WControllerFile); return d->pathStorage;
}

QString WControllerFile::pathLog() const
{
    Q_D(const WControllerFile); return d->pathLog;
}

void WControllerFile::setPathStorage(const QString & path)
{
    Q_D(WControllerFile);

    if (d->pathStorage == path) return;

    d->pathStorage = path;

    d->pathLog = path + "/log.txt";

    emit pathStorageChanged();
}

WCache * WControllerFile::cache() const
{
    Q_D(const WControllerFile); return d->cache;
}

void WControllerFile::setCache(WCache * cache)
{
    Q_D(WControllerFile);

    if (d->cache == cache) return;

    if (d->cache) delete d->cache;

    d->cache = cache;

    if (cache) cache->setParent(this);

    emit cacheChanged();
}

//-------------------------------------------------------------------------------------------------

int WControllerFile::watcherInterval() const
{
    Q_D(const WControllerFile); return d->timerWatcher.interval();
}

void WControllerFile::setWatcherInterval(int interval)
{
    Q_D(WControllerFile);

    if (d->timerWatcher.interval() == interval) return;

    if (d->timerWatcher.isActive())
    {
        d->timerWatcher.stop();

        d->timerWatcher.start(interval);
    }
    else d->timerWatcher.setInterval(interval);

    emit watcherIntervalChanged();
}

//-------------------------------------------------------------------------------------------------

int WControllerFile::maxLog() const
{
    Q_D(const WControllerFile); return d->maxLog;
}

void WControllerFile::setMaxLog(int max)
{
    Q_D(WControllerFile);

    if (d->maxLog == max) return;

    d->maxLog = max;

    emit maxLogChanged();
}

#endif // SK_NO_CONTROLLERFILE

#include "WControllerFile.moc"
