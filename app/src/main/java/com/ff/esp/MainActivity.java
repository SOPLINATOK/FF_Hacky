package com.ff.esp;

import android.app.Activity;
import android.content.Intent;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.provider.Settings;
import android.widget.Button;
import android.widget.Toast;

public class MainActivity extends Activity {
    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        Button btn = new Button(this);
        btn.setText("START AIMBOT (ROOT)");
        
        btn.setOnClickListener(v -> {
            if (isRooted()) {
                if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.M && !Settings.canDrawOverlays(this)) {
                    startActivity(new Intent(Settings.ACTION_MANAGE_OVERLAY_PERMISSION, Uri.parse("package:" + getPackageName())));
                } else {
                    startService(new Intent(this, MenuOverlay.class));
                    Intent launchIntent = getPackageManager().getLaunchIntentForPackage("com.dts.freefireth");
                    if (launchIntent != null) {
                        startActivity(launchIntent);
                    }
                }
            } else {
                Toast.makeText(this, "Root Access Denied! App requires root.", Toast.LENGTH_LONG).show();
            }
        });
        setContentView(btn);
    }

    private boolean isRooted() {
        try { return Runtime.getRuntime().exec("su -c id").waitFor() == 0; } catch (Exception e) { return false; }
    }
}
