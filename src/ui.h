// Copyright (C) 2026-2027 yam lynn
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU Affero General Public License
// as published by the Free Software Foundation,
// either version 3 of the License, or (at your option) any later version.

// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty
// of MERCHANTIBILITY or FITNESS FOR A PARTICULAR PURPOSE.
// See the GNU Affero General Public License for more details.

// You should have received a copy of the GNU Affero General Public License
// along with this program. if not, see <https://www.gnu.org/licenses/>

#define CHARTMAX 10
#define OUTERWHEEL 11
#define CPWHEEL 12
#define DATAMAX 13

#define SMALL 27
#define LARGE 48

#define SINGLE 1
#define TRANSIT 2
#define SYNASTRY 3
#define FIXED 4
#define TWELFTH 5
#define ANTISCIA 6
#define CANTISCIA 7

#define RELEASE 0
#define FIRDAR 1

#define FIND_ASPECT 0
#define FIND_INGRESS 1

#define LWINY 40
#define LWINX 33
#define LWIN_Y 0
#define LWIN_X 0

#define RWINY 9
#define RWINX 24
#define RWIN_Y LINES - 9
#define RWIN_X COLS - 24

#define IWINY 30
#define IWINX 47
#define IWIN_Y ((LINES - IWINY) / 2)
#define IWIN_X ((COLS - IWINX) / 2)

#define CWINY 15
#define CWINX 50
#define CWIN_Y ((LINES - CWINY) / 2)
#define CWIN_X ((COLS - CWINX) / 2)

#define M_COLOR 1
#define FIRE 2
#define EARTH 3
#define AIR 4
#define WATER 5

#define CTRLA 1
#define CTRLD 4
#define CTRLE 5
#define CTRLU 21
#define CTRLW 23
#define CTRLY 25

#define ELEMENT 0
#define RULER 1
#define EXALT 2
#define TRIPLD 3
#define TRIPLN 4
#define TRIPLC 5
#define BOUND0 6
#define BOUND1 7
#define BOUND2 8
#define BOUND3 9
#define BOUND4 10
#define DECAN0 11
#define DECAN1 12
#define DECAN2 13
#define DETRI 14
#define FALL 15
#define EMPTY 16
#define MAXZXX 17

#define CRULER 0
#define CEXALT 1
#define CTRIPL 2
#define CBOUND 3
#define CDECAN 4
#define CDETRI 5
#define CFALL 6
#define CALMAX 7

#define MAX_IPL 16

#define ARI 0
#define TAU 1
#define GEM 2
#define CAN 3
#define LEO 4
#define VIR 5
#define LIB 6
#define SCO 7
#define SAG 8
#define CAP 9
#define AQU 10
#define PIS 11
#define ZMAX 12

struct zxx {
	int iari[MAXZXX];
	int itau[MAXZXX];
	int igem[MAXZXX];
	int ican[MAXZXX];
	int ileo[MAXZXX];
	int ivir[MAXZXX];
	int ilib[MAXZXX];
	int isco[MAXZXX];
	int isag[MAXZXX];
	int icap[MAXZXX];
	int iaqu[MAXZXX];
	int ipis[MAXZXX];
};

#define PL_SYM_MAX MAX_PL
#define MOON_MAX 8
#define MONTH_MAX 13
#define WEEK_MAX 7
#define HNAME_MAX 12
#define ONAME_MAX 7
#define TLNAME_MAX 2
#define FIND_MAX 2

#define CANCEL -1

struct ui_sym {
	const char *pl_sym[PL_SYM_MAX];
	const char *pl_name[PL_SYM_MAX];
	const char *pl_fname[PL_SYM_MAX];
	const char *zo_sym[ZMAX];
	const char *zo_fname[ZMAX];
	const char *moon[MOON_MAX];
	const char *month[MONTH_MAX];
	const char *week[WEEK_MAX];
	const char *hname[HNAME_MAX];
	const char *oname[ONAME_MAX];
	const char *tlname[TLNAME_MAX];
	const char *find_name[FIND_MAX];
};

#define LARGE_PAD_SCR_Y 2
#define LARGE_PAD_SCR_H (LINES - 4)
#define SMALL_PAD_SCR_Y 20
#define SMALL_PAD_SCR_H (LINES - 22)

#define FB_HEIGHT 16
#define FB_WIDTH PCOL
#define FB_MAX_DIR 16
struct fb {
	char *name;
	char *desc;
};

struct pad {
	WINDOW *pad;
	char buf[PLINE][PCOL];
	char buf1[PMAX];
	int len[PLINE];
	int x;
	int y;
	int my;
};

struct ui {
	WINDOW *main_win;
	WINDOW *left_win;
	WINDOW *right_win;
	WINDOW *indat_win;
	WINDOW *indat_subwin;
	WINDOW *search_win;
	WINDOW *search_subwin;
	WINDOW *config_win;
	WINDOW *config_subwin;
	PANEL *main_panel;
	PANEL *left_panel;
	PANEL *right_panel;
	char *conf_timezone;
	double conf_dlat;
	double conf_dlon;
	int conf_hsys;
	int aspect_trig;
	int left_trig;
	int left_page;
	int left_height;
	int lht; // left height trigger
	int rf; // resize flag
	int right_trig;
	int old_l;
	int old_r;
	int cc; // current chart
	int bcc; // previous chart
	int win_h;
	int win_w;
	int cy; // center y
	int cx; // center x
	int radius;
	int or; // outer radius
	int ir; // inner radius
	int hr; // house radius
	int zr; // zodiac radius
	int pr; // planet radius
	int ar; // angle radius
	int sign_elem[ZMAX];
	int hsys[HNAME_MAX];
	int outer[ONAME_MAX];
	int timelord[TLNAME_MAX];
	int find[FIND_MAX];
	struct ui_sym sym;
	
	struct pad pad;
	// upper left corner in pad
	int pad_y;
	int pad_x;
	
	// where on screen to start drawing
	int scr_y; 
	int scr_x;
	
	// height of displayed region
	int scr_h;
	int scr_w; // width
	
	// inc, top/bottom line
	int inc;
	int tl;
	int bl;
	
	// file browser
	struct fb *name;
	ITEM **fb_item;
	WINDOW *fb_win;
	WINDOW *fb_subwin;
	MENU *fb_menu;
	
	char fb_newpath[MAXPATH];
	char fb_cur_dir[MAXPATH];
	char *fb_base_dir;
	char *fb_selected;
	
	int fb_saved_idx[FB_MAX_DIR];
	size_t fb_saved_c;
	int fb_restore_idx;
	
	size_t fb_c;
	int fb_header;
	int fb_width;
	int fb_height;
	int fb_sy;
	int fb_sx;
	int fb_save;
	
	bool fb_cancel;
};
