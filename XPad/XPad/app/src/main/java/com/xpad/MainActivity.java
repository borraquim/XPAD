package com.xpad;

import android.app.Activity;
import android.content.ComponentName;
import android.content.ServiceConnection;
import android.content.pm.PackageManager;
import android.os.Bundle;
import android.os.IBinder;
import android.view.Gravity;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.TextView;
import rikka.shizuku.Shizuku;

public class MainActivity extends Activity {
    private IPadService service;
    private TextView status;
    private Shizuku.UserServiceArgs args;

    private final ServiceConnection connection = new ServiceConnection() {
        @Override public void onServiceConnected(ComponentName n, IBinder b) {
            service = IPadService.Stub.asInterface(b);
            activate();
        }
        @Override public void onServiceDisconnected(ComponentName n) { service = null; }
    };

    @Override protected void onCreate(Bundle state) {
        super.onCreate(state);
        args = new Shizuku.UserServiceArgs(new ComponentName(getPackageName(), PadService.class.getName()))
                .daemon(true).processNameSuffix("pad").version(1);

        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setGravity(Gravity.CENTER);
        root.setPadding(48, 48, 48, 48);
        status = new TextView(this);
        status.setTextSize(18);
        status.setGravity(Gravity.CENTER);
        status.setText("1. Inicie o Shizuku\n2. Conecte o controle\n3. Toque em Ativar");
        root.addView(status);
        addButton(root, "Ativar modo Xbox", this::connect);
        addButton(root, "Desativar", () -> {
            try {
                if (service != null) service.stop();
                status.setText("Desativado.");
            } catch (Exception e) { status.setText("Erro: " + e.getMessage()); }
        });
        setContentView(root);
    }

    private void addButton(LinearLayout root, String label, Runnable action) {
        Button b = new Button(this);
        b.setText(label);
        b.setOnClickListener(v -> action.run());
        root.addView(b);
    }

    private void connect() {
        if (!Shizuku.pingBinder()) {
            status.setText("Abra o app Shizuku e inicie o serviço.");
        } else if (Shizuku.checkSelfPermission() != PackageManager.PERMISSION_GRANTED) {
            status.setText("Permita o acesso e toque em Ativar de novo.");
            Shizuku.requestPermission(1);
        } else if (service == null) {
            Shizuku.bindUserService(args, connection);
        } else {
            activate();
        }
    }

    private void activate() {
        try {
            status.setText(service.start(getApplicationInfo().nativeLibraryDir + "/libxpad.so"));
        } catch (Exception e) {
            status.setText("Erro: " + e.getMessage());
        }
    }
}
