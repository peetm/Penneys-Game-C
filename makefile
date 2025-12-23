# MAKEFILE - Modern makefile for Visual Studio 2022
#
# To build: NMAKE /F makefile
# or just:  NMAKE
#

CC = cl
RC = rc
LINK = link

# Modern compiler flags
CFLAGS = /c /W3 /O2 /D_CRT_SECURE_NO_WARNINGS /DWIN32 /D_WINDOWS
LFLAGS = /SUBSYSTEM:WINDOWS /ENTRY:WinMainCRTStartup

penneys.exe : penneys_modern.obj penneys.res
	$(LINK) $(LFLAGS) penneys_modern.obj penneys.res user32.lib gdi32.lib comdlg32.lib /OUT:penneys.exe

penneys_modern.obj : penneys_modern.c penneys.h
	$(CC) $(CFLAGS) penneys_modern.c

penneys.res : penneys.rc penneys.h
	$(RC) penneys.rc

clean:
	del *.obj *.res *.exe
