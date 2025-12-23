/*--------------------------------------------------------------------------
   PENNEYS.C -- Penney's Game Analyzer for Windows
                (c) 1988 Style, Modern Build
                
   This program demonstrates the non-transitive properties of coin-flip
   patterns through interactive simulation and analysis.
  --------------------------------------------------------------------------*/

#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <time.h>
#include "penneys.h"

/*--------------------------------------------------------------------------
   Configuration Constants
  --------------------------------------------------------------------------*/

#define DEFAULT_WAITING_TIME_SIMULATIONS  10000
#define DEFAULT_MATCHUP_GAMES             10000
#define DEFAULT_MATRIX_GAMES              10000
#define DEFAULT_STRATEGY_GAMES            5000
#define DEFAULT_INTERACTIVE_GAMES         1000

#define INI_FILE_NAME                     "Penneys.ini"

/*--------------------------------------------------------------------------
   Color definitions for output formatting
  --------------------------------------------------------------------------*/

#define COLOR_HEADER       RGB(44, 62, 80)      /* Dark blue-gray */
#define COLOR_SUCCESS      RGB(39, 174, 96)     /* Green - advantage */
#define COLOR_DANGER       RGB(231, 76, 60)     /* Red - disadvantage */
#define COLOR_WARNING      RGB(243, 156, 18)    /* Orange - even match */
#define COLOR_ACCENT       RGB(52, 152, 219)    /* Blue - highlights */
#define COLOR_LIGHTGRAY    RGB(236, 240, 241)   /* Light gray */
#define COLOR_TEXT         RGB(0, 0, 0)         /* Black */

/*--------------------------------------------------------------------------
   Pattern definitions
  --------------------------------------------------------------------------*/

static char *szPatterns[8] = 
{
    "HHH", "HHT", "HTH", "HTT", "THH", "THT", "TTH", "TTT"
} ;

/*--------------------------------------------------------------------------
   Matrix data structure for color-coded display
  --------------------------------------------------------------------------*/

typedef struct
{
    float winRate ;
    COLORREF bgColor ;
    COLORREF fgColor ;
} MATRIXCELL ;

static MATRIXCELL matrixData[8][8] ;

/*--------------------------------------------------------------------------
   Global variables
  --------------------------------------------------------------------------*/

static char  szAppName[]  = "Penneys" ;
static char  szIniFile[MAX_PATH] ;
static HWND  hwndResults ;
static HFONT hFont ;
static HFONT hUserFont = NULL ;
static LOGFONT lfUserFont ;
static BOOL  bSimulating  = FALSE ;
static BOOL  bUserFontSet = FALSE ;

/*--------------------------------------------------------------------------
   Function prototypes
  --------------------------------------------------------------------------*/

LRESULT CALLBACK WndProc       (HWND, UINT, WPARAM, LPARAM) ;
LRESULT CALLBACK MatrixWndProc (HWND, UINT, WPARAM, LPARAM) ;
INT_PTR CALLBACK AboutDlgProc  (HWND, UINT, WPARAM, LPARAM) ;
INT_PTR CALLBACK WaitingDlgProc(HWND, UINT, WPARAM, LPARAM) ;
INT_PTR CALLBACK MatchupDlgProc(HWND, UINT, WPARAM, LPARAM) ;
INT_PTR CALLBACK MatrixDlgProc (HWND, UINT, WPARAM, LPARAM) ;
INT_PTR CALLBACK StrategyDlgProc(HWND, UINT, WPARAM, LPARAM) ;
INT_PTR CALLBACK PlayDlgProc   (HWND, UINT, WPARAM, LPARAM) ;

void  SimulateHeadToHead   (char *, char *, int, int *, int *) ;
int   SimulateSinglePattern(char *) ;
float CalculateAverageTime (char *, int) ;
void  GetOptimalCounter    (char *, char *, char *) ;

void  LoadSettings         (HWND) ;
void  SaveSettings         (HWND) ;
void  LoadFontFromIni      (void) ;
void  SaveFontToIni        (void) ;
void  SelectUserFont       (HWND) ;

/*--------------------------------------------------------------------------
   WinMain -- Program entry point
  --------------------------------------------------------------------------*/

int WINAPI WinMain (HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpszCmdLine, int nCmdShow)
{
    HWND     hwnd ;
    MSG      msg ;
    WNDCLASS wndclass ;
    char     szPath[MAX_PATH] ;

    /* Get INI file path in same directory as executable */
    GetModuleFileName (NULL, szPath, MAX_PATH) ;
    strcpy (strrchr (szPath, '\\') + 1, INI_FILE_NAME) ;
    strcpy (szIniFile, szPath) ;

    /* Load font settings */
    LoadFontFromIni () ;

    if (!hPrevInstance)
    {
        wndclass.style         = CS_HREDRAW | CS_VREDRAW ;
        wndclass.lpfnWndProc   = WndProc ;
        wndclass.cbClsExtra    = 0 ;
        wndclass.cbWndExtra    = 0 ;
        wndclass.hInstance     = hInstance ;
        wndclass.hIcon         = LoadIcon (NULL, IDI_APPLICATION) ;
        wndclass.hCursor       = LoadCursor (NULL, IDC_ARROW) ;
        wndclass.hbrBackground = (HBRUSH) GetStockObject (WHITE_BRUSH) ;
        wndclass.lpszMenuName  = szAppName ;
        wndclass.lpszClassName = szAppName ;

        RegisterClass (&wndclass) ;

        /* Register custom matrix window class */
        wndclass.style         = CS_HREDRAW | CS_VREDRAW ;
        wndclass.lpfnWndProc   = MatrixWndProc ;
        wndclass.cbClsExtra    = 0 ;
        wndclass.cbWndExtra    = 0 ;
        wndclass.hInstance     = hInstance ;
        wndclass.hIcon         = NULL ;
        wndclass.hCursor       = LoadCursor (NULL, IDC_ARROW) ;
        wndclass.hbrBackground = (HBRUSH) GetStockObject (WHITE_BRUSH) ;
        wndclass.lpszMenuName  = NULL ;
        wndclass.lpszClassName = "MatrixDisplay" ;

        RegisterClass (&wndclass) ;
    }

    hwnd = CreateWindow (szAppName,
                        "Penney's Game Analyzer",
                        WS_OVERLAPPEDWINDOW,
                        CW_USEDEFAULT,
                        CW_USEDEFAULT,
                        CW_USEDEFAULT,
                        CW_USEDEFAULT,
                        NULL,
                        NULL,
                        hInstance,
                        NULL) ;

    /* Load window position/size after creation */
    LoadSettings (hwnd) ;

    ShowWindow (hwnd, nCmdShow) ;
    UpdateWindow (hwnd) ;

    srand ((unsigned) time (NULL)) ;

    while (GetMessage (&msg, NULL, 0, 0))
    {
        TranslateMessage (&msg) ;
        DispatchMessage (&msg) ;
    }
    return (int) msg.wParam ;
}

/*--------------------------------------------------------------------------
   WndProc -- Main window procedure
  --------------------------------------------------------------------------*/

LRESULT CALLBACK WndProc (HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    static HINSTANCE hInstance ;
    HDC              hdc ;
    PAINTSTRUCT      ps ;
    RECT             rect ;
    int              y ;

    switch (message)
    {
        case WM_CREATE:
            hInstance = ((LPCREATESTRUCT) lParam) -> hInstance ;

            hFont = CreateFont (14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                               ANSI_CHARSET, OUT_DEFAULT_PRECIS,
                               CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                               FIXED_PITCH | FF_MODERN, "Courier New") ;
            return 0 ;

        case WM_COMMAND:
            switch (LOWORD(wParam))
            {
                case IDM_WAITING_TIMES:
                    DialogBox (hInstance, "WaitingBox", hwnd, WaitingDlgProc) ;
                    return 0 ;

                case IDM_BEST_COUNTERS:
                    DialogBox (hInstance, "MatchupBox", hwnd, MatchupDlgProc) ;
                    return 0 ;

                case IDM_DOMINANCE_MATRIX:
                    DialogBox (hInstance, "MatrixBox", hwnd, MatrixDlgProc) ;
                    return 0 ;

                case IDM_OPTIMAL_STRATEGY:
                    DialogBox (hInstance, "StrategyBox", hwnd, StrategyDlgProc) ;
                    return 0 ;

                case IDM_PLAY_GAME:
                    DialogBox (hInstance, "PlayBox", hwnd, PlayDlgProc) ;
                    return 0 ;

                case IDM_ABOUT:
                    DialogBox (hInstance, "AboutBox", hwnd, AboutDlgProc) ;
                    return 0 ;

                case IDM_CHOOSE_FONT:
                    SelectUserFont (hwnd) ;
                    InvalidateRect (hwnd, NULL, TRUE) ;
                    return 0 ;
            }
            break ;

        case WM_PAINT:
            hdc = BeginPaint (hwnd, &ps) ;

            GetClientRect (hwnd, &rect) ;
            
            SetBkMode (hdc, TRANSPARENT) ;
            if (bUserFontSet && hUserFont)
                SelectObject (hdc, hUserFont) ;
            else
                SelectObject (hdc, GetStockObject (SYSTEM_FIXED_FONT)) ;

            y = rect.top + 20 ;

            TextOut (hdc, 20, y, "PENNEY'S GAME ANALYZER", 22) ;
            y += 30 ;
            TextOut (hdc, 20, y, 
                    "Exploring Non-Transitive Coin Flip Patterns", 44) ;
            y += 40 ;
            TextOut (hdc, 20, y,
                    "Select an option from the menu to begin:", 41) ;
            y += 25 ;
            TextOut (hdc, 20, y,
                    "  - Waiting Times: Average flips for patterns", 47) ;
            y += 20 ;
            TextOut (hdc, 20, y,
                    "  - Best Counters: Find optimal opponents", 43) ;
            y += 20 ;
            TextOut (hdc, 20, y,
                    "  - Dominance Matrix: Complete matchup grid", 45) ;
            y += 20 ;
            TextOut (hdc, 20, y,
                    "  - Optimal Strategy: Winning approach", 39) ;
            y += 20 ;
            TextOut (hdc, 20, y,
                    "  - Play Game: Interactive simulation", 38) ;

            EndPaint (hwnd, &ps) ;
            return 0 ;

        case WM_DESTROY:
            SaveSettings (hwnd) ;
            if (hFont)
                DeleteObject (hFont) ;
            if (hUserFont)
                DeleteObject (hUserFont) ;
            PostQuitMessage (0) ;
            return 0 ;
    }
    return DefWindowProc (hwnd, message, wParam, lParam) ;
}

/*--------------------------------------------------------------------------
   AboutDlgProc -- About dialog box procedure
  --------------------------------------------------------------------------*/

INT_PTR CALLBACK AboutDlgProc (HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
        case WM_INITDIALOG:
            return TRUE ;

        case WM_COMMAND:
            switch (LOWORD(wParam))
            {
                case IDOK:
                case IDCANCEL:
                    EndDialog (hDlg, 0) ;
                    return TRUE ;
            }
            break ;
    }
    return FALSE ;
}

/*--------------------------------------------------------------------------
   WaitingDlgProc -- Waiting Times dialog procedure
  --------------------------------------------------------------------------*/

INT_PTR CALLBACK WaitingDlgProc (HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    static HWND  hwndEdit ;
    char         szBuffer[256] ;
    char         szResults[4096] ;
    int          nSims, i ;
    float        avgTime ;
    float        minTime = 10000.0f, maxTime = 0.0f ;

    switch (message)
    {
        case WM_INITDIALOG:
            SetDlgItemInt (hDlg, IDD_WAITING_SIMS, DEFAULT_WAITING_TIME_SIMULATIONS, FALSE) ;
            hwndEdit = GetDlgItem (hDlg, IDC_RESULTS) ;
            SendMessage (hwndEdit, WM_SETFONT, (WPARAM) (bUserFontSet ? hUserFont : hFont), 0L) ;
            return TRUE ;

        case WM_COMMAND:
            switch (LOWORD(wParam))
            {
                case IDD_RUN_WAITING:
                    if (bSimulating)
                        return TRUE ;

                    nSims = GetDlgItemInt (hDlg, IDD_WAITING_SIMS, NULL, FALSE) ;
                    
                    if (nSims < 100 || nSims > 100000)
                    {
                        MessageBox (hDlg, "Please enter 100-100000 simulations", szAppName, MB_OK | MB_ICONEXCLAMATION) ;
                        return TRUE ;
                    }

                    bSimulating = TRUE ;
                    SetCursor (LoadCursor (NULL, IDC_WAIT)) ;

                    strcpy (szResults, "Pattern    Avg Flips    Explanation\r\n") ;
                    strcat (szResults, "========================================\r\n") ;

                    /* First pass - find min and max for color coding */
                    for (i = 0 ; i < 8 ; i++)
                    {
                        avgTime = CalculateAverageTime (szPatterns[i], nSims) ;
                        if (avgTime < minTime) minTime = avgTime ;
                        if (avgTime > maxTime) maxTime = avgTime ;
                    }

                    /* Second pass - display with annotations */
                    for (i = 0 ; i < 8 ; i++)
                    {
                        avgTime = CalculateAverageTime (szPatterns[i], nSims) ;
                        
                        /* Add indicator for fastest/slowest */
                        if (avgTime == minTime)
                            sprintf (szBuffer, "%-10s %8.2f *** FASTEST ***  ", szPatterns[i], avgTime) ;
                        else if (avgTime == maxTime)
                            sprintf (szBuffer, "%-10s %8.2f *** SLOWEST ***  ", szPatterns[i], avgTime) ;
                        else
                            sprintf (szBuffer, "%-10s %8.2f     ", szPatterns[i], avgTime) ;
                        strcat (szResults, szBuffer) ;

                        if (strcmp (szPatterns[i], "HTT") == 0 || strcmp (szPatterns[i], "THH") == 0)
                            strcat (szResults, "Quick to find\r\n") ;
                        else if (strcmp (szPatterns[i], "HTH") == 0 || strcmp (szPatterns[i], "THT") == 0)
                            strcat (szResults, "Alternating ends\r\n") ;
                        else if (strcmp (szPatterns[i], "HHH") == 0 || strcmp (szPatterns[i], "TTT") == 0)
                            strcat (szResults, "All same - rare\r\n") ;
                        else
                            strcat (szResults, "Two same\r\n") ;
                    }

                    strcat (szResults, "\r\n") ;
                    strcat (szResults, "========================================\r\n") ;
                    strcat (szResults, "KEY INSIGHT:\r\n") ;
                    strcat (szResults, "HTT appears faster (~8) than HTH (~10)!\r\n") ;
                    strcat (szResults, "HTH: ~10 flips (can reset on failure)\r\n") ;
                    strcat (szResults, "HTT: ~8 flips (more forgiving pattern)\r\n") ;

                    SetWindowText (hwndEdit, szResults) ;
                    
                    SetCursor (LoadCursor (NULL, IDC_ARROW)) ;
                    bSimulating = FALSE ;
                    return TRUE ;

                case IDCANCEL:
                    EndDialog (hDlg, 0) ;
                    return TRUE ;
            }
            break ;
    }
    return FALSE ;
}

/*--------------------------------------------------------------------------
   MatchupDlgProc -- Best Counters dialog procedure
  --------------------------------------------------------------------------*/

INT_PTR CALLBACK MatchupDlgProc (HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    static HWND  hwndEdit ;
    char         szBuffer[256] ;
    char         szResults[4096] ;
    int          nGames, i, j ;
    int          wins1, wins2, bestWins ;
    int          bestCounter ;
    float        winRate ;

    switch (message)
    {
        case WM_INITDIALOG:
            SetDlgItemInt (hDlg, IDD_MATCHUP_GAMES, DEFAULT_MATCHUP_GAMES, FALSE) ;
            hwndEdit = GetDlgItem (hDlg, IDC_RESULTS) ;
            SendMessage (hwndEdit, WM_SETFONT, (WPARAM) (bUserFontSet ? hUserFont : hFont), 0L) ;
            return TRUE ;

        case WM_COMMAND:
            switch (LOWORD(wParam))
            {
                case IDD_RUN_MATCHUP:
                    if (bSimulating)
                        return TRUE ;

                    nGames = GetDlgItemInt (hDlg, IDD_MATCHUP_GAMES, NULL, FALSE) ;
                    
                    if (nGames < 100 || nGames > 100000)
                    {
                        MessageBox (hDlg, "Please enter 100-100000 games", szAppName, MB_OK | MB_ICONEXCLAMATION) ;
                        return TRUE ;
                    }

                    bSimulating = TRUE ;
                    SetCursor (LoadCursor (NULL, IDC_WAIT)) ;

                    strcpy (szResults, "Pattern    Best Counter    Win Rate    Strength\r\n") ;
                    strcat (szResults, "====================================================\r\n") ;

                    for (i = 0 ; i < 8 ; i++)
                    {
                        bestWins    = 0 ;
                        bestCounter = 0 ;

                        for (j = 0 ; j < 8 ; j++)
                        {
                            if (i == j)
                                continue ;

                            SimulateHeadToHead (szPatterns[i], szPatterns[j], nGames, &wins1, &wins2) ;

                            if (wins2 > bestWins)
                            {
                                bestWins    = wins2 ;
                                bestCounter = j ;
                            }
                        }

                        winRate = (float) bestWins / (float) nGames * 100.0f ;

                        /* Add visual indicator based on strength */
                        if (winRate > 70.0f)
                            sprintf (szBuffer, "%-10s %-15s %6.1f%%    [***]\r\n", szPatterns[i], szPatterns[bestCounter], winRate) ;
                        else if (winRate > 65.0f)
                            sprintf (szBuffer, "%-10s %-15s %6.1f%%    [** ]\r\n", szPatterns[i], szPatterns[bestCounter], winRate) ;
                        else
                            sprintf (szBuffer, "%-10s %-15s %6.1f%%    [*  ]\r\n", szPatterns[i], szPatterns[bestCounter], winRate) ;
                        
                        strcat (szResults, szBuffer) ;
                    }

                    strcat (szResults, "\r\n") ;
                    strcat (szResults, "====================================================\r\n") ;
                    strcat (szResults, "KEY INSIGHT:\r\n") ;
                    strcat (szResults, "Every pattern has a ~67% counter!\r\n") ;
                    strcat (szResults, "No single pattern dominates.\r\n") ;
                    strcat (szResults, "\r\nStrength: [***]=Very Strong  [**]=Strong  [*]=Good\r\n") ;

                    SetWindowText (hwndEdit, szResults) ;
                    
                    SetCursor (LoadCursor (NULL, IDC_ARROW)) ;
                    bSimulating = FALSE ;
                    return TRUE ;

                case IDCANCEL:
                    EndDialog (hDlg, 0) ;
                    return TRUE ;
            }
            break ;
    }
    return FALSE ;
}

/*--------------------------------------------------------------------------
   MatrixWndProc -- Custom window procedure for matrix display
  --------------------------------------------------------------------------*/

LRESULT CALLBACK MatrixWndProc (HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    static BOOL bDataReady = FALSE ;
    HDC         hdc ;
    PAINTSTRUCT ps ;
    RECT        rect ;
    HPEN        hPen, hOldPen ;
    HFONT       hHeaderFont, hCellFont, hOldFont ;
    char        szBuffer[32] ;
    int         cellWidth, cellHeight ;
    int         startX, startY ;
    int         i, j ;

    switch (message)
    {
        case WM_CREATE:
            bDataReady = FALSE ;
            return 0 ;

        case WM_USER + 1:  /* Custom message to trigger data ready */
            bDataReady = TRUE ;
            InvalidateRect (hwnd, NULL, TRUE) ;
            return 0 ;

        case WM_PAINT:
            hdc = BeginPaint (hwnd, &ps) ;
            GetClientRect (hwnd, &rect) ;

            /* Fill background */
            FillRect (hdc, &rect, (HBRUSH) GetStockObject (WHITE_BRUSH)) ;

            if (!bDataReady)
            {
                /* Show instructions */
                SetBkMode (hdc, TRANSPARENT) ;
                SelectObject (hdc, GetStockObject (DEFAULT_GUI_FONT)) ;
                DrawText (hdc, "Click 'Run Analysis' to generate the matrix", -1, &rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE) ;
                EndPaint (hwnd, &ps) ;
                return 0 ;
            }

            /* Calculate cell dimensions */
            cellWidth  = (rect.right - rect.left - 100) / 9 ;
            cellHeight = (rect.bottom - rect.top - 50) / 9 ;
            startX     = 50 ;
            startY     = 30 ;

            /* Create fonts */
            hHeaderFont = CreateFont (16, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Arial") ;
            hCellFont   = CreateFont (14, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, FIXED_PITCH | FF_MODERN, "Courier New") ;

            hPen = CreatePen (PS_SOLID, 1, RGB(128, 128, 128)) ;
            hOldPen = (HPEN) SelectObject (hdc, hPen) ;
            
            /* Select DC_BRUSH for colored fills */
            SelectObject (hdc, GetStockObject (DC_BRUSH)) ;

            /* Draw column headers */
            hOldFont = (HFONT) SelectObject (hdc, hHeaderFont) ;

            for (i = 0 ; i < 8 ; i++)
            {
                RECT headerRect ;
                headerRect.left   = startX + (i + 1) * cellWidth ;
                headerRect.top    = startY ;
                headerRect.right  = headerRect.left + cellWidth ;
                headerRect.bottom = startY + cellHeight ;

                /* Set brush color and fill */
                SetDCBrushColor (hdc, COLOR_HEADER) ;
                Rectangle (hdc, headerRect.left, headerRect.top, headerRect.right, headerRect.bottom) ;

                /* Draw text */
                SetTextColor (hdc, RGB(255, 255, 255)) ;
                SetBkColor (hdc, COLOR_HEADER) ;
                SetBkMode (hdc, OPAQUE) ;
                DrawText (hdc, szPatterns[i], -1, &headerRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE) ;
            }

            /* Draw row headers and cells */
            for (i = 0 ; i < 8 ; i++)
            {
                RECT headerRect ;
                headerRect.left   = startX ;
                headerRect.top    = startY + (i + 1) * cellHeight ;
                headerRect.right  = startX + cellWidth ;
                headerRect.bottom = headerRect.top + cellHeight ;

                /* Set brush color and fill */
                SetDCBrushColor (hdc, COLOR_HEADER) ;
                Rectangle (hdc, headerRect.left, headerRect.top, headerRect.right, headerRect.bottom) ;

                /* Draw text */
                SetTextColor (hdc, RGB(255, 255, 255)) ;
                SetBkColor (hdc, COLOR_HEADER) ;
                DrawText (hdc, szPatterns[i], -1, &headerRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE) ;

                /* Draw data cells for this row */
                SelectObject (hdc, hCellFont) ;
                
                for (j = 0 ; j < 8 ; j++)
                {
                    RECT cellRect ;
                    cellRect.left   = startX + (j + 1) * cellWidth ;
                    cellRect.top    = startY + (i + 1) * cellHeight ;
                    cellRect.right  = cellRect.left + cellWidth ;
                    cellRect.bottom = cellRect.top + cellHeight ;

                    /* Set brush color and draw filled rectangle */
                    SetDCBrushColor (hdc, matrixData[i][j].bgColor) ;
                    Rectangle (hdc, cellRect.left, cellRect.top, cellRect.right, cellRect.bottom) ;

                    /* Draw win percentage */
                    SetTextColor (hdc, matrixData[i][j].fgColor) ;
                    SetBkColor (hdc, matrixData[i][j].bgColor) ;
                    sprintf (szBuffer, "%.1f%%", matrixData[i][j].winRate) ;
                    DrawText (hdc, szBuffer, -1, &cellRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE) ;
                }

                SelectObject (hdc, hHeaderFont) ;
            }

            /* Add legend */
            SelectObject (hdc, hOldFont) ;
            DeleteObject (hHeaderFont) ;
            DeleteObject (hCellFont) ;

            /* Draw color legend */
            {
                int legendY = rect.bottom - 25 ;
                int legendX = startX ;
                RECT legendRect ;

                hOldFont = (HFONT) SelectObject (hdc, GetStockObject (DEFAULT_GUI_FONT)) ;
                SetTextColor (hdc, COLOR_TEXT) ;
                SetBkMode (hdc, TRANSPARENT) ;

                /* Green legend */
                legendRect.left   = legendX ;
                legendRect.top    = legendY ;
                legendRect.right  = legendX + 20 ;
                legendRect.bottom = legendY + 15 ;
                SetDCBrushColor (hdc, COLOR_SUCCESS) ;
                Rectangle (hdc, legendRect.left, legendRect.top, legendRect.right, legendRect.bottom) ;
                TextOut (hdc, legendX + 25, legendY, ">60% (Strong)", 13) ;

                /* Orange legend */
                legendX += 150 ;
                legendRect.left   = legendX ;
                legendRect.right  = legendX + 20 ;
                SetDCBrushColor (hdc, COLOR_WARNING) ;
                Rectangle (hdc, legendRect.left, legendRect.top, legendRect.right, legendRect.bottom) ;
                TextOut (hdc, legendX + 25, legendY, "40-60% (Even)", 13) ;

                /* Red legend */
                legendX += 150 ;
                legendRect.left   = legendX ;
                legendRect.right  = legendX + 20 ;
                SetDCBrushColor (hdc, COLOR_DANGER) ;
                Rectangle (hdc, legendRect.left, legendRect.top, legendRect.right, legendRect.bottom) ;
                TextOut (hdc, legendX + 25, legendY, "<40% (Weak)", 11) ;

                SelectObject (hdc, hOldFont) ;
            }

            SelectObject (hdc, hOldPen) ;
            DeleteObject (hPen) ;

            EndPaint (hwnd, &ps) ;
            return 0 ;
    }
    return DefWindowProc (hwnd, message, wParam, lParam) ;
}

/*--------------------------------------------------------------------------
   MatrixDlgProc -- Dominance Matrix dialog procedure with GDI colors
  --------------------------------------------------------------------------*/

INT_PTR CALLBACK MatrixDlgProc (HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    static HWND hwndDisplay ;
    int         nGames, i, j ;
    int         wins1, wins2 ;
    float       winRate ;
    HINSTANCE   hInstance ;
    RECT        rect ;

    switch (message)
    {
        case WM_INITDIALOG:
            SetDlgItemInt (hDlg, IDD_MATRIX_GAMES, DEFAULT_MATRIX_GAMES, FALSE) ;
            
            /* Get instance handle */
            hInstance = (HINSTANCE) GetWindowLongPtr (hDlg, GWLP_HINSTANCE) ;
            
            /* Create custom matrix display window */
            hwndDisplay = CreateWindow ("MatrixDisplay", "",
                                       WS_CHILD | WS_VISIBLE | WS_BORDER,
                                       10, 42, 480, 330,
                                       hDlg, (HMENU) IDC_MATRIX_DISPLAY,
                                       hInstance, NULL) ;
            
            if (!hwndDisplay)
            {
                MessageBox (hDlg, "Failed to create matrix display!",
                           "Error", MB_OK | MB_ICONERROR) ;
            }
            
            /* Trigger initial sizing */
            GetClientRect (hDlg, &rect) ;
            SendMessage (hDlg, WM_SIZE, 0, MAKELPARAM(rect.right, rect.bottom)) ;
            
            return TRUE ;

        case WM_SIZE:
            /* Resize matrix display to fill available space */
            hwndDisplay = GetDlgItem (hDlg, IDC_MATRIX_DISPLAY) ;
            if (hwndDisplay)
            {
                HWND hwndClose ;
                RECT closeRect ;
                
                GetClientRect (hDlg, &rect) ;
                
                /* Get the Close button position to know where bottom is */
                hwndClose = GetDlgItem (hDlg, IDCANCEL) ;
                if (hwndClose)
                    GetWindowRect (hwndClose, &closeRect) ;
                
                /* Position matrix display */
                MoveWindow (hwndDisplay,
                           10,                          /* left margin */
                           42,                          /* top (below label) */
                           rect.right - 20,             /* width (both margins) */
                           rect.bottom - 42 - 30,       /* height (top offset + bottom margin) */
                           TRUE) ;                      /* repaint */
            }
            return TRUE ;

        case WM_COMMAND:
            switch (LOWORD(wParam))
            {
                case IDD_RUN_MATRIX:
                    if (bSimulating)
                        return TRUE ;

                    nGames = GetDlgItemInt (hDlg, IDD_MATRIX_GAMES, NULL, FALSE) ;
                    
                    if (nGames < 100 || nGames > 50000)
                    {
                        MessageBox (hDlg, "Please enter 100-50000 games",
                                   szAppName, MB_OK | MB_ICONEXCLAMATION) ;
                        return TRUE ;
                    }

                    bSimulating = TRUE ;
                    SetCursor (LoadCursor (NULL, IDC_WAIT)) ;

                    /* Calculate all matchups and assign colors */
                    for (i = 0 ; i < 8 ; i++)
                    {
                        for (j = 0 ; j < 8 ; j++)
                        {
                            if (i == j)
                            {
                                matrixData[i][j].winRate = 50.0f ;
                                matrixData[i][j].bgColor = COLOR_WARNING ;
                                matrixData[i][j].fgColor = RGB(0, 0, 0) ;
                            }
                            else
                            {
                                SimulateHeadToHead (szPatterns[i], szPatterns[j],nGames, &wins1, &wins2) ;

                                winRate = (float) wins1 / (float) (wins1 + wins2) * 100.0f ;
                                
                                matrixData[i][j].winRate = winRate ;
                                
                                /* Color code based on win rate */
                                if (winRate > 60.0f)
                                {
                                    /* Strong advantage - green */
                                    matrixData[i][j].bgColor = COLOR_SUCCESS ;
                                    matrixData[i][j].fgColor = RGB(255, 255, 255) ;
                                }
                                else if (winRate < 40.0f)
                                {
                                    /* Disadvantage - red */
                                    matrixData[i][j].bgColor = COLOR_DANGER ;
                                    matrixData[i][j].fgColor = RGB(255, 255, 255) ;
                                }
                                else
                                {
                                    /* Even match - orange/yellow */
                                    matrixData[i][j].bgColor = COLOR_WARNING ;
                                    matrixData[i][j].fgColor = RGB(0, 0, 0) ;
                                }
                            }
                        }
                    }

                    /* Notify custom window that data is ready */
                    SendMessage (hwndDisplay, WM_USER + 1, 0, 0) ;
                    
                    SetCursor (LoadCursor (NULL, IDC_ARROW)) ;
                    bSimulating = FALSE ;
                    return TRUE ;

                case IDCANCEL:
                    EndDialog (hDlg, 0) ;
                    return TRUE ;
            }
            break ;
    }
    return FALSE ;
}

/*--------------------------------------------------------------------------
   StrategyDlgProc -- Optimal Strategy dialog procedure
  --------------------------------------------------------------------------*/

INT_PTR CALLBACK StrategyDlgProc (HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    static HWND  hwndEdit ;
    char         szBuffer[256] ;
    char         szResults[4096] ;
    char         szCounter[4] ;
    char         szStrategy[80] ;
    int          nGames, i ;
    int          wins1, wins2 ;
    float        winRate ;

    switch (message)
    {
        case WM_INITDIALOG:
            SetDlgItemInt (hDlg, IDD_STRATEGY_GAMES, DEFAULT_STRATEGY_GAMES, FALSE) ;
            hwndEdit = GetDlgItem (hDlg, IDC_RESULTS) ;
            SendMessage (hwndEdit, WM_SETFONT, (WPARAM) (bUserFontSet ? hUserFont : hFont), 0L) ;
            return TRUE ;

        case WM_COMMAND:
            switch (LOWORD(wParam))
            {
                case IDD_RUN_STRATEGY:
                    if (bSimulating)
                        return TRUE ;

                    nGames = GetDlgItemInt (hDlg, IDD_STRATEGY_GAMES, NULL, FALSE) ;
                    
                    if (nGames < 100 || nGames > 100000)
                    {
                        MessageBox (hDlg, "Please enter 100-100000 games", szAppName, MB_OK | MB_ICONEXCLAMATION) ;
                        return TRUE ;
                    }

                    bSimulating = TRUE ;
                    SetCursor (LoadCursor (NULL, IDC_WAIT)) ;

                    strcpy (szResults,
                           "WINNING STRATEGY:\r\n") ;
                    strcat (szResults,
                           "Always let opponent choose first!\r\n\r\n") ;
                    strcat (szResults,
                           "Opponent   Counter    Win Rate\r\n") ;
                    strcat (szResults,
                           "==================================\r\n") ;

                    for (i = 0 ; i < 8 ; i++)
                    {
                        GetOptimalCounter (szPatterns[i], szCounter, szStrategy) ;
                        
                        SimulateHeadToHead (szPatterns[i], szCounter,
                                           nGames, &wins1, &wins2) ;
                        
                        winRate = (float) wins2 / (float) (wins1 + wins2) * 100.0f ;

                        sprintf (szBuffer, "%-10s %-10s %6.1f%%\r\n", szPatterns[i], szCounter, winRate) ;
                        strcat (szResults, szBuffer) ;
                    }

                    strcat (szResults, "\r\n") ;
                    strcat (szResults, "You win ~67% of all games!\r\n") ;

                    SetWindowText (hwndEdit, szResults) ;
                    
                    SetCursor (LoadCursor (NULL, IDC_ARROW)) ;
                    bSimulating = FALSE ;
                    return TRUE ;

                case IDCANCEL:
                    EndDialog (hDlg, 0) ;
                    return TRUE ;
            }
            break ;
    }
    return FALSE ;
}

/*--------------------------------------------------------------------------
   PlayDlgProc -- Interactive Play dialog procedure
  --------------------------------------------------------------------------*/

INT_PTR CALLBACK PlayDlgProc (HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    static HWND  hwndEdit, hwndCombo1, hwndCombo2 ;
    char         szPattern1[4], szPattern2[4] ;
    char         szBuffer[256] ;
    char         szResults[2048] ;
    int          wins1, wins2 ;
    float        winRate1, winRate2 ;
    int          i ;

    switch (message)
    {
        case WM_INITDIALOG:
            hwndCombo1 = GetDlgItem (hDlg, IDD_PATTERN1) ;
            hwndCombo2 = GetDlgItem (hDlg, IDD_PATTERN2) ;
            hwndEdit   = GetDlgItem (hDlg, IDC_RESULTS) ;

            for (i = 0 ; i < 8 ; i++)
            {
                SendMessage (hwndCombo1, CB_ADDSTRING, 0, (LPARAM) szPatterns[i]) ;
                SendMessage (hwndCombo2, CB_ADDSTRING, 0, (LPARAM) szPatterns[i]) ;
            }

            SendMessage (hwndCombo1, CB_SETCURSEL, 0, 0L) ;
            SendMessage (hwndCombo2, CB_SETCURSEL, 4, 0L) ;
            SendMessage (hwndEdit, WM_SETFONT, (WPARAM) (bUserFontSet ? hUserFont : hFont), 0L) ;
            return TRUE ;

        case WM_COMMAND:
            switch (LOWORD(wParam))
            {
                case IDD_SIMULATE:
                    if (bSimulating)
                        return TRUE ;

                    SendMessage (hwndCombo1, WM_GETTEXT, 4, (LPARAM) szPattern1) ;
                    SendMessage (hwndCombo2, WM_GETTEXT, 4, (LPARAM) szPattern2) ;

                    if (strcmp (szPattern1, szPattern2) == 0)
                    {
                        MessageBox (hDlg, "Please choose different patterns!", szAppName, MB_OK | MB_ICONEXCLAMATION) ;
                        return TRUE ;
                    }

                    bSimulating = TRUE ;
                    SetCursor (LoadCursor (NULL, IDC_WAIT)) ;

                    SimulateHeadToHead (szPattern1, szPattern2, DEFAULT_INTERACTIVE_GAMES, &wins1, &wins2) ;

                    winRate1 = (float) wins1 / (float) (wins1 + wins2) * 100.0f ;
                    winRate2 = (float) wins2 / (float) (wins1 + wins2) * 100.0f ;

                    strcpy (szResults, "\r\n") ;
                    strcat (szResults, "GAME RESULTS\r\n") ;
                    strcat (szResults, "============\r\n\r\n") ;

                    sprintf (szBuffer, "Pattern 1 (%s): %d wins (%.1f%%)\r\n", szPattern1, wins1, winRate1) ;
                    strcat (szResults, szBuffer) ;

                    sprintf (szBuffer, "Pattern 2 (%s): %d wins (%.1f%%)\r\n\r\n", szPattern2, wins2, winRate2) ;
                    strcat (szResults, szBuffer) ;

                    if (winRate1 > 60.0)
                        strcat (szResults, "Pattern 1 has a strong advantage!\r\n") ;
                    else if (winRate2 > 60.0)
                        strcat (szResults, "Pattern 2 has a strong advantage!\r\n") ;
                    else
                        strcat (szResults, "This is a fairly balanced matchup.\r\n") ;

                    SetWindowText (hwndEdit, szResults) ;
                    
                    SetCursor (LoadCursor (NULL, IDC_ARROW)) ;
                    bSimulating = FALSE ;
                    return TRUE ;

                case IDCANCEL:
                    EndDialog (hDlg, 0) ;
                    return TRUE ;
            }
            break ;
    }
    return FALSE ;
}

/*--------------------------------------------------------------------------
   Game simulation functions
  --------------------------------------------------------------------------*/

void SimulateHeadToHead (char *pattern1, char *pattern2, int nGames, int *pWins1, int *pWins2)
{
    int   i, flip ;
    char  sequence[10000] ;
    int   len ;

    *pWins1 = 0 ;
    *pWins2 = 0 ;

    for (i = 0 ; i < nGames ; i++)
    {
        len = 0 ;
        
        while (1)
        {
            flip = (rand() < RAND_MAX / 2) ? 'H' : 'T' ;
            sequence[len++] = (char) flip ;
            
            if (len >= 3)
            {
                if (sequence[len-3] == pattern1[0] &&
                    sequence[len-2] == pattern1[1] &&
                    sequence[len-1] == pattern1[2])
                {
                    (*pWins1)++ ;
                    break ;
                }
                else if (sequence[len-3] == pattern2[0] &&
                         sequence[len-2] == pattern2[1] &&
                         sequence[len-1] == pattern2[2])
                {
                    (*pWins2)++ ;
                    break ;
                }
            }
        }
    }
}

int SimulateSinglePattern (char *pattern)
{
    int   flips = 0 ;
    char  sequence[10000] ;

    while (flips < 10000)
    {
        sequence[flips] = (rand() < RAND_MAX / 2) ? 'H' : 'T' ;
        flips++ ;

        if (flips >= 3)
        {
            if (sequence[flips-3] == pattern[0] &&
                sequence[flips-2] == pattern[1] &&
                sequence[flips-1] == pattern[2])
            {
                return flips ;
            }
        }
    }
    return 10000 ;
}

float CalculateAverageTime (char *pattern, int nSimulations)
{
    int   i, total = 0 ;

    for (i = 0 ; i < nSimulations ; i++)
        total += SimulateSinglePattern (pattern) ;

    return (float) total / (float) nSimulations ;
}

void GetOptimalCounter (char *opponent, char *counter, char *strategy)
{
    /* Optimal counter strategy lookup table */
    
    if (strcmp (opponent, "HHH") == 0)
    {
        strcpy (counter, "THH") ;
        strcpy (strategy, "Prepend opposite") ;
    }
    else if (strcmp (opponent, "HHT") == 0)
    {
        strcpy (counter, "THH") ;
        strcpy (strategy, "Take 2nd, prepend opp") ;
    }
    else if (strcmp (opponent, "HTH") == 0)
    {
        strcpy (counter, "HHT") ;
        strcpy (strategy, "Take 2nd, prepend opp") ;
    }
    else if (strcmp (opponent, "HTT") == 0)
    {
        strcpy (counter, "HHT") ;
        strcpy (strategy, "Take 2nd, prepend opp") ;
    }
    else if (strcmp (opponent, "THH") == 0)
    {
        strcpy (counter, "TTH") ;
        strcpy (strategy, "Take 2nd, prepend opp") ;
    }
    else if (strcmp (opponent, "THT") == 0)
    {
        strcpy (counter, "TTH") ;
        strcpy (strategy, "Take 2nd, prepend opp") ;
    }
    else if (strcmp (opponent, "TTH") == 0)
    {
        strcpy (counter, "HTT") ;
        strcpy (strategy, "Take 2nd, prepend opp") ;
    }
    else  /* TTT */
    {
        strcpy (counter, "HTT") ;
        strcpy (strategy, "Prepend opposite") ;
    }
}

/*--------------------------------------------------------------------------
   LoadSettings -- Load window position and size from INI file
  --------------------------------------------------------------------------*/

void LoadSettings (HWND hwnd)
{
    int x, y, width, height ;
    
    x       = GetPrivateProfileInt ("Window", "X", -1, szIniFile) ;
    y       = GetPrivateProfileInt ("Window", "Y", -1, szIniFile) ;
    width   = GetPrivateProfileInt ("Window", "Width", 800, szIniFile) ;
    height  = GetPrivateProfileInt ("Window", "Height", 600, szIniFile) ;
    
    if (x != -1 && y != -1)
    {
        SetWindowPos (hwnd, NULL, x, y, width, height, SWP_NOZORDER) ;
    }
    else
    {
        SetWindowPos (hwnd, NULL, 0, 0, width, height, SWP_NOMOVE | SWP_NOZORDER) ;
    }
}

/*--------------------------------------------------------------------------
   SaveSettings -- Save window position and size to INI file
  --------------------------------------------------------------------------*/

void SaveSettings (HWND hwnd)
{
    RECT rect ;
    char szBuffer[32] ;
    WINDOWPLACEMENT wp ;
    
    wp.length = sizeof (WINDOWPLACEMENT) ;

    GetWindowPlacement (hwnd, &wp) ;
    
    if (wp.showCmd == SW_SHOWNORMAL)
    {
        GetWindowRect (hwnd, &rect) ;
        
        sprintf (szBuffer, "%d", rect.left) ;
        WritePrivateProfileString ("Window", "X", szBuffer, szIniFile) ;
        
        sprintf (szBuffer, "%d", rect.top) ;
        WritePrivateProfileString ("Window", "Y", szBuffer, szIniFile) ;
        
        sprintf (szBuffer, "%d", rect.right - rect.left) ;
        WritePrivateProfileString ("Window", "Width", szBuffer, szIniFile) ;
        
        sprintf (szBuffer, "%d", rect.bottom - rect.top) ;
        WritePrivateProfileString ("Window", "Height", szBuffer, szIniFile) ;
    }
}

/*--------------------------------------------------------------------------
   LoadFontFromIni -- Load font settings from INI file
  --------------------------------------------------------------------------*/

void LoadFontFromIni (void)
{
    char szFaceName[LF_FACESIZE] ;
    
    /* Initialize with default font */
    memset (&lfUserFont, 0, sizeof (LOGFONT)) ;
    lfUserFont.lfHeight = -14 ;
    lfUserFont.lfWeight = FW_NORMAL ;
    lfUserFont.lfCharSet = ANSI_CHARSET ;
    lfUserFont.lfOutPrecision = OUT_DEFAULT_PRECIS ;
    lfUserFont.lfClipPrecision = CLIP_DEFAULT_PRECIS ;
    lfUserFont.lfQuality = DEFAULT_QUALITY ;
    lfUserFont.lfPitchAndFamily = DEFAULT_PITCH | FF_DONTCARE ;
    strcpy (lfUserFont.lfFaceName, "Segoe UI") ;
    
    /* Try to load from INI */
    GetPrivateProfileString ("Font", "FaceName", "", szFaceName, LF_FACESIZE, szIniFile) ;
    
    if (szFaceName[0] != '\0')
    {
        bUserFontSet = TRUE ;
        strcpy (lfUserFont.lfFaceName, szFaceName) ;
        lfUserFont.lfHeight = GetPrivateProfileInt ("Font", "Height", -14, szIniFile) ;
        lfUserFont.lfWeight = GetPrivateProfileInt ("Font", "Weight", FW_NORMAL, szIniFile) ;
        lfUserFont.lfItalic = (BYTE) GetPrivateProfileInt ("Font", "Italic", 0, szIniFile) ;
        lfUserFont.lfUnderline = (BYTE) GetPrivateProfileInt ("Font", "Underline", 0, szIniFile) ;
        
        hUserFont = CreateFontIndirect (&lfUserFont) ;
    }
}

/*--------------------------------------------------------------------------
   SaveFontToIni -- Save font settings to INI file
  --------------------------------------------------------------------------*/

void SaveFontToIni (void)
{
    char szBuffer[32] ;
    
    WritePrivateProfileString ("Font", "FaceName", lfUserFont.lfFaceName, szIniFile) ;
    
    sprintf (szBuffer, "%d", lfUserFont.lfHeight) ;
    WritePrivateProfileString ("Font", "Height", szBuffer, szIniFile) ;
    
    sprintf (szBuffer, "%d", lfUserFont.lfWeight) ;
    WritePrivateProfileString ("Font", "Weight", szBuffer, szIniFile) ;
    
    sprintf (szBuffer, "%d", lfUserFont.lfItalic) ;
    WritePrivateProfileString ("Font", "Italic", szBuffer, szIniFile) ;
    
    sprintf (szBuffer, "%d", lfUserFont.lfUnderline) ;
    WritePrivateProfileString ("Font", "Underline", szBuffer, szIniFile) ;
}

/*--------------------------------------------------------------------------
   SelectUserFont -- Display font selection dialog
  --------------------------------------------------------------------------*/

void SelectUserFont (HWND hwnd)
{
    CHOOSEFONT cf ;
    
    memset (&cf, 0, sizeof (CHOOSEFONT)) ;
    cf.lStructSize = sizeof (CHOOSEFONT) ;
    cf.hwndOwner = hwnd ;
    cf.lpLogFont = &lfUserFont ;
    cf.Flags = CF_SCREENFONTS | CF_EFFECTS | CF_INITTOLOGFONTSTRUCT ;
    cf.nFontType = SCREEN_FONTTYPE ;
    
    if (ChooseFontA (&cf))
    {
        if (hUserFont)
            DeleteObject (hUserFont) ;
        
        hUserFont = CreateFontIndirect (&lfUserFont) ;
        bUserFontSet = TRUE ;
        SaveFontToIni () ;
    }
}
