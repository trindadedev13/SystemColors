/* SPDX-License-Identifier: GPL-3.0-only */
package dev.trindade.syscolors;

import android.content.ContentProvider;
import android.content.ContentValues;
import android.database.Cursor;
import android.net.Uri;
import android.os.Binder;
import android.os.Bundle;
import android.os.IBinder;
import android.os.Parcel;
import android.os.ParcelFileDescriptor;
import android.os.RemoteException;
import android.util.Log;

import moe.shizuku.api.BinderContainer;

/**
 * The only Java in the app itself: Shizuku delivers its binder by calling a
 * ContentProvider, and Android only creates those from Java classes. The C code
 * (src/android/shizuku.c) uses just openShell().
 *
 * The calls are the ones from Shizuku-API's IShizukuService.aidl, made by hand
 * so that the library is not needed.
 */
public final class ShizukuProvider extends ContentProvider {
        /** results of openShell(), besides the two file descriptors */
        private static final int NOT_RUNNING = 0, DENIED = 1, FAILED = 2;

        private static final String TAG = "SystemColors";
        private static final String SERVICE = "moe.shizuku.server.IShizukuService";
        private static final String PROCESS = "moe.shizuku.server.IRemoteProcess";

        /* transactions of IShizukuService */
        private static final int NEW_PROCESS = 8;
        private static final int ATTACH_V11 = 14;
        private static final int REQUEST_PERMISSION = 15;
        private static final int CHECK_PERMISSION = 16;
        private static final int ATTACH_V13 = 18;
        /* transactions of IShizukuApplication, which Shizuku calls here */
        private static final int PERMISSION_RESULT = 3;

        private static final Object lock = new Object();
        private static IBinder service;
        /** the service that already knows this app: it refuses a second time */
        private static IBinder attached;
        private static String packageName;
        private static boolean answered;
        /** Shizuku ends the shell when nobody holds this anymore */
        private static IBinder process;

        private static final Binder application = new Application();

        private static final class Application extends Binder {
                @Override
                protected boolean onTransact(int code, Parcel data, Parcel reply, int flags)
                                throws RemoteException {
                        if (code > LAST_CALL_TRANSACTION)
                                return super.onTransact(code, data, reply, flags);
                        if (code == PERMISSION_RESULT) {
                                synchronized (lock) {
                                        answered = true;
                                        lock.notifyAll();
                                }
                        }
                        return true;
                }
        }

        @Override
        public Bundle call(String method, String arg, Bundle extras) {
                if (!"sendBinder".equals(method) || extras == null)
                        return null;
                extras.setClassLoader(BinderContainer.class.getClassLoader());
                BinderContainer container = extras.getParcelable(
                                "moe.shizuku.privileged.api.intent.extra.BINDER");
                if (container != null && container.binder != null) {
                        synchronized (lock) {
                                service = container.binder;
                                packageName = getContext().getPackageName();
                                lock.notifyAll();
                        }
                }
                return new Bundle();
        }

        /**
         * Asks for permission if needed and starts "sh". Blocks: not for the main
         * thread. Returns { stdin, stdout } or { reason }.
         */
        static int[] openShell() {
                try {
                        IBinder shizuku = waitForService();

                        if (shizuku == null)
                                return new int[] { NOT_RUNNING };
                        if (shizuku != attached)
                                attach(shizuku);
                        attached = shizuku;
                        if (!hasPermission(shizuku) && !askPermission(shizuku))
                                return new int[] { DENIED };
                        process = newProcess(shizuku);
                        if (process == null)
                                return new int[] { FAILED };
                        return new int[] { stream(1), stream(2) };
                } catch (RemoteException | RuntimeException | InterruptedException e) {
                        Log.e(TAG, "Shizuku", e);
                        return new int[] { FAILED };
                }
        }

        /** a running Shizuku sends the binder as soon as the app opens */
        private static IBinder waitForService() throws InterruptedException {
                long deadline = System.currentTimeMillis() + 4000;

                synchronized (lock) {
                        while (service == null || !service.pingBinder()) {
                                long left = deadline - System.currentTimeMillis();

                                if (left <= 0)
                                        return null;
                                lock.wait(left);
                        }
                        return service;
                }
        }

        private static void attach(IBinder shizuku) throws RemoteException {
                Bundle args = new Bundle();

                args.putInt("shizuku:attach-api-version", 13);
                args.putString("shizuku:attach-package-name", packageName);
                Parcel data = request(SERVICE);
                data.writeStrongBinder(application);
                data.writeInt(1); /* not null */
                args.writeToParcel(data, 0);
                Parcel reply = send(shizuku, ATTACH_V13, data);

                if (reply == null) { /* Shizuku 11 and 12 */
                        data = request(SERVICE);
                        data.writeStrongBinder(application);
                        data.writeString(packageName);
                        reply = send(shizuku, ATTACH_V11, data);
                }
                if (reply != null)
                        reply.recycle();
        }

        private static boolean hasPermission(IBinder shizuku) throws RemoteException {
                Parcel reply = send(shizuku, CHECK_PERMISSION, request(SERVICE));
                boolean granted = reply != null && reply.readInt() != 0;

                if (reply != null)
                        reply.recycle();
                return granted;
        }

        private static boolean askPermission(IBinder shizuku)
                        throws RemoteException, InterruptedException {
                long deadline = System.currentTimeMillis() + 60000;
                Parcel data = request(SERVICE);

                synchronized (lock) {
                        answered = false;
                }
                data.writeInt(1); /* our number for this question */
                Parcel reply = send(shizuku, REQUEST_PERMISSION, data);
                if (reply == null)
                        return false;
                reply.recycle();
                synchronized (lock) {
                        while (!answered && System.currentTimeMillis() < deadline)
                                lock.wait(1000);
                }
                return hasPermission(shizuku);
        }

        private static IBinder newProcess(IBinder shizuku) throws RemoteException {
                Parcel data = request(SERVICE);

                data.writeStringArray(new String[] { "sh" });
                data.writeStringArray(null); /* environment */
                data.writeString(null); /* folder */
                Parcel reply = send(shizuku, NEW_PROCESS, data);
                if (reply == null)
                        return null;
                IBinder result = reply.readStrongBinder();
                reply.recycle();
                return result;
        }

        /** 1: its stdin, 2: its stdout; the C code closes them */
        private static int stream(int transaction) throws RemoteException {
                Parcel reply = send(process, transaction, request(PROCESS));

                if (reply == null || reply.readInt() == 0)
                        throw new RemoteException("no stream");
                int fd = ParcelFileDescriptor.CREATOR.createFromParcel(reply).detachFd();
                reply.recycle();
                return fd;
        }

        private static Parcel request(String descriptor) {
                Parcel data = Parcel.obtain();

                data.writeInterfaceToken(descriptor);
                return data;
        }

        /** null if the other side does not know the transaction */
        private static Parcel send(IBinder target, int code, Parcel data) throws RemoteException {
                Parcel reply = Parcel.obtain();

                try {
                        if (!target.transact(code, data, reply, 0)) {
                                reply.recycle();
                                return null;
                        }
                        reply.readException();
                        return reply;
                } finally {
                        data.recycle();
                }
        }

        /* ContentProvider requires these */

        @Override
        public boolean onCreate() {
                return true;
        }

        @Override
        public Cursor query(Uri uri, String[] projection, String selection, String[] args,
                        String order) {
                return null;
        }

        @Override
        public String getType(Uri uri) {
                return null;
        }

        @Override
        public Uri insert(Uri uri, ContentValues values) {
                return null;
        }

        @Override
        public int delete(Uri uri, String selection, String[] args) {
                return 0;
        }

        @Override
        public int update(Uri uri, ContentValues values, String selection, String[] args) {
                return 0;
        }
}
