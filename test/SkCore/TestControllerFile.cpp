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

// Qt includes
#include <QBuffer>
#include <QJsonDocument>

// Sk includes
#include <WControllerFile>
#include <WUnzipper>

// Test includes
#include <Test.h>

// Defines
#define File WControllerFile

class TestControllerFile : public QObject
{
    Q_OBJECT

private slots:
    void absolute();
    void fileUrl ();
    void filePath();
    void fileName();

    void fileNameValid_data();
    void fileNameValid();

    void folderPath ();
    void toLocalFile();
    void paths      ();

    void urlIs();

    void readAll();

    void writeFile ();
    void renameFile();
    void copyFile  ();
    void deleteFile();

    void setPermissionFiles();

    void createFolder       ();
    void deleteFolder       ();
    void deleteFolderContent();

    void recursiveEntryInfoList();

    void copyFiles_data();
    void copyFiles();

    void copyFolders_data();
    void copyFolders();

    void generateQml_data();
    void generateQml();

    void writeQml();

    void startFiles  ();
    void startFolders();
    void startEmpty  ();

    void startWriteJson_data();
    void startWriteJson();

    void properties_data();
    void properties();

    void benchGenerateQml();

private: // Functions
    QString path(const QString & name) const;

    bool wait(WControllerFileReply * reply) const;

private: // Variables
    QTemporaryDir dir;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

QString TestControllerFile::path(const QString & name) const
{
    return dir.path() + '/' + name;
}

bool TestControllerFile::wait(WControllerFileReply * reply) const
{
    QSignalSpy spy(reply, SIGNAL(complete(bool)));

    return (spy.wait() && spy.first().first().toBool());
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestControllerFile::absolute()
{
    QString path = QDir::currentPath();

    QCOMPARE(File::absolute("a"),       path + "/a");
    QCOMPARE(File::absolute(QUrl("a")), path + "/a");

    QCOMPARE(File::fileAbsolute("a"),       File::fileUrl(path + "/a"));
    QCOMPARE(File::fileAbsolute(QUrl("a")), File::fileUrl(path + "/a"));

    QCOMPARE(File::currentPath   ("a"), path + "/a");
    QCOMPARE(File::currentFileUrl("a"), File::fileUrl(path + "/a"));

    path = QCoreApplication::applicationDirPath();

    QCOMPARE(File::applicationPath   ("a"), path + "/a");
    QCOMPARE(File::applicationFileUrl("a"), File::fileUrl(path + "/a"));

    QCOMPARE(wControllerFile->pathApplication(), path);

    QVERIFY(File::applicationName().startsWith("Test"));
}

void TestControllerFile::fileUrl()
{
    QCOMPARE(File::fileUrl("/a b"),     QString("file:///a b"));
    QCOMPARE(File::fileUrl(QUrl("/a")), QString("file:///a"));

    QString name = QString::fromUtf8("/a %20#?\xc3\xa9");

    QCOMPARE(File::filePath(File::fileUrl(name)), name);
}

void TestControllerFile::filePath()
{
    QCOMPARE(File::filePath("file:///a%20b"), QString("/a b"));
    QCOMPARE(File::filePath("/a"),            QString("/a"));

    QCOMPARE(File::filePath(QUrl("file:///a%20b")), QString("/a b"));
    QCOMPARE(File::filePath(QUrl("http://a")),      QString("http://a"));
}

void TestControllerFile::fileName()
{
    QCOMPARE(File::fileName("/a/b.c.d"), QString("b.c.d"));
    QCOMPARE(File::fileName("b"),        QString("b"));

    QCOMPARE(File::fileBaseName("/a.b/c.d.e"), QString("c"));
    QCOMPARE(File::fileBaseName("/a.b/c"),     QString("c"));
    QCOMPARE(File::fileBaseName("c.d"),        QString("c"));

    QCOMPARE(File::folderName("/a/b"), QString("b"));
    QCOMPARE(File::folderName("b"),    QString("b"));
}

void TestControllerFile::fileNameValid_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<QString>("result");

    QTest::newRow("valid")    << "a b.c"             << "a b.c";
    QTest::newRow("invalid")  << "a<>:\"/\\|?*#%b"   << "ab";
    QTest::newRow("spaces")   << " a \n b "          << "a b";
    QTest::newRow("dots")     << "..a.."             << "a";
    QTest::newRow("empty")    << " ?. "              << "";
    QTest::newRow("reserved") << "con.txt"           << "_con.txt";
    QTest::newRow("port")     << "COM1"              << "_COM1";
    QTest::newRow("name")     << "console"           << "console";
    QTest::newRow("long")     << QString(200, 'a')   << QString(100, 'a');

    QString emoji = QString::fromUtf8("\xf0\x9f\x98\x80");

    // NOTE: We never cut a character in half.
    QTest::newRow("emoji") << QString(99, 'a') + emoji << QString(99, 'a');
}

void TestControllerFile::fileNameValid()
{
    QFETCH(QString, text);
    QFETCH(QString, result);

    QCOMPARE(File::fileNameValid(text), result);
}

void TestControllerFile::folderPath()
{
    QString path = QFileInfo(dir.path()).absoluteFilePath();

    QCOMPARE(File::folderPath(path),        path);
    QCOMPARE(File::folderPath(path + "/a"), path);

    QCOMPARE(File::folderPath(File::fileUrl(path + "/a")), path);

    QCOMPARE(File::folderUrl(path + "/a"), File::fileUrl(path));
}

void TestControllerFile::toLocalFile()
{
    QCOMPARE(File::toLocalFile("qrc:/a"),    QString(":/a"));
    QCOMPARE(File::toLocalFile("file:///a"), QString("/a"));
    QCOMPARE(File::toLocalFile("/a"),        QString("/a"));

    QCOMPARE(File::toString("QRC:/a"),    QString(":/a"));
    QCOMPARE(File::toString("file:///a"), QString("file:///a"));

    // NOTE: This object has no QML context.
    QCOMPARE(File::resolvedUrl(this, "a"),  QString("a"));
    QCOMPARE(File::resolvedUrl(this, "/a"), QString("/a"));
}

void TestControllerFile::paths()
{
    QVERIFY(File::pathWritable ().isEmpty() == false);
    QVERIFY(File::pathDesktop  ().isEmpty() == false);
    QVERIFY(File::pathDocuments().isEmpty() == false);
    QVERIFY(File::pathDownloads().isEmpty() == false);
    QVERIFY(File::pathPictures ().isEmpty() == false);

    QVERIFY(QFile::exists(File::pathTemp()));
}

//-------------------------------------------------------------------------------------------------

void TestControllerFile::urlIs()
{
    QVERIFY(File::urlIsSky("http://omega.gg/a.sky?b"));
    QVERIFY(File::urlIsSky("a.skz"));
    QVERIFY(File::urlIsSky("a.png") == false);

    QVERIFY(File::urlIsSkz("a.zip"));
    QVERIFY(File::urlIsSkz("a.sky") == false);

    QVERIFY(File::urlIsImage("a.PNG"));
    QVERIFY(File::urlIsImage("image://a"));
    QVERIFY(File::urlIsImage("a.txt") == false);

    // NOTE: The extension has to match entirely.
    QVERIFY(File::extensionIsSky  ("skya") == false);
    QVERIFY(File::extensionIsSkz  ("askz") == false);
    QVERIFY(File::extensionIsImage("pngs") == false);

    QVERIFY(File::getFilterImage().contains("*.png"));
}

//-------------------------------------------------------------------------------------------------

void TestControllerFile::readAll()
{
    QString fileName = path("readAll");

    QVERIFY(File::exists   (fileName) == false);
    QVERIFY(File::tryAppend(fileName) == false);

    QVERIFY(File::readAll (fileName).isEmpty());
    QVERIFY(File::readFile(fileName).isEmpty());

    QVERIFY(File::writeFile(fileName, "text"));

    QVERIFY(File::exists   (fileName));
    QVERIFY(File::tryAppend(fileName));

    QCOMPARE(File::readAll (File::fileUrl(fileName)), QByteArray("text"));
    QCOMPARE(File::readFile(fileName),                QByteArray("text"));

    QBuffer buffer;

    buffer.setData("text");

    QVERIFY(File::readAll(&buffer).isEmpty());

    buffer.open(QIODevice::ReadOnly);

    QCOMPARE(File::readAll(&buffer), QByteArray("text"));
}

void TestControllerFile::writeFile()
{
    QString fileName = path("writeFile");

    QVERIFY(File::writeFile (fileName, "long text"));
    QVERIFY(File::writeFile (fileName, "text"));
    QVERIFY(File::appendFile(fileName, " b"));

    QCOMPARE(File::readFile(fileName), QByteArray("text b"));

    QVERIFY(File::writeFile (path("none/a"), "text") == false);
    QVERIFY(File::appendFile(path("none/a"), "text") == false);
}

void TestControllerFile::renameFile()
{
    QString fileName = path("renameFile");

    QVERIFY(File::writeFile(fileName, "text"));

    QVERIFY(File::renameFile(fileName, fileName + 'B'));

    QVERIFY(File::exists(fileName) == false);

    QCOMPARE(File::readFile(fileName + 'B'), QByteArray("text"));

    QVERIFY(File::renameFile(fileName, fileName + 'C') == false);
}

void TestControllerFile::copyFile()
{
    QString fileName = path("copyFile");

    QVERIFY(File::writeFile(fileName, "text"));

    QVERIFY(File::copyFile(fileName, fileName + 'B'));

    QCOMPARE(File::readFile(fileName + 'B'), QByteArray("text"));

    QVERIFY(File::copyFile(fileName, fileName + 'C', File::ReadOwner | File::WriteOwner));

    QCOMPARE(File::readFile(fileName + 'C'), QByteArray("text"));

    // NOTE: We never overwrite a file.
    QVERIFY(File::copyFile(fileName, fileName + 'B')                  == false);
    QVERIFY(File::copyFile(fileName, fileName + 'B', File::ReadOwner) == false);
}

void TestControllerFile::deleteFile()
{
    QString fileName = path("deleteFile");

    QVERIFY(File::writeFile(fileName, "text"));

    QVERIFY(File::deleteFile(fileName));

    QVERIFY(File::exists(fileName) == false);

    QVERIFY(File::deleteFile(fileName) == false);
}

void TestControllerFile::setPermissionFiles()
{
    QString folder = path("setPermissionFiles");

    QVERIFY(File::createPath(folder + "/a"));

    QString fileA = folder + "/a/a.txt";
    QString fileB = folder + "/b.png";

    QVERIFY(File::writeFile(fileA, "text"));
    QVERIFY(File::writeFile(fileB, "text"));

    QFile::setPermissions(fileA, QFile::ReadOwner);
    QFile::setPermissions(fileB, QFile::ReadOwner);

    File::setPermissionFiles(folder, QStringList() << "*.txt", File::WriteOwner);

    QVERIFY(QFile::permissions(fileA) & QFile::WriteOwner);

    QVERIFY((QFile::permissions(fileB) & QFile::WriteOwner) == 0);

    // NOTE Windows: A read only file can't be deleted with its folder.
    QFile::setPermissions(fileB, QFile::ReadOwner | QFile::WriteOwner);
}

//-------------------------------------------------------------------------------------------------

void TestControllerFile::createFolder()
{
    QString folder = path("createFolder");

    QVERIFY(File::createFolder(folder + "/a/b") == false);

    QVERIFY(File::createFolder(folder));
    QVERIFY(File::createPath  (folder + "/a/b"));

    QVERIFY(QFile::exists(folder + "/a/b"));

    QVERIFY(File::moveFolder(folder + "/a", folder + "/c"));

    QVERIFY(QFile::exists(folder + "/c/b"));
    QVERIFY(QFile::exists(folder + "/a") == false);
}

void TestControllerFile::deleteFolder()
{
    QString folder = path("deleteFolder");

    QVERIFY(File::createPath(folder + "/a"));

    QVERIFY(File::writeFile(folder + "/a/b", "text"));
    QVERIFY(File::writeFile(folder + "/c",   "text"));

    // NOTE: We only delete the files, so the folder is not empty.
    QVERIFY(File::deleteFolder(folder, false) == false);

    QVERIFY(QFile::exists(folder + "/a/b"));
    QVERIFY(QFile::exists(folder + "/c") == false);

    QVERIFY(File::deleteFolder(folder));

    QVERIFY(QFile::exists(folder) == false);

    QVERIFY(File::deleteFolder(folder) == false);
}

void TestControllerFile::deleteFolderContent()
{
    QString folder = path("deleteFolderContent");

    QVERIFY(File::deleteFolderContent(folder) == false);

    QVERIFY(File::createPath(folder + "/a"));

    QVERIFY(File::writeFile(folder + "/a/b", "text"));

    QVERIFY(File::deleteFolderContent(folder));

    QVERIFY(QFile::exists(folder));
    QVERIFY(QFile::exists(folder + "/a") == false);
}

void TestControllerFile::recursiveEntryInfoList()
{
    QString folder = path("recursiveEntryInfoList");

    QVERIFY(File::createPath(folder + "/a/b"));

    QVERIFY(File::writeFile(folder + "/a/c", "text"));

    // NOTE: This only returns the folders.
    QFileInfoList list = File::recursiveEntryInfoList(folder);

    QCOMPARE(list.count(), 2);

    QCOMPARE(list.at(0).fileName(), QString("a"));
    QCOMPARE(list.at(1).fileName(), QString("b"));
}

//-------------------------------------------------------------------------------------------------

void TestControllerFile::copyFiles_data()
{
    QTest::addColumn<bool>("asynchronous");

    QTest::newRow("synchronous")  << false;
    QTest::newRow("asynchronous") << true;
}

void TestControllerFile::copyFiles()
{
    QFETCH(bool, asynchronous);

    QString folder = path("copyFiles") + QString::number(asynchronous);

    QVERIFY(File::createPath(folder));

    QVERIFY(File::writeFile(folder + "/a.TXT", "text"));
    QVERIFY(File::writeFile(folder + "/b.png", "text"));

    QString output = folder + "/output";

    WControllerFileReply * reply = File::copyFiles(folder, output, "txt", asynchronous);

    if (asynchronous) QVERIFY(wait(reply));

    QCOMPARE(QDir(output).entryList(QDir::Files), QStringList() << "a.TXT");
}

void TestControllerFile::copyFolders_data()
{
    copyFiles_data();
}

void TestControllerFile::copyFolders()
{
    QFETCH(bool, asynchronous);

    QString folder = path("copyFolders") + QString::number(asynchronous);

    QVERIFY(File::createPath(folder + "/a/b"));

    QVERIFY(File::writeFile(folder + "/a/b/c", "text"));
    QVERIFY(File::writeFile(folder + "/a/d",   "text"));

    QString output = folder + "/output";

    WControllerFileReply * reply = File::copyFolders(folder + "/a", output, asynchronous);

    if (asynchronous) QVERIFY(wait(reply));

    QCOMPARE(File::readFile(output + "/b/c"), QByteArray("text"));
    QCOMPARE(File::readFile(output + "/d"),   QByteArray("text"));
}

//-------------------------------------------------------------------------------------------------

void TestControllerFile::generateQml_data()
{
    QTest::addColumn<QString>("defines");
    QTest::addColumn<QString>("input");
    QTest::addColumn<QString>("result");

    QString elif = "//#A\na\n//#ELIF B\nb\n//#ELSE\nc\n//#END\nd";

    QTest::newRow("text") << "" << "a\n\nb" << "a\n\nb\n";

    QTest::newRow("if")   << "A" << "a\n//#A\nb\n//#END\nc" << "a\nb\nc\n";
    QTest::newRow("skip") << ""  << "a\n//#A\nb\n//#END\nc" << "a\nc\n";

    QTest::newRow("elif A")    << "A"   << elif << "a\nd\n";
    QTest::newRow("elif B")    << "B"   << elif << "b\nd\n";
    QTest::newRow("elif both") << "A B" << elif << "a\nd\n";
    QTest::newRow("elif else") << "C"   << elif << "c\nd\n";

    QTest::newRow("not")     << "B"    << "//#!A\na\n//#END"  << "a\n";
    QTest::newRow("not A")   << "A"    << "//#!A\na\n//#END"  << "";
    QTest::newRow("and")     << "A B"  << "//#A+B\na\n//#END" << "a\n";
    QTest::newRow("and A")   << "A"    << "//#A+B\na\n//#END" << "";
    QTest::newRow("or")      << "B"    << "//#A:B\na\n//#END" << "a\n";
    QTest::newRow("star")    << "QT_6" << "//#QT_*\na\n//#END" << "a\n";
    QTest::newRow("star no") << "A"    << "//#QT_*\na\n//#END" << "";

    QString nested = "//#A\na\n//#B\nb\n//#ELSE\nc\n//#END\nd\n"
                     "//#ELSE\n//#B\ne\n//#END\nf\n//#END\ng";

    QTest::newRow("nested")     << ""    << nested << "f\ng\n";
    QTest::newRow("nested A")   << "A"   << nested << "a\nc\nd\ng\n";
    QTest::newRow("nested B")   << "B"   << nested << "e\nf\ng\n";
    QTest::newRow("nested A B") << "A B" << nested << "a\nb\nd\ng\n";
}

void TestControllerFile::generateQml()
{
    QFETCH(QString, defines);
    QFETCH(QString, input);
    QFETCH(QString, result);

    QString fileName = path("generateQml");

    QVERIFY(File::writeFile(fileName, input.toUtf8()));

    QCOMPARE(File::generateQml(fileName, defines.split(' ')), result);
}

void TestControllerFile::writeQml()
{
    QString fileName = path("writeQml");

    QVERIFY(File::generateQml(fileName, QStringList()).isEmpty());

    QVERIFY(File::writeQml(fileName, fileName + 'B') == false);

    QVERIFY(File::writeFile(fileName, "//#A\na\n//#END"));

    QVERIFY(File::writeQml(fileName, fileName + 'B', QStringList() << "A"));

    QCOMPARE(File::readFile(fileName + 'B'), QByteArray("a\n"));
}

//-------------------------------------------------------------------------------------------------

void TestControllerFile::startFiles()
{
    QString fileName = path("startFiles");

    QVERIFY(wait(wControllerFile->startWriteFile (fileName, "a")));
    QVERIFY(wait(wControllerFile->startAppendFile(fileName, "b")));

    QCOMPARE(File::readFile(fileName), QByteArray("ab"));

    QVERIFY(wait(wControllerFile->startRenameFile(fileName,       fileName + 'B')));
    QVERIFY(wait(wControllerFile->startCopyFile  (fileName + 'B', fileName + 'C')));

    QVERIFY(File::exists(fileName) == false);

    QCOMPARE(File::readFile(fileName + 'C'), QByteArray("ab"));

    QVERIFY(wait(wControllerFile->startDeleteFile(fileName + 'C')));

    QVERIFY(File::exists(fileName + 'C') == false);

    wControllerFile->waitActions();
}

void TestControllerFile::startFolders()
{
    QString folder = path("startFolders");

    // NOTE: The actions run in the order we start them.
    wControllerFile->startCreateFolder(folder);

    QVERIFY(wait(wControllerFile->startCreatePath(folder + "/a/b")));

    QVERIFY(QFile::exists(folder + "/a/b"));

    QVERIFY(wait(wControllerFile->startDeleteFolderContent(folder)));

    QVERIFY(QFile::exists(folder));
    QVERIFY(QFile::exists(folder + "/a") == false);

    QVERIFY(wait(wControllerFile->startDeleteFolder(folder)));

    QVERIFY(QFile::exists(folder) == false);
}

void TestControllerFile::startEmpty()
{
    QStringList list;

    QStringList names = QStringList() << "a";

    QVERIFY(wControllerFile->startWriteFiles (list, QList<QByteArray>()) == NULL);
    QVERIFY(wControllerFile->startAppendFiles(list, QList<QByteArray>()) == NULL);

    QVERIFY(wControllerFile->startRenameFiles(names, list) == NULL);
    QVERIFY(wControllerFile->startCopyFiles  (names, list) == NULL);

    QVERIFY(wControllerFile->startDeleteFiles         (list) == NULL);
    QVERIFY(wControllerFile->startCreateFolders       (list) == NULL);
    QVERIFY(wControllerFile->startDeleteFolders       (list) == NULL);
    QVERIFY(wControllerFile->startDeleteFoldersContent(list) == NULL);
    QVERIFY(wControllerFile->startCreatePaths         (list) == NULL);
}

//-------------------------------------------------------------------------------------------------

void TestControllerFile::startWriteJson_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<bool>   ("values");
    QTest::addColumn<bool>   ("ok");

    QTest::newRow("text")    << "{\"a\": 1}" << false << true;
    QTest::newRow("values")  << "{\"a\": 1}" << true  << true;
    QTest::newRow("empty")   << "{ }"        << true  << true;
    QTest::newRow("invalid") << "a"          << true  << false;
}

void TestControllerFile::startWriteJson()
{
    QFETCH(QString, text);
    QFETCH(bool,    values);
    QFETCH(bool,    ok);

    QString fileName = path("startWriteJson");

    QVariantMap map;

    if (values) map.insert("key", QVariantList() << "value");

    QSignalSpy spy(wControllerFile,
                   SIGNAL(jsonWritten(int, bool, const QString &, const QVariantMap &)));

    int id = wControllerFile->startWriteJson(fileName, text, map);

    QVERIFY(spy.wait());

    QCOMPARE(spy.first().at(0).toInt (), id);
    QCOMPARE(spy.first().at(1).toBool(), ok);

    if (ok == false) return;

    QByteArray data = File::readFile(fileName);

    QCOMPARE(spy.first().at(2).toString(), QString(data));

    QVariantMap json = QJsonDocument::fromJson(data).toVariant().toMap();

    QCOMPARE(json.contains("a"), text.contains("a"));

    if (values == false) return;

    QByteArray value = json.value("key").toByteArray();

    QCOMPARE(WUnzipper::extractBase64(value), QByteArray("[\"value\"]"));

    QCOMPARE(spy.first().at(3).toMap().value("key").toByteArray(), value);
}

//-------------------------------------------------------------------------------------------------

void TestControllerFile::properties_data()
{
    QTest::addColumn<QByteArray>("name");
    QTest::addColumn<QVariant>  ("value");
    QTest::addColumn<QByteArray>("signal");

    QTest::newRow("log")             << QByteArray("log")             << QVariant("a")
                                     << QByteArray("logChanged(const QString &)");
    QTest::newRow("pathStorage")     << QByteArray("pathStorage")     << QVariant("a")
                                     << QByteArray("pathStorageChanged()");
    QTest::newRow("watcherInterval") << QByteArray("watcherInterval") << QVariant(10)
                                     << QByteArray("watcherIntervalChanged()");
    QTest::newRow("maxLog")          << QByteArray("maxLog")          << QVariant(10)
                                     << QByteArray("maxLogChanged()");
}

void TestControllerFile::properties()
{
    QFETCH(QByteArray, name);
    QFETCH(QVariant,   value);
    QFETCH(QByteArray, signal);

    QSignalSpy spy(wControllerFile, '2' + signal);

    QVariant old = wControllerFile->property(name);

    wControllerFile->setProperty(name, value);
    wControllerFile->setProperty(name, value);

    QCOMPARE(wControllerFile->property(name), value);

    // NOTE: The signal is only emitted when the value changes.
    QCOMPARE(spy.count(), 1);

    wControllerFile->setProperty(name, old);

    QCOMPARE(wControllerFile->property(name), old);

    QCOMPARE(wControllerFile->pathLog(), wControllerFile->pathStorage() + "/log.txt");
}

//-------------------------------------------------------------------------------------------------
// Benchmarks
//-------------------------------------------------------------------------------------------------

void TestControllerFile::benchGenerateQml()
{
    QString fileName = path("benchGenerateQml");

    QByteArray data = QByteArray("a\n//#A\nb\n//#ELSE\nc\n//#END\n").repeated(100);

    QVERIFY(File::writeFile(fileName, data));

    QStringList defines = QStringList() << "B";

    QBENCHMARK
    {
        File::generateQml(fileName, defines);
    }
}

W_TEST(TestControllerFile)

#include "TestControllerFile.moc"
