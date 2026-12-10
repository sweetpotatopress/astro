// Copyright (C) 2026 yam lynn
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

#include <ncurses.h>
#include <string.h>
#include "swephexp.h"
#include "astro.h"
#include "ui.h"

#define SMALL 27
#define LARGE 48

void ui_init(struct ui *ui)
{
	start_color();
	
	init_pair(M_COLOR, COLOR_WHITE,  COLOR_BLACK);
	init_pair(FIRE,    COLOR_RED,    COLOR_BLACK);
	init_pair(EARTH,   COLOR_GREEN,  COLOR_BLACK);
	init_pair(AIR,     COLOR_YELLOW, COLOR_BLACK);
	init_pair(WATER,   COLOR_BLUE,   COLOR_BLACK);
	
	define_key("\031", CTRLY);
	define_key("\005", CTRLE);
	
	ui->sym = (struct ui_sym) {
		.pl_sym = { "(o)", "(()", "(-o<)",
		"(~:o)", "(o->)", "(\\+)", "(h)", "(\\*/)", "(?)",
		"(P)", "(u)", "(^)", "as", "mc", "ds", "ic", "(x)",
		"(|)", "nec", "ero", "cou", "vic", "nem",
		
		"spica", "vega", "fomalhaut", "deneb", "alphecca", "regulus",
		"arcturus", "altair", "antares", "rigel", "alnilam", "menkalinan", "rukbat",
		"algol", "sirius", "pollux", "zubeneshamali", "castor", "bellatrix", "procyon",
		"betelgeuse", "alpheratz", "bungula", "acamar", "denebola", "zosma", "alphard",
		"aldebaran", "alcyone", "algorab", "alkaid", "deneb algedi", "capella" },
		
		.pl_name = { "su", "mo", "me", "ve", "ma", "ju",
		"sa", "ur", "ne", "pl", "so", "no" },
		
		.pl_fname = { "sun", "moon", "mercury", "venus", "mars",
		"jupiter", "saturn", "uranus", "neptune", "pluto", "south node", "north node" },
	
		.zo_sym = { "ari", "tau", "gem", "can",
		"leo", "vir", "lib", "sco", "sag",
		"cap", "aqu", "pis" },
		
		.zo_fname = { "aries", "taurus", "gemini", "cancer",
		"leo", "virgo", "libra", "scorpio", "sagittarius",
		"capricorn", "aquarius", "pisces" },
		
		.moon = { "new", "crescent", "quarter", "gibbous", "full",
		"2nd gibbous", "2nd quarter", "2nd crescent" },
		
		.month = { "err", "jan", "feb", "mar", "apr", "may", "jun",
		"jul", "aug", "sep", "oct", "nov", "dec" },
		
	 	.week = { "sun", "mon", "tue", "wed", "thu", "fri", "sat" },
	 	
		.hname = {
		"whole", "equal", "porphyry", "placidus",
		"campanus", "koch", "regiomontanus", "alcabitus",
		"carter", "polich", "aries" },
		
		.oname = {
		"transits", "synastry", "fixed stars", "dodekatemoria", "antiscia", "contra-antiscia" },
		
		.tlname = {
		"zodiacal releasing", "firdaria" }
	};
	
	int se[12] = { 
	FIRE, EARTH, AIR, WATER,
	FIRE, EARTH, AIR, WATER,
	FIRE, EARTH, AIR, WATER };
	memcpy(ui->sign_elem, se, sizeof se);
	
	int hsys[11] = {
	'W', 'A', 'O', 'P',
	'C', 'K', 'R', 'B',
	'F', 'T', 'N' };
	memcpy(ui->hsys, hsys, sizeof hsys);
	
	int outer[ONAME_MAX] = {
	TRANSIT, SYNASTRY, FIXED, TWELFTH, ANTISCIA, CANTISCIA };
	memcpy(ui->outer, outer, sizeof outer);
	
	int timelord[TLNAME_MAX] = {
	RELEASE, FIRDAR };
	memcpy(ui->timelord, timelord, sizeof timelord);
	
	ui->cc = 1;
	
	ui->main_win = newwin(LINES, COLS, 0, 0);
	ui->main_panel = new_panel(ui->main_win);
	getmaxyx(ui->main_win, ui->win_h, ui->win_w);
	hide_panel(ui->main_panel);
	wbkgdset(ui->main_win, COLOR_PAIR(M_COLOR));
	
	ui->indat_win = newwin(IWINY, IWINX, IWIN_Y, IWIN_X);
	ui->indat_subwin = derwin(ui->indat_win, IWINY-2, IWINX-2, 1, 1);
	wbkgdset(ui->indat_win, COLOR_PAIR(M_COLOR));
	
	// left table win
	ui->left_win = newwin(LWINY, LWINX, LWIN_Y, LWIN_X);
	ui->left_panel = new_panel(ui->left_win);
	hide_panel(ui->left_panel);
	
	ui->left_height = (ui->win_h < LARGE) ? SMALL : LARGE;
	ui->left_trig = 1;
	ui->left_page = 0;
	
	wbkgdset(ui->left_win, COLOR_PAIR(M_COLOR));
	
	// right table win
	ui->right_win = newwin(RWINY, RWINX, RWIN_Y, RWIN_X);
	ui->right_panel = new_panel(ui->right_win);
	hide_panel(ui->right_panel);
	
	ui->right_trig = 1;
	
	wbkgdset(ui->right_win, COLOR_PAIR(M_COLOR));
	
	keypad(ui->main_win, TRUE);
	show_panel(ui->main_panel);
	
	
	ui->rf = FALSE;
	ui->conf_timezone = ecalloc(1, MAXBUF);
	
	getmaxyx(stdscr, ui->win_h, ui->win_w);
	wheel_cycx(ui);
}

int keybinds(struct cdata **cdata, struct pxx **pxx, struct ui *ui, double **planet, int **zodiac, int ch)
{
	int done = 0;
	if (isdigit(ch))
		set_chart(cdata, pxx, ui, planet, zodiac, ch);
	
	table_trigger(cdata, pxx, ui, planet, zodiac, ch);
	
	switch(ch)
	{
		case '\n':
			cdata[ui->cc]->df = TRUE;
			animate_chart(cdata, pxx, ui, planet, zodiac);
			break;
		case 9: // tab
			ecst_init(planet, cdata[ui->cc]->se);
			realtime_chart(cdata, pxx, ui, planet, zodiac);
			break;
		case 'd':
			cdata[ui->cc]->dt = !cdata[ui->cc]->dt;
			break;
		case 'g':
			cdata[ui->cc]->gflag = !cdata[ui->cc]->gflag;
			break;
		case 'z':
			timelord_menu(cdata, pxx, ui, planet, zodiac);
			break;
		case 't':
			outer_wheel(cdata, pxx, ui, planet, zodiac);
			break;
		case 'r':
			ecst_init(planet, cdata[ui->cc]->se);
			wheel_cycx(ui);
			wheel_init(ui->main_win, ui, 0, 0, 0);
			break;
		case 'R':
			cdata[ui->cc]->df = FALSE;
			cdata_clear(cdata[ui->cc]);
			ecst_init(planet, cdata[ui->cc]->se);
			planet_init(planet, ui->cc, pxx);
			config_init(cdata[ui->cc], ui, planet);
			set_localtime(cdata[ui->cc]);
			wheel_cycx(ui);
			wheel_init(ui->main_win, ui, 0, 0, 0);
			owf_single(cdata, pxx, ui, planet);
			break;
		case 'i':
			cdata[ui->cc]->df = TRUE;
			in_cdata(cdata, pxx, ui, planet, zodiac);
			ecst_init(planet, cdata[ui->cc]->se);
			break;
		case 'w':
			cdata[ui->cc]->df = TRUE;
			save_chart(cdata[ui->cc], ui);
			break;
		case 'e':
			cdata[ui->cc]->df = TRUE;
			load_chart(cdata[ui->cc], ui);
			ecst_init(planet, cdata[ui->cc]->se);
			break;
		case 's':
			ecst_init(planet, cdata[ui->cc]->se);
			solar_return(cdata[ui->cc], pxx[ui->cc]);
			break;
		case 'c':
			if ((config_menu(cdata[ui->cc], ui, planet)) == 0)
			{
				for (int i = 0; i < OUTERWHEEL; ++i)
				{
					planet_init(planet, i, pxx);
					config_init(cdata[i], ui, planet);
				}
				planet_init(planet, ui->cc, pxx);
			}
			break;
		case 'h':
			if((ch = item_menu("house system", ui->sym.hname, ui->hsys, ARR_COUNT(ui->hsys))) != CANCEL)
				cdata[ui->cc]->hsys = ch;
			else
				ch = 'h';
			break;
		case 'j': case 'J':
			diary(cdata, pxx, ui, planet, zodiac, ch);
			break;
		case 'f':
			aspect_find(cdata, pxx, ui, planet, zodiac);
			break;
		case 'q':
			done = 1;
			break;
	}
	wheel_arrange(cdata, pxx, ui, planet, zodiac);
	doupdate();
	return done;
}

void timelord_menu(struct cdata **cdata, struct pxx **pxx, struct ui *ui, double **planet, int **zodiac)
{
	int ret = item_menu("timelord system", ui->sym.tlname, ui->timelord, ARR_COUNT(ui->timelord));
	if (ret == CANCEL)
		return;
		
	if (ret == RELEASE)
		zodiacal_releasing(cdata, pxx, ui, planet, zodiac);
	else if (ret == FIRDAR)
		firdaria(cdata, pxx, ui, planet, zodiac);
}

void init_pad(struct ui *ui)
{
	ui->pad = newpad(PLINE, PCOL);
	wbkgdset(ui->pad,COLOR_PAIR(M_COLOR));
	keypad(ui->pad, TRUE);
	
	// upper left corner in pad
	ui->pad_y = 0; 
	ui->pad_x = 0;
	
	// where on screen to start drawing
	ui->scr_y = 2; 
	ui->scr_x = COLS - PCOL;
	
	// height of displayed region
	ui->scr_h = LINES - 4;
	ui->scr_w = PCOL; // width

	ui->inc = 4;
	ui->tl = 0;
	ui->bl = ui->scr_h;
}

void up_line(int *y)
{
	if (*y > 0)
		(*y)--;
}

void down_line(int *y)
{
	if (*y < OLINE)
		(*y)++;
}

void down_pad(struct ui *ui)
{
	if (ui->pad_y < OLINE - ui->scr_h - 1)
	{
		ui->pad_y += ui->inc;
		ui->tl += ui->inc;
		ui->bl += ui->inc;
	}
}

void up_pad(struct ui *ui)
{
	if (ui->pad_y >= 0) 
	{
		ui->pad_y -= ui->inc;
		ui->tl -= ui->inc;
		ui->bl -= ui->inc;
	}
	if (ui->pad_y < 0)
		ui->pad_y = 0;
}

void pad_read(struct ui *ui)
{
	int y = 0;
	
	wmove(ui->pad, y, 0);
	
	prefresh(ui->pad, ui->pad_y, ui->pad_x, ui->scr_y, ui->scr_x, ui->scr_y + ui->scr_h, ui->scr_x + ui->scr_w);
	curs_set(1);

	int ch;
	bool done = FALSE;
	while (!done && (ch = wgetch(ui->pad)) != ERR)
	{
		if (y >= ui->bl)
			down_pad(ui);
		else if (y <= ui->tl)
			up_pad(ui);
	
		switch(ch)
		{
			case CTRLE:
				down_pad(ui);
				y+= ui->inc;
				break;
			case CTRLY:
				up_pad(ui);
				y-= ui->inc;
				break;
			case KEY_DOWN: case 'j':
				down_line(&y);
				break;
			case KEY_UP: case 'k':
				up_line(&y);
				break;
			case '\n':
				down_line(&y);
				break;
			case 'q': case 27:
				done = TRUE;
				break;
		}
		curs_set(1);
	
		wmove(ui->pad, y, 0);
		prefresh(ui->pad, ui->pad_y, ui->pad_x, ui->scr_y, ui->scr_x, ui->scr_y + ui->scr_h, ui->scr_x + ui->scr_w);
	}
	curs_set(0);
}

void wheel_cycx(struct ui *ui)
{
	ui->cy = (ui->win_h / 2);
	ui->cx = (ui->win_w / 2);
	if ((ui->win_w - ui->win_h) > 80)
		ui->cx += 9;
}

void wheel_init(WINDOW *win, struct ui *ui, int ro, int po, int ao)
{
	getmaxyx(win, ui->win_h, ui->win_w);
	
	int full_radius = (((ui->win_w / 2 < ui->win_h) ? ui->win_w / 2 : ui->win_h));
	ui->radius = (full_radius - 5) - ro;
	ui->or = ui->radius + 4;
	ui->ir = (ui->radius / 2) - 1;
	ui->hr = ui->radius;
	ui->zr = ui->radius + 3;
	
	ui->pr = ((full_radius - 10) + po) - ro;
	ui->ar = ((ui->radius / 2) + 6) + ao;
}

void set_chart(struct cdata **cdata, struct pxx **pxx, struct ui *ui, double **planet, int **zodiac, int ch)
{
	ui->cc = ch - '0';
	if (ui->cc >= 10 || ui->cc < 0)
		ui->cc = 0;
		
	ecst_init(planet, cdata[ui->cc]->se);
	planet_init(planet, ui->cc, pxx);
	wheel_arrange(cdata, pxx, ui, planet, zodiac);
	
	if (cdata[ui->cc]->rt)
		realtime_chart(cdata, pxx, ui, planet, zodiac);
}

void cp_struct(struct cdata *dst, struct cdata *src)
{
	dst->sec = src->sec;
	dst->min = src->min;
	dst->hour = src->hour;
	dst->mday = src->mday;
	dst->mon = src->mon;
	dst->year = src->year;
	dst->isdst = src->isdst;
	dst->wday = src->wday;
	dst->dlat = src->dlat;
	dst->dlon = src->dlon;
	dst->gflag = src->gflag;
	dst->dt = src->dt;
	dst->lt = src->lt;
	snprintf(dst->state, MAXBUF, "%s", src->state);
	snprintf(dst->country, MAXBUF, "%s", src->country);
	snprintf(dst->timezone, MAXBUF, "%s", src->timezone);
	snprintf(dst->chart_name, MAXBUF, "%s", src->chart_name);
}

void ui_resize(struct cdata **cdata, struct pxx **pxx, struct ui *ui, double **planet, int **zodiac, bool x)
{
	if (x == TRUE)
	{
		ui->rf = TRUE;
		
		ui->old_l = ui->left_trig;
		ui->old_r = ui->right_trig;
	
		int toty, totx;
		getmaxyx(ui->main_win, toty, totx);
		
		if (totx > 163)
		{
			ui->cx = (ui->radius + 45);
			if (toty > 50)
			{
				wheel_cycx(ui);
				wheel_init(ui->main_win, ui, 7, 0, 0);
				ui->cx = (ui->radius + 40);
			}
			ui->right_trig = 0;
			hide_panel(ui->right_panel);
		}
		else
		{
			ui->cx = (ui->radius + 5);
			ui->left_trig = 0;
			ui->right_trig = 0;
		
			hide_panel(ui->left_panel);
			hide_panel(ui->right_panel);
		}
		wheel_arrange(cdata, pxx, ui, planet, zodiac);
	}

	if (x == FALSE)
	{
		ui->rf = FALSE;
		ui->left_trig = ui->old_l;
		ui->right_trig = ui->old_r;
		wheel_cycx(ui);
		wheel_init(ui->main_win, ui, 0, 0, 0);
		wheel_arrange(cdata, pxx, ui, planet, zodiac);
	}
}

void wheel_arrange(struct cdata **cdata, struct pxx **pxx, struct ui *ui, double **planet, int **zodiac)
{
	if (cdata[ui->cc]->owf >= TRANSIT)
	{
		int tmp = cdata[ui->cc]->owf;
		
		cdata[ui->cc]->owf = SINGLE;
		
		wheel_init(ui->main_win, ui, 4, 0, 0);
		planet_init(planet, ui->cc, pxx);
		new_chart(cdata[ui->cc], pxx[ui->cc], ui, planet, zodiac);
		
		int chart = (tmp >= TRANSIT) ? OUTERWHEEL : ui->cc;
		
		cdata[chart]->t_cusp = cdata[ui->cc]->cusp[0];
		cdata[chart]->owf = tmp;
		
		if (tmp == SYNASTRY)
			set_timezone(cdata[chart]->timezone);
		
		if (ui->cc != chart && tmp > SYNASTRY)
			cp_struct(cdata[chart], cdata[ui->cc]);
			
		planet_init(planet, chart, pxx);
		pxx_init(cdata[chart], pxx[chart], ui, planet);
		wheel_init(ui->main_win, ui, 0, 9, 0);
		planet_pos(ui->main_win, cdata[chart], pxx[chart], ui, planet);
		
		if (tmp == TRANSIT || tmp == SYNASTRY)
			cc_data(ui->main_win, cdata[chart], ui);
						
		cdata[ui->cc]->owf = tmp;
		wheel_cycx(ui);
		wnoutrefresh(ui->main_win);
	}
	else if (cdata[ui->cc]->owf < TRANSIT && ui->rf == FALSE)
	{
		wheel_cycx(ui);
		wheel_init(ui->main_win, ui, 0, 0, 0);
		new_chart(cdata[ui->cc], pxx[ui->cc], ui, planet, zodiac);
	}
	else if (ui->rf == TRUE)
		new_chart(cdata[ui->cc], pxx[ui->cc], ui, planet, zodiac);
	if (cdata[ui->cc]->owf > SYNASTRY)
		mvwprintw(ui->main_win, 2, COLS-20, "%s", ui->sym.oname[cdata[ui->cc]->owf-2]);
		
	if (ui->right_trig == TRUE)
		top_panel(ui->right_panel);
	if (ui->left_trig == TRUE)
		top_panel(ui->left_panel);
	update_panels();
}

int item_menu(char *head, const char **name, int *num, int count)
{
	int ret = CANCEL;
	
	int header = 4;
	int width = 23;
	int height = count + header;
	
	int sy = (LINES - height) / 2;
	int sx = (COLS - width);
	
	WINDOW *win = newwin(height, width, sy, sx);
	WINDOW *subwin = derwin(win, height - header, width - 2, 3, 1);
	ITEM **item = ecalloc(count+1, sizeof(ITEM *));
	
	for (int i = 0; i < count; i++)
		item[i] = new_item(name[i], NULL);
	item[count] = NULL;
	
	MENU *menu = new_menu(item);
	
	box(win, 0, 0);
	keypad(win, TRUE);
	wbkgdset(win, COLOR_PAIR(M_COLOR));
	
	menu_opts_off(menu, O_NONCYCLIC);
	menu_opts_off(menu, O_SHOWDESC);
	set_menu_fore(menu, COLOR_PAIR(M_COLOR) | A_REVERSE);
	set_menu_back(menu, COLOR_PAIR(M_COLOR));
	set_menu_win(menu, win);
	set_menu_sub(menu, subwin);
	
	mvwprintw(win, 1, 1, " %s", head);
	mvwhline(win, 2, 1, ACS_HLINE, width - 2);

	post_menu(menu);
	wrefresh(win);
	
	ITEM *cur = NULL;
	
	int ch = 0, menu_done = 0;
	while (!menu_done && (ch = wgetch(win)))
	{
		cur = current_item(menu);
		
		switch(ch)
		{
			case 'j': case KEY_DOWN:
				menu_driver(menu, REQ_DOWN_ITEM);
				break;
			case 'k': case KEY_UP:
				menu_driver(menu, REQ_UP_ITEM);
				break;
			case 'l': case KEY_RIGHT: case '\n': case ' ':
				ret = num[item_index(cur)];
				menu_done = 1;
				break;
			case 'q': case 27:
				menu_done = 1;
				break;
		}
			
		box(win, 0, 0);
	}
	
	unpost_menu(menu);
	free_menu(menu);
	
	for (int i = 0; i < count+1; ++i)
		free_item(item[i]);
	free(item);
	
	werase(win);
	wrefresh(win);
	delwin(subwin);
	delwin(win);
	
	return ret; 
}

void status_bar(struct ui *ui, int c, char *str)
{
	string_color(ui->main_win, 0, COLS-14, str, c);
}

void table_trigger(struct cdata **cdata, struct pxx **pxx, struct ui *ui, double **planet, int **zodiac, int ch)
{
	int up = 0;
	if (ch == 'P')
	{
		ui->left_page += 1;
		if (ui->left_page > 1)
			ui->left_page = 0;
		up = 1;
	}
	if (ch == 'p' && ui->left_trig == 0)
	{
		ui->left_trig = 1;
		show_panel(ui->left_panel);
		up = 1;
	}
	else if (ch == 'p' && ui->left_trig == 1)
	{
		ui->left_trig = 0;
		hide_panel(ui->left_panel);
		up = 1;
	}
	if (ch == 'o' && ui->right_trig == 0)
	{
		ui->right_trig = 1;
		show_panel(ui->right_panel);
		up = 1;
	}
	else if (ch == 'o' && ui->right_trig == 1)
	{
		ui->right_trig = 0;
		hide_panel(ui->right_panel);
		up = 1;
	}
	if (up)
	{
		if (cdata[ui->cc]->owf >= TRANSIT)
			wheel_arrange(cdata, pxx, ui, planet, zodiac);
		else
		{
			new_chart(cdata[ui->cc], pxx[ui->cc], ui, planet, zodiac);
			doupdate();
		}
	}
}

static int bound_check(int sign, int degree)
{
	const int ari[] =
	{ 5, 11, 19, 24, 29 };
	const int tau[] =
	{ 7, 13, 21, 26, 29 };
	const int gem[] =
	{ 5, 11, 16, 24, 29 };
	const int can[] =
	{ 6, 12, 18, 25, 29 };
	const int leo[] =
	{ 5, 10, 17, 23, 29 };
	const int vir[] =
	{ 6, 16, 20, 27, 29 };
	const int lib[] =
	{ 5, 10, 18, 25, 29 };
	const int sco[] =
	{ 6, 10, 18, 23, 29 };
	const int sag[] =
	{ 11, 16, 20, 25, 29 };
	const int cap[] =
	{ 6, 13, 21, 25, 29 };
	const int aqu[] = 
	{ 6, 12, 19, 24, 29 };
	const int pis[] = 
	{ 11, 15, 18, 27, 29 };
	
	const int *z[] = {
	ari, tau, gem, can,
	leo, vir, lib, sco,
	sag, cap, aqu, pis };
	
	for (int i = 0; i < 5; ++i)
		if (degree <= z[sign][i])
			return i + BOUND0;
	return -1;
}

static void dignity_check(int *zodiac[], double *planet[], int result[PLMAX][CALMAX], struct pxx *pxx)
{
	int ipl = 0;
	for (; ipl < PLMAX; ++ipl)
	{
		int sign = (int)planet[ipl][SIGN];
		int degree = (int)planet[ipl][DEGREE];
		
		result[ipl][CRULER] = zodiac[sign][RULER];
		result[ipl][CEXALT] = zodiac[sign][EXALT];
		result[ipl][CFALL] = zodiac[sign][FALL];
		result[ipl][CDETRI] = zodiac[sign][DETRI];
		
		int chart_sect = sect(pxx);
		if (chart_sect == DAY_SECT)
			result[ipl][CTRIPL] = zodiac[sign][TRIPLD];
		else
			result[ipl][CTRIPL] = zodiac[sign][TRIPLN];
			
		result[ipl][CBOUND] = zodiac[sign][bound_check(sign, degree)];
		
		if (degree <= 9)
			result[ipl][CDECAN] = zodiac[sign][DECAN0];
		else if (degree > 9 && degree <= 19)
			result[ipl][CDECAN] = zodiac[sign][DECAN1];
		else if (degree > 19)
			result[ipl][CDECAN] = zodiac[sign][DECAN2];
		else // error
			result[ipl][CDECAN] = EMPTY;
	}
}

static void mutual_reception(WINDOW *win, int starty, int planet, int result[PLMAX][CALMAX])
{
	for (int ipl = 0; ipl < PLMAX; ++ipl)
	{
		for (int c = CRULER; c < CALMAX; ++c)
		{
			if (result[planet][c] == ipl && result[ipl][c] == planet && ipl != planet)
				string_color(win, starty, 4 + (c*4), "+", AIR);
		}
	}
}

void left_table(struct cdata *cdata, struct pxx *pxx, struct ui *ui, double **planet, int **zodiac)
{
	if (cdata->owf >= TRANSIT)
		return;
		
	const char *name[17] = { 
	"su", "mo", "me", "ve",
	"ma", "ju", "sa", "ur",
	"ne", "pl", "so", "no",
	"as", "mc", "ds", "ic",
	"  "};

	if (ui->lht == TRUE)
		ui->left_height = SMALL;
	else
		ui->left_height = (ui->win_h < LARGE) ? SMALL : LARGE;
		
	mvwin(ui->left_win, 0, 0);
	wresize(ui->left_win, ui->left_height, 33);
	
	werase(ui->left_win);
	
	int starty = 1, startx = 1;
	int j = 0;
	if (ui->left_height == SMALL)
		mvwprintw(ui->left_win, 0, 1, "page %d/2", ui->left_page+1);
	
	int p_count = 23;
	for (int i = 0; i < p_count; ++i)
	{
		int sign = (int)planet[i][SIGN];
		int full_deg = (int)planet[i][LONG];
		int deg = (int)planet[i][DEGREE];
		int minute = (int)planet[i][MIN];
		
		if (i < 12) // sun -> north node 
		{
			char buff[MAXBUF];
			
			snprintf(buff, sizeof(buff),
			"%-3s %3d.%02d : %6s %02d*%02d`",
			name[i], full_deg, minute,
			ui->sym.pl_sym[i], deg, minute);
			
			mvwprintw(ui->left_win, starty, startx, "%s ", buff);
			
			if (planet[i][RETRO] > 0)
				string_color(ui->left_win, starty, startx+12, "r", FIRE);
				
			if ((int)planet[i][STATION] == STATION_R)
				string_color(ui->left_win, starty, startx+12, "sr", EARTH);
				
			else if ((int)planet[i][STATION] == STATION_D)
				string_color(ui->left_win, starty, startx+12, "sd", EARTH);
			
			int color_x = startx + (int)strlen(buff) + 1;
			zo_color(ui->left_win, ui, starty, color_x, sign);
			
			starty += 1;
		}
		
		else if (i >= 12) // asc -> ic
		{
			if (i == 12 || i == 16)
			{
				mvwprintw(ui->left_win, starty, startx,
				"------------------------------");
				starty += 1;
			}
			
			const char *points[] = {
			"as", "mc", "ds", "ic",
			"fortune", "daimon", "neccessity", "eros", "courage", "victory", "nemesis"};
			
			char point_buff[MAXBUF];
			
			snprintf(point_buff, sizeof(point_buff),
			"%-10s %3d.%02d : %02d*%02d`",
			points[j], full_deg, minute, deg, minute);
			
			mvwprintw(ui->left_win, starty, startx, "%s", point_buff);
			
			int color_x = startx + (int)strlen(point_buff) + 1;
			zo_color(ui->left_win, ui, starty, color_x, sign);
	
			starty += 1;
			j++;
		}
	}
	mvwprintw(ui->left_win, starty, startx,
	"------------------------------");
	++starty;
	
	if (ui->left_height == SMALL && ui->left_page == 0)
		return;
		
	if (ui->left_height == SMALL && ui->left_page == 1)
	{
		werase(ui->left_win);
		starty = 1;
		mvwprintw(ui->left_win, 0, 1, "page %d/2", ui->left_page+1);
	}
			
	mvwprintw(ui->left_win, starty, startx, "pl:rul:exa:tri:bou:dec:det:fal:");
	++starty;
	mvwprintw(ui->left_win, starty, startx,
	"--:---:---:---:---:---:---:-xx");
	++starty;
	
	int ipl = 0;
	while (ipl < PLMAX)
	{
		int result[PLMAX][CALMAX] = {0};
		dignity_check(zodiac, planet, result, pxx);
	
		int dig[] = { CRULER, CEXALT, CTRIPL,
		CBOUND, CDECAN, CDETRI, CFALL };
		
		if (ipl == 12)
		{
			mvwprintw(ui->left_win, starty, startx,
			"--:---:---:---:---:---:---:---");
			++starty;
		}
		
		mvwprintw(ui->left_win, starty, startx, "%-2s:", 
		name[ipl]);
		startx += 4;
		for (int i = 0; i < ARR_COUNT(dig); ++i)
		{
			if (ipl == result[ipl][dig[i]] && i < 5)
			{
				wattron(ui->left_win, COLOR_PAIR(EARTH));
				mvwprintw(ui->left_win, starty, startx, "%-2s", 
				name[result[ipl][dig[i]]]);
				wattroff(ui->left_win, COLOR_PAIR(EARTH));
				
				startx += 2;
				mvwprintw(ui->left_win, starty, startx, ":");
				startx += 2;
			}
			else if (ipl == result[ipl][dig[i]] && i >= 5)
			{
				wattron(ui->left_win, COLOR_PAIR(FIRE));
				mvwprintw(ui->left_win, starty, startx, "%-2s", 
				name[result[ipl][dig[i]]]);
				wattroff(ui->left_win, COLOR_PAIR(FIRE));
				
				startx += 2;
				mvwprintw(ui->left_win, starty, startx, ":");
				startx += 2;
			}
			else
			{
				mvwprintw(ui->left_win, starty, startx, "%-2s:", 
				name[result[ipl][dig[i]]]);
				startx += 4;
			}
			mutual_reception(ui->left_win, starty, ipl, result);
		}
		startx = 1;
		++starty;
		++ipl;
	}
	mvwprintw(ui->left_win, starty, startx,
	"------------------------------");
	
	++starty;
	mvwprintw(ui->left_win, starty, startx, 
	"%s", ui->sym.moon[cdata->moonphase]);
	pl_dayhour(ui->left_win, cdata, starty, 15);
}

void right_table(struct cdata *cdata, struct ui *ui, double *planet[])
{
	if (cdata->owf >= TRANSIT)
		return;
	
	const char *name[13] = { 
	"su", "mo", "me", "ve",
	"ma", "ju", "sa", "ur",
	"ne", "pl", "so", "no",
	"  "};
	
	int p_count = 10;
	int y = 12, x = 27;
	int cx1 = 10, cx2 = 14, cx3 = 18, cx4 = 22;
	
	mvwin(ui->right_win, LINES - y, COLS - x);
	wresize(ui->right_win, y, x);
	
	werase(ui->right_win);
	
	mvwprintw(ui->right_win, 0, 1, "eclip:%s:", name[1]);
	zo_color(ui->right_win, ui, 0, cx1, (int)cdata->le[EN_SIGN]);
	mvwprintw(ui->right_win, 0, cx2, "%-3.f:", cdata->le[EN_JUL]);
 
	zo_color(ui->right_win, ui, 0, cx3, (int)cdata->le[EP_SIGN]);
	mvwprintw(ui->right_win, 0, cx4, "-%2.f", cdata->le[EP_JUL]);
	
	mvwprintw(ui->right_win, 1, 1, "-----:%s:", name[0]);
	zo_color(ui->right_win, ui, 1, cx1, (int)cdata->se[EN_SIGN]);
	mvwprintw(ui->right_win, 1, cx2, "%-3.f:", cdata->se[EN_JUL]);
 
	zo_color(ui->right_win, ui, 1, cx3, (int)cdata->se[EP_SIGN]);
	mvwprintw(ui->right_win, 1, cx4, "-%2.f", cdata->se[EP_JUL]);
	
	char *header = " speed:--:-next--:-prev--";
	mvwprintw(ui->right_win, 2, 0, "%s", header);
   
    int i = 2, j = SE_MERCURY;
	for (; i < p_count; ++i, ++j)
	{
		int nsign = (int)(planet[j][NEXT_Z] / 30);
		int psign = (int)(planet[j][PREV_Z] / 30);
		char dsign = (planet[j][LONG_S] > 0.0) ? ' ' : '-';
		
		mvwprintw(ui->right_win, i+1, 0, "%c%1.0f*%-2.02d':%-2s:",
		dsign, planet[j][DEGREE_S], (int)planet[j][MIN_S], name[j]);
		
		zo_color(ui->right_win, ui, i+1, cx1, nsign);
		mvwprintw(ui->right_win, i+1, cx2, "%-3.0f:", planet[j][NEXT_S]);
			
		zo_color(ui->right_win, ui, i+1, cx3, psign);
		mvwprintw(ui->right_win, i+1, cx4, "%-4.0f", planet[j][PREV_S]);
	}
	mvwprintw(ui->right_win, i+1, 0, " ------------------------");
}
