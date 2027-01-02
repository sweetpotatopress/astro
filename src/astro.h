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

#pragma once

#include <time.h>
#include <ncurses.h>
#include <menu.h>
#include <panel.h>
#include <form.h>

#define MAXBUF 256
#define MAXPATH 1024
#define MIN_YEAR (-12998 - 1900)
#define MAX_YEAR (16798 - 1900)

#define PLINE 2560
#define OLINE (PLINE-1)
#define PCOL 48
#define CCOL (PCOL-3)
#define NCOL (PCOL-2)
#define OCOL (PCOL-1)

#define PMAX (PLINE * PCOL)

#define ERR_EXIT(str) do { \
		endwin(); \
		swe_close(); \
		fprintf(stderr, "\n --?> %s <--\n\n", str); \
		exit(EXIT_FAILURE); \
		} while (0)
		
#define ARR_COUNT(arr) (int)(sizeof(arr)/sizeof(arr[0]))
		
// planet data
#define LONG 0
#define LAT 1
#define DIST 2
#define LONG_S 3
#define LAT_S 4
#define DIST_S 5
#define RETRO 6
#define STATION 7
#define DEGREE 8
#define MIN 9
#define DEGREE_S 10
#define SIGN 11
#define MIN_S 12
#define NEXT_S 13
#define NEXT_Z 14
#define NEXT_JUL 15
#define PREV_S 16
#define PREV_Z 17
#define PREV_JUL 18
#define RET_INIT 19
#define PL_X 20
#define PL_Y 21
#define DOD 22
#define DOD_SIGN 23
#define DOD_DEGREE 24
#define DOD_MIN 25
#define ANT 26
#define ANT_SIGN 27
#define ANT_DEGREE 28
#define ANT_MIN 29
#define CANT 30
#define CANT_SIGN 31
#define CANT_DEGREE 32
#define CANT_MIN 33
#define DRAWF 34
#define MAXPXX 35

#define SPXXMAX 24 // struct member count
#define MAX_OW 17
#define MAX_STAR 33
#define PLLIM 23
#define MAX_PL (PLLIM + MAX_STAR)
struct pxx {
	double dsun[MAXPXX];
	double dmoon[MAXPXX];
	double dmerc[MAXPXX];
	double dven[MAXPXX];
	double dmars[MAXPXX];
	double djup[MAXPXX];
	double dsat[MAXPXX];
	double dura[MAXPXX];
	double dnep[MAXPXX];
	double dplu[MAXPXX];
	double dmnod[MAXPXX];
	double dtnod[MAXPXX];
	double dasc[MAXPXX];
	double dmc[MAXPXX];
	double ddsc[MAXPXX];
	double dic[MAXPXX];
	// lots
	double dfor[MAXPXX];
	double ddai[MAXPXX];
	double dnec[MAXPXX];
	double deros[MAXPXX];
	double dcou[MAXPXX];
	double dvic[MAXPXX];
	double dnem[MAXPXX];
	//fixed stars
	double dfix[MAX_STAR][MAXPXX];
};

#define E_INIT 0
#define EN_JUL 1
#define EN_FJUL 2
#define EN_OBS 3
#define EN_SIGN 4
#define EP_JUL 5
#define EP_FJUL 6
#define EP_OBS 7
#define EP_SIGN 8
#define EMAX 9

struct cdata {
	char *city;
	char *state;
	char *country;
	char *timezone;
	char *latitude;
	char *longitude;
	char *chart_name;
	char *chart_path;
	double dlat;
	double dlon;
	double utc_hour; //0.0 .. 23.999999;
	int utc_hour_offset;
	int utc_min_offset;
	double jd_ut;
	double last_jd_ut;
	double plhour_last;
	double plhour_next;
	int plday_idx;
	int plhour_idx;
	int sec;
	int min;
	int hour;
	int mday;
	int mon;
	int year;
	int isdst;
	int wday;
	int utc_year;
	int utc_mon;
	int utc_mday;
	int moonphase;
	int gflag; // greg or jul flag
	bool gtog; // gflag toggle
	bool lt; // LMT flag
	bool dt; // dst reverse
	bool preview; // faster loading during load menu
	int rt; // realtime flag
	int df; // drawn chart flag
	int owf; // outer wheel flag
	int hsys; // house system
	int hidx; // house sys index
	double cusp[12];
	double sign_cusp[12];
	double t_cusp; // transit cusp
	double anchor;
	double le[EMAX]; // lunar eclipse
	double se[EMAX]; // solar eclipse
};

struct ui;

#define CITY 0
#define YEAR 1
#define MONTH 2
#define DAY 3
#define HOUR 4
#define MINUTE 5
#define SECOND 6
#define AMPM 7
#define DRAW 8
#define TIMEZONE 9
#define LATITUDE 10
#define LONGITUDE 11
#define HOUSESYS 12
#define CALENDAR 13
#define FIELDMAX 14

#define FCITY 0
#define FSTATE 1
#define FCOUNTRY 2
#define FYEAR 3
#define FMONTH 4
#define FDAY 5
#define FHOUR 6
#define FMIN 7
#define FSEC 8
#define FTZ 9
#define FLAT 10
#define FLON 11
#define FHSYS 12
#define FCALENDAR 13
#define FMAX 14

#define SAVE 1
#define LOAD 0

#define NIGHT_SECT 0
#define DAY_SECT 1

#define STATION_R 1
#define STATION_D 2

#define NEXT_E 0
#define PREV_E 1
#define JUL_SEC 0.00001157407407

// cpt
#define IN 1
#define OUT 0

struct field_spec {
	int id;
	const char *label;
	int width;
	int row;
	int col;
	bool button;
	const char *initial_val;
};

// astro.c
void *ecalloc(size_t n, size_t size);
void *erealloc(void *p, size_t size);
char *xstrdup(const char *s);
const char *xstrtok(char *s, const char *delim);
int estrtol(const char *s, int fallback);
double estrtod(const char *s, double fallback);
void norm360(double *n);
// conf.c
void config_init(struct cdata *cdata, struct ui *ui, double **planet);
int config_menu(struct cdata *cdata, struct ui *ui, double **planet);
// indat.c
void in_cdata(struct cdata **cdata, struct pxx **pxx, struct ui *ui, double **planet, int **zodiac);
// search.c 
int city_search(struct cdata *cdata,  struct ui *ui, FIELD *cdata_field[], FORM *cdata_form, char *search);
// zr.c
void zodiacal_releasing(struct cdata **cdata, struct pxx **pxx, struct ui *ui, double **planet, int **zodiac);
// find.c
void aspect_find(struct cdata **cdata, struct pxx **pxx, struct ui *ui, double **planet, int **zodiac);
FORM *make_form(WINDOW *win, WINDOW *subwin, struct field_spec *spec, size_t count,  FIELD **field);
FIELD *make_field(const struct field_spec *spec);
// diary.c
void diary(struct cdata **cdata, struct pxx **pxx, struct ui *ui, double **planet, int **zodiac, int ch);
// pad.c
void init_pad(struct ui *ui, int size);
void pad_clear(struct ui *ui);
void pad_fill(struct ui *ui, char *path);
size_t pad_write(struct ui *ui);
void up_line(struct ui *ui, int *y);
void down_line(struct ui *ui, int *y);
void down_pad(struct ui *ui, int *y);
void up_pad(struct ui *ui, int *y);
void center_pad(struct ui *ui, int *y);
void pad_refresh(struct ui *ui);
int pad_read(struct ui *ui, int ch);
// io.c
void path_check(char *path, const char *s);
void io_chart(struct cdata **cdata, struct pxx **pxx, struct ui *ui, double **planet, int **zodiac, const char *ls, bool sl, bool lp);
void load_chart_data(struct cdata *cdata, char *path);
void save_comment(struct ui *ui, char *path);
void print_fb(struct cdata **cdata, struct pxx **pxx, struct ui *ui, double **planet, int **zodiac, char *path, const char *head, const char *ls, bool sl, bool lp);
void datadir_check(void);
size_t file_count(const char *path, const int r);
void back_dir(char *filepath, char *cur_dir);
void popup_input(struct ui *ui, char *path, const char *s0, const char *s1);
void ftrim(FIELD *field, char *buf);
// draw.c
void zo_color(WINDOW *win, struct ui *ui, int y, int x, int sign);
void degree_color(WINDOW *win, struct cdata *cdata, struct ui *ui, int y, int x, int count, double *planet[]);
void string_color(WINDOW *win, int y, int x, const char *str, int color);
void planet_pos(WINDOW *win, struct cdata *cdata, struct pxx *pxx, struct ui *ui, double **planet);
void draw_chart(WINDOW *win, struct cdata *cdata, struct pxx *pxx, struct ui *ui, double **planet);
// anim.c
void cc_data(WINDOW *win, struct cdata *cdata, struct ui *ui);
void animate_chart(struct cdata **cdata, struct pxx **pxx, struct ui *ui, double **planet, int **zodiac);
void realtime_chart(struct cdata **cdata, struct pxx **pxx, struct ui *ui, double **planet, int **zodiac);
void outer_wheel(struct cdata **cdata, struct pxx **pxx, struct ui *ui, double **planet, int **zodiac);
void owf_single(struct cdata **cdata, struct pxx **pxx, struct ui *ui, double **planet);
// init.c
void cdata_clear(struct cdata *cdata);
void ecst_init(double *planet[], double *sol_eclipse);
void planet_init(double *planet[], int cur_chart, struct pxx **pxx);
void zxx_init(int *zodiac[]);
void pxx_init(struct cdata *cdata, struct pxx *pxx, struct ui *ui, double **planet);
// chronos.c
struct tm;
void enanosleep(unsigned int ms);
int sect(struct pxx *pxx);
void firdaria(struct cdata **cdata, struct pxx **pxx, struct ui *ui, double **planet, int **zodiac);
void pl_dayhour(WINDOW *win, struct cdata *cdata, int y, int x);
void gregjul(struct cdata *cdata, int flag);
void eclipse(double jd_ut, double *luna_eclipse, double *sol_eclipse);
void retro_station(double jd_ut, double *planet[]);
void solar_return(struct cdata *cdata, struct pxx *pxx, struct ui *ui);
void calculate_utc(struct cdata *cdata);
void chart_timeset(struct cdata *cdata, int *day_offset);
void lots(struct pxx *pxx);
void weekday_check(struct cdata *cdata);
void set_timezone(char *timezone);
void set_localtime(struct cdata *cdata);
int time_format(int th);
void cpt(struct cdata *cdata, struct tm *temp, time_t *t, bool x);
// ui.c
void bracketed_paste(bool x);
void ui_init(struct ui *ui);
bool esc_case(WINDOW *win);
int keybinds(struct cdata **cdata, struct pxx **pxx, struct ui *ui, double **planet, int **zodiac, int ch);
void timelord_menu(struct cdata **cdata, struct pxx **pxx, struct ui *ui, double **planet, int **zodiac);
int item_menu(const char *head, const char **name, int *num, size_t count);
void wheel_cycx(struct ui *ui);
void wheel_init(WINDOW *win, struct ui *ui, int ro, int po, int ao);
void set_chart(struct cdata **cdata, struct pxx **pxx, struct ui *ui, double **planet, int **zodiac, int ch);
void house_idx(struct cdata *cdata, struct ui *ui, int h);
void ui_resize(struct cdata **cdata, struct pxx **pxx, struct ui *ui, double **planet, int **zodiac, bool x);
void wheel_arrange(struct cdata **cdata, struct pxx **pxx, struct ui *ui, double **planet, int **zodiac, int color, const char *status);
void cp_struct(struct cdata *dst, struct cdata *src);
int paste(WINDOW *win, int ch);
void table_trigger(struct cdata **cdata, struct pxx **pxx, struct ui *ui, double **planet, int **zodiac, int ch);
void left_table(struct cdata *cdata, struct pxx *pxx, struct ui *ui, double **planet, int **zodiac);
void right_table(struct cdata *cdata, struct ui *ui, double **planet);
