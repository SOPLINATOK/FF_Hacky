package com.ff.esp;

import android.app.Service;
import android.content.Intent;
import android.graphics.Color;
import android.graphics.PixelFormat;
import android.os.IBinder;
import android.view.Gravity;
import android.view.WindowManager;
import android.widget.LinearLayout;
import android.widget.Switch;
import android.widget.RadioGroup;
import android.widget.RadioButton;
import android.widget.TextView;

public class MenuOverlay extends Service {
    static { System.loadLibrary("native-lib"); }
    
    public native void setAimbotState(boolean state);
    public native void setTargetBone(int bone);

    private LinearLayout menuLayout;
    private WindowManager windowManager;

    @Override
    public IBinder onBind(Intent intent) { return null; }

    @Override
    public void onCreate() {
        super.onCreate();
        windowManager = (WindowManager) getSystemService(WINDOW_SERVICE);
        
        menuLayout = new LinearLayout(this);
        menuLayout.setOrientation(LinearLayout.VERTICAL);
        menuLayout.setBackgroundColor(Color.parseColor("#DD1A1A1A"));
        menuLayout.setPadding(40, 40, 40, 40);

        TextView title = new TextView(this);
        title.setText("KOVAK AIMBOT MENU");
        title.setTextColor(Color.GREEN);
        title.setTextSize(18f);
        menuLayout.addView(title);

        Switch aimSwitch = new Switch(this);
        aimSwitch.setText("Enable Aimbot");
        aimSwitch.setTextColor(Color.WHITE);
        aimSwitch.setOnCheckedChangeListener((buttonView, isChecked) -> setAimbotState(isChecked));
        menuLayout.addView(aimSwitch);

        TextView targetText = new TextView(this);
        targetText.setText("Target Bone:");
        targetText.setTextColor(Color.WHITE);
        targetText.setPadding(0, 20, 0, 10);
        menuLayout.addView(targetText);

        RadioGroup radioGroup = new RadioGroup(this);
        radioGroup.setOrientation(RadioGroup.HORIZONTAL);

        RadioButton rbHead = new RadioButton(this);
        rbHead.setText("Head");
        rbHead.setTextColor(Color.WHITE);
        rbHead.setId(1);

        RadioButton rbNeck = new RadioButton(this);
        rbNeck.setText("Neck");
        rbNeck.setTextColor(Color.WHITE);
        rbNeck.setId(2);

        RadioButton rbChest = new RadioButton(this);
        rbChest.setText("Chest");
        rbChest.setTextColor(Color.WHITE);
        rbChest.setId(3);

        radioGroup.addView(rbHead);
        radioGroup.addView(rbNeck);
        radioGroup.addView(rbChest);
        radioGroup.check(1);

        radioGroup.setOnCheckedChangeListener((group, checkedId) -> {
            if (checkedId == 1) setTargetBone(0);
            else if (checkedId == 2) setTargetBone(1);
            else if (checkedId == 3) setTargetBone(2);
        });

        menuLayout.addView(radioGroup);

        WindowManager.LayoutParams params = new WindowManager.LayoutParams(
            WindowManager.LayoutParams.WRAP_CONTENT,
            WindowManager.LayoutParams.WRAP_CONTENT,
            WindowManager.LayoutParams.TYPE_APPLICATION_OVERLAY,
            WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE,
            PixelFormat.TRANSLUCENT
        );
        params.gravity = Gravity.TOP | Gravity.START;
        params.x = 50;
        params.y = 150;
        windowManager.addView(menuLayout, params);
    }

    @Override
    public void onDestroy() {
        super.onDestroy();
        if (menuLayout != null) windowManager.removeView(menuLayout);
    }
}
