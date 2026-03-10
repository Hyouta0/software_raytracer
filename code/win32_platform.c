#include <windows.h>
#include <stdio.h>
#include "renderer.h"
//      3. hot reload code

typedef struct{
	BITMAPINFO bitmapInfo;
	void* bitmapImage;
	int width;
	int height;
	int bytesPerPixel;
	int destScale;
}ScreenBuffer;

#define CREATE_UPDATE_AND_RENDER(name) void name(Canvas* canvas)
typedef CREATE_UPDATE_AND_RENDER(UpdateAndRenderFunc);

typedef struct{
	HMODULE rendererDll;
	UpdateAndRenderFunc* UpdateAndRender;
}RendererFunctions;

static int globalRunning;
static ScreenBuffer globalScreenBuffer;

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
WriteToScreen(HDC deviceContext,ScreenBuffer* screenBuffer){
	StretchDIBits(deviceContext,
						0,0,
						screenBuffer->destScale*screenBuffer->width, 
						screenBuffer->destScale*screenBuffer->height,
						0,0,
						screenBuffer->width, 
						screenBuffer->height,
						screenBuffer->bitmapImage,
						&screenBuffer->bitmapInfo,
						DIB_RGB_COLORS,SRCCOPY);
	OutputDebugStringA("In Side renderer\n");
}

/* ==================== Win Call back ========================= */
LRESULT CALLBACK
MainWindowCallback(HWND window, UINT msg, WPARAM wParam, LPARAM lParam){
	LRESULT Result = 0;
	switch(msg){
		case WM_DESTROY:
		case WM_CLOSE:{
			OutputDebugStringA("Closing Window\n");
			globalRunning = 0;
		}break;
		case WM_PAINT:{
			PAINTSTRUCT Paint;
			HDC deviceContext = BeginPaint(window,&Paint);
			WriteToScreen(deviceContext,&globalScreenBuffer);
			EndPaint(window,&Paint);
		}break;
		default:{
			Result = DefWindowProc(window,msg,wParam,lParam);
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
Win32CreateWindow(DWORD clientWidth, DWORD clientHeight,
				  char* title, HINSTANCE instance,HWND* window){

	WNDCLASSA Win32WinClass = {0};
	Win32WinClass.style = CS_HREDRAW | CS_VREDRAW;
	Win32WinClass.lpfnWndProc = MainWindowCallback;
	Win32WinClass.cbClsExtra = 0;
	Win32WinClass.hInstance = instance;
	Win32WinClass.hIcon = 0;
	Win32WinClass.hCursor = 0;//LoadCursorA(0,IDC_ARROW);
	Win32WinClass.hbrBackground = 0;
	Win32WinClass.lpszMenuName = 0;
	Win32WinClass.lpszClassName = "Only used while creating window :)";

	RegisterClassA(&Win32WinClass);

	DWORD Win32WindowStyle = (WS_VISIBLE| WS_OVERLAPPED| 
						  WS_CAPTION| WS_SYSMENU |
						  WS_BORDER | WS_MINIMIZEBOX | WS_MAXIMIZEBOX);

	RECT windowRect = {0,0,clientWidth,clientHeight};
	AdjustWindowRect(&windowRect,Win32WindowStyle,0);

	int windowWidth = windowRect.right - windowRect.left;
	int windowHeight = windowRect.bottom - windowRect.top;

	*window = CreateWindowExA(
						0,
						Win32WinClass.lpszClassName,
						title,
						Win32WindowStyle,
						CW_USEDEFAULT,CW_USEDEFAULT,
						windowWidth, windowHeight,
						0,0,instance,0);
	return (*window != 0);
}
/* ======================== Code Entry Point ================ */
int WinMain(
  HINSTANCE instance,
  HINSTANCE prevInstance,
  LPSTR     lpCmdLine,
  int       nShowCmd
){
	int clientWidth = 500;
	int clientHeight = 500;
	char* title = "3D Software Renderer";
	int framePerSec = 30;
	float deltaTime = 1.0f/framePerSec;
	HWND window = 0;

	if(Win32CreateWindow(clientWidth,clientHeight,title,instance,&window) == 0){
		OutputDebugStringA("[platform layer] error: cannot create window\n");
		return 1;
	}

	globalScreenBuffer.width = clientWidth;
	globalScreenBuffer.height = clientHeight;
	globalScreenBuffer.bytesPerPixel = 4;
	globalScreenBuffer.destScale = 1;

	globalScreenBuffer.bitmapInfo.bmiHeader.biSize = sizeof(globalScreenBuffer.bitmapInfo.bmiHeader);
	globalScreenBuffer.bitmapInfo.bmiHeader.biWidth = globalScreenBuffer.width;
	globalScreenBuffer.bitmapInfo.bmiHeader.biHeight = -globalScreenBuffer.height;
	globalScreenBuffer.bitmapInfo.bmiHeader.biPlanes = 1;
	globalScreenBuffer.bitmapInfo.bmiHeader.biBitCount = (WORD)globalScreenBuffer.bytesPerPixel*8;
	globalScreenBuffer.bitmapInfo.bmiHeader.biCompression = BI_RGB;

	DWORD bitmapImageSize = globalScreenBuffer.height * globalScreenBuffer.width 
							*globalScreenBuffer.bytesPerPixel;
	globalScreenBuffer.bitmapImage = VirtualAlloc(0,bitmapImageSize,MEM_COMMIT | MEM_RESERVE,PAGE_READWRITE);

	int DesiredSchedulerMs = 1;
	int sleepIsGranular = (timeBeginPeriod(DesiredSchedulerMs) == TIMERR_NOERROR);

	globalRunning = 1;
	LARGE_INTEGER frequency;
	LARGE_INTEGER startCounter;
	QueryPerformanceFrequency(&frequency);
	QueryPerformanceCounter(&startCounter);

	Canvas canvas = {0};
	canvas.bytes_per_pixel = globalScreenBuffer.bytesPerPixel;
	canvas.height = globalScreenBuffer.height;
	canvas.width = globalScreenBuffer.width;
	canvas.pixel_buffer = globalScreenBuffer.bitmapImage;

	/* use path of renderer.dll and create new path renderer_tmp.dll and make copy of dll*/
	char* rendererFilepath = "renderer.dll";
	char rendererTmpFilepath[MAX_PATH] = {0};
	int charIndex = 0;
	while(rendererFilepath[charIndex] != '\0'){
		rendererTmpFilepath[charIndex] = rendererFilepath[charIndex];
		charIndex++;
	}
	while(charIndex >0 && rendererTmpFilepath[charIndex] != '.'){
		charIndex--;
	}
	char* tempExtensions = "_tmp.dll";
	for(int i = 0; tempExtensions[i] != '\0';i++){
		rendererTmpFilepath[charIndex++] = tempExtensions[i];
	}
	rendererTmpFilepath[charIndex] = '\0';

	FILETIME dllFileTime = GetDllFileTime(rendererFilepath);

	RendererFunctions renderer = {0};
	LoadRendererFunctions(rendererFilepath,rendererTmpFilepath,&renderer);

	while(globalRunning){
		/* hot reloading */
		FILETIME tmpDllFileTime = GetDllFileTime(rendererFilepath);
		if(CompareFileTime(&dllFileTime,&tmpDllFileTime)){
			LoadRendererFunctions(rendererFilepath,rendererTmpFilepath,&renderer);
			dllFileTime = tmpDllFileTime;
#if DEBUG
			OutputDebugStringA("reloading Dll\n");
#endif
		}
		/*  */
		KeyboardProcessing();

		HDC deviceContext = GetDC(window);
		renderer.UpdateAndRender(&canvas);
		WriteToScreen(deviceContext,&globalScreenBuffer);
		ReleaseDC(window,deviceContext);


		/* Fixed DeltaTime Logic */
		LARGE_INTEGER endCounter;
		QueryPerformanceCounter(&endCounter);
		LONGLONG elapsedTicks = endCounter.QuadPart - startCounter.QuadPart;
		float elapsedSeconds = (float)elapsedTicks / frequency.QuadPart; // NOTE: use f64 when fps >= 144
		if(elapsedSeconds < deltaTime){
			DWORD sleepTimeMs = (int)((deltaTime - elapsedSeconds)*1000);
			if(sleepIsGranular && sleepTimeMs > 0) Sleep(sleepTimeMs-1);

			while(elapsedSeconds < deltaTime){
				QueryPerformanceCounter(&endCounter);
				elapsedTicks = endCounter.QuadPart - startCounter.QuadPart;
				elapsedSeconds = (float) elapsedTicks/ (float)frequency.QuadPart;
			}
			/*
			char buffer[256];
			sprintf_s(buffer,sizeof(buffer),"Total Ellaps Time : %.4fs :%d\n",ElapsedSeconds,SleepTimeMs);
			OutputDebugStringA(buffer);
			*/
		}else OutputDebugStringA("Elapsed time is greater\n");
		startCounter = endCounter;
	}
	FreeRendererFunctions(&renderer);
	// Un-used Variables 
	prevInstance;
	lpCmdLine;
	nShowCmd;


	return 0;
}
