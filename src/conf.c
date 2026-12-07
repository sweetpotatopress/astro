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

#include <form.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <time.h>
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
	snprintf(buffer[C_HSYS], MAXBUF, "%d", ui->conf_hsys);
}

void planet_defaults(double **planet, char *buf)
{
	for (int i = 0; i < SPXXMAX; ++i)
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
	
	char *endptr = NULL;
	double dret;
	long lret;
	errno = 0;

	dret = strtod(buffer[C_LATITUDE], &endptr);
	if (errno != ERANGE)
	{
		ui->conf_dlat = dret;
		if (cdata->df == FALSE)
			cdata->dlat = dret;
	}
	errno = 0;
	
	dret = strtod(buffer[C_LONGITUDE], &endptr);
	if (errno != ERANGE)
	{
		ui->conf_dlon = dret;
		if (cdata->df == FALSE)
			cdata->dlon = dret;
	}
	errno = 0;
	
	lret = strtol(buffer[C_HSYS], &endptr, 10);
	if (errno != ERANGE)
	{
		if (lret == 0)
			lret = 87;
		ui->conf_hsys = (int)lret;
		if (cdata->df == FALSE)
			cdata->hsys = (int)lret;
	}
	errno = 0;
	
	lret = strtol(buffer[C_ASP], &endptr, 10);
	if (errno != ERANGE)
		ui->aspect_trig = (int)lret;
	errno = 0;
	
	lret = strtol(buffer[C_SIZE], &endptr, 10);
	if (errno != ERANGE)
		ui->lht = (int)lret;
	errno = 0;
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

static void config_write(struct cdata *cdata, struct ui *ui, char **buffer)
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

static void field_label(struct ui *ui)
{
	const char *label[] = {
		"timezone",
		"latitude",
		"longitude",
		"house sys",
		"fixed stars",
		"aspect",
		"size",
		NULL };
		
	int y = 3, x = 1;
	
	for (size_t i = C_TIMEZONE; i < C_ASP; ++i, y+=2)
		mvwprintw(ui->config_win, y, x, "%s", label[i]);
	mvwprintw(ui->config_win, y, x, "%s", label[C_ASP]);
	x+= 17;
	mvwprintw(ui->config_win, y, x, "%s", label[C_SIZE]);
	x-= 17;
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

static void print_house(FIELD **field, struct cdata *cdata, struct ui *ui)
{
	set_field_buffer(field[C_HSYS], 0, "[ choose ]");
	house_idx(cdata, ui, ui->conf_hsys);
	mvwprintw(ui->config_win, 9, 28, "                ");
	wattron(ui->config_win, A_UNDERLINE);
	mvwprintw(ui->config_win, 9, 26, "%s", ui->sym.hname[cdata->hidx]);
	wattroff(ui->config_win, A_UNDERLINE);
}

struct side {
	const char *names[FSLIM];
	int count;
	ITEM *items[FSLIM+1];
	MENU *menu;
	WINDOW *win, *sub;
};

static void rebuild(struct side *s, char *head)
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

static void fixed_star_choose(struct ui *ui, double **planet, char *buffer)
{
	struct side left = {0}, right = {0};
	int a = 0;
	
	int header = 4;
	int win_h = 20;
	int win_w = 20;
	
	int y = (LINES - win_h) - CWINY;
	int x = (COLS - win_w * 2);
	
	char *lhead = "active";
	char *rhead = "inactive";
	
	for (int i = 0; i < PLLIM; ++i)
		buffer[i] = '1';
	
	for (int i = PLLIM; i < SPXXMAX; ++i)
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
				
				if (item && dst->count < FSLIM)
				{
					const char *name = item_name(item);
					int pidx = -1;
					
				for (int i = PLLIM; i < SPXXMAX; ++i)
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
	
int config_menu(struct cdata *cdata, struct ui *ui, double **planet)
{
	int ret = 0;
	FIELD *field[C_MAX] = { NULL };
	FORM *form = NULL;
	int sy = 0, sx = 12;
	
	char **buffer = ecalloc(C_NULL, sizeof *buffer);
	for (int i = C_TIMEZONE; i < C_NULL; ++i)
		buffer[i] = ecalloc(MAXBUF ,sizeof *buffer[i]);
		
	ui->config_win = newwin(CWINY, CWINX, CWIN_Y, CWIN_X);
	ui->config_subwin = derwin(ui->config_win, CWINY-4, CWINX-2, 3, 1);
	
	char *header = "conf - [tab]fill [space]toggle [enter]set -";
	
	mvwin(ui->config_win, (LINES - CWINY), (COLS - CWINX));
	wresize(ui->config_win, CWINY, CWINX);
	mvwprintw(ui->config_win, 1, 1, "%s", header);
	mvwhline(ui->config_win, 2, 1, ACS_HLINE, CWINX - 2);
	box(ui->config_win, 0, 0);
	
	curs_set(1);
	keypad(ui->config_win, TRUE);
	
	field[C_TIMEZONE] = new_field(1, 30, sy, sx, 0, 0);
	set_field_back(field[C_TIMEZONE], COLOR_PAIR (M_COLOR) | A_UNDERLINE);
	field_opts_off(field[C_TIMEZONE], O_STATIC);
	field_opts_off(field[C_TIMEZONE], O_AUTOSKIP);
	sy += 2;
	
	field[C_LATITUDE] = new_field(1, 11, sy, sx, 0, 0);
	set_field_back(field[C_LATITUDE], COLOR_PAIR (M_COLOR) | A_UNDERLINE);
	set_field_type(field[C_LATITUDE], TYPE_NUMERIC, 5, -90.0, 90.0);
	field_opts_off(field[C_LATITUDE], O_AUTOSKIP);
	sy+= 2;
	
	field[C_LONGITUDE] = new_field(1, 11, sy, sx, 0, 0);
	set_field_back(field[C_LONGITUDE], COLOR_PAIR (M_COLOR) | A_UNDERLINE);
	set_field_type(field[C_LONGITUDE], TYPE_NUMERIC, 5, -180.0, 180.0);
	field_opts_off(field[C_LONGITUDE], O_AUTOSKIP);
	sy+= 2;
	
	field[C_HSYS] = new_field(1, 11, sy, sx, 0, 0);
	field_opts_off(field[C_HSYS], O_EDIT);
	sy+= 2;
	
	field[C_FIXED] = new_field(1, 11, sy, sx, 0, 0);
	field_opts_off(field[C_FIXED], O_EDIT);
	sy+= 2;
	
	field[C_ASP] = new_field(1, 3, sy, sx, 0, 0);
	button_toggle(field, C_ASP, &ui->aspect_trig);
	field_opts_off(field[C_ASP], O_EDIT);
	
	sx += 9;
	field[C_SIZE] = new_field(1, 3, sy, sx, 0, 0);
	button_toggle(field, C_SIZE, &ui->lht);
	field_opts_off(field[C_SIZE], O_EDIT);
	sx -= 9;
	
	field[C_NULL] = NULL;

	form = new_form(field);
	set_form_win(form, ui->config_win);
	set_form_sub(form, ui->config_subwin);
	
	post_form(form);
    field_label(ui);
    
	config_parse(buffer);
	btf(field, buffer);
	
	set_field_buffer(field[C_FIXED], 0, "[ choose ]");
	print_house(field, cdata, ui);

	set_current_field(form, field[C_HSYS]);
	set_field_back(field[C_HSYS], COLOR_PAIR (M_COLOR) | A_REVERSE);
	pos_form_cursor(form);

	wrefresh(ui->config_win);
	
	int done = 0, ch = 0;
	while (!done && (ch = wgetch(ui->config_win)))
	{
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
					ui->conf_hsys = item_menu("house system", ui->sym.hname, ui->hsys, ARR_COUNT(ui->hsys));
					print_house(field, cdata, ui);
				}
				else if (current_field(form) == field[C_FIXED])
				{
					fixed_star_choose(ui, planet, buffer[C_FIXED]);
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
			done = 1;
				break;	
				
			case 27:
				ret = CANCEL;
				goto cleanup;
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
	config_set(cdata, ui, planet, buffer);
	
	config_write(cdata, ui, buffer);
	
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
