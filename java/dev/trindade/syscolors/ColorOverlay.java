/* SPDX-License-Identifier: GPL-3.0-only */
package dev.trindade.syscolors;

import android.content.res.Resources;
import android.os.IBinder;
import android.util.TypedValue;

import java.lang.reflect.Method;
import java.lang.reflect.InvocationTargetException;

/**
 * Not part of the running app: root starts it with app_process (see
 * src/root/android_palette.c). It gives Android an overlay with all the colors at
 * once, which "cmd overlay fabricate" can't do before Android 14.
 *
 * Usage: ColorOverlay OWNER NAME COLOR=AARRGGBB...
 */
public final class ColorOverlay {
        private static final String OM = "android.content.om.";

        public static void main(String[] args) {
                try {
                        apply(args);
                        System.out.println("ok");
                } catch (InvocationTargetException e) {
                        fail(e.getCause());
                } catch (Exception | LinkageError e) {
                        fail(e);
                }
        }

        private static void fail(Throwable e) {
                System.out.println(e);
                System.exit(1);
        }

        private static void apply(String[] args) throws Exception {
                Class<?> overlayType = Class.forName(OM + "FabricatedOverlay");
                Class<?> idType = Class.forName(OM + "OverlayIdentifier");
                Class<?> transactionType = Class.forName(OM + "OverlayManagerTransaction");

                Object colors = Class.forName(OM + "FabricatedOverlay$Builder")
                                .getConstructor(String.class, String.class, String.class)
                                .newInstance(args[0], args[1], "android");
                for (int i = 2; i < args.length; ++i) {
                        String[] color = args[i].split("=");
                        setColor(colors, color[0], (int) Long.parseLong(color[1], 16));
                }
                Object overlay = call(colors, "build");
                Object id = call(overlay, "getIdentifier");

                Object builder = Class.forName(OM + "OverlayManagerTransaction$Builder")
                                .getConstructor().newInstance();
                builder.getClass().getMethod("registerFabricatedOverlay", overlayType)
                                .invoke(builder, overlay);
                builder.getClass().getMethod("setEnabled", idType, boolean.class, int.class)
                                .invoke(builder, id, true, 0);

                IBinder binder = (IBinder) Class.forName("android.os.ServiceManager")
                                .getMethod("getService", String.class).invoke(null, "overlay");
                Object service = Class.forName(OM + "IOverlayManager$Stub")
                                .getMethod("asInterface", IBinder.class).invoke(null, binder);
                Class.forName(OM + "IOverlayManager").getMethod("commit", transactionType)
                                .invoke(service, call(builder, "build"));
        }

        /** Colors that this version of Android does not have are left out. */
        private static void setColor(Object builder, String name, int color) throws Exception {
                if (Resources.getSystem().getIdentifier(name, "color", "android") == 0)
                        return;
                name = "android:color/" + name;
                int type = TypedValue.TYPE_INT_COLOR_ARGB8;
                Method set;
                try {
                        set = builder.getClass().getMethod("setResourceValue", String.class,
                                        int.class, int.class);
                } catch (NoSuchMethodException e) { /* newer: with a configuration */
                        set = builder.getClass().getMethod("setResourceValue", String.class,
                                        int.class, int.class, String.class);
                        set.invoke(builder, name, type, color, null);
                        return;
                }
                set.invoke(builder, name, type, color);
        }

        private static Object call(Object o, String method) throws Exception {
                return o.getClass().getMethod(method).invoke(o);
        }
}
