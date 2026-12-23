package com.roxgaming.mu;

import android.app.NativeActivity;
import android.content.Context;
import android.graphics.Color;
import android.os.Build;
import android.os.Bundle;
import android.text.Editable;
import android.text.InputType;
import android.text.TextWatcher;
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
import android.widget.TextView;

/**
 * NativeActivity subclass that owns a hidden 1x1 EditText sentinel to drive
 * Android's InputMethodManager reliably across Android 7-15 and third-party
 * soft keyboards (Gboard, Samsung Keyboard, Xiaomi, SwiftKey).
 */
public class MuNativeActivity extends NativeActivity {
    private static final String SENTINEL = " ";

    private EditText mImeEditText;
    private boolean mUpdatingText = false;

    private static native void nativeOnImeCommitText(String text);
    private static native void nativeOnImeBackspace();
    private static native void nativeOnImeEnter();

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setupImeBridge();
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
                edit.setText(SENTINEL);
                edit.setSelection(SENTINEL.length());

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
                        mUpdatingText = true;
                        try {
                            if (value.isEmpty()) {
                                nativeOnImeBackspace();
                            } else if (value.length() > SENTINEL.length()) {
                                final String added = value.startsWith(SENTINEL)
                                        ? value.substring(SENTINEL.length())
                                        : value;
                                if (!added.isEmpty()) {
                                    if (added.indexOf('\n') >= 0 || added.indexOf('\r') >= 0) {
                                        final String cleaned = added.replace("\r", "").replace("\n", "");
                                        if (!cleaned.isEmpty()) {
                                            nativeOnImeCommitText(cleaned);
                                        }
                                        nativeOnImeEnter();
                                    } else {
                                        nativeOnImeCommitText(added);
                                    }
                                }
                            } else if (!SENTINEL.equals(value)) {
                                nativeOnImeCommitText(value);
                            }
                            s.replace(0, s.length(), SENTINEL);
                            edit.setSelection(SENTINEL.length());
                        } catch (UnsatisfiedLinkError ignored) {
                            // Native library not yet loaded.
                        } finally {
                            mUpdatingText = false;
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
                            } catch (UnsatisfiedLinkError ignored) {
                            }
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
                            if (keyCode == KeyEvent.KEYCODE_DEL) {
                                nativeOnImeBackspace();
                                return true;
                            }
                            if (keyCode == KeyEvent.KEYCODE_ENTER
                                    || keyCode == KeyEvent.KEYCODE_NUMPAD_ENTER) {
                                nativeOnImeEnter();
                                return true;
                            }
                        } catch (UnsatisfiedLinkError ignored) {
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
        runOnUiThread(new Runnable() {
            @Override
            public void run() {
                if (mImeEditText == null) {
                    setupImeBridge();
                }
                if (mImeEditText == null) {
                    return;
                }
                mImeEditText.setVisibility(View.VISIBLE);
                mUpdatingText = true;
                try {
                    mImeEditText.setText(SENTINEL);
                    mImeEditText.setSelection(SENTINEL.length());
                } finally {
                    mUpdatingText = false;
                }
                mImeEditText.requestFocus();
                final InputMethodManager imm =
                        (InputMethodManager) getSystemService(Context.INPUT_METHOD_SERVICE);
                if (imm != null) {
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
            }
        });
    }
}
