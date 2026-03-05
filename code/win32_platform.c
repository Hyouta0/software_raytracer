#include <windows.h>
#include <stdio.h>
#include "renderer.h"
//      3. hot reload code

typedef struct{
	BITMAPINFO BitmapInfo;
	void* BitmapImage;
	int Width;
	int Height;
	int BytesPerPixel;
	int DestScale;
}ScreenBuffer;

#define CREATE_UPDATE_AND_RENDER(name) void name(Viewport* viewport)
typedef CREATE_UPDATE_AND_RENDER(UpdateAndRenderFunc);

typedef struct{
	HMODULE rendererDll;
	UpdateAndRenderFunc* UpdateAndRender;
}RendererFunctions;

static int GlobalRunning;
static ScreenBuffer GlobalScreenBuffer;

/* ========================= Hod reload Renderer =============== */
inline FILETIME
GetDllFileTime(char* filePath){
	WIN32_FILE_ATTRIBUTE_DATA fileData;
	GetFileAttributesExA(filePath, GetFileExInfoStandard, &fileData);
	return fileData.ftLastWriteTime;
}

static void
FreeRendererFunctions(RendererFunctions *rendererFunctions){
	FreeLibrary(rendererFunctions->rendererDll);
	rendererFunctions->rendererDll = 0;
	rendererFunctions->UpdateAndRender = 0;

}

static void
LoadRendererFunctions(char* dllPath,char* tmpDllPath,RendererFunctions *renderFunctions){
	if(renderFunctions->rendererDll) FreeRendererFunctions(renderFunctions);
	BOOL copyDone = 0;
	while(!copyDone){
	copyDone = CopyFile(dllPath,tmpDllPath,0);
	}

	renderFunctions->rendererDll = LoadLibraryA(tmpDllPath);
	if(renderFunctions->rendererDll){
		renderFunctions->UpdateAndRender =
			(UpdateAndRenderFunc*)GetProcAddress(renderFunctions->rendererDll,"update_and_render");
#if DEBUG
		if(!renderFunctions->UpdateAndRender) OutputDebugStringA("cannot find update&render func\n");
#endif
	}
#if DEBUG 
	else OutputDebugStringA("cannot load renderer.dll\n");
#endif

}



/* ====================== Write to Screen ====================== */
inline void
WriteToScreen(HDC DeviceContext,ScreenBuffer* CurrScreenBuffer){
	StretchDIBits(DeviceContext,
						0,0,
						CurrScreenBuffer->DestScale*CurrScreenBuffer->Width, 
						CurrScreenBuffer->DestScale*CurrScreenBuffer->Height,
						0,0,
						CurrScreenBuffer->Width, 
						CurrScreenBuffer->Height,
						CurrScreenBuffer->BitmapImage,
						&CurrScreenBuffer->BitmapInfo,
						DIB_RGB_COLORS,SRCCOPY);
	OutputDebugStringA("In Side renderer\n");
}

/* ==================== Win Call back ========================= */
LRESULT CALLBACK
MainWindowCallback(HWND Window, UINT Message, WPARAM wParam, LPARAM lParam){
	LRESULT Result = 0;
	switch(Message){
		case WM_DESTROY:
		case WM_CLOSE:{
			OutputDebugStringA("Closing Window\n");
			GlobalRunning = 0;
		}break;
		case WM_PAINT:{
			PAINTSTRUCT Paint;
			HDC DeviceContext = BeginPaint(Window,&Paint);
			WriteToScreen(DeviceContext,&GlobalScreenBuffer);
			EndPaint(Window,&Paint);
		}break;
		default:{
			Result = DefWindowProc(Window,Message,wParam,lParam);
		}break;
	}
	return Result;
}

/* ===================== Keyboard Inputs ====================== */
static void
KeyboardProcessing(void){
	MSG msg;
	while(PeekMessageA(&msg,0,0,0,PM_REMOVE) > 0){
		switch(msg.message){
			default:{
				TranslateMessage(&msg);
				DispatchMessage(&msg);
			}break;
		}
	}
}


/* ====================== Window Creation ====================== */
inline DWORD
Win32CreateWindow(DWORD ClientWidth, DWORD ClientHeight,
				  char* Title, HINSTANCE Instance,HWND* Window){

	WNDCLASSA Win32WinClass = {0};
	Win32WinClass.style = CS_HREDRAW | CS_VREDRAW;
	Win32WinClass.lpfnWndProc = MainWindowCallback;
	Win32WinClass.cbClsExtra = 0;
	Win32WinClass.hInstance = Instance;
	Win32WinClass.hIcon = 0;
	Win32WinClass.hCursor = 0;//LoadCursorA(0,IDC_ARROW);
	Win32WinClass.hbrBackground = 0;
	Win32WinClass.lpszMenuName = 0;
	Win32WinClass.lpszClassName = "Only used while creating window :)";

	RegisterClassA(&Win32WinClass);

	DWORD Win32WindowStyle = (WS_VISIBLE| WS_OVERLAPPED| 
						  WS_CAPTION| WS_SYSMENU |
						  WS_BORDER | WS_MINIMIZEBOX | WS_MAXIMIZEBOX);

	RECT WindowRect = {0,0,ClientWidth,ClientHeight};
	AdjustWindowRect(&WindowRect,Win32WindowStyle,0);

	int WindowWidth = WindowRect.right - WindowRect.left;
	int WindowHeight = WindowRect.bottom - WindowRect.top;

	*Window = CreateWindowExA(
						0,
						Win32WinClass.lpszClassName,
						Title,
						Win32WindowStyle,
						CW_USEDEFAULT,CW_USEDEFAULT,
						WindowWidth, WindowHeight,
						0,0,Instance,0);
	return (*Window != 0);
}
/* ======================== Code Entry Point ================ */
int WinMain(
  HINSTANCE Instance,
  HINSTANCE PrevInstance,
  LPSTR     lpCmdLine,
  int       nShowCmd
){
	int ClientWidth = 500;
	int ClientHeight = 500;
	char* Title = "3D Software Renderer";
	int FramePerSec = 30;
	float DeltaTime = 1.0f/FramePerSec;
	HWND Window = 0;

	if(Win32CreateWindow(ClientWidth,ClientHeight,Title,Instance,&Window) == 0){
		OutputDebugStringA("[platform layer] error: cannot create window\n");
		return 1;
	}

	GlobalScreenBuffer.Width = ClientWidth;
	GlobalScreenBuffer.Height = ClientHeight;
	GlobalScreenBuffer.BytesPerPixel = 4;
	GlobalScreenBuffer.DestScale = 1;

	GlobalScreenBuffer.BitmapInfo.bmiHeader.biSize = sizeof(GlobalScreenBuffer.BitmapInfo.bmiHeader);
	GlobalScreenBuffer.BitmapInfo.bmiHeader.biWidth = GlobalScreenBuffer.Width;
	GlobalScreenBuffer.BitmapInfo.bmiHeader.biHeight = -GlobalScreenBuffer.Height;
	GlobalScreenBuffer.BitmapInfo.bmiHeader.biPlanes = 1;
	GlobalScreenBuffer.BitmapInfo.bmiHeader.biBitCount = (WORD)GlobalScreenBuffer.BytesPerPixel*8;
	GlobalScreenBuffer.BitmapInfo.bmiHeader.biCompression = BI_RGB;

	DWORD BitmapImageSize = GlobalScreenBuffer.Height * GlobalScreenBuffer.Width 
							*GlobalScreenBuffer.BytesPerPixel;
	GlobalScreenBuffer.BitmapImage = VirtualAlloc(0,BitmapImageSize,MEM_COMMIT | MEM_RESERVE,PAGE_READWRITE);

	int DesiredSchedulerMs = 1;
	int SleepIsGranular = (timeBeginPeriod(DesiredSchedulerMs) == TIMERR_NOERROR);

	GlobalRunning = 1;
	LARGE_INTEGER Frequency;
	LARGE_INTEGER StartCounter;
	QueryPerformanceFrequency(&Frequency);
	QueryPerformanceCounter(&StartCounter);

	Viewport viewport = {0};
	viewport.bytes_per_pixel = GlobalScreenBuffer.BytesPerPixel;
	viewport.height = GlobalScreenBuffer.Height;
	viewport.width = GlobalScreenBuffer.Width;
	viewport.pixel_buffer = GlobalScreenBuffer.BitmapImage;

	/* use path of renderer.dll and create new path renderer_tmp.dll and make copy of dll*/
	char* RendererFilepath = "renderer.dll";
	char RendererTmpFilepath[MAX_PATH] = {0};
	int CharIndex = 0;
	while(RendererFilepath[CharIndex] != '\0'){
		RendererTmpFilepath[CharIndex] = RendererFilepath[CharIndex];
		CharIndex++;
	}
	while(CharIndex >0 && RendererTmpFilepath[CharIndex] != '.'){
		CharIndex--;
	}
	char* tempExtensions = "_tmp.dll";
	for(int i = 0; tempExtensions[i] != '\0';i++){
		RendererTmpFilepath[CharIndex++] = tempExtensions[i];
	}
	RendererTmpFilepath[CharIndex] = '\0';

	FILETIME dllFileTime = GetDllFileTime(RendererFilepath);

	RendererFunctions renderer = {0};
	LoadRendererFunctions(RendererFilepath,RendererTmpFilepath,&renderer);

	while(GlobalRunning){
		/* hot reloading */
		FILETIME tmpDllFileTime = GetDllFileTime(RendererFilepath);
		if(CompareFileTime(&dllFileTime,&tmpDllFileTime)){
			LoadRendererFunctions(RendererFilepath,RendererTmpFilepath,&renderer);
			dllFileTime = tmpDllFileTime;
#if DEBUG
			OutputDebugStringA("reloading Dll\n");
#endif
		}
		/*  */
		KeyboardProcessing();

		HDC DeviceContext = GetDC(Window);
		renderer.UpdateAndRender(&viewport);
		WriteToScreen(DeviceContext,&GlobalScreenBuffer);
		ReleaseDC(Window,DeviceContext);


		/* Fixed DeltaTime Logic */
		LARGE_INTEGER EndCounter;
		QueryPerformanceCounter(&EndCounter);
		LONGLONG ElapsedTicks = EndCounter.QuadPart - StartCounter.QuadPart;
		float ElapsedSeconds = (float)ElapsedTicks / Frequency.QuadPart; // NOTE: use f64 when fps >= 144
		if(ElapsedSeconds < DeltaTime){
			DWORD SleepTimeMs = (int)((DeltaTime - ElapsedSeconds)*1000);
			if(SleepIsGranular && SleepTimeMs > 0) Sleep(SleepTimeMs-1);

			while(ElapsedSeconds < DeltaTime){
				QueryPerformanceCounter(&EndCounter);
				ElapsedTicks = EndCounter.QuadPart - StartCounter.QuadPart;
				ElapsedSeconds = (float) ElapsedTicks/ (float)Frequency.QuadPart;
			}
			/*
			char buffer[256];
			sprintf_s(buffer,sizeof(buffer),"Total Ellaps Time : %.4fs :%d\n",ElapsedSeconds,SleepTimeMs);
			OutputDebugStringA(buffer);
			*/
		}else OutputDebugStringA("Elapsed time is greater\n");
		StartCounter = EndCounter;
	}
	FreeRendererFunctions(&renderer);
	// Un-used Variables 
	PrevInstance;
	lpCmdLine;
	nShowCmd;


	return 0;
}
