package com.android.camera;


import android.content.Context;
import android.util.AttributeSet;
import android.util.Log;
import android.view.View;
import android.widget.TextView;

import androidx.constraintlayout.widget.ConstraintLayout;

import com.android.camera2.R;



public class WatermarkTemplateLayout extends ConstraintLayout {

    private static final String TAG = "WatermarkTemplateLayout";

    public WatermarkTemplateLayout(Context context) {
        this(context, null);
    }

    TextView device_text;
    TextView date_text;

    TextView custom_text;

    public WatermarkTemplateLayout(Context context, AttributeSet attrs) {
        super(context, attrs);
        View inflate = ConstraintLayout.inflate(context, R.layout.watermark, this);
        device_text = inflate.findViewById(R.id.device_text);
        date_text = inflate.findViewById(R.id.date_text);
        custom_text = inflate.findViewById(R.id.custom_text);

        setDeviceText("RK3588");
        setCustomText("Camera2");
    }

    public void setDateText(CharSequence text) {
        Log.d(TAG,"setDateText:"+text);
        date_text.setText(text);
        boolean visibale = text.length() > 0;
        date_text.setVisibility(visibale ? VISIBLE : GONE);
    }

    public void setCustomText(CharSequence text) {
        Log.d(TAG,"setCustomText:"+text);

        custom_text.setText(text);
        boolean visibale = text.length() > 0;
        custom_text.setVisibility(visibale ? VISIBLE : GONE);
    }

    public void setDeviceText(CharSequence text) {
        Log.d(TAG,"setDeviceText:"+text);
        device_text.setText(text);
        boolean visibale = text.length() > 0;
        device_text.setVisibility(visibale ? VISIBLE : GONE);
    }
    private void  setTextSize(float size){
        Log.d(TAG,"setDeviceText:"+size);
        device_text.setTextSize(size);
        custom_text.setTextSize(size * 0.8f);
        date_text.setTextSize(size * 0.8f);

    }
    public  void  setTextSizeWith(int width){
        Log.d(TAG,"setTextSizeWith:"+width);
        setTextSize( (20/1080.0f)*width);
    }
}