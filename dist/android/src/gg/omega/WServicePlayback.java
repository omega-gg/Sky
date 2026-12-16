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

// Java includes
import java.io.InputStream;
import java.net.URL;

// Android includes
import android.os.*;
import android.app.Service;
import android.app.Notification;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.app.PendingIntent;
import android.content.Intent;
import android.content.pm.ServiceInfo;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.drawable.Icon;
import android.media.MediaMetadata;
import android.media.session.MediaSession;
import android.media.session.PlaybackState;

// Sk includes
import gg.omega.WActivity;

// NOTE: A foreground service keeps the application running in the background. Its notification
//       and its media session hold the playback controls.
public class WServicePlayback extends Service
{
    //---------------------------------------------------------------------------------------------
    // Static variables
    //---------------------------------------------------------------------------------------------

    // NOTE: These match WControllerApplication::Playback.
    static final int PLAY     = 0;
    static final int PAUSE    = 1;
    static final int STOP     = 2;
    static final int PREVIOUS = 3;
    static final int NEXT     = 4;

    static final int ID = 1;

    static final String CHANNEL = "playback";

    static final String STATUS = "status";

    static final long ACTIONS = PlaybackState.ACTION_PLAY | PlaybackState.ACTION_PAUSE
                                |
                                PlaybackState.ACTION_PLAY_PAUSE | PlaybackState.ACTION_STOP
                                |
                                PlaybackState.ACTION_SKIP_TO_PREVIOUS
                                |
                                PlaybackState.ACTION_SKIP_TO_NEXT | PlaybackState.ACTION_SEEK_TO;

    // NOTE: The session sends the cover to the system, a large one goes over its limit.
    static final int COVER_SIZE = 512;

    // NOTE: Set once the service is in the foreground.
    static WServicePlayback instance = null;

    static boolean visible = false;

    static String title  = "";
    static String author = "";
    static String cover  = "";

    static boolean playing = false;

    static int currentTime = -1;
    static int duration    = -1;

    //---------------------------------------------------------------------------------------------
    // Private variables
    //---------------------------------------------------------------------------------------------

    MediaSession session;

    // NOTE: The cover we loaded and its source.
    Bitmap art       = null;
    String artSource = "";

    Handler handler = new Handler(Looper.getMainLooper());

    boolean pending = false;

    //---------------------------------------------------------------------------------------------
    // Interface
    //---------------------------------------------------------------------------------------------

    // NOTE: The calls of a same event make a single update.
    public void update()
    {
        if (pending) return;

        pending = true;

        handler.post(() ->
        {
            pending = false;

            if (instance != this) return;

            updateSession();

            getSystemService(NotificationManager.class).notify(ID, getNotification());
        });
    }

    //---------------------------------------------------------------------------------------------
    // Service reimplementation
    //---------------------------------------------------------------------------------------------

    @Override public void onCreate()
    {
        super.onCreate();

        NotificationChannel channel = new NotificationChannel(CHANNEL, "Playback",
                                                              NotificationManager.IMPORTANCE_LOW);

        getSystemService(NotificationManager.class).createNotificationChannel(channel);

        session = new MediaSession(this, "Sk");

        session.setCallback(new MediaSession.Callback()
        {
            @Override public void onPlay () { WActivity.playbackUpdated(PLAY);  }
            @Override public void onPause() { WActivity.playbackUpdated(PAUSE); }
            @Override public void onStop () { WActivity.playbackUpdated(STOP);  }

            @Override public void onSkipToPrevious() { WActivity.playbackUpdated(PREVIOUS); }
            @Override public void onSkipToNext    () { WActivity.playbackUpdated(NEXT);     }

            @Override public void onSeekTo(long position)
            {
                WActivity.playbackSeek((int) position);
            }
        });

        session.setActive(true);

        updateSession();
    }

    @Override public int onStartCommand(Intent intent, int flags, int id)
    {
        // NOTE: A notification action carries its status.
        if (intent != null && intent.hasExtra(STATUS))
        {
            WActivity.playbackUpdated(intent.getIntExtra(STATUS, PLAY));
        }
        else
        {
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.Q)
            {
                startForeground(ID, getNotification(),
                                ServiceInfo.FOREGROUND_SERVICE_TYPE_MEDIA_PLAYBACK);
            }
            else startForeground(ID, getNotification());

            // NOTE: Android wants startForeground even when the playback got hidden meanwhile.
            if (visible)
            {
                instance = this;
            }
            else stopSelf();
        }

        // NOTE: Without the application the service has nothing to control.
        return START_NOT_STICKY;
    }

    @Override public void onDestroy()
    {
        session.release();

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

    private void updateSession()
    {
        loadCover();

        MediaMetadata.Builder metadata = new MediaMetadata.Builder();

        metadata.putString(MediaMetadata.METADATA_KEY_TITLE,  title);
        metadata.putString(MediaMetadata.METADATA_KEY_ARTIST, author);

        // NOTE: The duration shows the progress, a live stream has none.
        if (duration > 0) metadata.putLong(MediaMetadata.METADATA_KEY_DURATION, duration);

        if (art != null) metadata.putBitmap(MediaMetadata.METADATA_KEY_ART, art);

        session.setMetadata(metadata.build());

        int state;

        if (playing) state = PlaybackState.STATE_PLAYING;
        else         state = PlaybackState.STATE_PAUSED;

        // NOTE: Android moves the progress on from the time, -1 is an unknown position.
        session.setPlaybackState(new PlaybackState.Builder()
                                 .setActions(ACTIONS)
                                 .setState(state, currentTime, 1)
                                 .build());
    }

    // NOTE: The cover loads on a thread, then updates the session and the notification.
    private void loadCover()
    {
        if (cover.equals(artSource)) return;

        artSource = cover;

        art = null;

        if (cover.isEmpty()) return;

        String source = cover;

        new Thread(() ->
        {
            Bitmap bitmap = getBitmap(source);

            handler.post(() ->
            {
                // NOTE: The cover may have changed during the loading.
                if (instance != this || source.equals(artSource) == false) return;

                art = bitmap;

                update();
            });
        }).start();
    }

    private Notification getNotification()
    {
        Notification.Action action;

        if (playing)
        {
            action = getAction(android.R.drawable.ic_media_pause, "Pause", PAUSE);
        }
        else action = getAction(android.R.drawable.ic_media_play, "Play", PLAY);

        PendingIntent intent = PendingIntent.getActivity(this, 0,
                                                         new Intent(this, WActivity.class),
                                                         PendingIntent.FLAG_IMMUTABLE);

        Notification.MediaStyle style = new Notification.MediaStyle();

        style.setMediaSession(session.getSessionToken());

        style.setShowActionsInCompactView(0, 1, 2);

        return new Notification.Builder(this, CHANNEL)
               .setSmallIcon(getApplicationInfo().icon)
               .setContentTitle(title)
               .setContentText(author)
               .setLargeIcon(art)
               .setContentIntent(intent)
               .setVisibility(Notification.VISIBILITY_PUBLIC)
               .setOngoing(true)
               .setStyle(style)
               .addAction(getAction(android.R.drawable.ic_media_previous, "Previous", PREVIOUS))
               .addAction(action)
               .addAction(getAction(android.R.drawable.ic_media_next, "Next", NEXT))
               .build();
    }

    private Notification.Action getAction(int icon, String name, int status)
    {
        Intent intent = new Intent(this, WServicePlayback.class);

        intent.putExtra(STATUS, status);

        // NOTE: The request code tells the actions apart.
        PendingIntent pending = PendingIntent.getService(this, status, intent,
                                                         PendingIntent.FLAG_IMMUTABLE);

        return new Notification.Action.Builder(Icon.createWithResource("android", icon), name,
                                               pending).build();
    }

    //---------------------------------------------------------------------------------------------
    // Private static functions
    //---------------------------------------------------------------------------------------------

    private static Bitmap getBitmap(String source)
    {
        try
        {
            InputStream stream = new URL(source).openStream();

            Bitmap bitmap = BitmapFactory.decodeStream(stream);

            stream.close();

            if (bitmap == null) return null;

            int width  = bitmap.getWidth ();
            int height = bitmap.getHeight();

            int size = Math.max(width, height);

            if (size <= COVER_SIZE) return bitmap;

            return Bitmap.createScaledBitmap(bitmap, width  * COVER_SIZE / size,
                                                     height * COVER_SIZE / size, true);
        }
        catch (Exception e)
        {
            return null;
        }
    }
}
