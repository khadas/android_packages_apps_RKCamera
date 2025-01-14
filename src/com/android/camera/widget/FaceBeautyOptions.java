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

package com.android.camera.widget;

import com.google.common.base.Optional;

import android.animation.Animator;
import android.animation.AnimatorListenerAdapter;
import android.animation.AnimatorSet;
import android.animation.ValueAnimator;
import android.content.Context;
import android.content.res.Configuration;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.RectF;
import android.util.AttributeSet;
import android.view.View;
import android.view.ViewGroup;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.ImageButton;
import android.widget.SeekBar;

import com.android.camera.MultiToggleImageButton;
import com.android.camera.debug.Log;
import com.android.camera.ui.RadioOptions;
import com.android.camera.ui.TopRightWeightedLayout;
import com.android.camera.util.CameraUtil;
import com.android.camera.util.Gusterpolator;
import com.android.camera2.R;

import java.util.ArrayList;
import java.util.List;

public class FaceBeautyOptions extends FrameLayout {
    private final Log.Tag TAG = new Log.Tag("FaceBeautyOptions");
    private int mBackgroundColor;
    private final Paint mPaint = new Paint();
    private boolean mIsHiddenOrHiding;
    private boolean mShouldShowModeOptionsToggle;
    private RectF mAnimateFrom = new RectF();
    private View mViewToShowHide;
    private View mViewToOverlay;
    private TopRightWeightedLayout mFaceBeautyOptionsButtons;

    private SeekBar mSmoothSeekBar;
    private SeekBar mWhiteningSeekBar;
    private SeekBar mFaceSlimSeekBar;
    private SeekBar mEyeZoomSeekBar;
    private SeekBar mLipStickSeekBar;
    private SeekBar mBlusherSeekBar;
    private FrameLayout mSeekbarLayout;

    private AnimatorSet mVisibleAnimator;
    private AnimatorSet mHiddenAnimator;
    private boolean mDrawCircle;
    private boolean mFill;
    private static final int RADIUS_ANIMATION_TIME = 250;
    private static final int SHOW_ALPHA_ANIMATION_TIME = 350;
    private static final int HIDE_ALPHA_ANIMATION_TIME = 200;
    public static final int PADDING_ANIMATION_TIME = 350;

    private ViewGroup mMainBar;
    private ViewGroup mActiveBar;
    public static final int BAR_INVALID = -1;
    public static final int BAR_STANDARD = 0;
    public static final int BAR_PANO = 1;

    private boolean mIsPortrait;
    private float mRadius = 0f;

    private boolean mShowScreenEffectsModeOptions;

    /**
     * A class implementing this interface will receive callback events from
     * mode options.
     */
    public interface Listener {
        /**
         * Called when about to start animating the mode options from hidden
         * to visible.
         */
        public void onBeginToShowModeOptions();

        /**
         * Called when about to start animating the mode options from visible
         * to hidden.
         */
        public void onBeginToHideModeOptions();
    }

    /** The listener. */
    private Optional<Listener> mListener;

    public FaceBeautyOptions(Context context, AttributeSet attrs) {
        super(context, attrs);
        mListener = Optional.absent();
    }

    /**
     * Whether the mode options is hidden or in the middle of fading
     * out.
     */
    public boolean isHiddenOrHiding() {
        return mIsHiddenOrHiding;
    }

    /**
     * Sets the listener.
     *
     * @param listener The listener to be set.
     */
    public void setListener(Listener listener) {
        mListener = Optional.of(listener);
    }

    public void setViewToShowHide(View v) {
        mViewToShowHide = v;
    }

    public void setViewToOverlay(View v) {
        mViewToOverlay = v;
    }

    private boolean isOtherViewOverlay() {
        if (mViewToOverlay != null){
            View parent = (View) mViewToOverlay.getParent();
            if (parent != null && parent.getVisibility() == View.VISIBLE)
                return true;
        }
        return false;
    }

    public void setFaceBeautySeekbarList(List<SeekBar> list) {
        mSmoothSeekBar = list.get(0);
        mWhiteningSeekBar = list.get(1);
        mFaceSlimSeekBar = list.get(2);
        mEyeZoomSeekBar = list.get(3);
        mLipStickSeekBar = list.get(4);
        mBlusherSeekBar = list.get(5);
    }

    public void setFaceBeautySeekbarLayout(FrameLayout layout) {
        mSeekbarLayout = layout;
    }

    public void setScreenEffectOptionsEnabled(boolean enable) {
        mShowScreenEffectsModeOptions = enable;
    }

    @Override
    public void onFinishInflate() {
        mIsHiddenOrHiding = true;
        mShouldShowModeOptionsToggle = true;
        mBackgroundColor = getResources().getColor(R.color.mode_options_background);
        mPaint.setAntiAlias(true);
        mPaint.setColor(mBackgroundColor);
        mFaceBeautyOptionsButtons = (TopRightWeightedLayout) findViewById(R.id.face_beauty_options_buttons);
        mMainBar = mActiveBar = mFaceBeautyOptionsButtons;
        setOnClickListenersForImageButtons(mFaceBeautyOptionsButtons);
    }

    private void setOnClickListenersForImageButtons(View view) {
        View.OnClickListener commonClickListener = new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                if (v instanceof ImageButton) {
                    ImageButton clickedImageButton = (ImageButton) v;
                    String tag = (String) clickedImageButton.getTag();
                    handleImageButtonClick(tag);
                }
            }
        };

        if (view instanceof ImageButton) {
            ImageButton imageButton = (ImageButton) view;
            imageButton.setOnClickListener(commonClickListener);
        } else if (view instanceof ViewGroup) {
            ViewGroup viewGroup = (ViewGroup) view;
            for (int i = 0; i < viewGroup.getChildCount(); i++) {
                View childView = viewGroup.getChildAt(i);
                setOnClickListenersForImageButtons(childView);
            }
        }
    }

    private void handleImageButtonClick(String tag) {
        mMainBar.setVisibility(View.INVISIBLE);
        setSeekBarLayoutVisibility(mSeekbarLayout, true);
        ViewGroup viewGroup = (ViewGroup) mSeekbarLayout;
        for (int i = 0; i < viewGroup.getChildCount(); i++) {
            View childView = viewGroup.getChildAt(i);
            if (childView instanceof SeekBar) {
                SeekBar seekBar = (SeekBar) childView;
                setSeekBarVisibility(seekBar, false);
            }
        }
        if ("smooth".equals(tag)) {
            Log.d(TAG, "Smooth button clicked");
            mSmoothSeekBar.setVisibility(View.VISIBLE);
        } else if ("facewhitening".equals(tag)) {
            Log.d(TAG, "Whiten button clicked");
            mWhiteningSeekBar.setVisibility(View.VISIBLE);
        } else if ("faceslim".equals(tag)) {
            Log.d(TAG, "faceslim button clicked");
            mFaceSlimSeekBar.setVisibility(View.VISIBLE);
        } else if ("eyezoom".equals(tag)) {
            Log.d(TAG, "eyezoom button clicked: " + tag);
            mEyeZoomSeekBar.setVisibility(View.VISIBLE);
        } else if ("lipstick".equals(tag)) {
            Log.d(TAG, "lipstick button clicked: " + tag);
            mLipStickSeekBar.setVisibility(View.VISIBLE);
        } else if ("blusher".equals(tag)) {
            Log.d(TAG, "blusher button clicked: " + tag);
            mBlusherSeekBar.setVisibility(View.VISIBLE);
        }
    }

    private void setSeekBarVisibility(SeekBar seekBar, boolean isVisible) {
        if (seekBar != null) {
            if (isVisible) {
                seekBar.setVisibility(View.VISIBLE);
            } else {
                seekBar.setVisibility(View.INVISIBLE);
            }
        }
    }

    private void setSeekBarLayoutVisibility(FrameLayout layout, boolean isVisible) {
        if (layout != null) {
            if (isVisible) {
                layout.setVisibility(View.VISIBLE);
            } else {
                layout.setVisibility(View.INVISIBLE);
            }
        }
    }

    @Override
    public void onWindowVisibilityChanged(int visibility) {
        super.onWindowVisibilityChanged(visibility);
        if (visibility != VISIBLE && !mIsHiddenOrHiding) {
            // Collapse mode options when window is not visible.
            setVisibility(INVISIBLE);
            if (mMainBar != null) {
                mMainBar.setVisibility(VISIBLE);
            }
            if (mActiveBar != null && mActiveBar != mMainBar) {
                mActiveBar.setVisibility(INVISIBLE);
            }
            if (mViewToShowHide != null && mShouldShowModeOptionsToggle
                    && !isOtherViewOverlay()) {
                mViewToShowHide.setVisibility(VISIBLE);
            }
            mShouldShowModeOptionsToggle = true;
            mIsHiddenOrHiding = true;
        }
    }

    @Override
    public void onLayout(boolean changed, int left, int top, int right, int bottom) {
        if (changed) {
            mIsPortrait = (getResources().getConfiguration().orientation ==
                           Configuration.ORIENTATION_PORTRAIT);

            int buttonSize = getResources()
                .getDimensionPixelSize(R.dimen.option_button_circle_size);
            int buttonPadding = getResources()
                .getDimensionPixelSize(R.dimen.mode_options_toggle_padding);

            float rLeft, rRight, rTop, rBottom;
            if (mIsPortrait) {
                rLeft = getWidth() - buttonPadding - buttonSize;
                rTop = (getHeight() - buttonSize) / 2.0f;
            } else {
                rLeft = buttonPadding;
                rTop = buttonPadding;
            }
            rRight = rLeft + buttonSize;
            rBottom = rTop + buttonSize;
            mAnimateFrom.set(rLeft, rTop, rRight, rBottom);

            setupAnimators();
            setupToggleButtonParams();
        }

        super.onLayout(changed, left, top, right, bottom);
    }

    @Override
    public void onDraw(Canvas canvas) {
        if (mDrawCircle) {
            canvas.drawCircle(mAnimateFrom.centerX(), mAnimateFrom.centerY(), mRadius, mPaint);
        } else if (mFill) {
            canvas.drawPaint(mPaint);
        }
        super.onDraw(canvas);
    }

    private void setupToggleButtonParams() {
        int size = (mIsPortrait ? getHeight() : getWidth());

        for (int i = 0; i < mFaceBeautyOptionsButtons.getChildCount(); i++) {
            View button = mFaceBeautyOptionsButtons.getChildAt(i);
            if (button instanceof MultiToggleImageButton) {
                MultiToggleImageButton toggleButton = (MultiToggleImageButton) button;
                toggleButton.setParentSize(size);
                toggleButton.setAnimDirection(mIsPortrait ?
                        MultiToggleImageButton.ANIM_DIRECTION_VERTICAL :
                        MultiToggleImageButton.ANIM_DIRECTION_HORIZONTAL);
            }
        }
    }

    private void setupAnimators() {
        if (mVisibleAnimator != null) {
            mVisibleAnimator.end();
        }
        if (mHiddenAnimator != null) {
            mHiddenAnimator.end();
        }

        final float fullSize = (mIsPortrait ? (float) getWidth() : (float) getHeight());

        // show
        {
            final ValueAnimator radiusAnimator =
                ValueAnimator.ofFloat(mAnimateFrom.width()/2.0f,
                    fullSize-mAnimateFrom.width()/2.0f);
            radiusAnimator.setDuration(RADIUS_ANIMATION_TIME);
            radiusAnimator.addUpdateListener(new ValueAnimator.AnimatorUpdateListener() {
                @Override
                public void onAnimationUpdate(ValueAnimator animation) {
                    mRadius = (Float) animation.getAnimatedValue();
                    mDrawCircle = true;
                    mFill = false;
                }
            });
            radiusAnimator.addListener(new AnimatorListenerAdapter() {
                @Override
                public void onAnimationEnd(Animator animation) {
                    mDrawCircle = false;
                    mFill = true;
                }
            });

            final ValueAnimator alphaAnimator = ValueAnimator.ofFloat(0.0f, 1.0f);
            alphaAnimator.setDuration(SHOW_ALPHA_ANIMATION_TIME);
            alphaAnimator.addUpdateListener(new ValueAnimator.AnimatorUpdateListener() {
                @Override
                public void onAnimationUpdate(ValueAnimator animation) {
                    mActiveBar.setAlpha((Float) animation.getAnimatedValue());
                }
            });
            alphaAnimator.addListener(new AnimatorListenerAdapter() {
                @Override
                public void onAnimationEnd(Animator animation) {
                    mActiveBar.setAlpha(1.0f);
                }
            });

            final int deltaX = getResources()
                .getDimensionPixelSize(R.dimen.mode_options_buttons_anim_delta_x);
            int childCount = mActiveBar.getChildCount();
            ArrayList<Animator> paddingAnimators = new ArrayList<Animator>();
            for (int i = 0; i < childCount; i++) {
                final View button;
                if (mIsPortrait) {
                    button = mActiveBar.getChildAt(i);
                } else {
                    button = mActiveBar.getChildAt(childCount-1-i);
                }

                final ValueAnimator paddingAnimator =
                    ValueAnimator.ofFloat(deltaX*(childCount-i), 0.0f);
                paddingAnimator.setDuration(PADDING_ANIMATION_TIME);
                paddingAnimator.addUpdateListener(new ValueAnimator.AnimatorUpdateListener() {
                    @Override
                    public void onAnimationUpdate(ValueAnimator animation) {
                        if (mIsPortrait) {
                            button.setTranslationX((Float) animation.getAnimatedValue());
                        } else {
                            button.setTranslationY(-((Float) animation.getAnimatedValue()));
                        }
                        invalidate();
                    }
                });

                paddingAnimators.add(paddingAnimator);
            }

            AnimatorSet paddingAnimatorSet = new AnimatorSet();
            paddingAnimatorSet.playTogether(paddingAnimators);

            mVisibleAnimator = new AnimatorSet();
            mVisibleAnimator.setInterpolator(Gusterpolator.INSTANCE);
            mVisibleAnimator.playTogether(radiusAnimator, alphaAnimator, paddingAnimatorSet);
        }

        // hide
        {
            final ValueAnimator radiusAnimator =
                ValueAnimator.ofFloat(fullSize-mAnimateFrom.width()/2.0f,
                    mAnimateFrom.width()/2.0f);
            radiusAnimator.setDuration(RADIUS_ANIMATION_TIME);
            radiusAnimator.addUpdateListener(new ValueAnimator.AnimatorUpdateListener() {
                @Override
                public void onAnimationUpdate(ValueAnimator animation) {
                    mRadius = (Float) animation.getAnimatedValue();
                    mDrawCircle = true;
                    mFill = false;
                    invalidate();
                }
            });
            radiusAnimator.addListener(new AnimatorListenerAdapter() {
                @Override
                public void onAnimationEnd(Animator animation) {
                    if (mViewToShowHide != null) {
                        if (mShouldShowModeOptionsToggle && !isOtherViewOverlay()) {
                            mViewToShowHide.setVisibility(View.VISIBLE);
                        }
                        mShouldShowModeOptionsToggle = true;
                        mDrawCircle = false;
                        mFill = false;
                        invalidate();
                    }
                }
            });

            final ValueAnimator alphaAnimator = ValueAnimator.ofFloat(1.0f, 0.0f);
            alphaAnimator.setDuration(HIDE_ALPHA_ANIMATION_TIME);
            alphaAnimator.addUpdateListener(new ValueAnimator.AnimatorUpdateListener() {
                @Override
                public void onAnimationUpdate(ValueAnimator animation) {
                    mActiveBar.setAlpha((Float) animation.getAnimatedValue());
                    invalidate();
                }
            });
            alphaAnimator.addListener(new AnimatorListenerAdapter() {
                @Override
                public void onAnimationEnd(Animator animation) {
                    setVisibility(View.INVISIBLE);
                    if (mActiveBar != mMainBar) {
                        mActiveBar.setAlpha(1.0f);
                        mActiveBar.setVisibility(View.INVISIBLE);
                    }
                    mMainBar.setAlpha(1.0f);
                    mMainBar.setVisibility(View.VISIBLE);
                    mActiveBar = mMainBar;
                    invalidate();
                }
            });

            mHiddenAnimator = new AnimatorSet();
            mHiddenAnimator.setInterpolator(Gusterpolator.INSTANCE);
            mHiddenAnimator.playTogether(radiusAnimator, alphaAnimator);
        }
    }

    public void animateVisible() {
        if (mIsHiddenOrHiding) {
            if (mViewToShowHide != null) {
                mViewToShowHide.setVisibility(View.INVISIBLE);
            }
            mHiddenAnimator.cancel();
            mVisibleAnimator.end();
            setVisibility(View.VISIBLE);
            mVisibleAnimator.start();
            if (mListener.isPresent()) {
                mListener.get().onBeginToShowModeOptions();
            }
        }
        mIsHiddenOrHiding = false;
    }

    public void animateHidden() {
        if (!mIsHiddenOrHiding) {
            mVisibleAnimator.cancel();
            mHiddenAnimator.end();
            mHiddenAnimator.start();
            if (mListener.isPresent()) {
                mListener.get().onBeginToHideModeOptions();
            }
        }
        mIsHiddenOrHiding = true;
    }

    public void animateHidden(boolean showToggle) {
        if (!mIsHiddenOrHiding) {
            mVisibleAnimator.cancel();
            mHiddenAnimator.end();
            mShouldShowModeOptionsToggle = showToggle;
            mHiddenAnimator.start();
        }
        mIsHiddenOrHiding = true;
    }

    public void updateUIByOrientation() {
        for (int i = 0; i < mFaceBeautyOptionsButtons.getChildCount(); i++)
            mFaceBeautyOptionsButtons.getChildAt(i).setRotation(CameraUtil.mUIRotated);
    }
}