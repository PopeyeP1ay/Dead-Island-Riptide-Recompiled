package com.popeyeplay.mobilerenderer;

import android.os.Bundle;
import android.util.Log;
import org.libsdl.app.SDLActivity;

public final class MobileRendererActivity extends SDLActivity {
    private static final String TAG = "MobileRendererV1";

    @Override
    protected String[] getLibraries() {
        return new String[] { "SDL2", "main" };
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        Log.i(TAG, "SDL2 2.32.10 activity created");
    }

    @Override
    protected void onPause() {
        Log.i(TAG, "activity pause");
        super.onPause();
    }

    @Override
    protected void onResume() {
        super.onResume();
        Log.i(TAG, "activity resume");
    }
}
