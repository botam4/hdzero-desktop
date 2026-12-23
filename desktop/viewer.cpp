// SPDX-License-Identifier: GPL-2.0-only
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include "viewer_rx.h"
#include <windows.h>
using namespace desktop;
static Receiver rx;
static Image shown;
static int ch=4;
static bool hd=true,full=false;
static RECT saved;
static void tune(){ shown={}; rx.start(ch,hd); }
static void paint(HWND window){
    PAINTSTRUCT ps;
    HDC dc=BeginPaint(window,&ps);
    RECT r; GetClientRect(window,&r);
    int w=r.right,h=r.bottom;
    std::string info; bool wide;
    {
        std::lock_guard lock(rx.guard);
        if(rx.fresh){std::swap(shown,rx.latest);rx.fresh=false;}
        info=rx.status;wide=rx.wide;
    }
    const int top=full?0:42, area=h-top*2;
    auto black=(HBRUSH)GetStockObject(BLACK_BRUSH);
    bool live=shown.w && Clock::now()-shown.at<std::chrono::milliseconds(600);
    if(live && area>0 && w>0){
        double ratio=wide?16./9:4./3;
        int dw=std::min(w,int(area*ratio)),dh=int(dw/ratio);
        int x=(w-dw)/2,y=top+(area-dh)/2;
        BITMAPINFO b{};auto& m=b.bmiHeader;
        m.biSize=sizeof(m);m.biWidth=shown.w;m.biHeight=-shown.h;m.biPlanes=1;m.biBitCount=32;m.biCompression=BI_RGB;
        StretchDIBits(dc,x,y,dw,dh,0,0,shown.w,shown.h,shown.pixels.data(),&b,DIB_RGB_COLORS,SRCCOPY);
        ExcludeClipRect(dc,x,y,x+dw,y+dh);
    }
    FillRect(dc,&r,black);
    SetBkMode(dc,TRANSPARENT);
    SelectObject(dc,GetStockObject(DEFAULT_GUI_FONT));
    auto line=[&](int y,std::string s,COLORREF color){
        RECT box{14,y,w-14,y+40};SetTextColor(dc,color);
        DrawTextA(dc,s.c_str(),-1,&box,DT_CENTER|DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS|DT_NOPREFIX);
    };
    if(!live)line(h/2-20,"NO LIVE VIDEO",RGB(255,185,85));
    if(!full||!live){
        line(0,std::string(hd?"HDZero":"Analog")+"   R"+std::to_string(ch+1)+"   "+std::to_string(band[ch])+
        " MHz      |      1-8  Channel      H  HDZero      A  Analog      R  Retry      S  Stop      F  Fullscreen",RGB(90,227,204));
        line(h-42,info,RGB(227,235,247));
    }
    EndPaint(window,&ps);
}
static LRESULT CALLBACK proc(HWND win,UINT msg,WPARAM key,LPARAM data){
    switch(msg){
    case WM_TIMER:InvalidateRect(win,nullptr,FALSE);return 0;
    case WM_PAINT:paint(win);return 0;
    case WM_KEYDOWN:
        if(data & (1L<<30))return 0;
        if(key>='1'&&key<='8'){ch=int(key-'1');tune();}
        if(key=='H'||key=='A'){hd=key=='H';tune();}
        if(key=='R')tune();
        if(key=='S'){rx.halt();shown={};}
        if(key=='F'||(full&&key==VK_ESCAPE)){
            if(!full)GetWindowRect(win,&saved);
            MONITORINFO mi{};mi.cbSize=sizeof(mi);
            GetMonitorInfoA(MonitorFromWindow(win,MONITOR_DEFAULTTONEAREST),&mi);
            full=!full;
            RECT rect=full?mi.rcMonitor:saved;
            SetWindowLongPtrA(win,GWL_STYLE,(full?WS_POPUP:WS_OVERLAPPEDWINDOW)|WS_VISIBLE);
            SetWindowPos(win,HWND_TOP,rect.left,rect.top,rect.right-rect.left,rect.bottom-rect.top,SWP_FRAMECHANGED);
        }
        return 0;
    case WM_DESTROY:KillTimer(win,1);rx.halt();PostQuitMessage(0);return 0;
    }
    return DefWindowProcA(win,msg,key,data);
}
int WINAPI WinMain(HINSTANCE inst,HINSTANCE,LPSTR,int show){
    std::freopen("receiver.log","w",stderr);
    SetProcessDPIAware();
    WNDCLASSA wc{};wc.hInstance=inst;wc.lpfnWndProc=proc;wc.lpszClassName="FPVDesktop";
    wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
    if(!RegisterClassA(&wc))return 1;
    HWND win=CreateWindowA(wc.lpszClassName,"fpvDROID Desktop  |  Experimental",WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,CW_USEDEFAULT,1100,730,nullptr,nullptr,inst,nullptr);
    if(!win)return 2;
    ShowWindow(win,show);SetTimer(win,1,16,nullptr);tune();
    MSG m;while(GetMessage(&m,nullptr,0,0)>0){TranslateMessage(&m);DispatchMessage(&m);}
    return 0;
}
