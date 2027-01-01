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

#include "WBashScript.h"

#ifndef SK_NO_SCRIPTBASH

// Qt includes
#include <QCoreApplication>
#include <QFileInfo>
#ifdef Q_OS_WIN
#include <QDir>
#elif defined(Q_OS_UNIX) && defined(QT_NEW)
#include <unistd.h>
#include <signal.h>
#endif
#ifdef QT_OLD
#include <QDebug>
#endif

// Sk includes
#include <WControllerApplication>

// Windows includes
#if defined(Q_OS_WIN) && defined(QT_NEW)
#include <qt_windows.h>
#endif

#ifdef Q_OS_UNIX

//=================================================================================================
// WBashProcess
//=================================================================================================

WBashProcess::WBashProcess()
{
#if defined(Q_OS_UNIX) && defined(QT_6)
    // NOTE unix: Run bash in its own session so it becomes a process-group leader (pgid == pid).
    //            This lets terminate kill the whole tree via killpg, like taskkill /T does on
    //            Windows.
    setChildProcessModifier([]() { setsid(); });
#endif
}

#ifdef QT_OLD
void WBashProcess::setupChildProcess() { setsid(); }
#endif

#endif // Q_OS_UNIX

//=================================================================================================
// WBashScriptPrivate
//=================================================================================================

WBashScriptPrivate::WBashScriptPrivate(WBashScript * p) : WPrivate(p) {}

/* virtual */ WBashScriptPrivate::~WBashScriptPrivate()
{
    if (running) terminate();

#if defined(Q_OS_WIN) && defined(QT_NEW)
    if (job) CloseHandle(job);
#endif
}

void WBashScriptPrivate::init()
{
    running = false;

    loginEnabled = true;

#if defined(Q_OS_WIN) && defined(QT_NEW)
    job = NULL;
#endif
}

//-------------------------------------------------------------------------------------------------
// Private functions
//-------------------------------------------------------------------------------------------------

void WBashScriptPrivate::applyRunning(bool running)
{
    Q_Q(WBashScript);

    this->running = running;

    emit q->runningChanged();
}

#if defined(Q_OS_WIN) && defined(QT_NEW)

void WBashScriptPrivate::applyJob()
{
    // NOTE windows: Git bash starts its commands through the msys runtime, from processes that do
    //               not stay their parents, so taskkill /T misses them. A job holds every process
    //               started under it whatever its parent, so ending the job ends them all, like
    //               killpg does on unix.
    if (job == NULL)
    {
        job = CreateJobObject(NULL, NULL);

        if (job == NULL) return;

        JOBOBJECT_EXTENDED_LIMIT_INFORMATION info = {};

        info.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;

        SetInformationJobObject(job, JobObjectExtendedLimitInformation, &info, sizeof(info));
    }

    HANDLE handle = OpenProcess(PROCESS_SET_QUOTA | PROCESS_TERMINATE, FALSE,
                                process.processId());

    if (handle == NULL) return;

    AssignProcessToJobObject(job, handle);

    CloseHandle(handle);
}

#endif

void WBashScriptPrivate::terminate()
{
#if defined(Q_OS_WIN) && defined(QT_NEW)
    if (job)
    {
        TerminateJobObject(job, 1);
    }
    else process.terminate();
#elif defined(Q_OS_UNIX) && defined(QT_NEW)
    qint64 id = process.processId();

    if (id > 0)
    {
        // NOTE unix: Terminate bash and all its child processes.
        killpg(static_cast<pid_t> (id), SIGTERM);
    }
    else process.terminate();
#else
    process.terminate();
#endif

    if (process.waitForFinished(1000) == false)
    {
        if (process.waitForFinished(2000) == false)
        {
#if defined(Q_OS_UNIX) && defined(QT_NEW)
            if (id > 0)
            {
                killpg(static_cast<pid_t> (id), SIGKILL);
            }
            else process.kill();
#else
            process.kill();
#endif

            process.waitForFinished(1000);
        }
    }
}

//-------------------------------------------------------------------------------------------------
// Private slots
//-------------------------------------------------------------------------------------------------

void WBashScriptPrivate::onFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    if (running == false) return;

    Q_Q(WBashScript);

    QObject::disconnect(&process, 0, q, 0);

    onOutput     ();
    onOutputError();

    applyRunning(false);

    WBashScriptResult result(exitCode == 0 && exitStatus == QProcess::NormalExit);

    result.output      = output;
    result.outputError = outputError;

    emit q->finished(result);
}

void WBashScriptPrivate::onOutput()
{
    QByteArray data = process.readAllStandardOutput();

    if (data.isEmpty()) return;

    output.append(data);

#ifdef Q_OS_WIN
    while (data.endsWith('\n') || data.endsWith('\r')) data.chop(1);
#else
    while (data.endsWith('\n')) data.chop(1);
#endif

#ifdef QT_4
    qDebug().nospace() << QString::fromUtf8(data);
#else
    qDebug().noquote().nospace() << QString::fromUtf8(data);
#endif
}

void WBashScriptPrivate::onOutputError()
{
    QByteArray data = process.readAllStandardError();

    if (data.isEmpty()) return;

    outputError.append(data);

#ifdef Q_OS_WIN
    while (data.endsWith('\n') || data.endsWith('\r')) data.chop(1);
#else
    while (data.endsWith('\n')) data.chop(1);
#endif

#ifdef QT_4
    qDebug().nospace() << QString::fromUtf8(data);
#else
    qDebug().noquote().nospace() << QString::fromUtf8(data);
#endif
}

//=================================================================================================
// WBashScript
//=================================================================================================

/* explicit */ WBashScript::WBashScript(QObject * parent)
    : QObject(parent), WPrivatable(new WBashScriptPrivate(this))
{
    Q_D(WBashScript); d->init();
}

//-------------------------------------------------------------------------------------------------
// Interface
//-------------------------------------------------------------------------------------------------

/* Q_INVOKABLE */ WBashScriptResult WBashScript::run(const QString     & fileName,
                                                     const QStringList & arguments,
                                                     bool                asynchronous)
{
    Q_D(WBashScript);

    if (d->running == false)
    {
        d->output      = QString();
        d->outputError = QString();
    }
    else stop();

    if (d->pathBash.isEmpty())
    {
        setPathBash(findBash());
    }

    if (QFile::exists(fileName) == false)
    {
        qWarning("WBashScript::run: fileName %s does not exist.", fileName.C_STR);

        return WBashScriptResult();
    }

#ifdef Q_OS_WIN
    QString command = quote(QDir::fromNativeSeparators(fileName));
#else
    QString command = quote(fileName);
#endif

    foreach (const QString & string, arguments)
    {
        command.append(' ' + quote(string));
    }

    QStringList list;

    if (d->loginEnabled) list.append("-lc");
    else                 list.append("-c");

    list.append(command);

#ifndef QT_4
    d->process.setProgram(d->pathBash);

    d->process.setArguments(list);
#endif

    connect(&(d->process), SIGNAL(readyReadStandardOutput()), this, SLOT(onOutput     ()));
    connect(&(d->process), SIGNAL(readyReadStandardError ()), this, SLOT(onOutputError()));

    d->process.setWorkingDirectory(QFileInfo(fileName).absolutePath());

#ifdef Q_OS_WIN
    if (d->environment.isEmpty() == false)
    {
        QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();

        environment.insert("PATH", d->environment + environment.value("PATH"));

        d->process.setProcessEnvironment(environment);
    }
#endif

    if (asynchronous)
    {
        connect(&(d->process), SIGNAL(finished(int, QProcess::ExitStatus)),
                this,          SLOT(onFinished(int, QProcess::ExitStatus)));

#ifdef QT_4
        d->process.start(d->pathBash, list);
#else
        d->process.start();

#ifdef Q_OS_WIN
        d->applyJob();
#endif
#endif

        d->applyRunning(true);

        return WBashScriptResult(true);
    }
    else
    {
#ifdef QT_4
        d->process.start(d->pathBash, list);
#else
        d->process.start();

#ifdef Q_OS_WIN
        d->applyJob();
#endif
#endif

        d->applyRunning(true);

        if (d->process.waitForStarted() == false)
        {
            QObject::disconnect(&(d->process), 0, this, 0);

            d->applyRunning(false);

            return WBashScriptResult();
        }

        QEventLoop loop;

        connect(&(d->process), SIGNAL(finished(int, QProcess::ExitStatus)), &loop, SLOT(quit()));

        connect(sk, SIGNAL(aboutToQuit()), &loop, SLOT(quit()));

        while (d->process.state() != QProcess::NotRunning)
        {
            loop.exec();

            if (sk->isQuitting())
            {
                QObject::disconnect(&(d->process), 0, this, 0);

                d->terminate();

                d->applyRunning(false);

                return WBashScriptResult();
            }
        }

        /*while (d->process.state() != QProcess::NotRunning)
        {
            QCoreApplication::processEvents();

            if (sk->isQuitting())
            {
                QObject::disconnect(&(d->process), 0, this, 0);

                return WBashScriptResult();
            }
        }*/

        QObject::disconnect(&(d->process), 0, this, 0);

        d->applyRunning(false);

        d->onOutput     ();
        d->onOutputError();

        WBashScriptResult result(d->process.exitCode() == 0
                                 &&
                                 d->process.exitStatus() == QProcess::NormalExit);

        result.output      = d->output;
        result.outputError = d->outputError;

        return result;
    }
}

/* Q_INVOKABLE */ void WBashScript::stop()
{
    Q_D(WBashScript);

    if (d->running == false) return;

    disconnect(&(d->process), 0, this, 0);

    d->terminate();

    d->applyRunning(false);

    d->output      = QString();
    d->outputError = QString();
}

//-------------------------------------------------------------------------------------------------
// Static functions
//-------------------------------------------------------------------------------------------------

/* Q_INVOKABLE static */ QString WBashScript::findBash()
{
    QString environment = QString::fromLocal8Bit(qgetenv("SKY_PATH_BASH"));

    if (environment.isEmpty() == false)
    {
        return environment;
    }

#ifdef Q_OS_WIN
    QStringList list;

    list.append("C:/Program Files/Git/usr/bin/bash.exe");
    list.append("C:/Program Files/Git/bin/bash.exe");
    list.append("C:/Program Files (x86)/Git/usr/bin/bash.exe");
    list.append("C:/Program Files (x86)/Git/bin/bash.exe");

    foreach (const QString & string, list)
    {
        if (QFile::exists(string)) return string;
    }

    return "bash.exe";
#elif defined(Q_OS_MACOS)
    QStringList list;

    list.append("/opt/homebrew/bin/bash");
    list.append("/usr/local/bin/bash");
    list.append("/bin/bash");

    foreach (const QString & string, list)
    {
        if (QFile::exists(string)) return string;
    }

    return "bash";
#elif defined(Q_OS_LINUX)
    QStringList list;

    list.append("/usr/bin/bash");
    list.append("/bin/bash");

    foreach (const QString & string, list)
    {
        if (QFile::exists(string)) return string;
    }

    return "bash";
#else
    return "bash";
#endif
}

/* Q_INVOKABLE static */ QString WBashScript::quote(const QString & string)
{
    QString result = string;

    result.replace('\'', "'\"'\"'");

    return "'" + result + "'";
}

/* Q_INVOKABLE static */ QVariantMap WBashScript::resultToMap(const WBashScriptResult & result)
{
    QVariantMap map;

    map.insert("ok", result.ok);

    map.insert("output",      result.output);
    map.insert("outputError", result.outputError);

    return map;
}

//-------------------------------------------------------------------------------------------------
// Properties
//-------------------------------------------------------------------------------------------------

bool WBashScript::isRunning() const
{
    Q_D(const WBashScript); return d->running;
}

QString WBashScript::pathBash() const
{
    Q_D(const WBashScript); return d->pathBash;
}

void WBashScript::setPathBash(const QString & path)
{
    Q_D(WBashScript);

    if (d->pathBash == path) return;

    d->pathBash = path;

#ifdef Q_OS_WIN
    if (path.contains("usr/bin/bash.exe"))
    {
        QString pathUser = d->pathBash;

        pathUser.remove("/bash.exe");

        QString pathMingw = pathUser;

        pathMingw.replace("usr/", "mingw64/");

        if (QFile::exists(pathMingw))
        {
             d->environment = pathMingw + ";" + pathUser + ";";
        }
        else d->environment = QString();
    }
    else d->environment = QString();
#endif

    emit pathBashChanged();
}

bool WBashScript::loginEnabled() const
{
    Q_D(const WBashScript); return d->loginEnabled;
}

void WBashScript::setLoginEnabled(bool enabled)
{
    Q_D(WBashScript);

    if (d->loginEnabled == enabled) return;

    d->loginEnabled = enabled;

    emit loginEnabledChanged();
}

#endif // SK_NO_SCRIPTBASH
