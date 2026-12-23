package com.ollie.bsmod;

import android.content.Intent;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.provider.Settings;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.TextView;

import androidx.appcompat.app.AppCompatActivity;

public class MainActivity extends AppCompatActivity {
    private static final int REQ_OVERLAY = 1337;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);

        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        int p = (int) (16 * getResources().getDisplayMetrics().density);
        root.setPadding(p, p * 2, p, p);

        TextView title = new TextView(this);
        title.setText("BS Mod Menu");
        title.setTextSize(22f);
        root.addView(title);

        TextView hint = new TextView(this);
        hint.setText("1) Grant overlay permission.\n2) Start menu.\n3) Open Brawl Stars inside a virtual/cloner app with this module loaded.\nNo PC cable needed.");
        hint.setPadding(0, p, 0, p);
        root.addView(hint);

        Button perm = new Button(this);
        perm.setText("Grant overlay permission");
        perm.setOnClickListener(v -> {
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.M) {
                Intent i = new Intent(Settings.ACTION_MANAGE_OVERLAY_PERMISSION,
                        Uri.parse("package:" + getPackageName()));
                startActivityForResult(i, REQ_OVERLAY);
            }
        });
        root.addView(perm);

        Button start = new Button(this);
        start.setText("Start menu");
        start.setOnClickListener(v -> {
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.M && !Settings.canDrawOverlays(this)) {
                hint.setText("Overlay permission not granted yet.");
                return;
            }
            startService(new Intent(this, MenuService.class));
            hint.setText("Menu running. Open game in virtual space.");
        });
        root.addView(start);

        Button stop = new Button(this);
        stop.setText("Stop menu");
        stop.setOnClickListener(v -> {
            stopService(new Intent(this, MenuService.class));
            hint.setText("Menu stopped.");
        });
        root.addView(stop);

        setContentView(root);
    }
}
