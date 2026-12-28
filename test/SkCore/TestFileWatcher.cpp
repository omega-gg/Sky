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
#include <WFileWatcher>
#include <WControllerApplication>
#include <WControllerFile>

// Test includes
#include <Test.h>

class TestFileWatcher : public QObject
{
    Q_OBJECT

private slots:
    void init();

    void cleanup();

    void contains();

    void file  ();
    void folder();

    void recursive();

private: // Functions
    void write(const QString & name, const QByteArray & data) const;

private: // Variables
    QTemporaryDir * dir;

    QString path;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

void TestFileWatcher::write(const QString & name, const QByteArray & data) const
{
    // NOTE: The watcher relies on the modification date, so it has to be different.
    Sk::wait(20);

    WControllerFile::writeFile(path + '/' + name, data);
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestFileWatcher::init()
{
    dir = new QTemporaryDir;

    path = QFileInfo(dir->path()).absoluteFilePath();

    wControllerFile->setWatcherInterval(1);
}

void TestFileWatcher::cleanup()
{
    wControllerFile->setWatcherInterval(0);

    delete dir;
}

//-------------------------------------------------------------------------------------------------

void TestFileWatcher::contains()
{
    write("a", "text");

    QString file = path + "/a";

    WFileWatcher watcher;

    // NOTE: We only add what exists, with the right type.
    watcher.addFile  (path + "/none");
    watcher.addFile  (path);
    watcher.addFolder(file);

    QVERIFY(watcher.contains(path + "/none") == false);
    QVERIFY(watcher.contains(path)           == false);
    QVERIFY(watcher.contains(file)           == false);

    watcher.addFile  (WControllerFile::fileUrl(file));
    watcher.addFolder(path);

    QVERIFY(watcher.contains(file));
    QVERIFY(watcher.contains(path));

    watcher.removePath(file);
    watcher.removePath(path);

    QVERIFY(watcher.contains(file) == false);
    QVERIFY(watcher.contains(path) == false);

    watcher.addFile  (file);
    watcher.addFolder(path);

    watcher.clearPaths();

    QVERIFY(watcher.contains(file) == false);
    QVERIFY(watcher.contains(path) == false);
}

void TestFileWatcher::file()
{
    write("a", "text");

    WFileWatcher watcher;

    watcher.addFile(path + "/a");

    QSignalSpy spy       (&watcher, SIGNAL(filesModified(const QString &, const QStringList &)));
    QSignalSpy spyDeleted(&watcher, SIGNAL(filesDeleted (const QString &, const QStringList &)));

    write("a", "long text");

    QVERIFY(spy.wait());

    QCOMPARE(spy.first().at(0).toString    (), path);
    QCOMPARE(spy.first().at(1).toStringList(), QStringList() << "a");

    QVERIFY(WControllerFile::deleteFile(path + "/a"));

    QVERIFY(spyDeleted.wait());

    QCOMPARE(spyDeleted.first().at(0).toString    (), path);
    QCOMPARE(spyDeleted.first().at(1).toStringList(), QStringList() << "a");
}

void TestFileWatcher::folder()
{
    QString folder = path + "/folder";

    QVERIFY(WControllerFile::createFolder(folder));

    WFileWatcher watcher;

    watcher.addFolder(folder);

    QSignalSpy spy       (&watcher, SIGNAL(foldersModified(const QString &, const QStringList &)));
    QSignalSpy spyDeleted(&watcher, SIGNAL(foldersDeleted (const QString &, const QStringList &)));

    write("folder/a", "text");

    QVERIFY(spy.wait());

    QCOMPARE(spy.first().at(0).toString    (), path);
    QCOMPARE(spy.first().at(1).toStringList(), QStringList() << "folder");

    QVERIFY(WControllerFile::deleteFolder(folder));

    QVERIFY(spyDeleted.wait());

    QCOMPARE(spyDeleted.first().at(1).toStringList(), QStringList() << "folder");
}

void TestFileWatcher::recursive()
{
    QString folder = path + "/folder";

    QVERIFY(WControllerFile::createPath(folder + "/a"));

    write("folder/a/b", "text");

    WFileWatcher watcher;

    QSignalSpy created(&watcher, SIGNAL(filesCreated  (const QString &, const QStringList &)));
    QSignalSpy deleted(&watcher, SIGNAL(filesDeleted  (const QString &, const QStringList &)));
    QSignalSpy folders(&watcher, SIGNAL(foldersCreated(const QString &, const QStringList &)));
    QSignalSpy removed(&watcher, SIGNAL(foldersDeleted(const QString &, const QStringList &)));

    // NOTE: This sends the files and the folders that are already there.
    watcher.addFolder(folder, true);

    QCOMPARE(created.count(), 1);
    QCOMPARE(folders.count(), 1);

    QCOMPARE(created.first().at(0).toString    (), folder + "/a");
    QCOMPARE(created.first().at(1).toStringList(), QStringList() << "b");

    QCOMPARE(folders.first().at(0).toString    (), folder);
    QCOMPARE(folders.first().at(1).toStringList(), QStringList() << "a");

    write("folder/a/c", "text");

    QVERIFY(created.wait());

    QCOMPARE(created.last().at(1).toStringList(), QStringList() << "c");

    Sk::wait(20);

    QVERIFY(WControllerFile::deleteFile(folder + "/a/b"));

    QVERIFY(deleted.wait());

    QCOMPARE(deleted.first().at(0).toString    (), folder + "/a");
    QCOMPARE(deleted.first().at(1).toStringList(), QStringList() << "b");

    Sk::wait(20);

    QVERIFY(WControllerFile::deleteFolder(folder + "/a"));

    QVERIFY(removed.wait());

    QCOMPARE(removed.first().at(0).toString    (), folder);
    QCOMPARE(removed.first().at(1).toStringList(), QStringList() << "a");
}

W_TEST(TestFileWatcher)

#include "TestFileWatcher.moc"
