package com.android.camera.widget.wheelview;

import android.app.Activity;
import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.ColorFilter;
import android.graphics.Paint;
import android.graphics.PixelFormat;
import android.graphics.drawable.Drawable;
import android.util.AttributeSet;
import android.util.Log;
import android.util.TypedValue;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.View;
import android.view.ViewGroup;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import android.widget.Button;
import com.android.camera2.R;
import java.util.ArrayList;
import java.util.List;
import android.graphics.Bitmap;
import android.graphics.Matrix;
import android.graphics.drawable.BitmapDrawable;

public class NewWheelView extends ScrollView {
    private String selectedTextColor="#FFFFFFFF";//被选中的文字的颜色
    private String unSelectedTextColor="#909497";//未被选中的文字的颜色
    private String dividerColor="#eeeeee";//分割线的颜色
    private int itemPadding=10;//item上下的padding，单位dp
    private int itemTextSize=12;//item的字体大小，单位sp
    public static final String TAG = NewWheelView.class.getSimpleName();
    private Drawable centerDrawable;
    private int wheelForeground = R.drawable.wheel_val;
    private boolean mIsEnabled = true;
    private Button mPhotoButton, mVideoButton;

    public interface OnWheelViewListener {
        void onSelected(int selectedIndex, String item);
        void onOverScrolled(boolean clampedY);
    }

    private Context context;

    private LinearLayout views;

    public NewWheelView(Context context) {
        super(context);
        init(context);
    }

    public NewWheelView(Context context, AttributeSet attrs) {
        super(context, attrs);
        init(context);
    }

    public NewWheelView(Context context, AttributeSet attrs, int defStyle) {
        super(context, attrs, defStyle);
        init(context);
    }

    List<String> items;

    private List<String> getItems() {
        return items;
    }

    public void setItems(List<String> list, int modeIndex) {
        if (null == items) {
            items = new ArrayList<String>();
        }
        items.clear();
        items.addAll(list);

        for (int i = 0; i < offset; i++) {
            items.add(0, "");
            items.add("");
        }
        initData(modeIndex);
    }


    public static final int OFF_SET_DEFAULT = 1;
    int offset = OFF_SET_DEFAULT; // 偏移量（需要在最前面和最后面补全）

    public int getOffset() {
        return offset;
    }

    public void setOffset(int offset) {
        this.offset = offset;
    }

    int displayItemCount; // 每页显示的数量

    int selectedIndex = 0;


    private void init(Context context) {
        this.context = context;
        this.setVerticalScrollBarEnabled(false);

        views = new LinearLayout(context);
        views.setOrientation(LinearLayout.VERTICAL);
        this.addView(views);

        scrollerTask = new Runnable() {

            public void run() {

                int newY = getScrollY();
                if (initialY - newY == 0) { // stopped
                    final int remainder = initialY % itemHeight;
                    final int divided = initialY / itemHeight;
                    if (remainder == 0) {
                        selectedIndex = divided + offset;

                        onSeletedCallBack();
                    } else {
                        if (remainder > itemHeight / 2) {
                            NewWheelView.this.post(new Runnable() {
                                @Override
                                public void run() {
                                    NewWheelView.this.smoothScrollTo(0, initialY - remainder + itemHeight);
                                    selectedIndex = divided + offset + 1;
                                    onSeletedCallBack();
                                }
                            });
                        } else {
                            NewWheelView.this.post(new Runnable() {
                                @Override
                                public void run() {
                                    NewWheelView.this.smoothScrollTo(0, initialY - remainder);
                                    selectedIndex = divided + offset;
                                    onSeletedCallBack();
                                }
                            });
                        }


                    }


                } else {
                    initialY = getScrollY();
                    NewWheelView.this.postDelayed(scrollerTask, newCheck);
                }
            }
        };


    }

    int initialY;

    Runnable scrollerTask;
    int newCheck = 50;

    public void startScrollerTask() {
        initialY = getScrollY();
        this.postDelayed(scrollerTask, newCheck);
    }

    private void initData(int modeIndex) {
        displayItemCount = offset * 2 + 1;

        for (String item : items) {
            views.addView(createView(item));
        }
        mPhotoButton = (Button) views.getChildAt(1);
        mPhotoButton.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                if (null != onWheelViewListener) {
                    try {
                        onWheelViewListener.onSelected(0, items.get(0));
                    } catch (Exception e) {
                        e.printStackTrace();
                    }
                }
                setSeletion(0);
            }
        });
        mVideoButton = (Button) views.getChildAt(2);
        mVideoButton.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                if (null != onWheelViewListener) {
                    try {
                        onWheelViewListener.onSelected(1, items.get(1));
                    } catch (Exception e) {
                        e.printStackTrace();
                    }
                }
                setSeletion(1);
            }
        });
        setButtonUI(modeIndex + 1);
    }

    int itemHeight = 0;

    private Button createView(String item) {
        Button btn = new Button(context);
        btn.setLayoutParams(new LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT));
        btn.setSingleLine(true);
        btn.setTextSize(TypedValue.COMPLEX_UNIT_SP, itemTextSize);
        btn.setText(item);
        btn.setGravity(Gravity.CENTER);
        btn.setBackground(null);
        int padding = dip2px(itemPadding);
        btn.setPadding(padding, padding, padding, padding);
        if (0 == itemHeight) {
            itemHeight = getViewMeasuredHeight(btn);
            // itemHeight: " + itemHeight + ",displayItemCount:" + displayItemCount);
            views.setLayoutParams(new LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, itemHeight * displayItemCount));
            LinearLayout.LayoutParams lp = (LinearLayout.LayoutParams) this.getLayoutParams();
            this.setLayoutParams(new LinearLayout.LayoutParams(lp.width, itemHeight * displayItemCount));
        }
        return btn;
    }


    @Override
    protected void onScrollChanged(int l, int t, int oldl, int oldt) {
        super.onScrollChanged(l, t, oldl, oldt);
        //refreshItemView(t);
        if (t > oldt) {//向下滚动
            scrollDirection = SCROLL_DIRECTION_DOWN;
        } else {//向上滚动
            scrollDirection = SCROLL_DIRECTION_UP;
        }
    }

    @Override
    protected void onOverScrolled(int scrollX, int scrollY, boolean clampedX,
            boolean clampedY) {
        super.onOverScrolled(scrollX, scrollY, clampedX, clampedY);
        onWheelViewListener.onOverScrolled(clampedY);
        if (clampedY) {
            refreshItemView(scrollY);
        }
     }

    private void refreshItemView(int y) {
        int position = y / itemHeight + offset;
        int remainder = y % itemHeight;
        int divided = y / itemHeight;

        if (remainder == 0) {
            position = divided + offset;
        } else {
            if (remainder > itemHeight / 2) {
                position = divided + offset + 1;
            }
        }
        setButtonUI(position);
    }

    private void setButtonUI(int modeIndex) {
        int childSize = views.getChildCount();
        for (int i = 0; i < childSize; i++) {
            Button btn = (Button) views.getChildAt(i);
            if (null == btn) {
                return;
            }
            if (modeIndex == i) {
                btn.setTextColor(Color.parseColor(selectedTextColor));//设置被选中的item的字体颜色
                btn.setTextSize(14);
            } else {
                btn.setTextColor(Color.parseColor(unSelectedTextColor));
                btn.setTextSize(12);
            }
        }
    }

    /**
     * 获取选中区域的边界
     */
    int[] selectedAreaBorder;

    private int[] obtainSelectedAreaBorder() {
        if (null == selectedAreaBorder) {
            selectedAreaBorder = new int[2];
            selectedAreaBorder[0] = itemHeight * offset;
            selectedAreaBorder[1] = itemHeight * (offset + 1);
        }
        return selectedAreaBorder;
    }


    private int scrollDirection = -1;
    private static final int SCROLL_DIRECTION_UP = 0;
    private static final int SCROLL_DIRECTION_DOWN = 1;

    Paint paint;
    int viewWidth;

    @Override
    public void setBackgroundDrawable(Drawable background) {
        if (centerDrawable == null) {
			centerDrawable = getContext().getResources().getDrawable(wheelForeground);
		}
        background = new Drawable() {
            @Override
            public void draw(Canvas canvas) {
                int heightCenter = getHeight() / 2;
                int widthCenter = getWidth() / 2;
		        int widthOffset = (int) (getWidth() / 3);
                int heightOffset = (int) (itemHeight / 3.5f);
                int left = widthCenter - widthOffset;
                int top = heightCenter - heightOffset;
                int right = widthCenter + widthOffset;
                int bottom = heightCenter + heightOffset;
		        centerDrawable.setBounds(left, top, right, bottom);
                centerDrawable.draw(canvas);
            }

            @Override
            public void setAlpha(int alpha) {

            }

            @Override
            public void setColorFilter(ColorFilter cf) {

            }

            @Override
            public int getOpacity() {
                return PixelFormat.TRANSLUCENT;
            }
        };


        super.setBackgroundDrawable(background);

    }

    /*@Override
	protected void onDraw(Canvas canvas) {
		super.onDraw(canvas);
        int center = getHeight() * 2 / 3;
		int offset = (int) (itemHeight / 2);
        int top = center - offset + 5;
        int right = getWidth();
        int bottom = center + offset;
		centerDrawable.setBounds(0, top, right, bottom);
        centerDrawable.draw(canvas);
	}*/

    @Override
    protected void onSizeChanged(int w, int h, int oldw, int oldh) {
        super.onSizeChanged(w, h, oldw, oldh);
        Log.d(TAG, "w: " + w + ", h: " + h + ", oldw: " + oldw + ", oldh: " + oldh);
        viewWidth = w;
        setBackgroundDrawable(null);
    }

    /**
     * 选中回调
     */
    private void onSeletedCallBack() {
        if (null != onWheelViewListener) {
            try {
                onWheelViewListener.onSelected(selectedIndex - 1, items.get(selectedIndex));
            } catch (Exception e) {
                e.printStackTrace();
            }
        }
    }

    public void setSeletion(int position) {
        final int p = position;
        selectedIndex = p + offset;
        this.post(new Runnable() {
            @Override
            public void run() {
                NewWheelView.this.scrollTo(0, p * itemHeight);
                setButtonUI(position + 1);
                try {
                    onWheelViewListener.onSelected(position, items.get(position));
                } catch (Exception e) {
                    e.printStackTrace();
                }
            }
        });

    }

    public String getSeletedItem() {
        return items.get(selectedIndex);
    }

    public int getSeletedIndex() {
        return selectedIndex - offset;
    }


    @Override
    public void fling(int velocityY) {
        super.fling(velocityY / 3);
    }

    @Override
    public boolean onTouchEvent(MotionEvent ev) {
        if (ev.getAction() == MotionEvent.ACTION_UP) {
            if (mIsEnabled)
                startScrollerTask();
        }
        return super.onTouchEvent(ev);
    }

    private OnWheelViewListener onWheelViewListener;

    public OnWheelViewListener getOnWheelViewListener() {
        return onWheelViewListener;
    }

    public void setOnWheelViewListener(OnWheelViewListener onWheelViewListener) {
        this.onWheelViewListener = onWheelViewListener;
    }

    private int dip2px(float dpValue) {
        final float scale = context.getResources().getDisplayMetrics().density;
        return (int) (dpValue * scale + 0.5f);
    }

    private int getViewMeasuredHeight(View view) {
        int width = MeasureSpec.makeMeasureSpec(0, MeasureSpec.UNSPECIFIED);
        int expandSpec = MeasureSpec.makeMeasureSpec(Integer.MAX_VALUE >> 2, MeasureSpec.AT_MOST);
        view.measure(width, expandSpec);
        return view.getMeasuredHeight();
    }

    public String getSelectedTextColor() {
        return selectedTextColor;
    }

    public void setSelectedTextColor(String selectedTextColor) {
        this.selectedTextColor = selectedTextColor;
    }

    public String getUnSelectedTextColor() {
        return unSelectedTextColor;
    }

    public void setUnSelectedTextColor(String unSelectedTextColor) {
        this.unSelectedTextColor = unSelectedTextColor;
    }

    public String getDividerColor() {
        return dividerColor;
    }

    public void setDividerColor(String dividerColor) {
        this.dividerColor = dividerColor;
    }

    public int getItemPadding() {
        return itemPadding;
    }

    public void setItemPadding(int itemPadding) {
        this.itemPadding = itemPadding;
    }

    public int getItemTextSize() {
        return itemTextSize;
    }

    public void setItemTextSize(int itemTextSize) {
        this.itemTextSize = itemTextSize;
    }

    public void setNewWheelViewEnabled(boolean isEnabled) {
        //if (isEnabled)
            //setSeletion(0);
        mPhotoButton.setClickable(isEnabled);
        mVideoButton.setClickable(isEnabled);
        mIsEnabled = isEnabled;
    }
}


