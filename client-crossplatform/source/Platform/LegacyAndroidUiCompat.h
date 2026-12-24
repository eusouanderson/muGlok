#pragma once

#if defined(__ANDROID__)

#include <stddef.h>

class CUITextInputBox;

namespace platform
{
	typedef void (*AndroidSoftKeyboardCallback)(bool show, void* context);

	void SetAndroidSoftKeyboardCallback(AndroidSoftKeyboardCallback callback, void* context);
	void NotifyAndroidSoftKeyboard(bool show);

	void RegisterLegacyAndroidTextInputBox(CUITextInputBox* input_box, int max_length);
	void UnregisterLegacyAndroidTextInputBox(CUITextInputBox* input_box);
	void SetLegacyAndroidTextInputLimit(CUITextInputBox* input_box, int max_length);
	int GetLegacyAndroidTextInputLimit(const CUITextInputBox* input_box);
	bool IsLegacyAndroidTextInputPassword(const CUITextInputBox* input_box);
	void SetLegacyAndroidTextInputVisible(CUITextInputBox* input_box, bool visible);
	void SetLegacyAndroidTextInputText(CUITextInputBox* input_box, const char* text);
	void GetLegacyAndroidTextInputText(const CUITextInputBox* input_box, char* out_text, size_t out_size);
	void FocusLegacyAndroidTextInputBox(CUITextInputBox* input_box);
	CUITextInputBox* GetFocusedAndroidTextInputBox();

	void ClearLegacyAndroidTextInputFocus();
	void BlurAndroidTextInputBox();
	bool IsLegacyAndroidTextInputFocused(const CUITextInputBox* input_box);
	bool AppendLegacyAndroidTextInputChar(CUITextInputBox* input_box, char value);
	bool BackspaceLegacyAndroidTextInput(CUITextInputBox* input_box);

	bool DispatchAndroidTextInputReplaceText(const char* raw_text);
	bool DispatchAndroidTextInputChar(char value);
	bool DispatchAndroidTextInputBackspace();
	bool DispatchAndroidTextInputTab();
	bool DispatchAndroidTextInputEnter();
}

#endif
