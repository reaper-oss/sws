/******************************************************************************
/ sws_util_generic.cpp
/
/ Copyright (c) 2010 ans later Tim Payne (SWS), Jeffos, Dominik Martin Drzic

/ Permission is hereby granted, free of charge, to any person obtaining a copy
/ of this software and associated documentation files (the "Software"), to deal
/ in the Software without restriction, including without limitation the rights to
/ use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies
/ of the Software, and to permit persons to whom the Software is furnished to
/ do so, subject to the following conditions:
/
/ The above copyright notice and this permission notice shall be included in all
/ copies or substantial portions of the Software.
/
/ THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
/ EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES
/ OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
/ NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT
/ HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY,
/ WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
/ FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR
/ OTHER DEALINGS IN THE SOFTWARE.
/
******************************************************************************/

#include "stdafx.h"

#ifndef SWS_NOGDK
#include <gdk/gdk.h>
#pragma weak gdk_cursor_new_from_pixbuf
#pragma weak gdk_display_get_default
#pragma weak gdk_pixbuf_new_from_data
#pragma weak g_object_unref
#endif

extern "C" void *SWELLAPI_GetFunc(const char *) __attribute__((weak));

void SWS_GetDateString(int time, char* buf, int bufsize)
{
  time_t a = time;
  struct tm *tm = a >= 0 && a < WDL_INT64_CONST(0x793406fff) ? localtime(&a) : NULL;
  if (!tm) lstrcpyn_safe(buf,"?",bufsize);
  else strftime(buf,bufsize,"%x",tm);
}

void SWS_GetTimeString(int time, char* buf, int bufsize)
{
  time_t a = time;
  struct tm *tm = a >= 0 && a < WDL_INT64_CONST(0x793406fff) ? localtime(&a) : NULL;
  if (!tm) lstrcpyn_safe(buf,"?",bufsize);
  else strftime(buf,bufsize,"%X",tm);
}

HCURSOR SWS_Cursor::makeFromData()
{
  if (inst)
    return inst;

  if (SWELLAPI_GetFunc && SWELLAPI_GetFunc("DestroyCursor")) {
    LICE_pixel pixels[32*32];
    for (size_t i = 0; i < 32*32; ++i) {
      const unsigned int gray = (data[i] >> 4) * 17, alpha = (data[i] & 15) * 17;
      pixels[i] = LICE_RGBA(gray, gray, gray, alpha);
    }

    ICONINFO info {};
    info.xHotspot = hotspot_x;
    info.yHotspot = hotspot_y;
    info.hbmColor = CreateBitmap(32, 32, 1, 32, reinterpret_cast<unsigned char*>(pixels));
    if (!info.hbmColor) return nullptr;
    inst = reinterpret_cast<HCURSOR>(CreateIconIndirect(&info));
    DeleteObject(info.hbmColor);
    return inst;
  }

#ifdef SWS_NOGDK
  return nullptr;
#else
  if (!gdk_display_get_default || !gdk_cursor_new_from_pixbuf ||
      !gdk_pixbuf_new_from_data || !g_object_unref)
    return nullptr;
  using GetOSWindow = void *(*)(HWND, const char *);
  const auto getOSWindow = SWELLAPI_GetFunc ?
    reinterpret_cast<GetOSWindow>(SWELLAPI_GetFunc("SWELL_GetOSWindow")) : nullptr;
  GdkDisplay *display = gdk_display_get_default();
  if (!display || (getOSWindow && !getOSWindow(g_hwndParent, "GdkWindow")))
    return nullptr;

  unsigned char rgba[32*32*4];
  for (size_t i = 0; i < 32*32; ++i) {
    rgba[4*i+0] = rgba[4*i+1] = rgba[4*i+2] = (data[i]&0xF0) | (data[i]>>4);
    rgba[4*i+3] = (data[i]<<4) | (data[i]&0xF);
  }

  GdkPixbuf *pb = gdk_pixbuf_new_from_data(rgba, GDK_COLORSPACE_RGB, true, 8, 32, 32, 32*4, nullptr, nullptr);
  if (!pb) return nullptr;

  GdkCursor *cur = gdk_cursor_new_from_pixbuf(display, pb, hotspot_x, hotspot_y);
  g_object_unref(pb);

  return inst = reinterpret_cast<HCURSOR>(cur);
#endif
}

void mouse_event(DWORD dwFlags, DWORD dx, DWORD dy, DWORD dwData, ULONG_PTR dwExtraInfo)
{
}

// not implemented, would be used by WaitAction in Macros.cpp
// void waitUntil(bool(*)(void *), void *)
// {
// }
