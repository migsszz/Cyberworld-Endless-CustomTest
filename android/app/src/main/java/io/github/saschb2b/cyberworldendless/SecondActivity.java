package io.github.saschb2b.cyberworldendless;

import android.app.Activity;
import android.os.Bundle;
import android.view.KeyEvent;

/**
 * The second screen on Android's own display, for a game that runs on
 * another: on some handhelds the own display is the lower of the two, and
 * most can move a game across. A Presentation may go anywhere but there, so
 * there the same picture stands in this activity's window, which
 * SecondScreen.java opens and closes. It lives in the game's process.
 *
 * It takes the focus once, as it opens: Android hides a display's bars for
 * a window that could have the focus alone, and leaves them hidden when it
 * gives that up. From then on it is as passive as the Presentation, so a
 * finger on it leaves the gamepad with the game, brought back to the front.
 */
public final class SecondActivity extends Activity {
    private static final int BARS_GONE = 150, NEVER_FOCUSED = 700;   // milliseconds
    private boolean settled;

    @Override
    protected void onCreate(Bundle state) {
        super.onCreate(state);
        WholeScreen.take(getWindow());
        SecondScreen game = SecondScreen.now();
        // (none: Android made it again without its game)
        if (game == null || !game.arrived(this)) {
            finish();
            return;
        }
        getWindow().getDecorView().postDelayed(this::settle, NEVER_FOCUSED);
    }

    @Override
    public void onWindowFocusChanged(boolean focused) {
        super.onWindowFocusChanged(focused);
        if (!focused || settled) return;
        WholeScreen.take(getWindow());
        getWindow().getDecorView().postDelayed(this::settle, BARS_GONE);
    }

    private void settle() {
        SecondScreen game = SecondScreen.now();
        if (settled || game == null || isFinishing()) return;
        settled = true;
        SecondScreen.passive(getWindow());
        game.toFront(this);
    }

    /* (the gamepad's in that first moment: its B is Android's Back too) */
    @Override
    public boolean dispatchKeyEvent(KeyEvent event) {
        boolean volume = event.isSystem() && event.getKeyCode() != KeyEvent.KEYCODE_BACK;
        return volume ? super.dispatchKeyEvent(event) : true;
    }

    /* (something else opened on this display: it is the player's now) */
    @Override
    protected void onStop() {
        SecondScreen game = SecondScreen.now();
        if (game != null) game.left(this);
        if (!isFinishing()) finish();
        super.onStop();
    }
}
