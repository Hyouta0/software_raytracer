#include <windows.h>
#include <stdio.h>
//TODO: 1. basic software renderer
//      3. hot reload code

typedef struct{
	BITMAPINFO BitmapInfo;
	void* BitmapImage;
	int ViewportWidth;
	int ViewportHeight;
	int BytesPerPixel;
	int DestScale;
}View_port;

static WORD GlobalRunning;
static View_port GlobalViewPort;

static void
Renderer(HDC DeviceContext,View_port* CurrViewPort){
	StretchDIBits(DeviceContext,
						0,0,
						CurrViewPort->DestScale*CurrViewPort->ViewportWidth, 
						CurrViewPort->DestScale*CurrViewPort->ViewportHeight,
						0,0,
						CurrViewPort->ViewportWidth, 
						CurrViewPort->ViewportHeight,
						CurrViewPort->BitmapImage,
						&CurrViewPort->BitmapInfo,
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
			Renderer(DeviceContext,&GlobalViewPort);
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
Win32CreateWindow(DWORD WindowWidth, DWORD WindowHeight,
				  char* Title, HINSTANCE Instance,HWND* Window){
	WNDCLASSA Win32WinClass;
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
	int ScreenWidth = 500;
	int ScreenHeight = 500;
	char* Title = "3D Software Renderer";
	int FramePerSec = 30;
	float DeltaTime = 1.0f/FramePerSec;
	HWND Window = 0;

	if(Win32CreateWindow(ScreenWidth,ScreenHeight,Title,Instance,&Window) == 0){
		OutputDebugStringA("[platform layer] error: cannot create window\n");
		return 1;
	}

	GlobalViewPort.ViewportWidth = ScreenWidth;
	GlobalViewPort.ViewportHeight = ScreenHeight;
	GlobalViewPort.BytesPerPixel = 4;
	GlobalViewPort.DestScale = 1;

	GlobalViewPort.BitmapInfo.bmiHeader.biSize = sizeof(GlobalViewPort.BitmapInfo.bmiHeader);
	GlobalViewPort.BitmapInfo.bmiHeader.biWidth = GlobalViewPort.ViewportWidth;
	GlobalViewPort.BitmapInfo.bmiHeader.biHeight = -GlobalViewPort.ViewportHeight;
	GlobalViewPort.BitmapInfo.bmiHeader.biPlanes = 1;
	GlobalViewPort.BitmapInfo.bmiHeader.biBitCount = (WORD)GlobalViewPort.BytesPerPixel*8;
	GlobalViewPort.BitmapInfo.bmiHeader.biCompression = BI_RGB;

	DWORD BitmapImageSize = GlobalViewPort.ViewportHeight * GlobalViewPort.ViewportWidth 
							*GlobalViewPort.BytesPerPixel;
	GlobalViewPort.BitmapImage = VirtualAlloc(0,BitmapImageSize,MEM_COMMIT | MEM_RESERVE,PAGE_READWRITE);

	int DesiredSchedulerMs = 1;
	int SleepIsGranular = (timeBeginPeriod(DesiredSchedulerMs) == TIMERR_NOERROR);

	GlobalRunning = 1;
	LARGE_INTEGER Frequency;
	LARGE_INTEGER StartCounter;
	QueryPerformanceFrequency(&Frequency);
	QueryPerformanceCounter(&StartCounter);
	while(GlobalRunning){
		KeyboardProcessing();

		HDC DeviceContext = GetDC(Window);
		Renderer(DeviceContext,&GlobalViewPort);
		ReleaseDC(Window,DeviceContext);

		LARGE_INTEGER EndCounter;
		QueryPerformanceCounter(&EndCounter);
		LONGLONG ElapsedTicks = EndCounter.QuadPart - StartCounter.QuadPart;
		float ElapsedSeconds = (float) ElapsedTicks/ Frequency.QuadPart;
		if(ElapsedSeconds < DeltaTime){
			DWORD SleepTimeMs = (DWORD)((DeltaTime - ElapsedSeconds)*1000);
			if(SleepIsGranular) Sleep(SleepTimeMs);
			else OutputDebugStringA("Time is not granular \n");

			/*
			char buffer[256];
			float total_ellips_time = ElapsedSeconds*1000 + SleepTimeMs;
			sprintf_s(buffer,sizeof(buffer),"Total Ellaps Time : %f ms\n",total_ellips_time);
			OutputDebugStringA(buffer);
			*/
		}
		StartCounter = EndCounter;
	}

	// Un-used Variables 
	PrevInstance;
	lpCmdLine;
	nShowCmd;

	return 0;
}
