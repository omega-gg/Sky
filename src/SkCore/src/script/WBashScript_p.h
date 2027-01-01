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

#ifndef WBASHSCRIPT_P_H
#define WBASHSCRIPT_P_H

/*  W A R N I N G
    -------------

    This file is not part of the Sk API. It exists purely as an
    implementation detail. This header file may change from version to
    version without notice, or even be removed.

    We mean it.
*/

// Qt includes
#include <QProcess>

// Private includes
#include <private/Sk_p>

#ifndef SK_NO_BASHSCRIPT

#ifdef Q_OS_UNIX

//-------------------------------------------------------------------------------------------------
// WBashProcess
//-------------------------------------------------------------------------------------------------

class SK_CORE_EXPORT WBashProcess : public QProcess
{
public:
    WBashProcess();

#ifdef QT_OLD
protected:
    void setupChildProcess();
#endif
};

#endif

//-------------------------------------------------------------------------------------------------
// WBashScriptPrivate
//-------------------------------------------------------------------------------------------------

class SK_CORE_EXPORT WBashScriptPrivate : public WPrivate
{
public:
    WBashScriptPrivate(WBashScript * p);

    /* virtual */ ~WBashScriptPrivate();

    void init();

public: // Functions
    void applyRunning(bool running);

#if defined(Q_OS_WIN) && defined(QT_NEW)
    void applyJob();
#endif

    void terminate();

public: // Slots
    void onFinished(int exitCode, QProcess::ExitStatus exitStatus);

    void onOutput     ();
    void onOutputError();

public: // Variables
#ifdef Q_OS_UNIX
    WBashProcess process;
#else
    QProcess process;
#endif

    bool running;

    QString pathBash;

    bool loginEnabled;

#ifdef Q_OS_WIN
    QString environment;
#endif

#if defined(Q_OS_WIN) && defined(QT_NEW)
    Qt::HANDLE job;
#endif

    QString output;
    QString outputError;

protected:
    W_DECLARE_PUBLIC(WBashScript)
};

#endif // SK_NO_BASHSCRIPT
#endif // WBASHSCRIPT_P_H
