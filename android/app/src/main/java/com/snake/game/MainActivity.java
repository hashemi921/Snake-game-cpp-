package com.snake.game;

import android.app.AlertDialog;
import android.app.NativeActivity;
import android.content.Intent;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.view.View;
import android.widget.EditText;
import java.io.*;

public class MainActivity extends NativeActivity {
    private boolean quitting;

    @Override public void onWindowFocusChanged(boolean focus) {
        super.onWindowFocusChanged(focus);
        if (focus) getWindow().getDecorView().setSystemUiVisibility(
            View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY | View.SYSTEM_UI_FLAG_FULLSCREEN
            | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION);
    }

    public void askName() {
        runOnUiThread(() -> {
            EditText input = new EditText(this);
            input.setSingleLine();
            new AlertDialog.Builder(this).setTitle("Name / نام").setView(input)
                .setPositiveButton("OK", (d, w) -> {
                    try (OutputStream out = new FileOutputStream(new File(getFilesDir(), "name_input.tmp"))) {
                        out.write(input.getText().toString().getBytes("UTF-8"));
                    } catch (IOException ignored) { return; }
                    new File(getFilesDir(), "name_input.tmp").renameTo(new File(getFilesDir(), "name_input.txt"));
                }).show();
        });
    }

    public void pickPhoto() {
        Intent i = new Intent(Intent.ACTION_GET_CONTENT).setType("image/*");
        runOnUiThread(() -> startActivityForResult(i, 1));
    }

    @Override protected void onActivityResult(int request, int result, Intent data) {
        if (request != 1 || result != RESULT_OK || data == null) return;
        try {
            BitmapFactory.Options o = new BitmapFactory.Options();
            o.inJustDecodeBounds = true;
            try (InputStream in = getContentResolver().openInputStream(data.getData())) {
                BitmapFactory.decodeStream(in, null, o);
            }
            o.inSampleSize = Math.max(1, Math.max(o.outWidth, o.outHeight) / 512);
            o.inJustDecodeBounds = false;
            Bitmap b;
            try (InputStream in = getContentResolver().openInputStream(data.getData())) {
                b = BitmapFactory.decodeStream(in, null, o);
            }
            File tmp = new File(getFilesDir(), "picked.tmp");
            try (OutputStream out = new FileOutputStream(tmp)) {
                b.compress(Bitmap.CompressFormat.PNG, 100, out);
            }
            tmp.renameTo(new File(getFilesDir(), "picked.png"));
        } catch (Exception ignored) { }
    }

    public void quit() {
        quitting = true;
        runOnUiThread(this::finishAndRemoveTask);
    }

    @Override protected void onDestroy() {
        super.onDestroy();
        if (quitting) android.os.Process.killProcess(android.os.Process.myPid());
    }
}
