package com.ollie.bsmod;

import android.app.Service;
import android.content.Intent;
import android.graphics.PixelFormat;
import android.os.Build;
import android.os.IBinder;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.View;
import android.view.WindowManager;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.Switch;
import android.widget.TextView;

public class MenuService extends Service {
    static {
        System.loadLibrary("bsmod");
    }

    public static native void nativeSetFeature(int id, boolean on);
    public static native boolean nativeGetFeature(int id);
    public static native String nativeStatus();

    // Feature IDs must match Menu.h
    private static final int F_AIMBOT = 0;
    private static final int F_AIM_PREDICT = 1;
    private static final int F_AUTO_DODGE = 2;
    private static final int F_DODGE_PROJECTILES = 3;
    private static final int F_SHOW_STATUS = 4;

    private WindowManager wm;
    private View bubble;
    private View panel;
    private WindowManager.LayoutParams bubbleLp;
    private WindowManager.LayoutParams panelLp;

    @Override
    public IBinder onBind(Intent intent) {
        return null;
    }

    @Override
    public void onCreate() {
        super.onCreate();
        wm = (WindowManager) getSystemService(WINDOW_SERVICE);
        int type = (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O)
                ? WindowManager.LayoutParams.TYPE_APPLICATION_OVERLAY
                : WindowManager.LayoutParams.TYPE_PHONE;
        buildBubble(type);
        buildPanel(type);

        // Defaults on
        nativeSetFeature(F_AIMBOT, true);
        nativeSetFeature(F_AIM_PREDICT, true);
        nativeSetFeature(F_AUTO_DODGE, true);
        nativeSetFeature(F_DODGE_PROJECTILES, true);
    }

    private void buildBubble(int type) {
        Button b = new Button(this);
        b.setText("BS");
        b.setAlpha(0.85f);

        bubbleLp = new WindowManager.LayoutParams(
                WindowManager.LayoutParams.WRAP_CONTENT,
                WindowManager.LayoutParams.WRAP_CONTENT,
                type,
                WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE,
                PixelFormat.TRANSLUCENT);
        bubbleLp.gravity = Gravity.TOP | Gravity.START;
        bubbleLp.x = 40;
        bubbleLp.y = 200;

        b.setOnTouchListener(new View.OnTouchListener() {
            private int lastX;
            private int lastY;
            private float touchX;
            private float touchY;
            private long down;

            @Override
            public boolean onTouch(View v, MotionEvent e) {
                switch (e.getAction()) {
                    case MotionEvent.ACTION_DOWN:
                        down = System.currentTimeMillis();
                        lastX = bubbleLp.x;
                        lastY = bubbleLp.y;
                        touchX = e.getRawX();
                        touchY = e.getRawY();
                        return true;
                    case MotionEvent.ACTION_MOVE:
                        bubbleLp.x = lastX + (int) (e.getRawX() - touchX);
                        bubbleLp.y = lastY + (int) (e.getRawY() - touchY);
                        wm.updateViewLayout(bubble, bubbleLp);
                        return true;
                    case MotionEvent.ACTION_UP:
                        if (System.currentTimeMillis() - down < 180) {
                            togglePanel();
                        }
                        return true;
                    default:
                        return false;
                }
            }
        });

        bubble = b;
        wm.addView(bubble, bubbleLp);
    }

    private void buildPanel(int type) {
        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        int p = (int) (12 * getResources().getDisplayMetrics().density);
        root.setPadding(p, p, p, p);
        root.setBackgroundColor(0xEE1E1E1E);

        TextView title = new TextView(this);
        title.setText("BS Mod");
        title.setTextColor(0xFFFFFFFF);
        title.setTextSize(18f);
        root.addView(title);

        TextView status = new TextView(this);
        status.setTextColor(0xFFB0FFB0);
        status.setText(nativeStatus());
        root.addView(status);

        root.addView(makeSwitch("Auto Aim", F_AIMBOT));
        root.addView(makeSwitch("Aim Prediction", F_AIM_PREDICT));
        root.addView(makeSwitch("Auto Dodge", F_AUTO_DODGE));
        root.addView(makeSwitch("Dodge Projectiles", F_DODGE_PROJECTILES));

        Button hide = new Button(this);
        hide.setText("Hide");
        hide.setOnClickListener(v -> panel.setVisibility(View.GONE));
        root.addView(hide);

        panelLp = new WindowManager.LayoutParams(
                WindowManager.LayoutParams.WRAP_CONTENT,
                WindowManager.LayoutParams.WRAP_CONTENT,
                type,
                WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE,
                PixelFormat.TRANSLUCENT);
        panelLp.gravity = Gravity.CENTER;
        panel = root;
        panel.setVisibility(View.GONE);
        wm.addView(panel, panelLp);
    }

    private Switch makeSwitch(String label, int id) {
        Switch s = new Switch(this);
        s.setText(label);
        s.setTextColor(0xFFFFFFFF);
        s.setChecked(nativeGetFeature(id));
        s.setOnCheckedChangeListener((btn, on) -> nativeSetFeature(id, on));
        return s;
    }

    private void togglePanel() {
        if (panel.getVisibility() == View.VISIBLE) {
            panel.setVisibility(View.GONE);
        } else {
            // Refresh status when opening
            if (panel instanceof LinearLayout) {
                LinearLayout root = (LinearLayout) panel;
                // status is child index 1
                if (root.getChildCount() > 1 && root.getChildAt(1) instanceof TextView) {
                    ((TextView) root.getChildAt(1)).setText(nativeStatus());
                }
            }
            panel.setVisibility(View.VISIBLE);
        }
    }

    @Override
    public void onDestroy() {
        super.onDestroy();
        if (bubble != null) {
            wm.removeView(bubble);
            bubble = null;
        }
        if (panel != null) {
            wm.removeView(panel);
            panel = null;
        }
    }
}
