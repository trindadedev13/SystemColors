/* SPDX-License-Identifier: GPL-3.0-only */
package moe.shizuku.api;

import android.os.IBinder;
import android.os.Parcel;
import android.os.Parcelable;

/** Shizuku sends its binder inside this class, so the name can't change. */
public class BinderContainer implements Parcelable {
        public final IBinder binder;

        BinderContainer(IBinder binder) {
                this.binder = binder;
        }

        @Override
        public int describeContents() {
                return 0;
        }

        @Override
        public void writeToParcel(Parcel out, int flags) {
                out.writeStrongBinder(binder);
        }

        public static final Creator<BinderContainer> CREATOR = new Reader();

        private static final class Reader implements Creator<BinderContainer> {
                @Override
                public BinderContainer createFromParcel(Parcel in) {
                        return new BinderContainer(in.readStrongBinder());
                }

                @Override
                public BinderContainer[] newArray(int size) {
                        return new BinderContainer[size];
                }
        }
}
