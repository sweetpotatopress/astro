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
#include <strings.h>
#include <form.h>
#include <errno.h>
#include <time.h>
#include "swephexp.h"
#include "astro.h"
#include "ui.h"

static void setfield_localtime(FIELD *field[], struct cdata *cdata)
{
	char buff[MAXBUF] = {0};
	if ((setenv("TZ", cdata->timezone, 1) != 0))
		return;
	tzset();
	
	struct tm gt;
		
	time_t now = time(NULL);
	localtime_r(&now, &gt);
	
	char *tod = (gt.tm_hour > 11) ? "PM" : "AM";
	int th = time_format(gt.tm_hour);
	
	set_field_buffer(field[AMPM], 0, tod);
	
	snprintf(buff, sizeof(buff), "%d", gt.tm_year+1900);
	set_field_buffer(field[YEAR], 0, buff);
	
	snprintf(buff, sizeof(buff), "%d", gt.tm_mon + 1);
	set_field_buffer(field[MONTH], 0, buff);
	
	snprintf(buff, sizeof(buff), "%d", gt.tm_mday);
	set_field_buffer(field[DAY], 0, buff);
	
	snprintf(buff, sizeof(buff), "%d", th);
	set_field_buffer(field[HOUR], 0, buff);
	
	snprintf(buff, sizeof(buff), "%d", gt.tm_min);
	set_field_buffer(field[MINUTE], 0, buff);
	
	snprintf(buff, sizeof(buff), "%d", gt.tm_sec);
	set_field_buffer(field[SECOND], 0, buff);
}

static void mon_cmp(struct ui *ui, char *buffer)
{
	for (int i = 1; i <= 12; ++i)
	{
		if ((strcmp(ui->sym.month[i], buffer)) == 0)
			snprintf(buffer, MAXBUF, "%d", i);
	}
}

static void field_to_member (struct cdata *cdata, struct ui *ui, FORM *form, FIELD *field[])
{
	char *endptr = NULL;
	long iret;
	double dret;
	errno = 0;
	
	FIELD *current = current_field(form);
	int index = field_index(current);
	
	char buffer[MAXBUF] = {0};
	char *f = field_buffer(current, 0);
	int len = 0;
	field_info(current, NULL, &len, NULL, NULL, NULL, NULL);
	
	if (len <= 0)
		buffer[0] = '\0';
	
	memcpy(buffer, f, (size_t)len);
	
	while(len > 0 && buffer[len - 1] == ' ')
		--len;
	buffer[len] = '\0';
	
	switch(index)
	{
		case CITY:
			city_search(cdata, ui, field, form, buffer);
			touchwin(ui->main_win);
			wnoutrefresh(ui->main_win);
			if (ui->left_trig > 0)
				top_panel(ui->left_panel);
			update_panels();
			doupdate();
			
			break;
			
		case YEAR:
			iret = strtol(buffer, &endptr, 10);
			if (errno != ERANGE)
				cdata->year = (int)iret;
			else
				cdata->year = 1970;
			break;
			
		case MONTH:
			mon_cmp(ui, buffer);
			iret = strtol(buffer, &endptr, 10);
			if (errno != ERANGE && iret != -1)
				cdata->mon = (int)iret;
			else
				cdata->mon = 1;
			break;
			
		case DAY: 
			iret = strtol(buffer, &endptr, 10);
			if (errno != ERANGE && iret != -1)
				cdata->mday = (int)iret;
			else
				cdata->mday = 1;
			break;
			
		case HOUR:
			iret = strtol(buffer, &endptr, 10);
			if (errno != ERANGE && iret != -1 && iret <= 12) 
				cdata->hour = (int)iret;
			else
				cdata->hour = 1;
			break;
			
		case MINUTE:
			iret = strtol(buffer, &endptr, 10);
			if (errno != ERANGE && iret != -1)
				cdata->min = (int)iret;
			else
				cdata->min = 1;
			break;
			
		case SECOND:
			iret = strtol(buffer, &endptr, 10);
			if (errno != ERANGE && iret != -1)
				cdata->sec = (int)iret;
			else
				cdata->sec = 1;
			break;
		
		case AMPM:
			if ((!strcasecmp(buffer, "p") || !strcasecmp(buffer, "pm"))
			&& cdata->hour != 12)
				cdata->hour += 12;
			if (cdata->hour >= 24)
				cdata->hour = 0;
			break;
			
		case TIMEZONE:
			set_timezone(buffer);
			memcpy(cdata->timezone, buffer, strlen(buffer) + 1);
			break;
			
		case LATITUDE:
			dret = strtod(buffer, &endptr);
			if (errno != ERANGE)
				cdata->dlat = dret;
			else
				cdata->dlat = 0.0;
			break;
			
		case LONGITUDE:
			dret = strtod(buffer, &endptr);
			if (errno != ERANGE)
				cdata->dlon = dret;
			else
				cdata->dlon = 0.0;
			break;
		
		case HOUSESYS:
			break;
		case CALENDAR:
			cdata->gflag = (strcmp(buffer, "gregorian") == 0) ? SE_GREG_CAL : SE_JUL_CAL;
			break;
	}
}

static void field_label(struct ui *ui)
{
	const char *label[] = {
		"city search:",
		"year:",
		"month:",
		"day:",
		"hour:",
		"minute:",
		"second:",
		"am/pm:",
		" ",
		"timezone:",
		"latitude:",
		"longitude:",
		"house sys:",
		"greg/jul:",
		NULL };
		
	int y = 1, x = 1;
	for (size_t i = CITY; i < FIELDMAX; ++i, y += 2)
		mvwprintw(ui->indat_win, y, x, "%s", label[i]);
}

void in_cdata(struct cdata **cdata, struct pxx **pxx, struct ui *ui, double **planet, int **zodiac)
{
	char tmp_city[MAXBUF] = {0};
	char tmp_state[MAXBUF] = {0};
	char tmp_country[MAXBUF] = {0};
	
	snprintf(tmp_city, sizeof tmp_city, "%s", cdata[ui->cc]->city);
	snprintf(tmp_state, sizeof tmp_state, "%s", cdata[ui->cc]->state);
	snprintf(tmp_country, sizeof tmp_country, "%s", cdata[ui->cc]->country);
	
	FIELD *field[FIELDMAX + 1];
	FORM *form;
	int starty = 0, startx = 13;
	
	mvwin(ui->indat_win, (LINES - IWINY), (COLS - IWINX));
	wresize(ui->indat_win, IWINY, IWINX);
	ui_resize(cdata, pxx, ui, planet, zodiac, TRUE);
	box(ui->indat_win, 0, 0);
	
	curs_set(1);
	
	keypad(ui->indat_win, TRUE);	
	
	field[CITY] = new_field(1, 25, starty, startx, 0, 0);
	set_field_back(field[CITY], COLOR_PAIR (M_COLOR) | A_UNDERLINE);
	field_opts_off(field[CITY], O_STATIC);
	field_opts_off(field[CITY], O_AUTOSKIP);
	starty += 2;
	
	field[YEAR] = new_field(1, 6, starty, startx, 0, 0);
	set_field_back(field[YEAR], COLOR_PAIR (M_COLOR) | A_UNDERLINE);
	set_field_type(field[YEAR], TYPE_INTEGER, 0, MIN_YEAR, MAX_YEAR);
	field_opts_off(field[YEAR], O_AUTOSKIP);
	starty += 2;
	
	field[MONTH] = new_field(1, 4, starty, startx, 0, 0);
	set_field_back(field[MONTH], COLOR_PAIR (M_COLOR) | A_UNDERLINE);
	field_opts_off(field[MONTH], O_AUTOSKIP);
	starty += 2;
	
	field[DAY] = new_field(1, 3, starty, startx, 0, 0);
	set_field_back(field[DAY], COLOR_PAIR (M_COLOR) | A_UNDERLINE);
	set_field_type(field[DAY], TYPE_INTEGER, 0, 1, 31);
	field_opts_off(field[DAY], O_AUTOSKIP);
	starty += 2;
	
	field[HOUR] = new_field(1, 3, starty, startx, 0, 0);
	set_field_back(field[HOUR], COLOR_PAIR (M_COLOR) | A_UNDERLINE);
	set_field_type(field[HOUR], TYPE_INTEGER, 0, 0, 24);
	field_opts_off(field[HOUR], O_AUTOSKIP);
	starty+= 2;
	
	field[MINUTE] = new_field(1, 3, starty, startx, 0, 0);
	set_field_back(field[MINUTE], COLOR_PAIR (M_COLOR) | A_UNDERLINE);
	set_field_type(field[MINUTE], TYPE_INTEGER, 0, 0, 59);
	field_opts_off(field[MINUTE], O_AUTOSKIP);
	starty+= 2;
	
	field[SECOND] = new_field(1, 3, starty, startx, 0, 0);
	set_field_back(field[SECOND], COLOR_PAIR (M_COLOR) | A_UNDERLINE);
	set_field_type(field[SECOND], TYPE_INTEGER, 0, 0, 59);
	field_opts_off(field[SECOND], O_AUTOSKIP);
	starty+= 2;
	
	field[AMPM] = new_field(1, 3, starty, startx, 0, 0);
	set_field_back(field[AMPM], COLOR_PAIR (M_COLOR) | A_UNDERLINE);
	set_field_type(field[AMPM], TYPE_ALPHA, 0);
	field_opts_off(field[AMPM], O_AUTOSKIP);
	starty+= 2;
	
	field[DRAW] = new_field(1, 8, starty, startx, 0, 0);
	set_field_buffer(field[DRAW], 0, "[ draw ]");
	field_opts_off(field[DRAW], O_EDIT);
	starty += 2;
	
	field[TIMEZONE] = new_field(1, 30, starty, startx, 0, 0);
	set_field_back(field[TIMEZONE], COLOR_PAIR (M_COLOR) | A_UNDERLINE);
	field_opts_off(field[TIMEZONE], O_STATIC);
	field_opts_off(field[TIMEZONE], O_AUTOSKIP);
	starty += 2;
	
	field[LATITUDE] = new_field(1, 11, starty, startx, 0, 0);
	set_field_back(field[LATITUDE], COLOR_PAIR (M_COLOR) | A_UNDERLINE);
	set_field_type(field[LATITUDE], TYPE_NUMERIC, 5, -90.0, 90.0);
	field_opts_off(field[LATITUDE], O_AUTOSKIP);
	starty+= 2;
	
	field[LONGITUDE] = new_field(1, 11, starty, startx, 0, 0);
	set_field_back(field[LONGITUDE], COLOR_PAIR (M_COLOR) | A_UNDERLINE);
	set_field_type(field[LONGITUDE], TYPE_NUMERIC, 5, -180.0, 180.0);
	field_opts_off(field[LONGITUDE], O_AUTOSKIP);
	starty+= 2;
	
	field[HOUSESYS] = new_field(1, 11, starty, startx, 0, 0);
	set_field_buffer(field[HOUSESYS], 0, "[ choose ]");
	field_opts_off(field[HOUSESYS], O_EDIT);
	starty+= 2;
	
	field[CALENDAR] = new_field(1, 9, starty, startx, 0, 0);
	bool gj = TRUE;
	char *gn[2] = { "julian", "gregorian" };
	set_field_back(field[CALENDAR], COLOR_PAIR (M_COLOR) | A_UNDERLINE);
	set_field_buffer(field[CALENDAR], 0, gn[gj]);
	field_opts_off(field[CALENDAR], O_EDIT);

	field[FIELDMAX] = NULL;

	form = new_form(field);
	set_form_win(form, ui->indat_win);
	set_form_sub(form, ui->indat_subwin);
	
	post_form(form);
	
	set_current_field(form, field[CITY]);
	
	field_label(ui);
	wrefresh(ui->indat_win);
	pos_form_cursor(form);
	
	FIELD *current = NULL;
	int index = 0;
	int cdata_entry = 0, ch = 0;
	while(!cdata_entry && (ch = wgetch(ui->indat_win)))
	{
		current = current_field(form);
		index = field_index(current);
		
		switch (ch)
		{
			 case '\n':
				if (index == CITY)
				{
					form_driver(form, REQ_VALIDATION);
					field_to_member(cdata[ui->cc], ui, form, field);
				}
				if (index == HOUSESYS)
				{
					cdata[ui->cc]->hsys = item_menu("house system", ui->sym.hname, ui->hsys, ARR_COUNT(ui->hsys));
					house_idx(cdata[ui->cc], ui, cdata[ui->cc]->hsys);
					mvwprintw(ui->indat_subwin, 24, 24, ": %s", ui->sym.hname[cdata[ui->cc]->hidx]);
				}
				if (index == DRAW)
				{
					memset(cdata[ui->cc]->chart_name, 0, MAXBUF);
					cdata_entry = 1;
					break;
				}
				if (index == CALENDAR)
				{
					gj = !gj;
					set_field_buffer(field[CALENDAR], 0, gn[gj]);
					break;
				}
	
				form_driver(form, REQ_NEXT_FIELD);
				form_driver(form, REQ_END_LINE);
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
			
			case KEY_F(1):
				for (int i = 0; i < FIELDMAX; i++)
				{
					set_current_field(form, field[i]);
					form_driver(form, REQ_CLR_FIELD);
				}
				set_current_field(form, field[CITY]);
				break;
				
			case 9: // tab
				setfield_localtime(field, cdata[ui->cc]);
				break;
				
			case '\\': case '[': case ']':
				memset(cdata[ui->cc]->chart_name, 0, MAXBUF);
				cdata[ui->cc]->isdst = -1;
				cdata_entry = 1;
				break;	
				
			case 27:
				unpost_form(form);
				free_form(form);
				for (int i = CITY; i < FIELDMAX; ++i)
					free_field(field[i]);
				delwin(ui->indat_win);
				snprintf(cdata[ui->cc]->city, sizeof tmp_city, "%s", tmp_city);
				snprintf(cdata[ui->cc]->state, sizeof tmp_state, "%s", tmp_state);
				snprintf(cdata[ui->cc]->country, sizeof tmp_country, "%s", tmp_country);
				ui_resize(cdata, pxx, ui, planet, zodiac, FALSE);
				return;
				break;
				
			default:
				form_driver(form, ch);
				break;
		}
		current = current_field(form);
		index = field_index(current);
		
		if (index == DRAW)
			set_field_back(field[DRAW], COLOR_PAIR (M_COLOR) | A_REVERSE);
		else
			set_field_back(field[DRAW], COLOR_PAIR (M_COLOR));
		if (index == HOUSESYS)
			set_field_back(field[HOUSESYS], COLOR_PAIR (M_COLOR) | A_REVERSE);
		else
			set_field_back(field[HOUSESYS], COLOR_PAIR (M_COLOR));
		if (index == CALENDAR)
			set_field_back(field[CALENDAR], COLOR_PAIR (M_COLOR) | A_REVERSE);
		else
			set_field_back(field[CALENDAR], COLOR_PAIR (M_COLOR) | A_UNDERLINE);
			
		pos_form_cursor(form);
		box(ui->indat_win, 0, 0);
		wrefresh(ui->indat_win);
	}
	for (int i = 1; i < FIELDMAX; i++)
	{
		set_current_field(form, field[i]);
		form_driver(form, REQ_VALIDATION);
		field_to_member(cdata[ui->cc], ui, form, field);
	}

	unpost_form(form);
	werase(ui->indat_win);
	wrefresh(ui->indat_win);
	free_form(form);
	
	for (int i = CITY; i < FIELDMAX; ++i)
		free_field(field[i]);
	ui_resize(cdata, pxx, ui, planet, zodiac, FALSE);
	delwin(ui->indat_win);
}

