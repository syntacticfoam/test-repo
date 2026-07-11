#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <hidsdi.h>
#include <hidpi.h>
#include <stdlib.h>
#include <string.h>

/*	Failure Key
 *
 *	-1 (Window Class Registration)
 *	-2 (Console Allocation)
 *	-3 (Console Attachment)
 *	-4 (Gamepad HID Registration)
 *
 */


UINT g_Width = 1920;
UINT g_Height = 1080;
POINT g_pt = {0, 0};

char g_TextBuffer[1024] = "";

HFONT initNintendoFont(HWND hWnd);

char* getText(void);

void blitText(HDC canvas, RECT canvasRect, char* text); 

LRESULT CALLBACK MainWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK LayeredWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrevInst, LPSTR lpCmdLine, int nShowCmd) {

/*	
 *	1. Create Window Class Object
 * 	2. Create Window Surface 
 *  3. Show Window Surface
 */

	WNDCLASSEXA wcMain = {
		.cbSize = sizeof(WNDCLASSEXA),
		.style  = CS_HREDRAW | CS_VREDRAW | CS_PARENTDC | CS_DBLCLKS,
		.lpfnWndProc   = MainWndProc,
		.hInstance     = hInst,
		.hbrBackground = (HBRUSH)COLOR_WINDOW,
		.hCursor       = LoadCursorA(NULL, IDC_ARROW),
		.lpszMenuName  = "Vk Menu",
		.lpszClassName = "VkClass"
	};
 
	if (RegisterClassExA(&wcMain) == 0)
		return -1;

	HWND MainWindowHandle = CreateWindowExA(
		WS_EX_OVERLAPPEDWINDOW,
		"VkClass",
		"Vk Window",
		WS_OVERLAPPEDWINDOW,
		0, 0, 1920, 1080,
		NULL, NULL, NULL, NULL
	);

	ShowWindow(MainWindowHandle, SW_SHOW);

	WNDCLASSEXA wcLayered = {
		.cbSize = sizeof(WNDCLASSEXA),
		.style  = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS,
		.lpfnWndProc   = LayeredWndProc,
		.hInstance     = hInst,
		.hbrBackground = (HBRUSH)(GetStockObject(GRAY_BRUSH)),
		.lpszMenuName  = "Layered Menu",
		.lpszClassName = "LayeredClass"
	};
	
	if (RegisterClassExA(&wcLayered) == 0)
		return -1;

	HWND LayeredWindowHandle = CreateWindowExA(
		/*WS_EX_NOACTIVATE |*/ WS_EX_LAYERED,
		"LayeredClass",
		"Layered Window",
		WS_VSCROLL,
		0, 0, 1920, 1080,
		MainWindowHandle, NULL, NULL, NULL
	);

	ShowWindow(LayeredWindowHandle, SW_SHOW);
		

	
/*
 *	1. Determine if Console is Attached
 *	2. Attach Console
 *
 *  ERROR_ACCESS_DENIED		 (Already Attached)
 *	ERROR_INVALID_HANDLE	 (No Console Attached)
 *	ERROR_INVALID_PARAMETER  (Program DNE)
 *
 */


	switch(AttachConsole(ATTACH_PARENT_PROCESS)) 
	{
	
		case ERROR_ACCESS_DENIED:
		{
			break;
		}
				
		case ERROR_INVALID_HANDLE:
		{
			if (AllocConsole() == 0)
				return -2;
			if (AttachConsole(ATTACH_PARENT_PROCESS) == 0)
				return -3;
		}

		case ERROR_INVALID_PARAMETER:
		{
			break;
		}
	}

	
/*
 *	Registering input for Nintendo Switch Gamepad
 *
 *	1. Filter for a Gamepad through RAWINPUTDEVICE object
		UP:0x01	UID:0x05
		057E PID:2009
 *	2. Register the device
 *
 */


	RAWINPUTDEVICE Gamepads = {
		.usUsagePage = 0x01,
		.usUsage     = 0x05,
		.dwFlags     = RIDEV_DEVNOTIFY | RIDEV_INPUTSINK,
		.hwndTarget  = MainWindowHandle
	};

	if (RegisterRawInputDevices(&Gamepads, 1, sizeof(Gamepads)) ==  0)
			return -4;


/*
 *	Initializer Message Loop
 *	Obtain the Preparsed Descriptor ONCE for Each Input Device
 *	
 */



	MSG msg = {0};
	PHIDP_PREPARSED_DATA gp_reportDescriptor = nullptr;	
	PRID_DEVICE_INFO_HID gp_gamepadInfo      = nullptr;

	while(GetMessageA(&msg, nullptr, 0, 0) != 0) 
	{	
		
		UINT size;
		UINT result;
		PRAWINPUT p_report = nullptr;

		TranslateMessage(&msg);
	
		if (msg.message == WM_INPUT) {
	

								/* 1. Get Raw Input Report (WinUser) */


			GetRawInputData((HRAWINPUT)(msg.lParam), RID_INPUT, NULL, &size, sizeof(RAWINPUTHEADER));

			p_report = (PRAWINPUT)malloc(size);

			result = GetRawInputData((HRAWINPUT)(msg.lParam), RID_INPUT, p_report, &size, sizeof(RAWINPUTHEADER));
		}
		else { 

		DefWindowProcA(msg.hwnd, msg.message, msg.wParam, msg.lParam);	
		free(p_report);
		continue;

		}

		if (result != 0) {

			MessageBoxA(MainWindowHandle, "SUCCESS! GetRawInputData()\n", NULL, MB_OK);

		}
		else {
		
		DefWindowProcA(msg.hwnd, msg.message, msg.wParam, msg.lParam);	
		free(p_report);
		continue;

		}

		if (result == size) {

			MessageBoxA(MainWindowHandle, "SUCCESS! Raw Input Report - Allocated Size matches Real Size\n", NULL, MB_OK);

		}
		else {
		
		DefWindowProcA(msg.hwnd, msg.message, msg.wParam, msg.lParam);	
		free(p_report);
		continue;

		}
			
		if (p_report->header.dwType == RIM_TYPEHID) {


						/* 2. Get Raw Input Report DESCRIPTOR (WinUser) */


		GetRawInputDeviceInfo(p_report->header.hDevice, RIDI_PREPARSEDDATA, nullptr, &size);

		gp_reportDescriptor = (PHIDP_PREPARSED_DATA)malloc(size);

		result = GetRawInputDeviceInfo(p_report->header.hDevice, RIDI_PREPARSEDDATA, gp_reportDescriptor, &size);
		
		}
		else {
			
		DefWindowProcA(msg.hwnd, msg.message, msg.wParam, msg.lParam);	
		free(p_report);
		continue;

		}

		if (result == size) {

			MessageBoxA(MainWindowHandle, "SUCCESS! GetRawInputDeviceInfo() : Preparsed Data\n", NULL, MB_OK);
		
		}
		else {

		MessageBoxA(MainWindowHandle, "FAILURE... GetRawInputDeviceInfo() : Preparsed Data\n", NULL, MB_OK);	
	
		DefWindowProcA(msg.hwnd, msg.message, msg.wParam, msg.lParam);	
		free(p_report);
		continue;
	
		}

		GetRawInputDeviceInfo(p_report->header.hDevice, RIDI_DEVICEINFO, nullptr, &size);
	
		gp_gamepadInfo = (PRID_DEVICE_INFO_HID)malloc(size);	

		result = GetRawInputDeviceInfo(p_report->header.hDevice, RIDI_DEVICEINFO, gp_gamepadInfo, &size);

		if (result == size)	{
			
			MessageBoxA(MainWindowHandle, "SUCCESS! GetRawInputDeviceInfo() : Device Info\n", NULL, MB_OK);	

		}
		else {
	
		DefWindowProcA(msg.hwnd, msg.message, msg.wParam, msg.lParam);	
		free(p_report);
		continue;
		
					
	}

	MessageBoxA(MainWindowHandle, "completed msg initialization...\n", NULL, MB_OK);	


/*
 *	 Main Message Loop
 */

	SetTimer(LayeredWindowHandle, 1, 16, NULL);	

	while(GetMessageA(&msg, nullptr, 0, 0) != 0) 
	{

		TranslateMessage(&msg);
		DispatchMessageA(&msg);

	}


/* End of WinMain */


	return 0;
}



LRESULT CALLBACK MainWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {

	switch (msg) 
	{
		case WM_DESTROY:
		{
			FreeConsole();
			PostQuitMessage(0);
			return 0;
		}

		case WM_INPUT:
		{
			//MessageBoxA(hWnd, "entered mainwndproc WM_INPUT...\n", NULL, MB_OK);	
			UINT size;
			PRAWINPUT prid;
		
			GetRawInputData((HRAWINPUT)lParam,
				RID_INPUT, nullptr, &size, sizeof(RAWINPUTHEADER)
			);
			
			prid = (PRAWINPUT)malloc(size);
			
			GetRawInputData((HRAWINPUT)lParam,
				RID_INPUT, prid, &size, sizeof(RAWINPUTHEADER)
			);
			

			if (prid->header.dwType == RIM_TYPEHID) {
				if (strlen(g_TextBuffer) < 900) {
					strcat_s(g_TextBuffer, 
						1023,
						"UP:0x01 U:0x05 Input Detected\n"
					);

				}
				
			}

			free(prid);
			return 0;

		}

		case WM_TIMER:
		{
			return 0;
		}

		case WM_SIZE:
		{
			g_Width = LOWORD(lParam);
			g_Height = HIWORD(lParam);
			return 0;
		}
		
		case WM_MOVE:
		{	
			POINT clientSpacePt = {0, 0};
			ClientToScreen(hWnd, &clientSpacePt);
		
			g_pt = clientSpacePt; 
			
			return 0;
		}

		default:
			return DefWindowProcA(hWnd, msg, wParam, lParam);
		
	}	

	return 0;

}

LRESULT CALLBACK LayeredWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {

	switch (msg) 
	{
		case WM_DESTROY:
		{
			FreeConsole();
			PostQuitMessage(0);
			return 0;
		}

		case WM_TIMER:
		{
			//MessageBoxA(hWnd, "timer message success", NULL, MB_OK);	

			/* Layer-Window Mimics Primary-Window's Transforms */
			RECT canvasRect = {
				.left = 0,
				.top  = 0,
				.right  = (LONG)g_Width,
				.bottom = (LONG)g_Height
			};

			/* 1. Create GDI Device Context to Layered Window's Screen
			 * 2. Create GDI Device Context to a Bitmap Framebuffer/Canvas
			 */
			HDC screenDC = GetDC(NULL);
			if (screenDC == NULL) 
				MessageBoxA(hWnd, "screen creation failure", NULL, MB_OK);

			HDC canvasDC = CreateCompatibleDC(screenDC);
			if (canvasDC == NULL) 
				MessageBoxA(hWnd, "canvas creation failure", NULL, MB_OK);


			/* 1. Initialize Bitmap
			 * 2. Set All, and Exactly All Pixels to Black, and Transparent
			 * 3. Register Bitmap to Canvas's GDI Device Context
			 */
			BITMAPINFO bmi = {
				.bmiHeader.biSize = sizeof(BITMAPINFOHEADER),
				.bmiHeader.biWidth = g_Width,
				.bmiHeader.biHeight = g_Height,
				.bmiHeader.biPlanes = 1,
				.bmiHeader.biBitCount = 32,
				.bmiHeader.biCompression = BI_RGB
			};
	
			void* pixels = nullptr;	
			HBITMAP bmp = CreateDIBSection(canvasDC, &bmi, DIB_RGB_COLORS,
				&pixels, NULL, 0 
			);
			
			if (bmp == NULL) 
				MessageBoxA(hWnd, "bmp null", NULL, MB_OK);

			memset(pixels, 0x00, bmi.bmiHeader.biWidth * bmi.bmiHeader.biHeight * 4);
	
			if (SelectObject(canvasDC, bmp) == NULL)
				MessageBoxA(hWnd, "failed select object: canvasDC, bmp", NULL, MB_OK);
			
			/* 1. Initialize a Font from Window's System Fonts
			 * 2. Register Font to Canvas's GDI Device Context
			 */
			HFONT nintendoFont = initNintendoFont(hWnd);	
			SelectObject(canvasDC, nintendoFont);
			
			/* Custom Printing Routiene
			 * -WARNING: 'canvasRect' is Mutilated in the Process
			 */
			char* text = getText();
			blitText(canvasDC, canvasRect, text);

			
		
			BLENDFUNCTION blend = {
				.BlendOp = AC_SRC_OVER,
				.BlendFlags = 0,
				.SourceConstantAlpha = 155,
				.AlphaFormat = AC_SRC_ALPHA
			};
	
			POINT srcPt = {0, 0};
			POINT dstPt = {g_pt.x, g_pt.y};
			
			SIZE canvasSize = {bmi.bmiHeader.biWidth, bmi.bmiHeader.biHeight};

			BOOL result = UpdateLayeredWindow(hWnd, screenDC, &dstPt, &canvasSize, canvasDC, &srcPt,
					 /*RGB(20, 125, 20)*/0, &blend, ULW_ALPHA);

			if (result == 0) 
				MessageBoxA(hWnd, "update layered window failed", NULL, MB_OK);
			
			DeleteObject(nintendoFont);
			free(text);
			DeleteObject(bmp);
			DeleteDC(canvasDC);
			ReleaseDC(NULL, screenDC);


			return 0;
		}

		case WM_INPUT:
		{
			MessageBoxA(hWnd, "layout window recieved WM_INPUT...", NULL, MB_OK);
		}
	
		case WM_SIZE:
		{

		}

		default:
			return DefWindowProcA(hWnd, msg, wParam, lParam);
		
	}	

	return 0;

}


HFONT initNintendoFont(HWND hWnd) {

	HFONT nintendoFont;

	nintendoFont = CreateFont(
			18, 0, 0, 0,
			FW_DONTCARE,
			FALSE, FALSE,
			FALSE, DEFAULT_CHARSET,
			OUT_TT_ONLY_PRECIS,
			CLIP_STROKE_PRECIS,
			CLEARTYPE_QUALITY,
			FF_DONTCARE,
			"nintendo_NTLG-DB_001"
	);
			
	if (nintendoFont == NULL) {
		MessageBoxA(hWnd, "Failed to Create 'nintendo_NTLG-DB_001' FONT\n", NULL, MB_OK);
		return nullptr;
	}

	return nintendoFont;	

}	


char* getText(void) {

	UINT size = strlen(g_TextBuffer) + 1;
	char* text = malloc(size);

	memmove(text, g_TextBuffer, size);

	return text;

}

void blitText(HDC canvas, RECT canvasRect, char* text) {
	
	SetTextColor(canvas, RGB(25, 23, 255));

	SetBkMode(canvas, TRANSPARENT);

	DrawText(canvas, text, -1, &canvasRect, DT_CALCRECT);
	DrawText(canvas, text, -1, &canvasRect, DT_NOCLIP);

}
