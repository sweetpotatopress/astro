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

#include <strings.h>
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
	
	const char *tod = (gt.tm_hour > 11) ? "PM" : "AM";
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
	FIELD *current = current_field(form);
	int index = field_index(current);
	
	char *buffer = field_buffer(field[index], 0);
	ftrim(current, buffer);
	
	switch(index)
	{
		case CITY:
			break;
		case YEAR:
			cdata->year = estrtol(buffer, 1970);
			break;
		case MONTH:
			mon_cmp(ui, buffer);
			cdata->mon = estrtol(buffer, 1);
			break;
		case DAY: 
			cdata->mday = estrtol(buffer, 1);
			break;
		case HOUR:
			cdata->hour = estrtol(buffer, 12);
			break;
		case MINUTE:
			cdata->min = estrtol(buffer, 0);
			break;
		case SECOND:
			cdata->sec = estrtol(buffer, 0);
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
			cdata->dlat = estrtod(buffer, 0.0);
			break;
		case LONGITUDE:
			cdata->dlon = estrtod(buffer, 0.0);
			break;
		case HOUSESYS:
			break;
		case CALENDAR:
			gregjul(cdata, (strcmp(buffer, "gregorian") == 0) ? SE_GREG_CAL : SE_JUL_CAL);
			break;
	}
}

static struct field_spec input[] = {
	{ CITY,		"city:",		25,	0,	13,	FALSE,	NULL },
	{ YEAR,		"year:",		6,	2,	13,	FALSE,	NULL },
	{ MONTH,	"month:",		4,	4,	13,	FALSE,	NULL },
	{ DAY,		"day:",			3,	6,	13,	FALSE,	NULL },
	{ HOUR,		"hour:",		3,	8,	13,	FALSE,	NULL },
	{ MINUTE,	"minute:",		3,	10, 13,	FALSE,	NULL },
	{ SECOND,	"second:",		3,	12,	13,	FALSE,	NULL },
	{ AMPM,		"am/pm:",		3, 	14,	13,	FALSE,	NULL },
	{ DRAW,		" ",			8,	16,	13,	TRUE,	"[ draw ]" },		
	{ TIMEZONE,	"timezone:",	30,	18,	13,	FALSE,	NULL },
	{ LATITUDE,	"latitude:",	11,	20,	13,	FALSE,	NULL },
	{ LONGITUDE,"longitude:",	11,	22,	13,	FALSE,	NULL },
	{ HOUSESYS,	"house sys:",	11,	24,	13,	TRUE,	"[ choose ]" },
	{ CALENDAR,	"greg/jul:",	9,	26,	13,	TRUE,	"gregorian" }
};

void in_cdata(struct cdata **cdata, struct pxx **pxx, struct ui *ui, double **planet, int **zodiac)
{
	char tmp_city[MAXBUF] = {0};
	char tmp_state[MAXBUF] = {0};
	char tmp_country[MAXBUF] = {0};
	
	snprintf(tmp_city, sizeof tmp_city, "%s", cdata[ui->cc]->city);
	snprintf(tmp_state, sizeof tmp_state, "%s", cdata[ui->cc]->state);
	snprintf(tmp_country, sizeof tmp_country, "%s", cdata[ui->cc]->country);
	
	FIELD *field[FIELDMAX + 1];
	struct field_spec *spec = input;
	size_t count = ARR_COUNT(input);
	
	bool gj = TRUE;
	const char *gn[2] = { "julian", "gregorian" };
		
	mvwin(ui->indat_win, (LINES - IWINY), (COLS - IWINX));
	wresize(ui->indat_win, IWINY, IWINX);
	ui_resize(cdata, pxx, ui, planet, zodiac, TRUE);
	box(ui->indat_win, 0, 0);
	curs_set(1);
	keypad(ui->indat_win, TRUE);	
	
	FORM *form = make_form(ui->indat_win, ui->indat_subwin, spec, count, field);
	post_form(form);
	
	for (size_t i = CITY; i < FIELDMAX; ++i)
		mvwaddstr(ui->indat_win, spec[i].row+1, 1, spec[i].label);
	
	set_current_field(form, field[CITY]);
	wrefresh(ui->indat_win);
	pos_form_cursor(form);
	
	FIELD *current = NULL;
	int index = 0;
	int done = 0, ch = 0;
	while(!done && (ch = wgetch(ui->indat_win)))
	{
		if (paste(ui->indat_win, ch))
			continue;
		current = current_field(form);
		index = field_index(current);
		
		switch (ch)
		{
			 case '\n':
				if (index == CITY)
				{
					form_driver(form, REQ_VALIDATION);
					char *buf = field_buffer(field[CITY], 0);
					ftrim(field[CITY], buf);
					if (city_search(cdata[ui->cc], ui, field, form, buf) == CANCEL)
					{
						set_field_buffer(field[CITY], 0, "");
						break;
					}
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
					done = TRUE;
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
				done = TRUE;
				break;	
			case 27:
				if (esc_case(ui->indat_win) == TRUE)
				{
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
				}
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

