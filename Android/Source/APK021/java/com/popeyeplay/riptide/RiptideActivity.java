package com.popeyeplay.riptide;

import org.libsdl.app.SDLActivity;
import android.os.Bundle;
import java.io.File;
import java.io.FileWriter;

public class RiptideActivity extends SDLActivity {

    private void trace(String message) {
        android.util.Log.i("RiptideBoot", message);

        try (FileWriter writer = new FileWriter(
                new File(getFilesDir(), "Activity021.log"), true)) {
            writer.write(message + "\n");
        } catch (Exception e) {
            android.util.Log.e("RiptideBoot", "Log error", e);
        }
    }

    @Override
    public void onCreate(Bundle state) {
        trace("[JAVA] Activity onCreate");
        super.onCreate(state);
        trace("[JAVA] SDL onCreate returned");
    }

    @Override
    protected String[] getLibraries() {
        return new String[] {
            "c++_shared",
            "SDL3",
            "RiptideBootstrap"
        };
    }

    @Override
    protected String getMainFunction() {
        return "SDL_main";
    }

    @Override
    protected void main() {
        trace("[JAVA] SDL native thread started");
        super.main();
        trace("[JAVA] SDL native thread returned");
    }

    @Override
    protected String[] getArguments() {
        File game = new File(
            getExternalFilesDir(null), "GameFiles"
        );

        trace("[JAVA] Game folder: " + game);
        trace("[JAVA] XEX exists: " +
              new File(game, "default.xex").exists());

        return new String[] {
            getFilesDir().getAbsolutePath(),
            getApplicationInfo().nativeLibraryDir,
            "--game_data_root=" + game.getAbsolutePath(),
            "--user_data_root=" + getFilesDir().getAbsolutePath(),
            "--gpu.driver=vulkan"
        };
    }
}
