package com.roxgaming.mu;

import android.app.NativeActivity;
import android.content.Context;
import android.content.SharedPreferences;
import android.graphics.Color;
import android.os.Build;
import android.os.Bundle;
import android.text.Editable;
import android.text.InputFilter;
import android.text.InputType;
import android.text.TextWatcher;
import android.util.Log;
import android.view.Gravity;
import android.view.KeyEvent;
import android.view.View;
import android.view.ViewGroup;
import android.view.WindowInsets;
import android.view.WindowInsetsController;
import android.view.inputmethod.EditorInfo;
import android.view.inputmethod.InputMethodManager;
import android.widget.EditText;
import android.widget.FrameLayout;
import java.io.BufferedReader;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.io.OutputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.nio.charset.StandardCharsets;
import android.widget.TextView;

/**
 * NativeActivity subclass that explicitly loads libmu_android_bootstrap.so into
 * ART (so JNI native methods bind reliably instead of throwing
 * UnsatisfiedLinkError) and owns a hidden 1x1 EditText synchronized with the
 * focused native CUITextInputBox across Android 7-15 soft keyboards.
 */
public class MuNativeActivity extends NativeActivity {
    private static final String TAG = "MuIme";
    private static final String HUD_PREFS_NAME = "muglok_mobile_hud_prefs";
    private static final String HUD_PREFS_KEY = "ini_content";

    static {
        try {
            System.loadLibrary("mu_android_bootstrap");
        } catch (UnsatisfiedLinkError e) {
            Log.e(TAG, "Failed to load mu_android_bootstrap library", e);
        }
    }

    private EditText mImeEditText;
    private boolean mUpdatingText = false;
    private int mCurrentMaxLength = 64;
    private boolean mCurrentIsPassword = false;

    private static native void nativeOnImeReplaceText(String fullText);
    private static native void nativeOnImeCommitText(String text);
    private static native void nativeOnImeBackspace();
    private static native void nativeOnImeEnter();

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        enableImmersiveFullscreen();
        setupImeBridge();
    }

    @Override
    protected void onResume() {
        super.onResume();
        enableImmersiveFullscreen();
    }

    @Override
    public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        if (hasFocus) {
            enableImmersiveFullscreen();
        }
    }

    @SuppressWarnings("deprecation")
    private void enableImmersiveFullscreen() {
        runOnUiThread(new Runnable() {
            @Override
            public void run() {
                if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
                    getWindow().setDecorFitsSystemWindows(false);
                    final WindowInsetsController controller = getWindow().getInsetsController();
                    if (controller != null) {
                        controller.hide(WindowInsets.Type.statusBars() | WindowInsets.Type.navigationBars());
                        controller.setSystemBarsBehavior(
                                WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
                    }
                } else {
                    final View decor = getWindow().getDecorView();
                    if (decor != null) {
                        decor.setSystemUiVisibility(
                                View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
                                        | View.SYSTEM_UI_FLAG_FULLSCREEN
                                        | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
                                        | View.SYSTEM_UI_FLAG_LAYOUT_STABLE
                                        | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION
                                        | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
                        );
                    }
                }
            }
        });
    }

    private void setupImeBridge() {
        runOnUiThread(new Runnable() {
            @Override
            public void run() {
                if (mImeEditText != null) {
                    return;
                }
                final EditText edit = new EditText(MuNativeActivity.this);
                edit.setSingleLine(true);
                edit.setBackgroundColor(Color.TRANSPARENT);
                edit.setTextColor(Color.TRANSPARENT);
                edit.setCursorVisible(false);
                edit.setAlpha(0.0f);
                edit.setFocusable(true);
                edit.setFocusableInTouchMode(true);
                edit.setInputType(
                        InputType.TYPE_CLASS_TEXT
                                | InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS
                                | InputType.TYPE_TEXT_VARIATION_VISIBLE_PASSWORD
                );
                edit.setImeOptions(
                        EditorInfo.IME_FLAG_NO_EXTRACT_UI
                                | EditorInfo.IME_ACTION_DONE
                );
                edit.setFilters(new InputFilter[]{ new InputFilter.LengthFilter(mCurrentMaxLength) });

                edit.addTextChangedListener(new TextWatcher() {
                    @Override
                    public void beforeTextChanged(CharSequence s, int start, int count, int after) {
                    }

                    @Override
                    public void onTextChanged(CharSequence s, int start, int before, int count) {
                    }

                    @Override
                    public void afterTextChanged(Editable s) {
                        if (mUpdatingText) {
                            return;
                        }
                        final String value = s.toString();
                        try {
                            nativeOnImeReplaceText(value);
                        } catch (UnsatisfiedLinkError e) {
                            Log.e(TAG, "nativeOnImeReplaceText failed to bind", e);
                        }
                    }
                });

                edit.setOnEditorActionListener(new TextView.OnEditorActionListener() {
                    @Override
                    public boolean onEditorAction(TextView v, int actionId, KeyEvent event) {
                        if (actionId == EditorInfo.IME_ACTION_DONE
                                || actionId == EditorInfo.IME_ACTION_GO
                                || actionId == EditorInfo.IME_ACTION_SEND
                                || actionId == EditorInfo.IME_ACTION_NEXT
                                || actionId == EditorInfo.IME_NULL) {
                            try {
                                nativeOnImeEnter();
                            } catch (UnsatisfiedLinkError e) {
                                Log.e(TAG, "nativeOnImeEnter failed to bind", e);
                            }
                            hideSoftKeyboard();
                            return true;
                        }
                        return false;
                    }
                });

                edit.setOnKeyListener(new View.OnKeyListener() {
                    @Override
                    public boolean onKey(View v, int keyCode, KeyEvent event) {
                        if (event.getAction() != KeyEvent.ACTION_DOWN) {
                            return false;
                        }
                        try {
                            if (keyCode == KeyEvent.KEYCODE_ENTER
                                    || keyCode == KeyEvent.KEYCODE_NUMPAD_ENTER) {
                                nativeOnImeEnter();
                                hideSoftKeyboard();
                                return true;
                            }
                        } catch (UnsatisfiedLinkError e) {
                            Log.e(TAG, "nativeOnImeEnter key failed to bind", e);
                        }
                        return false;
                    }
                });

                FrameLayout.LayoutParams params = new FrameLayout.LayoutParams(
                        1, 1, Gravity.TOP | Gravity.START);
                ViewGroup content = findViewById(android.R.id.content);
                if (content != null) {
                    content.addView(edit, params);
                }
                edit.setVisibility(View.INVISIBLE);
                mImeEditText = edit;
            }
        });
    }

    public void showSoftKeyboard() {
        showSoftKeyboardWithState("", 64, false);
    }

    public void showSoftKeyboardWithState(final String initialText, final int maxLength, final boolean isPassword) {
        runOnUiThread(new Runnable() {
            @Override
            public void run() {
                if (mImeEditText == null) {
                    setupImeBridge();
                }
                if (mImeEditText == null) {
                    return;
                }

                final int safeMax = maxLength > 0 ? maxLength : 64;
                final String safeText = initialText != null ? initialText : "";
                final boolean optionsChanged = (mCurrentMaxLength != safeMax) || (mCurrentIsPassword != isPassword);
                mCurrentMaxLength = safeMax;
                mCurrentIsPassword = isPassword;

                final InputMethodManager imm =
                        (InputMethodManager) getSystemService(Context.INPUT_METHOD_SERVICE);

                mUpdatingText = true;
                try {
                    mImeEditText.setVisibility(View.VISIBLE);
                    mImeEditText.setFilters(new InputFilter[]{ new InputFilter.LengthFilter(safeMax) });
                    mImeEditText.setInputType(
                            InputType.TYPE_CLASS_TEXT
                                    | InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS
                                    | InputType.TYPE_TEXT_VARIATION_VISIBLE_PASSWORD
                    );
                    mImeEditText.setImeOptions(
                            EditorInfo.IME_FLAG_NO_EXTRACT_UI
                                    | EditorInfo.IME_ACTION_DONE
                    );
                    mImeEditText.setText(safeText);
                    mImeEditText.setSelection(mImeEditText.getText().length());
                } finally {
                    mUpdatingText = false;
                }

                mImeEditText.requestFocus();
                if (imm != null) {
                    if (optionsChanged) {
                        imm.restartInput(mImeEditText);
                    }
                    imm.showSoftInput(mImeEditText, InputMethodManager.SHOW_FORCED);
                }
                if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
                    final WindowInsetsController controller = getWindow().getInsetsController();
                    if (controller != null) {
                        controller.show(WindowInsets.Type.ime());
                    }
                }

                mImeEditText.postDelayed(new Runnable() {
                    @Override
                    public void run() {
                        if (mImeEditText != null && mImeEditText.getVisibility() == View.VISIBLE) {
                            mImeEditText.requestFocus();
                            if (imm != null) {
                                imm.showSoftInput(mImeEditText, InputMethodManager.SHOW_IMPLICIT);
                            }
                            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
                                final WindowInsetsController c = getWindow().getInsetsController();
                                if (c != null) {
                                    c.show(WindowInsets.Type.ime());
                                }
                            }
                        }
                    }
                }, 80L);
            }
        });
    }

    public void hideSoftKeyboard() {
        runOnUiThread(new Runnable() {
            @Override
            public void run() {
                if (mImeEditText != null) {
                    mImeEditText.clearFocus();
                    final InputMethodManager imm =
                            (InputMethodManager) getSystemService(Context.INPUT_METHOD_SERVICE);
                    if (imm != null) {
                        imm.hideSoftInputFromWindow(mImeEditText.getWindowToken(), 0);
                    }
                    mImeEditText.setVisibility(View.INVISIBLE);
                }
                if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
                    final WindowInsetsController controller = getWindow().getInsetsController();
                    if (controller != null) {
                        controller.hide(WindowInsets.Type.ime());
                    }
                }
                enableImmersiveFullscreen();
            }
        });
    }

    public boolean saveMobileHudPrefs(final String iniContent) {
        try {
            final SharedPreferences prefs = getSharedPreferences(HUD_PREFS_NAME, Context.MODE_PRIVATE);
            return prefs.edit().putString(HUD_PREFS_KEY, iniContent != null ? iniContent : "").commit();
        } catch (Throwable t) {
            Log.e(TAG, "saveMobileHudPrefs failed", t);
            return false;
        }
    }

    public String loadMobileHudPrefs() {
        try {
            final SharedPreferences prefs = getSharedPreferences(HUD_PREFS_NAME, Context.MODE_PRIVATE);
            return prefs.getString(HUD_PREFS_KEY, "");
        } catch (Throwable t) {
            Log.e(TAG, "loadMobileHudPrefs failed", t);
            return "";
        }
    }

    public String httpPostRegisterAccount(final String urlStr, final String jsonBody) {
        HttpURLConnection conn = null;
        try {
            final URL url = new URL(urlStr);
            conn = (HttpURLConnection) url.openConnection();
            conn.setRequestMethod("POST");
            conn.setConnectTimeout(6000);
            conn.setReadTimeout(8000);
            conn.setDoOutput(true);
            conn.setRequestProperty("Content-Type", "application/json; charset=UTF-8");
            conn.setRequestProperty("Accept", "application/json");

            final byte[] payload = (jsonBody != null ? jsonBody : "{}").getBytes(StandardCharsets.UTF_8);
            conn.setFixedLengthStreamingMode(payload.length);
            try (OutputStream os = conn.getOutputStream()) {
                os.write(payload);
            }

            final int code = conn.getResponseCode();
            final InputStream stream = code >= 400 ? conn.getErrorStream() : conn.getInputStream();
            final StringBuilder sb = new StringBuilder();
            if (stream != null) {
                try (BufferedReader reader = new BufferedReader(new InputStreamReader(stream, StandardCharsets.UTF_8))) {
                    String line;
                    while ((line = reader.readLine()) != null && sb.length() < 8192) {
                        sb.append(line);
                    }
                }
            }
            return code + "|" + sb.toString();
        } catch (Throwable t) {
            Log.e(TAG, "httpPostRegisterAccount failed", t);
            return "0|";
        } finally {
            if (conn != null) {
                conn.disconnect();
            }
        }
    }
}
