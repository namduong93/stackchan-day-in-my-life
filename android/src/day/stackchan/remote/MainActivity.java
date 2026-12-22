package day.stackchan.remote;

import android.Manifest;
import android.annotation.SuppressLint;
import android.app.Activity;
import android.bluetooth.BluetoothAdapter;
import android.bluetooth.BluetoothDevice;
import android.bluetooth.BluetoothGatt;
import android.bluetooth.BluetoothGattCallback;
import android.bluetooth.BluetoothGattCharacteristic;
import android.bluetooth.BluetoothGattDescriptor;
import android.bluetooth.BluetoothGattService;
import android.bluetooth.BluetoothManager;
import android.bluetooth.BluetoothProfile;
import android.bluetooth.le.BluetoothLeScanner;
import android.bluetooth.le.ScanCallback;
import android.bluetooth.le.ScanFilter;
import android.bluetooth.le.ScanResult;
import android.bluetooth.le.ScanSettings;
import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import android.content.IntentFilter;
import android.content.pm.PackageManager;
import android.graphics.Color;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.os.ParcelUuid;
import android.view.View;
import android.view.WindowManager;
import android.webkit.JavascriptInterface;
import android.webkit.WebResourceRequest;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.webkit.WebViewClient;

import android.util.Base64;

import java.io.ByteArrayOutputStream;
import java.util.ArrayDeque;
import java.util.Collections;
import java.util.UUID;

/**
 * Stack-chan remote. The screen is a local web page (assets/ui); this class only does Bluetooth LE:
 * find Stack-chan, pair with the code shown on its screen, send one-letter commands and pass its state to the page.
 * The app has no INTERNET permission and the page can only load files bundled in the APK.
 */
@SuppressLint("MissingPermission")
public class MainActivity extends Activity {
    static final UUID SVC = UUID.fromString("eafec97c-c93d-4653-9b71-50fdc9fa6287");
    static final UUID CMD = UUID.fromString("bdd6ec4d-25a7-48a6-978e-a886588a8caf");
    static final UUID STATE = UUID.fromString("7bf82a51-669a-429d-a2ab-7e478ed2d183");
    static final UUID CAM = UUID.fromString("a9c1b616-15fd-4ef6-9113-761c344fccbf");
    static final UUID CCCD = UUID.fromString("00002902-0000-1000-8000-00805f9b34fb");

    final Handler ui = new Handler(Looper.getMainLooper());
    WebView web;
    BluetoothAdapter adapter;
    BluetoothGatt gatt;
    BluetoothGattCharacteristic cmdChr, stateChr, camChr;
    byte[][] camParts; int camFrame = -1, camGot;
    boolean started, scanning, ready, pageReady;
    String lastStatus = "idle";
    final ArrayDeque<Runnable> ops = new ArrayDeque<>();   // Android GATT runs one operation at a time
    boolean opBusy;

    @Override protected void onCreate(Bundle b) {
        super.onCreate(b);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        getWindow().setStatusBarColor(Color.rgb(20, 18, 16));
        getWindow().setNavigationBarColor(Color.rgb(20, 18, 16));
        web = new WebView(this);
        web.setBackgroundColor(Color.rgb(20, 18, 16));
        WebSettings s = web.getSettings();
        s.setJavaScriptEnabled(true);
        s.setAllowFileAccess(false);
        s.setAllowContentAccess(false);
        s.setDomStorageEnabled(true);
        s.setTextZoom(100);
        web.setOverScrollMode(View.OVER_SCROLL_NEVER);
        web.setWebViewClient(new WebViewClient() {
            @Override public boolean shouldOverrideUrlLoading(WebView v, WebResourceRequest r) { return true; }  // stay on our page
        });
        web.addJavascriptInterface(new Bridge(), "Remote");
        web.loadUrl("file:///android_asset/ui/index.html");
        setContentView(web);
        adapter = ((BluetoothManager) getSystemService(Context.BLUETOOTH_SERVICE)).getAdapter();
        registerReceiver(bondRx, new IntentFilter(BluetoothDevice.ACTION_BOND_STATE_CHANGED));
        registerReceiver(btRx, new IntentFilter(BluetoothAdapter.ACTION_STATE_CHANGED));
    }

    @Override protected void onStart() { super.onStart(); started = true; begin(); }
    @Override protected void onStop() { super.onStop(); started = false; stopAll(); }
    @Override protected void onDestroy() { unregisterReceiver(bondRx); unregisterReceiver(btRx); super.onDestroy(); }

    boolean hasPerms() {
        return checkSelfPermission(Manifest.permission.BLUETOOTH_SCAN) == PackageManager.PERMISSION_GRANTED
            && checkSelfPermission(Manifest.permission.BLUETOOTH_CONNECT) == PackageManager.PERMISSION_GRANTED;
    }

    void begin() {
        if (!started) return;
        if (!hasPerms()) { status("permission"); return; }
        if (adapter == null || !adapter.isEnabled()) { status("bt_off"); return; }
        if (gatt == null) scan();
    }

    @Override public void onRequestPermissionsResult(int code, String[] p, int[] r) { begin(); }

    // ---------------------------------------------------------------- scan + connect
    final ScanCallback scanCb = new ScanCallback() {
        @Override public void onScanResult(int type, ScanResult r) {
            if (gatt != null) return;
            stopScan();
            status("connecting");
            gatt = r.getDevice().connectGatt(MainActivity.this, false, gattCb, BluetoothDevice.TRANSPORT_LE);
        }
        @Override public void onScanFailed(int code) { scanning = false; ui.postDelayed(MainActivity.this::begin, 2000); }
    };

    void scan() {
        if (scanning) return;
        BluetoothLeScanner sc = adapter.getBluetoothLeScanner();
        if (sc == null) { status("bt_off"); return; }
        status("scanning");
        scanning = true;
        ScanFilter f = new ScanFilter.Builder().setServiceUuid(new ParcelUuid(SVC)).build();
        ScanSettings set = new ScanSettings.Builder().setScanMode(ScanSettings.SCAN_MODE_LOW_LATENCY).build();
        sc.startScan(Collections.singletonList(f), set, scanCb);
    }

    void stopScan() {
        if (!scanning) return;
        scanning = false;
        BluetoothLeScanner sc = adapter.getBluetoothLeScanner();
        if (sc != null) sc.stopScan(scanCb);
    }

    void stopAll() {
        stopScan();
        if (gatt != null) { gatt.disconnect(); gatt.close(); gatt = null; }
        ready = false; cmdChr = stateChr = null; ops.clear(); opBusy = false;
    }

    void reconnectSoon() {
        ui.post(() -> { stopAll(); if (started) { status("scanning"); ui.postDelayed(this::begin, 1200); } });
    }

    // ---------------------------------------------------------------- GATT
    void enqueue(Runnable r) { ui.post(() -> { ops.add(r); next(); }); }
    void next() {
        if (opBusy || ops.isEmpty() || gatt == null) return;
        opBusy = true;
        ops.poll().run();
    }
    void opDone() { ui.post(() -> { opBusy = false; next(); }); }

    void readState() {
        enqueue(() -> { if (gatt == null || stateChr == null || !gatt.readCharacteristic(stateChr)) { opBusy = false; next(); } });
    }

    void subscribe(BluetoothGattCharacteristic ch) {
        enqueue(() -> {
            if (gatt == null || ch == null) { opBusy = false; next(); return; }
            gatt.setCharacteristicNotification(ch, true);
            BluetoothGattDescriptor d = ch.getDescriptor(CCCD);
            if (d == null) { opBusy = false; next(); return; }
            if (gatt.writeDescriptor(d, BluetoothGattDescriptor.ENABLE_NOTIFICATION_VALUE) != BluetoothGatt.GATT_SUCCESS) { opBusy = false; next(); }
        });
    }

    void write(byte[] v) {
        if (!ready) return;
        enqueue(() -> {
            if (gatt == null || cmdChr == null
                || gatt.writeCharacteristic(cmdChr, v, BluetoothGattCharacteristic.WRITE_TYPE_DEFAULT) != BluetoothGatt.GATT_SUCCESS) {
                opBusy = false; next();
            }
        });
    }

    final BluetoothGattCallback gattCb = new BluetoothGattCallback() {
        @Override public void onConnectionStateChange(BluetoothGatt g, int st, int newState) {
            if (newState == BluetoothProfile.STATE_CONNECTED) {
                g.requestConnectionPriority(BluetoothGatt.CONNECTION_PRIORITY_HIGH);   // snappy commands
                ui.postDelayed(() -> { if (!g.requestMtu(517)) g.discoverServices(); }, 300);   // big packets for camera frames
            } else if (newState == BluetoothProfile.STATE_DISCONNECTED) {
                reconnectSoon();
            }
        }
        @Override public void onMtuChanged(BluetoothGatt g, int mtu, int st) { ui.post(g::discoverServices); }
        @Override public void onServicesDiscovered(BluetoothGatt g, int st) {
            BluetoothGattService svc = g.getService(SVC);
            if (svc == null) { reconnectSoon(); return; }
            cmdChr = svc.getCharacteristic(CMD);
            stateChr = svc.getCharacteristic(STATE);
            camChr = svc.getCharacteristic(CAM);
            if (g.getDevice().getBondState() != BluetoothDevice.BOND_BONDED) status("pairing");
            readState();   // needs a bond: Android shows its pairing box if we don't have one yet
        }
        @Override public void onCharacteristicRead(BluetoothGatt g, BluetoothGattCharacteristic c, byte[] v, int st) {
            opDone();
            if (st == BluetoothGatt.GATT_SUCCESS) {
                if (!ready) { ready = true; status("connected"); subscribe(stateChr); subscribe(camChr); }
                state(v);
            } else {
                status("pairing");
                if (g.getDevice().getBondState() == BluetoothDevice.BOND_NONE) g.getDevice().createBond();
            }
        }
        @Override public void onDescriptorWrite(BluetoothGatt g, BluetoothGattDescriptor d, int st) { opDone(); }
        @Override public void onCharacteristicWrite(BluetoothGatt g, BluetoothGattCharacteristic c, int st) { opDone(); }
        @Override public void onCharacteristicChanged(BluetoothGatt g, BluetoothGattCharacteristic c, byte[] v) {
            if (CAM.equals(c.getUuid())) camChunk(v); else state(v);
        }
    };

    final BroadcastReceiver bondRx = new BroadcastReceiver() {
        @Override public void onReceive(Context c, Intent i) {
            BluetoothDevice d = i.getParcelableExtra(BluetoothDevice.EXTRA_DEVICE, BluetoothDevice.class);
            if (gatt == null || d == null || !d.equals(gatt.getDevice())) return;
            int s = i.getIntExtra(BluetoothDevice.EXTRA_BOND_STATE, BluetoothDevice.BOND_NONE);
            if (s == BluetoothDevice.BOND_BONDING) status("pairing");
            else if (s == BluetoothDevice.BOND_BONDED) ui.postDelayed(MainActivity.this::readState, 600);
            else if (s == BluetoothDevice.BOND_NONE && !ready) status("pair_failed");
        }
    };

    final BroadcastReceiver btRx = new BroadcastReceiver() {
        @Override public void onReceive(Context c, Intent i) {
            int s = i.getIntExtra(BluetoothAdapter.EXTRA_STATE, BluetoothAdapter.STATE_OFF);
            if (s == BluetoothAdapter.STATE_ON) begin();
            else if (s == BluetoothAdapter.STATE_OFF) { stopAll(); status("bt_off"); }
        }
    };

    // ---------------------------------------------------------------- to the page
    void state(byte[] v) {
        if (v == null || v.length < 12) return;
        int scene = v[1] & 0xff, flags = v[2] & 0xff, batt = v[3] & 0xff;
        long ms = (v[4] & 0xffL) | (v[5] & 0xffL) << 8 | (v[6] & 0xffL) << 16 | (v[7] & 0xffL) << 24;
        long len = (v[8] & 0xffL) | (v[9] & 0xffL) << 8 | (v[10] & 0xffL) << 16 | (v[11] & 0xffL) << 24;
        String extra = v.length >= 16 ? ",react:" + ((v[12] & 0xff) == 255 ? "null" : (v[12] & 0xff)) + ",pats:" + (v[13] & 0xff) + ",bright:" + (v[14] & 0xff) : "";
        js("window.onState&&onState({scene:" + scene + ",fast:" + ((flags & 1) != 0) + ",sleeping:" + ((flags & 2) != 0)
            + ",charging:" + ((flags & 4) != 0) + ",battery:" + (batt == 255 ? "null" : batt) + ",ms:" + ms + ",len:" + len + extra + "})");
    }

    // camera: chunks [frame id, index, count, 0, data...] -> one JPEG -> the page
    void camChunk(byte[] v) {
        if (v == null || v.length < 5) return;
        int id = v[0] & 0xff, idx = v[1] & 0xff, n = v[2] & 0xff;
        if (id != camFrame || camParts == null || camParts.length != n) { camFrame = id; camParts = new byte[n][]; camGot = 0; }
        if (idx >= n || camParts[idx] != null) return;
        camParts[idx] = java.util.Arrays.copyOfRange(v, 4, v.length);
        if (++camGot < n) return;
        ByteArrayOutputStream o = new ByteArrayOutputStream();
        for (byte[] p : camParts) o.write(p, 0, p.length);
        camParts = null; camFrame = -1;
        js("window.onCam&&onCam('data:image/jpeg;base64," + Base64.encodeToString(o.toByteArray(), Base64.NO_WRAP) + "')");
    }

    void status(String s) {
        lastStatus = s;
        js("window.onStatus&&onStatus('" + s + "')");
    }

    void js(String code) { ui.post(() -> { if (pageReady) web.evaluateJavascript(code, null); }); }

    // ---------------------------------------------------------------- from the page
    class Bridge {
        @JavascriptInterface public void ready() { ui.post(() -> { pageReady = true; status(lastStatus); }); }
        @JavascriptInterface public void send(String c) {
            if (c == null || c.isEmpty()) return;
            if (c.charAt(0) == 'p') {
                try { write(new byte[] {'p', (byte) Integer.parseInt(c.substring(1))}); } catch (NumberFormatException e) { /* ignore */ }
            } else if ("nbfFsw".indexOf(c.charAt(0)) >= 0) {
                write(new byte[] {(byte) c.charAt(0)});
            }
        }
        @JavascriptInterface public void bytes(String csv) {          // e.g. "104,236,10" = 'h' yaw pitch
            if (csv == null) return;
            String[] p = csv.split(",");
            if (p.length == 0 || p.length > 64) return;
            byte[] b = new byte[p.length];
            try { for (int i = 0; i < p.length; i++) b[i] = (byte) Integer.parseInt(p[i].trim()); } catch (NumberFormatException e) { return; }
            if ("nbpfFswrhglBmc".indexOf((char) (b[0] & 0xff)) < 0) return;
            write(b);
        }
        @JavascriptInterface public void message(String text) {
            if (text == null) return;
            StringBuilder t = new StringBuilder();
            for (char ch : text.toCharArray()) if (ch >= 32 && ch < 127 && t.length() < 60) t.append(ch);
            byte[] b = new byte[t.length() + 1];
            b[0] = 'm';
            for (int i = 0; i < t.length(); i++) b[i + 1] = (byte) t.charAt(i);
            write(b);
        }
        @JavascriptInterface public void fix() {
            ui.post(() -> {
                if (!hasPerms()) requestPermissions(new String[] {Manifest.permission.BLUETOOTH_SCAN, Manifest.permission.BLUETOOTH_CONNECT}, 1);
                else if (!adapter.isEnabled()) startActivity(new Intent(BluetoothAdapter.ACTION_REQUEST_ENABLE));
                else reconnectSoon();
            });
        }
    }
}
