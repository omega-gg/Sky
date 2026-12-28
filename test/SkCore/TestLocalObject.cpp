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
#include <WLocalObject>
#include <WAbstractThreadAction>
#include <WControllerFile>

// Test includes
#include <Test.h>

//-------------------------------------------------------------------------------------------------
// ActionSave
//-------------------------------------------------------------------------------------------------

class ActionSave : public WAbstractThreadAction
{
    Q_OBJECT

protected: // WAbstractThreadAction implementation
    /* virtual */ bool run()
    {
        return WControllerFile::writeFile(path, "text");
    }

protected: // WAbstractThreadAction reimplementation
    /* virtual */ WAbstractThreadReply * createReply() const
    {
        return new WLocalObjectReplySave(object);
    }

public: // Variables
    WLocalObject * object;

    QString path;
};

//-------------------------------------------------------------------------------------------------
// ActionLoad
//-------------------------------------------------------------------------------------------------

class ActionLoad : public ActionSave
{
    Q_OBJECT

protected: // ActionSave reimplementation
    /* virtual */ bool run()
    {
        return (WControllerFile::readFile(path) == "text");
    }

    /* virtual */ WAbstractThreadReply * createReply() const
    {
        return new WLocalObjectReplyLoad(object);
    }
};

//-------------------------------------------------------------------------------------------------
// Object
//-------------------------------------------------------------------------------------------------

class Object : public WLocalObject
{
    Q_OBJECT

public:
    Object(const QString & path, int id = 1)
    {
        this->path = path;

        setId(id);

        setSaveEnabled(true);
    }

public: // WLocalObject reimplementation
    /* virtual */ QString getParentPath() const
    {
        return path;
    }

protected: // WLocalObject reimplementation
    /* virtual */ WAbstractThreadAction * onSave(const QString & path)
    {
        return create(new ActionSave, path);
    }

    /* virtual */ WAbstractThreadAction * onLoad(const QString & path)
    {
        return create(new ActionLoad, path);
    }

    /* virtual */ bool hasFolder() const
    {
        return true;
    }

private: // Functions
    WAbstractThreadAction * create(ActionSave * action, const QString & path)
    {
        action->object = this;
        action->path   = path;

        return action;
    }

public: // Variables
    QString path;

    // NOTE: This function is protected.
    using WLocalObject::setBlocked;
};

//-------------------------------------------------------------------------------------------------
// TestLocalObject
//-------------------------------------------------------------------------------------------------

class TestLocalObject : public QObject
{
    Q_OBJECT

private slots:
    void init();

    void cleanup();

    void setId();
    void paths();

    void save_data();
    void save();

    void saveInvalid();
    void saveTwice  ();
    void abortSave  ();

    void load_data();
    void load();

    void loadInvalid();
    void abortLoad  ();

    void deleteFile_data();
    void deleteFile();

    void deleteLock  ();
    void deleteSaving();
    void deleteReused();
    void deleteBlock ();
    void deleteNew   ();

    void abortAndDelete();

private: // Functions
    bool isDeleted(const QPointer<Object> & object) const;

private: // Variables
    QTemporaryDir * dir;

    QString path;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

bool TestLocalObject::isDeleted(const QPointer<Object> & object) const
{
    QCoreApplication::sendPostedEvents(NULL, QEvent::DeferredDelete);

    return object.isNull();
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestLocalObject::init()
{
    dir = new QTemporaryDir;

    // NOTE: The object has to create this path.
    path = dir->path() + "/a/b";
}

void TestLocalObject::cleanup()
{
    delete dir;
}

//-------------------------------------------------------------------------------------------------

void TestLocalObject::setId()
{
    WLocalObject object;

    QSignalSpy spy       (&object, SIGNAL(idChanged()));
    QSignalSpy spyEnabled(&object, SIGNAL(saveEnabledChanged()));

    QCOMPARE(object.id(), -1);

    QVERIFY(object.isDefault());

    // NOTE: The id can only be set once.
    object.setId(1);
    object.setId(2);

    QCOMPARE(object.id(), 1);

    QCOMPARE(spy.count(), 1);

    QVERIFY(object.saveEnabled() == false);

    object.setSaveEnabled(true);
    object.setSaveEnabled(true);

    QVERIFY(object.saveEnabled());

    QCOMPARE(spyEnabled.count(), 1);

    // NOTE: The default object does not support these.
    QVERIFY(object.save(true) == false);
    QVERIFY(object.load(true) == false);

    QVERIFY(object.isSaving() == false);
}

void TestLocalObject::paths()
{
    WLocalObject object;

    object.setId(1);

    QString path = wControllerFile->pathStorage();

    QCOMPARE(object.getParentPath(), path);
    QCOMPARE(object.getFilePath  (), path + "/1.xml");
    QCOMPARE(object.getFolderPath(), path + "/1");

    QCOMPARE(object.pathFileFromId  (2), path + "/2.xml");
    QCOMPARE(object.pathFolderFromId(2), path + "/2");
    QCOMPARE(object.pathChildFile   (2), path + "/1/2.xml");
    QCOMPARE(object.pathChildFolder (2), path + "/1/2");
}

//-------------------------------------------------------------------------------------------------

void TestLocalObject::save_data()
{
    QTest::addColumn<bool>("instant");

    QTest::newRow("thread")  << false;
    QTest::newRow("instant") << true;
}

void TestLocalObject::save()
{
    QFETCH(bool, instant);

    Object object(path);

    QSignalSpy spy          (&object, SIGNAL(saved()));
    QSignalSpy spyProcessing(&object, SIGNAL(processingChanged()));

    if (instant)
    {
        QVERIFY(object.save(true));
    }
    else
    {
        QVERIFY(object.saveNow());

        QVERIFY(object.isSaving    ());
        QVERIFY(object.isProcessing());
        QVERIFY(object.isLocked    ());

        QVERIFY(spy.wait());
    }

    QCOMPARE(spy          .count(), 1);
    QCOMPARE(spyProcessing.count(), 2);

    QVERIFY(object.isSaving    () == false);
    QVERIFY(object.isProcessing() == false);
    QVERIFY(object.isLocked    () == false);

    QVERIFY(object.isLoaded());

    QCOMPARE(WControllerFile::readAll(object.getFilePath()), QByteArray("text"));

    QVERIFY(QFile::exists(object.getFolderPath()));
}

void TestLocalObject::saveInvalid()
{
    Object object(path, -1);

    QVERIFY(object.save(true) == false);
    QVERIFY(object.load(true) == false);

    object.setId(1);

    object.setSaveEnabled(false);

    QVERIFY(object.save(true) == false);

    QVERIFY(QFile::exists(object.getFilePath()) == false);
}

void TestLocalObject::saveTwice()
{
    Object object(path);

    QSignalSpy spy(&object, SIGNAL(saved()));

    // NOTE: Several calls give a single save.
    QVERIFY(object.save(false, 1));
    QVERIFY(object.save(false, 1));

    QVERIFY(spy.wait());

    QVERIFY(object.isSaving() == false);

    QCOMPARE(spy.count(), 1);
}

void TestLocalObject::abortSave()
{
    Object object(path);

    QVERIFY(object.save());

    QVERIFY(object.isSaving());

    object.abortSave();

    QVERIFY(object.isSaving() == false);

    QVERIFY(QFile::exists(object.getFilePath()) == false);
}

//-------------------------------------------------------------------------------------------------

void TestLocalObject::load_data()
{
    QTest::addColumn<bool>      ("instant");
    QTest::addColumn<QByteArray>("data");
    QTest::addColumn<int>       ("state");

    QTest::newRow("thread")          << false << QByteArray("text") << (int) Object::Loaded;
    QTest::newRow("instant")         << true  << QByteArray("text") << (int) Object::Loaded;
    QTest::newRow("thread failure")  << false << QByteArray("none") << (int) Object::Default;
    QTest::newRow("instant failure") << true  << QByteArray("none") << (int) Object::Default;
}

void TestLocalObject::load()
{
    QFETCH(bool,       instant);
    QFETCH(QByteArray, data);
    QFETCH(int,        state);

    Object object(path);

    object.createPath();

    QVERIFY(WControllerFile::writeFile(object.getFilePath(), data));

    QSignalSpy spy(&object, SIGNAL(loaded()));

    QVERIFY(object.load(instant));

    if (instant == false)
    {
        QVERIFY(object.isLoading   ());
        QVERIFY(object.isProcessing());

        QVERIFY(object.load() == false);

        QVERIFY(spy.wait());
    }

    QCOMPARE(spy.count(), 1);

    QCOMPARE((int) object.state(), state);

    QVERIFY(object.isProcessing() == false);
}

void TestLocalObject::loadInvalid()
{
    Object object(path);

    // NOTE: The file does not exist.
    QVERIFY(object.load() == false);

    QVERIFY(object.isDefault());

    QVERIFY(object.save(true));

    // NOTE: The object is already loaded.
    QVERIFY(object.load() == false);
}

void TestLocalObject::abortLoad()
{
    Object object(path);

    object.createPath();

    QVERIFY(WControllerFile::writeFile(object.getFilePath(), "text"));

    QSignalSpy spy(&object, SIGNAL(loaded()));

    QVERIFY(object.load());

    object.abortAll();

    QCOMPARE(spy.count(), 1);

    QVERIFY(object.isDefault());

    // NOTE: The object can load again.
    QVERIFY(object.load(true));

    QVERIFY(object.isLoaded());
}

//-------------------------------------------------------------------------------------------------

void TestLocalObject::deleteFile_data()
{
    save_data();
}

void TestLocalObject::deleteFile()
{
    QFETCH(bool, instant);

    Object object(path);

    QVERIFY(object.save(true));

    QString file   = object.getFilePath  ();
    QString folder = object.getFolderPath();

    object.deleteFileAndFolder(instant);

    QTRY_VERIFY(QFile::exists(file)   == false);
    QTRY_VERIFY(QFile::exists(folder) == false);

    // NOTE: The file and the folder are created again.
    QVERIFY(object.save(true));

    QVERIFY(QFile::exists(file));
    QVERIFY(QFile::exists(folder));
}

//-------------------------------------------------------------------------------------------------

void TestLocalObject::deleteLock()
{
    QPointer<Object> object = new Object(path);

    QVERIFY(object->save(true));

    QSignalSpy spy(object, SIGNAL(lockCountChanged()));

    object->addDeleteLock();
    object->addDeleteLock();

    QCOMPARE(object->lockCount(), 2);

    QVERIFY(object->isLocked());

    QVERIFY(object->tryDelete() == false);

    QCOMPARE(object->lockCount(), 1);

    object->clearDeleteLock();

    QCOMPARE(object->lockCount(), 0);

    QCOMPARE(spy.count(), 4);

    QVERIFY(object->isLocked() == false);

    QVERIFY(isDeleted(object) == false);

    QVERIFY(object->tryDelete());

    QVERIFY(isDeleted(object));
}

void TestLocalObject::deleteSaving()
{
    QPointer<Object> object = new Object(path);

    QString file = object->getFilePath();

    QVERIFY(object->saveNow());

    QVERIFY(object->tryDelete());

    QVERIFY(isDeleted(object) == false);

    // NOTE: The object is deleted once it's saved.
    QTRY_VERIFY(object.isNull());

    QCOMPARE(WControllerFile::readAll(file), QByteArray("text"));
}

void TestLocalObject::deleteReused()
{
    QPointer<Object> object = new Object(path);

    QVERIFY(object->saveNow());

    QVERIFY(object->tryDelete());

    // NOTE: We take the object over while it's saving.
    object->addDeleteLock();

    QCOMPARE(object->lockCount(), 0);

    QSignalSpy spy(object, SIGNAL(saved()));

    QVERIFY(spy.wait());

    QVERIFY(isDeleted(object) == false);

    QVERIFY(object->tryDelete());

    QVERIFY(isDeleted(object));
}

void TestLocalObject::deleteBlock()
{
    QPointer<Object> object = new Object(path);

    object->setBlocked(true);

    QVERIFY(object->tryDelete());

    QVERIFY(isDeleted(object) == false);

    object->setBlocked(false);

    QVERIFY(isDeleted(object));
}

void TestLocalObject::deleteNew()
{
    QPointer<Object> object = new Object(path);

    QVERIFY(object->tryDelete());

    // FIXME: The object is locked until it's saved, loaded or locked once.
    QEXPECT_FAIL("", "New object", Continue);

    QVERIFY(isDeleted(object));

    delete object;
}

void TestLocalObject::abortAndDelete()
{
    QPointer<Object> object = new Object(path);

    QVERIFY(object->save());

    object->abortAndDelete();

    QVERIFY(isDeleted(object));

    QVERIFY(QFile::exists(path + "/1.xml") == false);
}

W_TEST(TestLocalObject)

#include "TestLocalObject.moc"
