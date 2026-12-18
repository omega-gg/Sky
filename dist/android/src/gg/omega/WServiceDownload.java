//=================================================================================================
/*
    Copyright (C) 2015-2026 Sky kit authors. <http://omega.gg/Sky>

    Author: Benjamin Arnaud. <http://bunjee.me> <bunjee@omega.gg>

    This file is part of Sky kit.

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

package gg.omega;

// Android includes
import android.os.*;
import android.app.Service;
import android.app.Notification;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.app.PendingIntent;
import android.content.Intent;
import android.content.pm.ServiceInfo;

// Sk includes
import gg.omega.WActivity;

// NOTE: A foreground service keeps the application running in the background during the
//       downloads. Its notification shows their progress.
public class WServiceDownload extends Service
{
    //---------------------------------------------------------------------------------------------
    // Static variables
    //---------------------------------------------------------------------------------------------

    static final int ID = 2;

    static final String CHANNEL = "download";

    // NOTE: Set once the service is in the foreground.
    static WServiceDownload instance = null;

    static boolean visible = false;

    static String title = "";

    // NOTE: In percent.
    static int progress = 0;

    //---------------------------------------------------------------------------------------------
    // Interface
    //---------------------------------------------------------------------------------------------

    public void update()
    {
        getSystemService(NotificationManager.class).notify(ID, getNotification());
    }

    //---------------------------------------------------------------------------------------------
    // Service reimplementation
    //---------------------------------------------------------------------------------------------

    @Override public void onCreate()
    {
        super.onCreate();

        NotificationChannel channel = new NotificationChannel(CHANNEL, "Download",
                                                              NotificationManager.IMPORTANCE_LOW);

        getSystemService(NotificationManager.class).createNotificationChannel(channel);
    }

    @Override public int onStartCommand(Intent intent, int flags, int id)
    {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.Q)
        {
            startForeground(ID, getNotification(), ServiceInfo.FOREGROUND_SERVICE_TYPE_DATA_SYNC);
        }
        else startForeground(ID, getNotification());

        // NOTE: Android wants startForeground even when the download got hidden meanwhile.
        if (visible)
        {
            instance = this;
        }
        else stopSelf();

        // NOTE: Without the application the service has nothing to download.
        return START_NOT_STICKY;
    }

    // NOTE: Android 15 limits a data sync service to 6 hours a day.
    @Override public void onTimeout(int id, int type)
    {
        stopSelf();
    }

    @Override public void onDestroy()
    {
        instance = null;

        super.onDestroy();
    }

    @Override public IBinder onBind(Intent intent)
    {
        return null;
    }

    //---------------------------------------------------------------------------------------------
    // Private functions
    //---------------------------------------------------------------------------------------------

    private Notification getNotification()
    {
        PendingIntent intent = PendingIntent.getActivity(this, 0,
                                                         new Intent(this, WActivity.class),
                                                         PendingIntent.FLAG_IMMUTABLE);

        return new Notification.Builder(this, CHANNEL)
               .setSmallIcon(android.R.drawable.stat_sys_download)
               .setContentTitle(title)
               .setProgress(100, progress, false)
               .setContentIntent(intent)
               .setOngoing(true)
               .build();
    }
}
