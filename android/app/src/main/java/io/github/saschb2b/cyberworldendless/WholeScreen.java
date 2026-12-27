package io.github.saschb2b.cyberworldendless;

import android.graphics.Color;
import android.os.Build;
import android.view.View;
import android.view.Window;
import android.view.WindowInsets;
import android.view.WindowInsetsController;
import android.view.WindowManager;

/**
 * A window that has its whole display: Android's status and navigation bars
 * hidden on it, back for a moment with a swipe, and nothing painted where
 * they would be. Both of the game's windows take it (GameActivity, the
 * second screen's), and take it again whenever Android may have undone it.
 *
 * The clear colours are the part the AYN Thor needs. A window paints a strip
 * in its theme's colour behind a bar it takes for shown, over everything in
 * it. The Thor's firmware hides the bar and leaves the strip: 55 black rows
 * over the picture's top, which is eight of the game's own rows at Fill.
 */
final class WholeScreen {
    private WholeScreen() { }

    @SuppressWarnings("deprecation")
    static void take(Window w) {
        if (w == null) return;
        View decor = w.getDecorView();   // (made first: Android 11's controller needs it)
        w.addFlags(WindowManager.LayoutParams.FLAG_DRAWS_SYSTEM_BAR_BACKGROUNDS);
        w.setStatusBarColor(Color.TRANSPARENT);
        w.setNavigationBarColor(Color.TRANSPARENT);
        if (Build.VERSION.SDK_INT >= 29) {   // (no shade of the system's own there either)
            w.setStatusBarContrastEnforced(false);
            w.setNavigationBarContrastEnforced(false);
        }
        if (Build.VERSION.SDK_INT >= 28) {   // under a camera's hole too, as SDL asks for its window
            WindowManager.LayoutParams p = w.getAttributes();
            p.layoutInDisplayCutoutMode = Build.VERSION.SDK_INT >= 30
                ? WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_ALWAYS
                : WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
            w.setAttributes(p);
        }
        decor.setSystemUiVisibility(View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY | View.SYSTEM_UI_FLAG_FULLSCREEN
            | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION | View.SYSTEM_UI_FLAG_LAYOUT_STABLE
            | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION);
        if (Build.VERSION.SDK_INT < 30) return;
        w.setDecorFitsSystemWindows(false);
        WindowInsetsController bars = w.getInsetsController();
        if (bars == null) return;
        bars.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
        bars.hide(WindowInsets.Type.systemBars());
    }
}
