package com.popeyeplay.riptide;

import org.libsdl.app.SDLActivity;
import java.io.File;

public class RiptideActivity extends SDLActivity {

    @Override
    protected String[] getLibraries() {
        return new String[] {
            "c++_shared",
            "SDL3",
            "Riptide"
        };
    }

    @Override
    protected String getMainFunction() {
        return "main";
    }

    @Override
    protected String[] getArguments() {
        File game = new File(
            getExternalFilesDir(null), "GameFiles"
        );

        return new String[] {
            "--game_data_root=" + game.getAbsolutePath(),
            "--user_data_root=" + getFilesDir().getAbsolutePath(),
            "--gpu.driver=vulkan"
        };
    }
}
