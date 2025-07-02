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
import com.android.camera.ui.TopRightWeightedLayout;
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
    private TopRightWeightedLayout mFaceBeautyOptionsButtons;
    private TopRightWeightedLayout mStyleOptionsButtons;
    private TopRightWeightedLayout mProModeOptionsButtons;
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
        mFaceBeautyOptionsButtons = (TopRightWeightedLayout) findViewById(R.id.face_beauty_options_buttons);
        mStyleOptionsButtons = (TopRightWeightedLayout) findViewById(R.id.style_options_buttons);
        mProModeOptionsButtons = (TopRightWeightedLayout) findViewById(R.id.pro_mode_options_buttons);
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
        boolean aiEnabled = mSettingsManager.getBoolean(
                SettingsManager.SCOPE_GLOBAL, Keys.KEY_AI_ENABLED);
        boolean bfcEnabled = mSettingsManager.getBoolean(SettingsManager.SCOPE_GLOBAL, Keys.KEY_BFC_ENABLED);
        mFaceBeautyOptionsToggle.setVisibility(aiEnabled && bfcEnabled ? View.VISIBLE : View.INVISIBLE);
    }

    public void closeStyleOptions() {
        mStyleOptions.animateHidden();
        boolean aiEnabled = mSettingsManager.getBoolean(
                SettingsManager.SCOPE_GLOBAL, Keys.KEY_AI_ENABLED);
        boolean bfcEnabled = mSettingsManager.getBoolean(SettingsManager.SCOPE_GLOBAL, Keys.KEY_BFC_ENABLED);
        mStyleOptionsToggle.setVisibility(aiEnabled && bfcEnabled ? View.VISIBLE : View.INVISIBLE);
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
        FrameLayout.LayoutParams faceBeautyToggleParams = (FrameLayout.LayoutParams) mFaceBeautyOptionsToggle.getLayoutParams();
        FrameLayout.LayoutParams faceBeautyOptionsParams = (FrameLayout.LayoutParams) mFaceBeautyOptions.getLayoutParams();
        FrameLayout.LayoutParams faceBeautySeekBarParams = (FrameLayout.LayoutParams) mFaceBeautySeekBarLayout.getLayoutParams();
        FrameLayout.LayoutParams styleToggleParams = (FrameLayout.LayoutParams) mStyleOptionsToggle.getLayoutParams();
        FrameLayout.LayoutParams styleOptionsParams = (FrameLayout.LayoutParams) mStyleOptions.getLayoutParams();
        FrameLayout.LayoutParams proModeParams = (FrameLayout.LayoutParams) mProModeOptionsToggle.getLayoutParams();
        FrameLayout.LayoutParams proModeOptionsParams = (FrameLayout.LayoutParams) mProModeOptions.getLayoutParams();
        FrameLayout.LayoutParams proModeSeekBarParams = (FrameLayout.LayoutParams) mProModeSeekBarLayout.getLayoutParams();
        if (isPortrait) {
            //face beauty
            faceBeautyToggleParams.gravity = Gravity.BOTTOM | Gravity.LEFT;
            faceBeautyToggleParams.topMargin = 0;
            faceBeautyToggleParams.rightMargin = 0;
            faceBeautyToggleParams.bottomMargin = (int) getResources().getDimension(R.dimen.rk_face_beauty_toggle_margin_bottom_right);
            faceBeautyToggleParams.leftMargin = (int) getResources().getDimension(R.dimen.rk_face_beauty_toggle_margin_top_left);
            faceBeautyOptionsParams.gravity = Gravity.BOTTOM;
            faceBeautyOptionsParams.width = FrameLayout.LayoutParams.MATCH_PARENT;
            faceBeautyOptionsParams.height = (int) getResources().getDimension(R.dimen.rk_mode_options_size);
            mFaceBeautyOptionsButtons.setOrientation(LinearLayout.HORIZONTAL);
            faceBeautySeekBarParams.gravity = Gravity.BOTTOM;
            faceBeautySeekBarParams.width = FrameLayout.LayoutParams.MATCH_PARENT;
            faceBeautySeekBarParams.height = (int) getResources().getDimension(R.dimen.rk_mode_options_size);
            mSmoothSeekBar.setBackground(getResources().getDrawable(R.drawable.ic_manual_focus_progress_horizontal));
            mWhiteningSeekBar.setBackground(getResources().getDrawable(R.drawable.ic_manual_focus_progress_horizontal));
            mFaceSlimSeekBar.setBackground(getResources().getDrawable(R.drawable.ic_manual_focus_progress_horizontal));
            mEyeZoomSeekBar.setBackground(getResources().getDrawable(R.drawable.ic_manual_focus_progress_horizontal));
            mLipStickSeekBar.setBackground(getResources().getDrawable(R.drawable.ic_manual_focus_progress_horizontal));
            mBlusherSeekBar.setBackground(getResources().getDrawable(R.drawable.ic_manual_focus_progress_horizontal));
            //style
            styleToggleParams.gravity = Gravity.BOTTOM | Gravity.LEFT;
            styleToggleParams.topMargin = 0;
            styleToggleParams.rightMargin = 0;
            styleToggleParams.bottomMargin = (int) getResources().getDimension(R.dimen.rk_style_toggle_margin_bottom_right);
            styleToggleParams.leftMargin = (int) getResources().getDimension(R.dimen.rk_style_toggle_margin_top_left);
            styleOptionsParams.gravity = Gravity.BOTTOM;
            styleOptionsParams.width = FrameLayout.LayoutParams.MATCH_PARENT;
            styleOptionsParams.height = (int) getResources().getDimension(R.dimen.rk_mode_options_size);
            mStyleOptionsButtons.setOrientation(LinearLayout.HORIZONTAL);
            //proMode
            proModeParams.gravity = Gravity.BOTTOM | Gravity.LEFT;
            proModeParams.topMargin = 0;
            proModeParams.rightMargin = 0;
            proModeParams.bottomMargin = (int) getResources().getDimension(R.dimen.rk_pro_mode_toggle_margin_bottom_right);
            proModeParams.leftMargin = (int) getResources().getDimension(R.dimen.rk_pro_mode_toggle_margin_top_left);
            proModeOptionsParams.gravity = Gravity.BOTTOM;
            proModeOptionsParams.width = FrameLayout.LayoutParams.MATCH_PARENT;
            proModeOptionsParams.height = (int) getResources().getDimension(R.dimen.rk_mode_options_size);
            mProModeOptionsButtons.setOrientation(LinearLayout.HORIZONTAL);
            proModeSeekBarParams.gravity = Gravity.BOTTOM;
            proModeSeekBarParams.width = FrameLayout.LayoutParams.MATCH_PARENT;
            proModeSeekBarParams.height = (int) getResources().getDimension(R.dimen.rk_mode_options_size);
            mBrightnessSeekBar.setBackground(getResources().getDrawable(R.drawable.ic_manual_focus_progress_horizontal));
            mContrastSeekBar.setBackground(getResources().getDrawable(R.drawable.ic_manual_focus_progress_horizontal));
            mSaturationSeekBar.setBackground(getResources().getDrawable(R.drawable.ic_manual_focus_progress_horizontal));
        } else {
            //face beauty
            faceBeautyToggleParams.gravity = Gravity.TOP | Gravity.RIGHT;
            faceBeautyToggleParams.topMargin = (int) getResources().getDimension(R.dimen.rk_face_beauty_toggle_margin_top_left);
            faceBeautyToggleParams.rightMargin = (int) getResources().getDimension(R.dimen.rk_face_beauty_toggle_margin_bottom_right);
            faceBeautyToggleParams.bottomMargin = 0;
            faceBeautyToggleParams.leftMargin = 0;
            faceBeautyOptionsParams.gravity = Gravity.RIGHT;
            faceBeautyOptionsParams.width = (int) getResources().getDimension(R.dimen.rk_mode_options_size);
            faceBeautyOptionsParams.height = FrameLayout.LayoutParams.MATCH_PARENT;
            mFaceBeautyOptionsButtons.setOrientation(LinearLayout.VERTICAL);
            faceBeautySeekBarParams.gravity = Gravity.RIGHT;
            faceBeautySeekBarParams.width = (int) getResources().getDimension(R.dimen.rk_mode_options_size);
            faceBeautySeekBarParams.height = FrameLayout.LayoutParams.MATCH_PARENT;
            mSmoothSeekBar.setBackground(getResources().getDrawable(R.drawable.ic_manual_focus_progress_vertical));
            mWhiteningSeekBar.setBackground(getResources().getDrawable(R.drawable.ic_manual_focus_progress_vertical));
            mFaceSlimSeekBar.setBackground(getResources().getDrawable(R.drawable.ic_manual_focus_progress_vertical));
            mEyeZoomSeekBar.setBackground(getResources().getDrawable(R.drawable.ic_manual_focus_progress_vertical));
            mLipStickSeekBar.setBackground(getResources().getDrawable(R.drawable.ic_manual_focus_progress_vertical));
            mBlusherSeekBar.setBackground(getResources().getDrawable(R.drawable.ic_manual_focus_progress_vertical));
            //style
            styleToggleParams.gravity = Gravity.TOP | Gravity.RIGHT;
            styleToggleParams.topMargin = (int) getResources().getDimension(R.dimen.rk_style_toggle_margin_top_left);
            styleToggleParams.rightMargin = (int) getResources().getDimension(R.dimen.rk_style_toggle_margin_bottom_right);
            styleToggleParams.bottomMargin = 0;
            styleToggleParams.leftMargin = 0;
            styleOptionsParams.gravity = Gravity.RIGHT;
            styleOptionsParams.width = (int) getResources().getDimension(R.dimen.rk_mode_options_size);
            styleOptionsParams.height = FrameLayout.LayoutParams.MATCH_PARENT;
            mStyleOptionsButtons.setOrientation(LinearLayout.VERTICAL);
            //proMode
            proModeParams.gravity = Gravity.TOP | Gravity.RIGHT;
            proModeParams.topMargin = (int) getResources().getDimension(R.dimen.rk_pro_mode_toggle_margin_top_left);
            proModeParams.rightMargin = (int) getResources().getDimension(R.dimen.rk_pro_mode_toggle_margin_bottom_right);
            proModeParams.bottomMargin = 0;
            proModeParams.leftMargin = 0;
            proModeOptionsParams.gravity = Gravity.RIGHT;
            proModeOptionsParams.width = (int) getResources().getDimension(R.dimen.rk_mode_options_size);
            proModeOptionsParams.height = FrameLayout.LayoutParams.MATCH_PARENT;
            mProModeOptionsButtons.setOrientation(LinearLayout.VERTICAL);
            proModeSeekBarParams.gravity = Gravity.RIGHT;
            proModeSeekBarParams.width = (int) getResources().getDimension(R.dimen.rk_mode_options_size);
            proModeSeekBarParams.height = FrameLayout.LayoutParams.MATCH_PARENT;
            mBrightnessSeekBar.setBackground(getResources().getDrawable(R.drawable.ic_manual_focus_progress_vertical));
            mContrastSeekBar.setBackground(getResources().getDrawable(R.drawable.ic_manual_focus_progress_vertical));
            mSaturationSeekBar.setBackground(getResources().getDrawable(R.drawable.ic_manual_focus_progress_vertical));
        }
        mFaceBeautyOptionsToggle.setLayoutParams(faceBeautyToggleParams);
        mFaceBeautyOptions.setLayoutParams(faceBeautyOptionsParams);
        mFaceBeautySeekBarLayout.setLayoutParams(faceBeautySeekBarParams);
        mStyleOptionsToggle.setLayoutParams(styleToggleParams);
        mStyleOptions.setLayoutParams(styleOptionsParams);
        mProModeOptionsToggle.setLayoutParams(proModeParams);
        mProModeOptions.setLayoutParams(proModeOptionsParams);
        mProModeSeekBarLayout.setLayoutParams(proModeSeekBarParams);
        requestLayout();
    }

    public void updateUIByOrientation() {
        mModeOptionsScreenEffects.setRotation(CameraUtil.mUIRotated);
        mModeOptions.updateUIByOrientation();
    }

}
