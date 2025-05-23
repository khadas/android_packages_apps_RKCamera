/*
 * Copyright (C) 2014 The Android Open Source Project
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

package com.android.camera.widget;

import android.content.Context;
import android.content.res.Configuration;
import android.graphics.RectF;
import android.util.AttributeSet;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.View;
import android.view.ViewGroup;
import android.widget.FrameLayout;
import android.widget.ImageView;
import android.widget.LinearLayout;
import android.widget.SeekBar;

import com.android.camera.app.CameraServicesImpl;
import com.android.camera.CaptureLayoutHelper;
import com.android.camera.settings.Keys;
import com.android.camera.settings.SettingsManager;
import com.android.camera.ShutterButton;
import com.android.camera.debug.Log;
import com.android.camera.ui.PreviewOverlay;
import com.android.camera.ui.TouchCoordinate;
import com.android.camera.util.CameraUtil;
import com.android.camera2.R;

import java.util.ArrayList;
import java.util.List;

/**
 * ModeOptionsOverlay is a FrameLayout which positions mode options in
 * in the bottom of the preview that is visible above the bottom bar.
 */
public class ModeOptionsOverlay extends FrameLayout
    implements PreviewOverlay.OnPreviewTouchedListener,
               ShutterButton.OnShutterButtonListener {

    private final static Log.Tag TAG = new Log.Tag("ModeOptionsOverlay");

    private static final int BOTTOMBAR_OPTIONS_TIMEOUT_MS = 2000;
    private static final int BOTTOM_RIGHT = Gravity.BOTTOM | Gravity.RIGHT;
    private static final int TOP_RIGHT = Gravity.TOP | Gravity.RIGHT;

    private SettingsManager mSettingsManager;

    private ModeOptions mModeOptions;
    private FaceBeautyOptions mFaceBeautyOptions;
    private StyleOptions mStyleOptions;
    private ProModeOptions mProModeOptions;
    // need a reference to set the onClickListener and fix the layout gravity on orientation change
    private LinearLayout mModeOptionsToggle;
    private LinearLayout mFaceBeautyOptionsToggle;
    private LinearLayout mStyleOptionsToggle;
    private LinearLayout mProModeOptionsToggle;
    private FrameLayout mFaceBeautySeekBarLayout;
    private FrameLayout mProModeSeekBarLayout;
    // need a reference to fix the rotation on orientation change
    private ImageView mThreeDots;
    private CaptureLayoutHelper mCaptureLayoutHelper = null;

    private ModeOptionsScreenEffects mModeOptionsScreenEffects;

    private SeekBar mManualFocusBar;
    private SeekBar mSmoothSeekBar;
    private SeekBar mWhiteningSeekBar;
    private SeekBar mFaceSlimSeekBar;
    private SeekBar mEyeZoomSeekBar;
    private SeekBar mLipStickSeekBar;
    private SeekBar mBlusherSeekBar;
    private SeekBar mBrightnessSeekBar;
    private SeekBar mContrastSeekBar;
    private SeekBar mSaturationSeekBar;

    public ModeOptionsOverlay(Context context, AttributeSet attrs) {
        super(context, attrs);
    }

    /**
     * Whether the mode options are hidden.
     */
    public boolean isModeOptionsHidden() {
        return mModeOptions.isHiddenOrHiding();
    }

    /**
     * Gets the current width of the mode options toggle including the three dots and various mode
     * option indicators.
     */
    public float getModeOptionsToggleWidth() {
        return mModeOptionsToggle.getWidth();
    }

    /**
     * Sets a capture layout helper to query layout rect from.
     */
    public void setCaptureLayoutHelper(CaptureLayoutHelper helper) {
        mCaptureLayoutHelper = helper;
    }

    public void setToggleClickable(boolean clickable) {
        mModeOptionsToggle.setClickable(clickable);
    }

    public void showExposureOptions() {
        mModeOptions.showExposureOptions();
    }

    /**
     * Sets the mode options listener.
     *
     * @param listener The listener to be set.
     */
    public void setModeOptionsListener(ModeOptions.Listener listener) {
        mModeOptions.setListener(listener);
    }

    @Override
    public void onFinishInflate() {
        mModeOptions = (ModeOptions) findViewById(R.id.mode_options);
        mModeOptions.setClickable(true);
        mModeOptions.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                closeModeOptions();
            }
        });
        mFaceBeautyOptions = (FaceBeautyOptions) findViewById(R.id.face_beauty_options);
        mFaceBeautyOptions.setClickable(true);
        mFaceBeautyOptions.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                closeFaceBeautyOptions();
            }
        });
        mStyleOptions = (StyleOptions) findViewById(R.id.style_options);
        mStyleOptions.setClickable(true);
        mStyleOptions.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                closeStyleOptions();
            }
        });
        mProModeOptions = (ProModeOptions) findViewById(R.id.pro_mode_options);
        mProModeOptions.setClickable(true);
        mProModeOptions.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                closeProModeOptions();
            }
        });
        mModeOptionsToggle = (LinearLayout) findViewById(R.id.mode_options_toggle);
        mModeOptionsToggle.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                mModeOptions.animateVisible();
            }
        });
        mFaceBeautyOptionsToggle = (LinearLayout) findViewById(R.id.face_beauty_options_toggle);
        mFaceBeautyOptionsToggle.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                Log.e(TAG, "mFaceBeautyOptionsToggle onClick");
                mFaceBeautyOptions.animateVisible();
                mStyleOptionsToggle.setVisibility(View.INVISIBLE);
                mProModeOptionsToggle.setVisibility(View.INVISIBLE);
            }
        });
        mStyleOptionsToggle = (LinearLayout) findViewById(R.id.style_options_toggle);
        mStyleOptionsToggle.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                mStyleOptions.animateVisible();
                mFaceBeautyOptionsToggle.setVisibility(View.INVISIBLE);
                mProModeOptionsToggle.setVisibility(View.INVISIBLE);
            }
        });
        mProModeOptionsToggle = (LinearLayout) findViewById(R.id.pro_mode_options_toggle);
        mProModeOptionsToggle.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                Log.e(TAG, "mProModeOptionsToggle onClick");
                mProModeOptions.animateVisible();
                mFaceBeautyOptionsToggle.setVisibility(View.INVISIBLE);
                mStyleOptionsToggle.setVisibility(View.INVISIBLE);
            }
        });
        mModeOptions.setViewToShowHide(mModeOptionsToggle);
        mFaceBeautyOptions.setViewToShowHide(mFaceBeautyOptionsToggle);
        mStyleOptions.setViewToShowHide(mStyleOptionsToggle);
        mProModeOptions.setViewToShowHide(mProModeOptionsToggle);
        mModeOptionsToggle.setVisibility(View.GONE);

        mModeOptionsScreenEffects = (ModeOptionsScreenEffects) findViewById(R.id.mode_options_screen);
        mModeOptions.setScreenEffectsView(mModeOptionsScreenEffects);

        mThreeDots = (ImageView) findViewById(R.id.three_dots);

        mManualFocusBar = (SeekBar) findViewById(R.id.manual_focus);
        mModeOptions.setViewToOverlay(mManualFocusBar);

        mFaceBeautySeekBarLayout = (FrameLayout) findViewById(R.id.face_beauty_seekbar_layout);
        mSmoothSeekBar = (SeekBar) findViewById(R.id.face_smooth_seekbar);
        mWhiteningSeekBar = (SeekBar) findViewById(R.id.face_whitening_seekbar);
        mFaceSlimSeekBar = (SeekBar) findViewById(R.id.face_slim_seekbar);
        mEyeZoomSeekBar = (SeekBar) findViewById(R.id.face_eyezoom_seekbar);
        mLipStickSeekBar = (SeekBar) findViewById(R.id.face_lipstick_seekbar);
        mBlusherSeekBar = (SeekBar) findViewById(R.id.face_blusher_seekbar);
        List<SeekBar> faceSeekBarList = new ArrayList<>();
        faceSeekBarList.add(mSmoothSeekBar);
        faceSeekBarList.add(mWhiteningSeekBar);
        faceSeekBarList.add(mFaceSlimSeekBar);
        faceSeekBarList.add(mEyeZoomSeekBar);
        faceSeekBarList.add(mLipStickSeekBar);
        faceSeekBarList.add(mBlusherSeekBar);
        mFaceBeautyOptions.setFaceBeautySeekBarList(faceSeekBarList);
        mFaceBeautyOptions.setFaceBeautySeekBarLayout(mFaceBeautySeekBarLayout);

        mProModeSeekBarLayout = (FrameLayout) findViewById(R.id.pro_mode_seekbar_layout);
        mBrightnessSeekBar = (SeekBar) findViewById(R.id.pro_mode_brightness_seekbar);
        mContrastSeekBar = (SeekBar) findViewById(R.id.pro_mode_contrast_seekbar);
        mSaturationSeekBar = (SeekBar) findViewById(R.id.pro_mode_saturation_seekbar);
        List<SeekBar> proModeSeekBarList = new ArrayList<>();
        proModeSeekBarList.add(mBrightnessSeekBar);
        proModeSeekBarList.add(mContrastSeekBar);
        proModeSeekBarList.add(mSaturationSeekBar);
        mProModeOptions.setFaceBeautySeekBarList(proModeSeekBarList);
        mProModeOptions.setFaceBeautySeekBarLayout(mProModeSeekBarLayout);

        checkOrientation(getResources().getConfiguration().orientation);

        mSettingsManager = CameraServicesImpl.instance().getSettingsManager();
    }

    @Override
    public void onPreviewTouched(MotionEvent ev) {
        if (mModeOptions.getVisibility() == View.VISIBLE ||
                mModeOptionsScreenEffects.getVisibility() == View.VISIBLE) {
            closeModeOptions();
        }
        closeFaceBeautyOptions();
        closeStyleOptions();
        closeFaceBeautySeekBar();
        closeProModeOptions();
        closeProModeSeekBar();
    }

    @Override
    public void onShutterButtonClick() {
        if (mModeOptions.getVisibility() == View.VISIBLE ||
                mModeOptionsScreenEffects.getVisibility() == View.VISIBLE) {
            closeModeOptions();
        }
        closeFaceBeautyOptions();
        closeStyleOptions();
        closeFaceBeautySeekBar();
        closeProModeOptions();
        closeProModeSeekBar();
    }

    @Override
    public void onShutterCoordinate(TouchCoordinate coord) {
        // Do nothing.
    }

    @Override
    public void onShutterButtonFocus(boolean pressed) {
        // noop
    }

    @Override
    public void onShutterButtonLongPressed() {
        // TODO Auto-generated method stub
        if (mModeOptions.getVisibility() == View.VISIBLE ||
                mModeOptionsScreenEffects.getVisibility() == View.VISIBLE) {
            closeModeOptions();
        }
        closeFaceBeautyOptions();
        closeStyleOptions();
        closeFaceBeautySeekBar();
        closeProModeOptions();
        closeProModeSeekBar();
    }

    @Override
    public void onShutterButtonLongClickRelease() {
        // TODO Auto-generated method stub
    }

    public boolean onBackPressed() {
        closeFaceBeautyOptions();
        closeStyleOptions();
        closeFaceBeautySeekBar();
        closeProModeOptions();
        closeProModeSeekBar();
        if (mModeOptions.getVisibility() == View.VISIBLE ||
                mModeOptionsScreenEffects.getVisibility() == View.VISIBLE) {
            closeModeOptions();
            return true;
        }
        return false;
    }

    /**
     * Schedule (or re-schedule) the options menu to be closed after a number
     * of milliseconds.  If the options menu is already closed, nothing is
     * scheduled.
     */
    public void closeModeOptions() {
        mModeOptions.animateHidden();
        mModeOptionsScreenEffects.animateHidden();
    }

    public void closeModeOptions(boolean showToggle) {
        mModeOptions.animateHidden(showToggle);
        mModeOptionsScreenEffects.animateHidden();
    }

    public void closeFaceBeautyOptions() {
        mFaceBeautyOptions.animateHidden();
        boolean portraitEnabled = mSettingsManager.getBoolean(
                SettingsManager.SCOPE_GLOBAL, Keys.KEY_PORTRAIT_ENABLED);
        boolean bfcEnabled = mSettingsManager.getBoolean(SettingsManager.SCOPE_GLOBAL, Keys.KEY_BFC_ENABLED);
        mFaceBeautyOptionsToggle.setVisibility(portraitEnabled && bfcEnabled ? View.VISIBLE : View.INVISIBLE);
    }

    public void closeStyleOptions() {
        mStyleOptions.animateHidden();
        boolean portraitEnabled = mSettingsManager.getBoolean(
                SettingsManager.SCOPE_GLOBAL, Keys.KEY_PORTRAIT_ENABLED);
        boolean bfcEnabled = mSettingsManager.getBoolean(SettingsManager.SCOPE_GLOBAL, Keys.KEY_BFC_ENABLED);
        mStyleOptionsToggle.setVisibility(portraitEnabled && bfcEnabled ? View.VISIBLE : View.INVISIBLE);
    }

    public void closeProModeOptions() {
        mProModeOptions.animateHidden();
        boolean proModeEnabled = mSettingsManager.getBoolean(SettingsManager.SCOPE_GLOBAL, Keys.KEY_PRO_MODE_ENABLED);
        mProModeOptionsToggle.setVisibility(proModeEnabled ? View.VISIBLE : View.INVISIBLE);
    }

    public void closeFaceBeautySeekBar() {
        mFaceBeautySeekBarLayout.setVisibility(View.INVISIBLE);
    }

    public void closeProModeSeekBar() {
        mProModeSeekBarLayout.setVisibility(View.INVISIBLE);
    }

    public void closeManualFocusBar() {
        if (mManualFocusBar != null) {
            View parent = (View) mManualFocusBar.getParent();
            if (parent != null && parent.getVisibility() == View.VISIBLE)
                mManualFocusBar.setVisibility(View.GONE);
        }
    }

    @Override
    public void onConfigurationChanged(Configuration configuration) {
        super.onConfigurationChanged(configuration);
        checkOrientation(configuration.orientation);
    }

    @Override
    public void onMeasure(int widthMeasureSpec, int heightMeasureSpec) {
        if (mCaptureLayoutHelper == null) {
            super.onMeasure(widthMeasureSpec, heightMeasureSpec);
            Log.e(TAG, "Capture layout helper needs to be set first.");
        } else {
            RectF uncoveredPreviewRect = mCaptureLayoutHelper.getUncoveredPreviewRect();
            super.onMeasure(MeasureSpec.makeMeasureSpec(
                            (int) uncoveredPreviewRect.width(), MeasureSpec.EXACTLY),
                    MeasureSpec.makeMeasureSpec((int) uncoveredPreviewRect.height(),
                            MeasureSpec.EXACTLY)
            );
        }
    }

    /**
     * Set the layout gravity of the child layout to be bottom or top right
     * depending on orientation.
     */
    public void checkOrientation(int orientation) {
        final boolean isPortrait = (Configuration.ORIENTATION_PORTRAIT == orientation);

        final int modeOptionsDimension = (int) getResources()
            .getDimension(R.dimen.mode_options_height);

        FrameLayout.LayoutParams modeOptionsParams
            = (FrameLayout.LayoutParams) mModeOptions.getLayoutParams();
        FrameLayout.LayoutParams modeOptionsToggleParams
            = (FrameLayout.LayoutParams) mModeOptionsToggle.getLayoutParams();

        LinearLayout manualFocusParent = (LinearLayout) mManualFocusBar.getParent();
        FrameLayout.LayoutParams manualFocusParentParams
            = (FrameLayout.LayoutParams) manualFocusParent.getLayoutParams();
        LinearLayout.LayoutParams manulFocusParams
            = (LinearLayout.LayoutParams) mManualFocusBar.getLayoutParams();

        /*if (isPortrait) {
            modeOptionsParams.height = modeOptionsDimension;
            modeOptionsParams.width = ViewGroup.LayoutParams.MATCH_PARENT;
            modeOptionsParams.gravity = Gravity.BOTTOM;

            modeOptionsToggleParams.gravity = BOTTOM_RIGHT;

            mThreeDots.setImageResource(R.drawable.ic_options_port);

            manualFocusParent.setOrientation(LinearLayout.HORIZONTAL);
            int left = (int) getResources().getDimension(R.dimen.manual_focus_seek_padding);
            int top = 0;
            int right = (int) getResources().getDimension(R.dimen.manual_focus_seek_padding);
            int bottom = 0;
            manualFocusParent.setPadding(left, top, right, bottom);
            manualFocusParent.setBackgroundResource(R.drawable.ic_manual_focus_tip_horizontal);
            manualFocusParentParams.height = modeOptionsDimension;
            manualFocusParentParams.width = ViewGroup.LayoutParams.MATCH_PARENT;
            manualFocusParentParams.gravity = Gravity.BOTTOM;

            manulFocusParams.width = ViewGroup.LayoutParams.MATCH_PARENT;
            manulFocusParams.height = ViewGroup.LayoutParams.WRAP_CONTENT;

            mManualFocusBar.setBackgroundResource(R.drawable.ic_manual_focus_progress_horizontal);
        } else {
            modeOptionsParams.width = modeOptionsDimension;
            modeOptionsParams.height = ViewGroup.LayoutParams.MATCH_PARENT;
            modeOptionsParams.gravity = Gravity.RIGHT;

            modeOptionsToggleParams.gravity = TOP_RIGHT;

            mThreeDots.setImageResource(R.drawable.ic_options_land);

            manualFocusParent.setOrientation(LinearLayout.VERTICAL);
            int left = 0;
            int top = (int) getResources().getDimension(R.dimen.manual_focus_seek_padding);
            int right = 0;
            int bottom = (int) getResources().getDimension(R.dimen.manual_focus_seek_padding);
            manualFocusParent.setPadding(left, top, right, bottom);
            manualFocusParent.setBackgroundResource(R.drawable.ic_manual_focus_tip_vertical);
            manualFocusParentParams.height = ViewGroup.LayoutParams.MATCH_PARENT;
            manualFocusParentParams.width = modeOptionsDimension;
            manualFocusParentParams.gravity = Gravity.RIGHT;

            manulFocusParams.width = ViewGroup.LayoutParams.WRAP_CONTENT;
            manulFocusParams.height = ViewGroup.LayoutParams.MATCH_PARENT;

            mManualFocusBar.setBackgroundResource(R.drawable.ic_manual_focus_progress_vertical);
        }*/

        requestLayout();
    }

    public void updateUIByOrientation() {
        mModeOptionsScreenEffects.setRotation(CameraUtil.mUIRotated);
        mModeOptions.updateUIByOrientation();
    }

}
