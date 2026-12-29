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

#ifndef TESTMODEL_H
#define TESTMODEL_H

// Qt includes
#include <QAbstractItemModel>
#include <QSignalSpy>

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

// NOTE: This returns the values of a role, for each row.
inline QString modelText(const QAbstractItemModel & model, int role)
{
    QStringList list;

    for (int i = 0; i < model.rowCount(); i++)
    {
        list.append(model.data(model.index(i, 0), role).toString());
    }

    return list.join(' ');
}

// NOTE: This returns the rows that changed since the last time.
inline QString modelChanges(QSignalSpy * spy)
{
    QStringList list;

    for (int i = 0; i < spy->count(); i++)
    {
        int first = spy->at(i).at(0).toModelIndex().row();
        int last  = spy->at(i).at(1).toModelIndex().row();

        list.append(QString("%1-%2").arg(first).arg(last));
    }

    spy->clear();

    return list.join(' ');
}

#endif // TESTMODEL_H
