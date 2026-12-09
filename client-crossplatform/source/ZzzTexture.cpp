///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include <setjmp.h>
#include "ZzzTexture.h"
#include "./Utilities/Log/ErrorReport.h"
#include "WSclient.h"
#include "DSPlaySound.h"
#if defined(__ANDROID__)
#include "../Dependencies/jpeg-9e-src/jpeglib.h"
#else
#include "../Dependencies/include/Jpeglib.h"
#endif
#include "ProtocolSend.h"
#include "Platform/GameAssetPath.h"
#if defined(__ANDROID__)
#include <android/log.h>
#endif

CGlobalBitmap Bitmaps;

struct my_error_mgr 
{
	struct jpeg_error_mgr pub;	
	jmp_buf setjmp_buffer;	
};

typedef struct my_error_mgr * my_error_ptr;

METHODDEF(void) my_error_exit (j_common_ptr cinfo)
{
	my_error_ptr myerr = (my_error_ptr) cinfo->err;
	(*cinfo->err->output_message) (cinfo);
	longjmp(myerr->setjmp_buffer, 1);
}

bool WriteJpeg(char *filename,int Width,int Height,unsigned char *Buffer,int quality)
{
	struct jpeg_compress_struct cinfo;
	struct jpeg_error_mgr jerr;
	FILE * outfile;
	JSAMPROW row_pointer[1];	
	int row_stride;	
	
	cinfo.err = jpeg_std_error(&jerr);
	jpeg_create_compress(&cinfo);
	
	if ((outfile = fopen(filename, "wb")) == NULL)
	{
		//fprintf(stderr, "can't open %s\n", filename);
		//exit(1);
		return FALSE;
	}
	jpeg_stdio_dest(&cinfo, outfile);
	
	cinfo.image_width = Width; 
	cinfo.image_height = Height;
	cinfo.input_components = 3;		
	cinfo.in_color_space = JCS_RGB;
	jpeg_set_defaults(&cinfo);
	jpeg_set_quality(&cinfo, quality, TRUE);
	jpeg_start_compress(&cinfo, TRUE);
	row_stride = cinfo.image_width * 3;
	
	while (cinfo.next_scanline < cinfo.image_height)
	{
		row_pointer[0] = &Buffer[(Height-1-cinfo.next_scanline) * row_stride];
		(void) jpeg_write_scanlines(&cinfo, row_pointer, 1);
	}
	
	jpeg_finish_compress(&cinfo);
	fclose(outfile);
	jpeg_destroy_compress(&cinfo);
	return TRUE;
}

void SaveImage(int HeaderSize,char *Ext,char *filename,BYTE *PakBuffer,int Size)
{
	if(PakBuffer==NULL || Size==0)
	{
		char OpenFileName[256];
		strcpy(OpenFileName,"Data2\\");
		strcat(OpenFileName,filename);
		FILE *fp = fopen(OpenFileName,"rb");
		if(fp == NULL)
		{
			return;
		}
		fseek(fp,0,SEEK_END);
		Size = ftell(fp);
		fseek(fp,0,SEEK_SET);
		PakBuffer = new unsigned char [Size];
		fread(PakBuffer,1,Size,fp);
		fclose(fp);
	}

	char Header[24];
	memcpy(Header,PakBuffer,HeaderSize);

	char NewFileName[256];
	int iTextcnt = 0;
	for(int i=0;i<(int)strlen(filename);i++)
	{
		iTextcnt = i;
		NewFileName[i] = filename[i];
		if(filename[i]=='.') break;
	}
	NewFileName[iTextcnt+1] = NULL;
	strcat(NewFileName,Ext);
	char SaveFileName[256];
	strcpy(SaveFileName,"Data\\");
	strcat(SaveFileName,NewFileName);
	FILE *fp = fopen(SaveFileName,"wb");
	if(fp == NULL) return;
	fwrite(Header,1,HeaderSize,fp);
	fwrite(PakBuffer,1,Size,fp);
	fclose(fp);

	if(PakBuffer==NULL || Size==0)
	{
		SAFE_DELETE_ARRAY(PakBuffer);
	}
}

bool OpenJpegBuffer(char *filename,float *BufferFloat)
{
	struct jpeg_decompress_struct cinfo;
	struct my_error_mgr jerr;
	FILE * infile;		
	JSAMPARRAY buffer;	
	int row_stride;	
	
	char FileName[_MAX_PATH];

	char NewFileName[256];
	int iTextcnt = 0;
	for(int i=0;i<(int)strlen(filename);i++)
	{
		iTextcnt = i;
		NewFileName[i] = filename[i];
		if(filename[i]=='.') break;
	}
	NewFileName[iTextcnt+1] = NULL;

	char szRelativePath[_MAX_PATH] = { 0 };
	strcpy(szRelativePath, "Data\\");
	strcat(szRelativePath, NewFileName);
	strcat(szRelativePath, "OZJ");

	if (false == platform::CopyResolvedGameAssetPath(FileName, _countof(FileName), szRelativePath))
	{
		char Text[256];
		sprintf(Text, "%s - Path resolve failed.", szRelativePath);
		g_ErrorReport.Write(Text);
		g_ErrorReport.Write("\r\n");
		MessageBox(g_hWnd, Text, NULL, MB_OK);
		SendMessage(g_hWnd, WM_DESTROY, 0, 0);
		return false;
	}

	if((infile = fopen(FileName, "rb")) == NULL) 
	{
		char Text[256];
    	sprintf(Text,"%s - File not exist.",FileName);
		g_ErrorReport.Write( Text);
		g_ErrorReport.Write( "\r\n");
		MessageBox(g_hWnd,Text,NULL,MB_OK);
		SendMessage(g_hWnd,WM_DESTROY,0,0);
		return false;
	}

	fseek(infile,24,SEEK_SET);
	
	cinfo.err = jpeg_std_error(&jerr.pub);
	jerr.pub.error_exit = my_error_exit;
	if (setjmp(jerr.setjmp_buffer)) 
	{
		jpeg_destroy_decompress(&cinfo);
		fclose(infile);
		return false;
	}
	jpeg_create_decompress(&cinfo);
	
	jpeg_stdio_src(&cinfo, infile);
	
	(void) jpeg_read_header(&cinfo, TRUE);
	
	(void) jpeg_start_decompress(&cinfo);
	row_stride = cinfo.output_width * cinfo.output_components;
	buffer = (*cinfo.mem->alloc_sarray)((j_common_ptr) &cinfo, JPOOL_IMAGE, row_stride, 1);
	
	unsigned char *Buffer = (unsigned char*) new BYTE [cinfo.output_width*cinfo.output_height*cinfo.output_components];
	while (cinfo.output_scanline < cinfo.output_height) 
	{
		(void) jpeg_read_scanlines(&cinfo, buffer, 1);
		memcpy(Buffer+(cinfo.output_height-cinfo.output_scanline)*row_stride,buffer[0],row_stride);
	}
	int Index = 0;
	for(unsigned int y=0;y<cinfo.output_height;y++)
	{
		for(unsigned int x=0;x<cinfo.output_width;x++)
		{
			BufferFloat[Index  ] = (float)Buffer[Index  ]/255.f;
			BufferFloat[Index+1] = (float)Buffer[Index+1]/255.f;
			BufferFloat[Index+2] = (float)Buffer[Index+2]/255.f;
			Index += 3;
		}
	}
	SAFE_DELETE_ARRAY(Buffer);
	
	(void) jpeg_finish_decompress(&cinfo);
	jpeg_destroy_decompress(&cinfo);
	fclose(infile);
	return true;
}

namespace
{
	char ToLowerAsciiChar(char ch)
	{
		return (ch >= 'A' && ch <= 'Z') ? static_cast<char>(ch + ('a' - 'A')) : ch;
	}

	bool ContainsIgnoreCaseAscii(const char* haystack, const char* needle)
	{
		if (haystack == NULL || needle == NULL || needle[0] == '\0')
		{
			return false;
		}
		for (size_t i = 0; haystack[i] != '\0'; ++i)
		{
			size_t j = 0;
			while (needle[j] != '\0' && haystack[i + j] != '\0' &&
				ToLowerAsciiChar(haystack[i + j]) == ToLowerAsciiChar(needle[j]))
			{
				++j;
			}
			if (needle[j] == '\0')
			{
				return true;
			}
		}
		return false;
	}

	bool TryLoadCustomUiFallback(GLuint uiTextureIndex, const char* szFullPath, GLuint uiFilter, GLuint uiWrapMode)
	{
		if (!ContainsIgnoreCaseAscii(szFullPath, "Custom\\") && !ContainsIgnoreCaseAscii(szFullPath, "Custom/"))
		{
			return false;
		}

		const char* fallback_rel = "Data\\Interface\\newui_msgbox_back.jpg";
		if (ContainsIgnoreCaseAscii(szFullPath, "btn"))
		{
			fallback_rel = "Data\\Interface\\newui_btn_empty.jpg";
		}
		else if (ContainsIgnoreCaseAscii(szFullPath, "login_back"))
		{
			fallback_rel = "Data\\Interface\\newui_msgbox_back.jpg";
		}

		const std::string fallback_path = platform::ResolveGameAssetPath(fallback_rel);
		if (fallback_path.empty())
		{
			return false;
		}
		return Bitmaps.LoadImage(uiTextureIndex, fallback_path.c_str(), uiFilter, uiWrapMode);
	}
}

#ifdef KJH_ADD_INGAMESHOP_UI_SYSTEM
bool LoadBitmap(const char* szFileName, GLuint uiTextureIndex, GLuint uiFilter, GLuint uiWrapMode, bool bCheck, bool bFullPath)
#else // KJH_ADD_INGAMESHOP_UI_SYSTEM
bool LoadBitmap(const char* szFileName, GLuint uiTextureIndex, GLuint uiFilter, GLuint uiWrapMode, bool bCheck)
#endif // KJH_ADD_INGAMESHOP_UI_SYSTEM
{
	char szFullPath[_MAX_PATH] = {0, };
#ifdef KJH_ADD_INGAMESHOP_UI_SYSTEM
	if( bFullPath == true )
	{
		strcpy(szFullPath, szFileName);
	}
	else
	{
		if (false == platform::CopyResolvedGameAssetPath(szFullPath, _countof(szFullPath), szFileName))
		{
			char szErrorMsg[256] = {0, };
			sprintf(szErrorMsg, "LoadBitmap Path Failed: %s", szFileName);
			PopUpErrorCheckMsgBox(szErrorMsg, true);
			return false;
		}
	}	
#else // KJH_ADD_INGAMESHOP_UI_SYSTEM
	if (false == platform::CopyResolvedGameAssetPath(szFullPath, _countof(szFullPath), szFileName))
	{
		char szErrorMsg[256] = {0, };
		sprintf(szErrorMsg, "LoadBitmap Path Failed: %s", szFileName);
		PopUpErrorCheckMsgBox(szErrorMsg, true);
		return false;
	}
#endif // KJH_ADD_INGAMESHOP_UI_SYSTEM
	if (Bitmaps.LoadImage(uiTextureIndex, szFullPath, uiFilter, uiWrapMode))
	{
		return true;
	}
	if (TryLoadCustomUiFallback(uiTextureIndex, szFullPath, uiFilter, uiWrapMode))
	{
		g_ErrorReport.Write("LoadBitmap Failed (fallback): %s\r\n", szFullPath);
		return true;
	}
	if (bCheck)
	{
		g_ErrorReport.Write("LoadBitmap Failed (non-fatal): %s\r\n", szFullPath);
	}
	return false;
}
void DeleteBitmap(GLuint uiTextureIndex, bool bForce)
{
	Bitmaps.UnloadImage(uiTextureIndex, bForce);
}
void PopUpErrorCheckMsgBox(const char* szErrorMsg, bool bForceDestroy)
{
#if defined(__ANDROID__)
	// On Android, missing textures are non-fatal — just log and return.
	__android_log_print(ANDROID_LOG_WARN, "MUAndroidTexture",
		"PopUpErrorCheckMsgBox (non-fatal): %s", szErrorMsg);
	return;
#else
	(void)bForceDestroy;
	g_ErrorReport.Write("PopUpErrorCheckMsgBox (non-fatal): %s\r\n", szErrorMsg != NULL ? szErrorMsg : "");
	return;
#endif
}
