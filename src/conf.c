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

#include <string.h>
#include <stdlib.h>
#include "swephexp.h"
#include "astro.h"
#include "ui.h"

#define C_TIMEZONE 0
#define C_LATITUDE 1
#define C_LONGITUDE 2
#define C_HSYS 3
#define C_FIXED 4
#define C_ASP 5
#define C_SIZE 6
#define C_NULL 7
#define C_MAX C_NULL+1

static void config_parse(char **buffer)
{
	char config_path[MAXPATH] = {0};
	path_check(config_path, "config");
	
	FILE *fp = fopen(config_path, "r");
	if (fp == NULL)
		return;
		
	for (int i = C_TIMEZONE; i < C_NULL; ++i)
	{
		if (fgets(buffer[i], MAXBUF, fp) == NULL)
			break;
		
		buffer[i][strcspn(buffer[i], "\n")] = '\0';
	}
	fclose(fp);
}

static void btf(FIELD **field, char **buffer)
{
	for (int i = C_TIMEZONE; i < C_FIXED; ++i)
	{
		set_field_buffer(field[i], 0, buffer[i]);
	}
}
	
static void ftb(struct ui *ui, FIELD **field, char **buffer)
{
	snprintf(buffer[C_ASP], MAXBUF, "%d", ui->aspect_trig);
	snprintf(buffer[C_SIZE], MAXBUF, "%d", ui->lht);
	
	for (int i = C_TIMEZONE; i < C_FIXED; ++i)
	{
		const char *v = field_buffer(field[i], 0);
		
		snprintf(buffer[i], MAXBUF, "%s", v);
		size_t len = strlen(buffer[i]);
		while (len > 0 && (buffer[i][len-1] == ' ' || buffer[i][len-1] == '\n'))
			buffer[i][--len] = '\0';
	}
}

static void planet_defaults(double **planet, char *buf)
{
	for (int i = 0; i < MAX_PL; ++i)
	{
		if (buf[i] == '1')
			planet[i][DRAWF] = TRUE;
		if (buf[i] == '0')
			planet[i][DRAWF] = FALSE;
	}
}
	
static void config_set(struct cdata *cdata, struct ui *ui, double **planet, char **buffer)
{
	if (cdata->df == FALSE)
	{
		set_timezone(buffer[C_TIMEZONE]);
		memcpy(cdata->timezone, buffer[C_TIMEZONE], strlen(buffer[C_TIMEZONE]) + 1);
	}
	memcpy(ui->conf_timezone, buffer[C_TIMEZONE], strlen(buffer[C_TIMEZONE]) + 1);
	
	planet_defaults(planet, buffer[C_FIXED]);
	
	ui->conf_dlat = estrtod(buffer[C_LATITUDE], 0);
	if (cdata->df == FALSE)
		cdata->dlat = estrtod(buffer[C_LATITUDE], 0);
	
	ui->conf_dlon = estrtod(buffer[C_LONGITUDE], 0);
	if (cdata->df == FALSE)
		cdata->dlon = estrtod(buffer[C_LONGITUDE], 0);
	
	ui->conf_hsys = estrtol(buffer[C_HSYS], 87);
	if (ui->conf_hsys<= 0)
		ui->conf_hsys = 87;
	if (cdata->df == FALSE)
		cdata->hsys = ui->conf_hsys;
	
	ui->aspect_trig = estrtol(buffer[C_ASP], 0);
	
	ui->lht = estrtol(buffer[C_SIZE], 0);
}

void config_init(struct cdata *cdata, struct ui *ui, double **planet)
{
	char path[MAXPATH] = {0};
	path_check(path, "config");
	if (access(path, F_OK) == -1)
		return;
	
	char **buffer = ecalloc(C_NULL, sizeof *buffer);
	for (int i = C_TIMEZONE; i < C_NULL; ++i)
		buffer[i] = ecalloc(MAXBUF ,sizeof *buffer[i]);
	config_parse(buffer);
	config_set(cdata, ui, planet, buffer);
	for (int i = C_TIMEZONE; i < C_NULL; ++i)
		free(buffer[i]);
	free(buffer);
}

static void config_write(char **buffer)
{
	char config_path[MAXPATH] = {0};
	path_check(config_path, "config");
	
	FILE *ifp = fopen(config_path, "w");
	if (!ifp)
		ERR_EXIT("ERR: set_current ifp");
		
	fprintf(ifp, "%s\n%s\n%s\n%s\n%s\n%s\n%s\n",
		buffer[C_TIMEZONE],
		buffer[C_LATITUDE],
		buffer[C_LONGITUDE],
		buffer[C_HSYS],
		buffer[C_FIXED],
		buffer[C_ASP],
		buffer[C_SIZE]);
		
	fclose(ifp);
}

static void set_current(FIELD **field, struct cdata *cdata)
{
	char buf[MAXBUF] = {0};
	
	set_field_buffer(field[C_TIMEZONE], 0, cdata->timezone);
	
	snprintf(buf, sizeof buf, "%f", cdata->dlat);
	set_field_buffer(field[C_LATITUDE], 0, buf);
	
	snprintf(buf, sizeof buf, "%f", cdata->dlon);
	set_field_buffer(field[C_LONGITUDE], 0, buf);
}

static void button_toggle(FIELD **field, int idx, int *trig)
{
	if (*trig)
	{
		set_field_buffer(field[idx], 0, "off");
		set_field_back(field[idx], COLOR_PAIR (FIRE) | A_REVERSE);
	}
	else
	{
		set_field_buffer(field[idx], 0, "on ");
		set_field_back(field[idx], COLOR_PAIR (EARTH) | A_REVERSE);
	}
}

static void print_house(FIELD **field, struct cdata *cdata, struct ui *ui, int hs)
{
	set_field_buffer(field[C_HSYS], 0, "[ choose ]");
	house_idx(cdata, ui, hs);
	mvwprintw(ui->config_win, 9, 28, "                ");
	wattron(ui->config_win, A_UNDERLINE);
	mvwprintw(ui->config_win, 9, 28, "%s", ui->sym.hname[cdata->hidx]);
	wattroff(ui->config_win, A_UNDERLINE);
}

struct side {
	const char *names[MAX_STAR];
	int count;
	ITEM *items[MAX_STAR+1];
	MENU *menu;
	WINDOW *win, *sub;
};

static void rebuild(struct side *s, const char *head)
{
	if (s->menu)
	{
		unpost_menu(s->menu);
		free_menu(s->menu);
		for (int i = 0; s->items[i]; i++)
			free_item(s->items[i]);
	}
	
	for (int i = 0; i < s->count; i++)
		s->items[i] = new_item(s->names[i], "");
	s->items[s->count] = NULL;
	
	werase(s->win);
	box(s->win, 0, 0);

	s->menu = new_menu(s->items);
	set_menu_win(s->menu, s->win);
	set_menu_sub(s->menu, s->sub);
	set_menu_format(s->menu, 16, 1);
	set_menu_mark(s->menu, "> ");
	mvwprintw(s->win, 1, 1, "%s", head);
	mvwhline(s->win, 2, 1, ACS_HLINE, 18);
	post_menu(s->menu);
	
	wrefresh(s->win);
}

static void fixedstar_menu(struct ui *ui, double **planet, char *buffer)
{
	struct side left = {0}, right = {0};
	int a = 0;
	
	int header = 4;
	int win_h = 20;
	int win_w = 20;
	
	int y = (LINES - win_h) - CWINY;
	int x = (COLS - win_w * 2);
	
	const char *lhead = "enabled";
	const char *rhead = "disabled";
	
	for (int i = 0; i < PLLIM; ++i)
		buffer[i] = '1';
	
	for (int i = PLLIM; i < MAX_PL; ++i)
	{
		if (planet[i][DRAWF] == FALSE)
		{
			buffer[i] = '0';
			right.names[right.count++] = ui->sym.pl_sym[i];
		}
		else
		{
			buffer[i] = '1';
			left.names[left.count++] = ui->sym.pl_sym[i];
		}
	}
	
	right.win = newwin(win_h, win_w, y, x+ win_w);
	left.win = newwin(win_h, win_w, y, x);
	
	right.sub = derwin(right.win, win_h - header, win_w - 2, 3, 1);
	left.sub = derwin(left.win, win_h - header, win_w - 2, 3, 1);
	
	rebuild(&right, rhead);
	rebuild(&left, lhead);
	
	int ch;
	int done = FALSE;
	while (done != TRUE && (ch = wgetch(ui->main_win)))
	{
		if (paste(ui->main_win, ch))
			continue;
		struct side *src = a ? &right : &left;
		struct side *dst = a ? &left : &right;
		
		switch(ch)
		{
			case 'h': case 'l': case KEY_LEFT: case KEY_RIGHT:
				a = !a;
				src = a ? &right : &left;
				pos_menu_cursor(src->menu);
				wrefresh(src->win);
				break;
			case 'k': case KEY_UP:
				menu_driver(src->menu, REQ_UP_ITEM);
				wrefresh(src->win);
				break;
			case 'j': case KEY_DOWN:
				menu_driver(src->menu, REQ_DOWN_ITEM);
				wrefresh(src->win);
				break;
			case ' ':
			{
				ITEM *item = current_item(src->menu);
				
				if (item && dst->count <= MAX_STAR)
				{
					const char *name = item_name(item);
					int pidx = -1;
					
				for (int i = PLLIM; i < MAX_PL; ++i)
					{
						if (strcmp(name, ui->sym.pl_sym[i]) == 0)
						{
							pidx = i;
							break;
						}
					}
					if (pidx >= 0)
						buffer[pidx] = (dst == &right) ? '0' : '1';
						
					dst->names[dst->count++] = name;
					
					for (int i = item_index(item); i < src->count -1; i++)
						src->names[i] = src->names[i+1];
					
					int oidx = item_index(item);
					src->count--;
					rebuild(src, (src == &right) ? rhead : lhead);
					rebuild(dst, (dst == &right) ? rhead : lhead);
					if (src->count > 0)
					{
						int nidx = oidx < src->count ? oidx : src->count - 1;
						set_current_item(src->menu, src->items[nidx]);
						pos_menu_cursor(src->menu);
						wrefresh(src->win);
					}
				}
				break;
			}
			case 'q': case 27: case '\n':
				if (ch == 'q' || ch == '\n' || esc_case(ui->main_win) == TRUE)
					done = TRUE;
				break;
		}
	}
	
	unpost_menu(left.menu);
	unpost_menu(right.menu);
	free_menu(left.menu);
	free_menu(right.menu);
	
	for (int i = 0; left.items[i]; i++)
		free_item(left.items[i]);
	for (int i = 0; right.items[i]; i++)
		free_item(right.items[i]);
		
	werase(left.win);
	werase(right.win);
	wrefresh(left.win);
	wrefresh(right.win);
	delwin(left.sub);
	delwin(right.sub);
	delwin(left.win);
	delwin(right.win);
}

static struct field_spec conf[] = {
	{ C_TIMEZONE,	"timezone:",	30,	0,	14,	FALSE,	NULL },
	{ C_LATITUDE,	"latitude:",	11,	2,	14,	FALSE,	NULL },
	{ C_LONGITUDE,	"longitude:",	11,	4,	14,	FALSE,	NULL },
	{ C_HSYS,		"house sys:",	11,	6,	14,	TRUE,	"[ choose ]" },
	{ C_FIXED,		"fixed stars:",	11,	8,	14,	TRUE,	"[ choose ]" },
	{ C_ASP,		"aspects:",		3,	10,	14,	TRUE,	"on " },
	{ C_SIZE,		"size:",		3,	10,	25,	TRUE,	"on " },
};
	
int config_menu(struct cdata *cdata, struct ui *ui, double **planet)
{
	int ret = 0;
	FIELD *field[C_MAX] = { NULL };
	
	struct field_spec *spec = conf;
	size_t count = ARR_COUNT(conf);
	
	char **buffer = ecalloc(C_NULL, sizeof *buffer);
	for (int i = C_TIMEZONE; i < C_NULL; ++i)
		buffer[i] = ecalloc(MAXBUF ,sizeof *buffer[i]);
		
	ui->config_win = newwin(CWINY, CWINX, CWIN_Y, CWIN_X);
	ui->config_subwin = derwin(ui->config_win, CWINY-4, CWINX-2, 3, 1);
	
	const char *header = "defaults: [tab]fill [space]toggle [enter]set";
	
	mvwin(ui->config_win, (LINES - CWINY), (COLS - CWINX));
	wresize(ui->config_win, CWINY, CWINX);
	mvwprintw(ui->config_win, 1, 1, "%s", header);
	mvwhline(ui->config_win, 2, 1, ACS_HLINE, CWINX - 2);
	box(ui->config_win, 0, 0);
	
	curs_set(1);
	keypad(ui->config_win, TRUE);
	
	FORM *form = make_form(ui->config_win, ui->config_subwin, spec, count, field);
	post_form(form);
	
	for (size_t i = C_TIMEZONE; i < C_SIZE; ++i)
		mvwaddstr(ui->config_win, spec[i].row+3, 1, spec[i].label);
	mvwaddstr(ui->config_win, spec[C_SIZE].row+3, 20, spec[C_SIZE].label);
	button_toggle(field, C_ASP, &ui->aspect_trig);
	button_toggle(field, C_SIZE, &ui->lht);
 
	config_parse(buffer);
	btf(field, buffer);
	
	print_house(field, cdata, ui, ui->conf_hsys);

	set_current_field(form, field[C_HSYS]);
	set_field_back(field[C_HSYS], COLOR_PAIR (M_COLOR) | A_REVERSE);
	pos_form_cursor(form);
	wrefresh(ui->config_win);
	
	int hs = ui->conf_hsys;
	int done = 0, ch = 0;
	while (!done && (ch = wgetch(ui->config_win)))
	{
		if (paste(ui->config_win, ch))
			continue;
		switch (ch)
		{
			case ' ':
				if (current_field(form) == field[C_ASP])
				{
					ui->aspect_trig = !ui->aspect_trig;
					button_toggle(field, C_ASP, &ui->aspect_trig);
				}
				
				else if (current_field(form) == field[C_SIZE])
				{
					ui->lht = !ui->lht;
					button_toggle(field, C_SIZE, &ui->lht);
				}
				
				else if (current_field(form) == field[C_HSYS])
				{
					hs = item_menu("house system", ui->sym.hname, ui->hsys, ARR_COUNT(ui->hsys));
					print_house(field, cdata, ui, hs);
				}
				else if (current_field(form) == field[C_FIXED])
				{
					fixedstar_menu(ui, planet, buffer[C_FIXED]);
					set_current_field(form, field[C_FIXED]);
					pos_form_cursor(form);
					wrefresh(ui->main_win);
					wrefresh(ui->config_win);
				}
				break;
			case 9:
				set_current(field, cdata);
				pos_form_cursor(form);
				break;
			case KEY_DOWN: case ';':
				form_driver(form, REQ_NEXT_FIELD);
				form_driver(form, REQ_END_LINE);
				break;
			case KEY_UP: case '\'':
				form_driver(form, REQ_PREV_FIELD);
				form_driver(form, REQ_END_LINE);
				break;
			case KEY_LEFT:
				form_driver(form, REQ_LEFT_CHAR);
				break;
			case KEY_RIGHT:
				form_driver(form, REQ_RIGHT_CHAR);
				break;
			case KEY_BACKSPACE:
				form_driver(form, REQ_DEL_PREV);
				break;
			case '\\': case '[': case ']': case '\n':
			done = TRUE;
				break;	
			case 27:
				if (esc_case(ui->config_win) == TRUE)
				{
					ret = CANCEL;
					goto cleanup;
				}
				break;
			default:
				form_driver(form, ch);
				break;
		}
		if (current_field(form) == field[C_HSYS])
		{
			set_field_back(field[C_HSYS], COLOR_PAIR (M_COLOR) | A_REVERSE);
			set_field_back(field[C_FIXED], COLOR_PAIR (M_COLOR));
		}
		else if (current_field(form) == field[C_FIXED])
		{
			set_field_back(field[C_FIXED], COLOR_PAIR (M_COLOR) | A_REVERSE);
			set_field_back(field[C_HSYS], COLOR_PAIR (M_COLOR));
		}
		else
		{
			set_field_back(field[C_HSYS], COLOR_PAIR (M_COLOR));
			set_field_back(field[C_FIXED], COLOR_PAIR (M_COLOR));
		}
	
		pos_form_cursor(form);
		box(ui->config_win, 0, 0);
		wrefresh(ui->config_win);
	}
	for(int i = C_TIMEZONE; i < C_ASP; ++i)
	{
		set_current_field(form, field[i]);
		form_driver(form, REQ_VALIDATION);
	}
	ftb(ui, field, buffer);
	snprintf(buffer[C_HSYS], MAXBUF, "%d", hs);
	config_set(cdata, ui, planet, buffer);
	
	config_write(buffer);
	
	cleanup:
	unpost_form(form);
	free_form(form);
	
	for (int i = C_TIMEZONE; i < C_NULL; ++i)
	{
		free_field(field[i]);
		free(buffer[i]);
	}
	delwin(ui->config_win);
	free(buffer);
	
	return ret;
}
