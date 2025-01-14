/*
 * Copyright 2025 Rockchip Electronics S.LSI Co. LTD
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

package com.android.camera.ui;

import com.android.camera.debug.Log;
import com.android.camera.debug.Log.Tag;

import android.content.Context;
import android.util.AttributeSet;
import android.view.View;
import android.widget.LinearLayout;

public class FaceBeautyOptionsToggle extends LinearLayout {
    private final static Tag TAG = new Log.Tag("FaceBeautyOptionsToggle");

    public interface OnVisibilityOrLayoutChangedListener {
        void onLayoutChanged();
        void onVisibilityChanged();
    }
    private OnVisibilityOrLayoutChangedListener mListener;

    public void setOnVisibilityOrLayoutChangedListener(OnVisibilityOrLayoutChangedListener listener) {
        mListener = listener;
    }

    public FaceBeautyOptionsToggle(Context context, AttributeSet attrs) {
        super(context, attrs);
        // TODO Auto-generated constructor stub
    }

    @Override
    protected void onLayout(boolean changed, int l, int t, int r, int b) {
        // TODO Auto-generated method stub
        super.onLayout(changed, l, t, r, b);
        if (mListener != null)
            mListener.onLayoutChanged();
    }

    @Override
    protected void onVisibilityChanged(View changedView, int visibility) {
        // TODO Auto-generated method stub
        super.onVisibilityChanged(changedView, visibility);
        if (mListener != null)
            mListener.onVisibilityChanged();
    }

}
