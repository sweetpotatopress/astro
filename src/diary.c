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

#include <dirent.h>
#include <sys/stat.h>
#include <stdlib.h>
#include "swephexp.h"
#include "astro.h"
#include "ui.h"

static const char *file_extension = ".md";

static void diary_path(char *full_path, int year, int mon, int mday)
{
	char filename[12] = {0};
	int n = snprintf(filename, 12, "%02d%s", mday, file_extension);
	if (n > 12)
		ERR_EXIT("ERR: diary filename too long");
	
	char path[MAXPATH] = {0};
	path_check(path, "diary");
	
	char year_path[MAXPATH] = {0};
	n = snprintf(year_path, MAXPATH, "%s/%d", path, year);
	if (n > MAXPATH)
		ERR_EXIT("ERR: diary.c year_path too long");
	
	if (access(year_path, R_OK) == -1)
		if (mkdir(year_path, 0755) == -1)
			ERR_EXIT("ERR: year_path mkdir");
			
	char mon_path[MAXPATH] = {0};
	n = snprintf(mon_path, MAXPATH, "%s/%02d", year_path, mon);
	if (n > MAXPATH)
		ERR_EXIT("ERR: mon_path too long");
		
	if (access(mon_path, R_OK) == -1)
		if (mkdir(mon_path, 0755) == -1)
			ERR_EXIT("ERR: mon path mkdir");
		
	n = snprintf(full_path, MAXPATH, "%s/%s", mon_path, filename);
	if (n > MAXPATH)
		ERR_EXIT("ERR: diary.c full_path too long");
}

static void save_diary(struct cdata *cdata, struct ui *ui, size_t size)
{
	size_t i = 0;
	for (; ui->pad.buf1[i] != '\0' && isspace((unsigned char)ui->pad.buf1[i]); ++i)
		;
	if (i == size || ui->pad.buf1[i] == '\0')
		return;
		
	struct cdata time = {0};
	set_timezone(ui->conf_timezone);
	set_localtime(&time);
	set_timezone(cdata->timezone);
	
	const char *tod = (time.hour > 11) ? "PM" : "AM";
	int th = time_format(time.hour);
	
	char full_path[MAXPATH] = {0};
	diary_path(full_path, time.year, time.mon, time.mday);

	char header[MAXBUF] = {0};
	if (access(full_path, R_OK) == -1)
		snprintf(header, MAXBUF, "%s,%s,%s,%d,%d,%d,%d,%d,%d,%s,%f,%f,%d,%d\n- - - - - - -\n%02d:%02d:%02d%s",
		cdata->city, cdata->state, cdata->country,
		time.year, time.mon, time.mday,
		time.hour, time.min, time.sec, 
		ui->conf_timezone, ui->conf_dlat, ui->conf_dlon, ui->conf_hsys, SE_GREG_CAL,
		th, time.min, time.sec, tod);
	else
		snprintf(header, MAXBUF, "%02d:%02d:%02d%s", th, time.min, time.sec, tod);
	const char *footer = "\n- - - - - - -";
	
	FILE *fp = fopen(full_path, "a");
	if (!fp)
		ERR_EXIT("ERR: diary fopen");

	fprintf(fp, "%s\n%s%s\n", header, ui->pad.buf1, footer);
		
	fclose(fp);
}

struct ct {
	int hour;
	int min;
	int sec;
	int y;
};

static int diary_to_pad(struct ui *ui, struct ct **ct, char *path)
{
	FILE *fp;
	size_t bm = PLINE;
	char *buf = NULL;
	int ly = 1;

	fp = fopen(path, "r");
	if (!fp)
		ERR_EXIT("ERR: read_diary fopen");
	ssize_t n;
	
	char *cp = path;
	for (int i = 0; i < 3; ++i, ++cp)
		cp = strchr(cp, '/');
	cp--;
	
	mvwprintw(ui->pad.pad, 0, 0, "%.*s", PCOL, cp);

	int hour, min, sec;
	char ampm[3];
	
	int c = 0;
	n = getline(&buf, &bm, fp);
	while ((n = getline(&buf, &bm, fp)) != -1)
	{
		mvwprintw(ui->pad.pad, ly, 0, "%s", buf);
			
		if (sscanf(buf, "%2d:%2d:%2d%2s", &hour, &min, &sec, ampm) == 4) 
		{
			string_color(ui->pad.pad, ly, 0, buf, WATER);
		    if (strcmp(ampm, "PM") == 0 && hour < 12)
		        hour += 12;
		    else if (strcmp(ampm, "AM") == 0 && hour == 12)
		        hour = 0;
		        
		    ct[c]->hour = hour;
		    ct[c]->min = min;
		    ct[c]->sec = sec;
		    ct[c]->y = ly;
		    c++;
		}
			
		ly++;
		if (ly == PLINE)
			wresize(ui->pad.pad, (int)bm, PCOL);
	}
	free(buf);
	fclose(fp);
	return c-1;
}

static void dir_date(struct cdata *cdata, char *cp, char buf[3][8])
{
	char *p;
	for (int i = 0; i < 3; ++i)
	{
		p = strrchr(cp, '/');
		memcpy(buf[i], p, strlen(p) + 1);
		*p = '\0';
	}
	snprintf(cdata->chart_name, MAXBUF, "%d/%02d/%02d%s",
	estrtol(buf[2]+1, 1970), estrtol(buf[1]+1, 1), estrtol(buf[0]+1, 1), file_extension);
}

static bool next_page(struct cdata *cdata, struct ui *ui, char *path, struct ct **ct, int *c, int *cm, int *y, int sign)
{
	char cp[MAXPATH];
	memcpy(cp, path, MAXPATH);
	char buf[3][8] = {0};
	dir_date(cdata, cp, buf);

	int day = estrtol(buf[0]+1, 1) + sign;
	int month = estrtol(buf[1]+1, 1);
	int year = estrtol(buf[2]+1, 1970); 
	int base = year;
	
	char np[MAXPATH];
	while(TRUE)
	{
		int n = snprintf(np, MAXPATH, "%s/%d/%02d/%02d%s", cp, year, month, day, file_extension);
		if (n > MAXPATH)
			ERR_EXIT("ERR: diary.c next_page snprintf");
			
		if (access(np, R_OK) == 0)
			break;
			
		day += sign;
		if (day < 1)
		{
			day = 31;
			month += sign;
		}
		else if (day > 31)
		{
			day = 1;
			month += sign;
		}
		
		if (month < 1)
		{
			month = 12;
			year += sign;
		}
		else if (month > 12)
		{
			month = 1;
			year += sign;
		}
		if (abs(year - base) > 7)
			break;
	}
		
	if (access(np, R_OK) == 0)
	{
		werase(ui->pad.pad);
		memcpy(path, np, MAXPATH);
		snprintf(cdata->chart_name, MAXBUF, "%d/%02d/%02d%s", year, month, day, file_extension);
		*cm = diary_to_pad(ui, ct, path);
		*c = 0;
		*y = ct[0]->y;
		if (sign < 0)
		{
			*c = *cm;
			*y = ct[*cm]->y;
		}
		
		center_pad(ui, *y);
	
		load_chart_data(cdata, path);
		return TRUE;
	}
	return FALSE;
}

static void next_entry(struct cdata *cdata, struct ui *ui, char *path, struct ct **ct, int *c, int *cm, int *y, int sign)
{
	bool f = FALSE;
	int dif;
	*c += sign;
	if (*c > *cm)
	{
		*c = *cm;
		f = next_page(cdata, ui, path, ct, c, cm, y, sign);
	}
	else if (*c < 0)
	{
		*c = 0;
		f = next_page(cdata, ui, path, ct, c, cm, y, sign);
	}
	
	if (sign > 0)
	{
		dif = LINES * 3/4;
		*y = ct[*c]->y;
		while(*y+dif > ui->bl)
			down_pad(ui);
	}
	else if (sign < 0)
	{
		dif = LINES / 4;
		if (f == TRUE)
			dif = LINES * 3/4;
		*y = ct[*c]->y;	
		int tmp = *y;
		if (f == TRUE)
			tmp += dif;
		else
			tmp -= dif;
		if (tmp < 0)
			tmp = 0;
		if (f == TRUE)
		{
			while(*y+dif > ui->bl)
				down_pad(ui);
		}
		else
		{
			while(tmp < ui->tl)
				up_pad(ui);
		}
	}
	cdata->hour = ct[*c]->hour;
	cdata->min = ct[*c]->min;
	cdata->sec = ct[*c]->sec;
}

static void free_ct(struct ct **ct, size_t n)
{
	for (size_t i = 0; i < n; ++i)
		free(ct[i]);
	free(ct);
}

static void diary_set_name(struct cdata *cdata, char *path)
{
	char cp[MAXPATH];
	memcpy(cp, path, MAXPATH);
	char buf[3][8] = {0};
	dir_date(cdata, cp, buf);
}

static void diary_read(struct cdata **cdata, struct pxx **pxx, struct ui *ui, double **planet, int **zodiac)
{
	size_t ent_max = 1024;	
	
	struct ct **ct = ecalloc(ent_max, sizeof(*ct));
	for (size_t i = 0; i < ent_max; ++i)
		ct[i] = ecalloc(1, sizeof(*ct[i]));
	
	char path[MAXPATH];
	path_check(path, "diary");
	
	print_fb(cdata, pxx, ui, planet, zodiac, path, "/diary", "load", LOAD, FALSE);
	if (ui->fb_cancel == TRUE)
	{
		ui->fb_cancel = FALSE;
		free_ct(ct, ent_max);
		return;
	}
	init_pad(ui, LARGE_PAD_Y, LARGE_PAD_SCR_H);
	diary_set_name(cdata[ui->cc], path);

	int cm = diary_to_pad(ui, ct, path);	
	
	int c = 0;
	int y = ct[0]->y;
	
	wmove(ui->pad.pad, y, 0);
	
	wheel_arrange(cdata, pxx, ui, planet, zodiac, WATER, "diary");
	wnoutrefresh(ui->main_win);
	pad_refresh(ui);
	doupdate();
	curs_set(1);

	int ch;
	bool done = FALSE;
	while (!done && (ch = wgetch(ui->pad.pad)) != ERR)
	{
		if (paste(ui->pad.pad, ch))
			continue;
		center_pad(ui, y);
	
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
			case 'l':
				next_entry(cdata[ui->cc], ui, path, ct, &c, &cm, &y, 1);
				wheel_arrange(cdata, pxx, ui, planet, zodiac, WATER, "diary");
				break;
			case 'h':
				next_entry(cdata[ui->cc], ui, path, ct, &c, &cm, &y, -1);
				wheel_arrange(cdata, pxx, ui, planet, zodiac, WATER, "diary");
				break;
			case KEY_DOWN: case 'j':
				down_line(&y);
				break;
			case KEY_UP: case 'k':
				up_line(&y);
				break;
			case 'J':
			{
				char op[MAXPATH];
				memcpy(op, path, MAXPATH);
				
				path_check(path, "diary");
				cp_struct(cdata[CPWHEEL], cdata[ui->cc]);
				print_fb(cdata, pxx, ui, planet, zodiac, path, "/diary", "load", LOAD, FALSE);
				if (ui->fb_cancel == TRUE)
				{
					ui->fb_cancel = FALSE;
					memcpy(path, op, MAXPATH);
					cp_struct(cdata[ui->cc], cdata[CPWHEEL]);
					cm = diary_to_pad(ui, ct, path);
					load_chart_data(cdata[ui->cc], path);
					wheel_arrange(cdata, pxx, ui, planet, zodiac, WATER, "diary");
					break;
				}
				delwin(ui->pad.pad);
				ui->pad.pad = NULL;
				init_pad(ui, LARGE_PAD_Y, LARGE_PAD_SCR_H);
				diary_set_name(cdata[ui->cc], path);
				cm = diary_to_pad(ui, ct, path);
				break;
			}	
			case '\n':
				down_line(&y);
				break;
			case 'q':
				done = TRUE;
				break;
			case 27:
				if (esc_case(ui->pad.pad) == TRUE)
					done = TRUE;
				break;
		}

		wmove(ui->pad.pad, y, 0);
		wheel_arrange(cdata, pxx, ui, planet, zodiac, WATER, "diary");
		curs_set(1);
		pad_refresh(ui);
		doupdate();
		enanosleep(10);
		flushinp();
	}
	curs_set(0);
	
	for (size_t i = 0; i < ent_max; ++i)
		free(ct[i]);
	free(ct);
}

void diary(struct cdata **cdata, struct pxx **pxx, struct ui *ui, double **planet, int **zodiac, int ch)
{
	struct cdata *tmp = ecalloc(1, sizeof(*tmp));
	memcpy(tmp, cdata[ui->cc], sizeof(*tmp));
	
	char tz[MAXBUF];
	memcpy(tz, cdata[ui->cc]->timezone, MAXBUF);
	
	ui_resize(cdata, pxx, ui, planet, zodiac, TRUE);
	wrefresh(ui->main_win);

	if (ch == 'j')
	{		
		init_pad(ui, LARGE_PAD_Y, LARGE_PAD_SCR_H);
		pad_clear(ui);
		size_t n = pad_write(ui);
		save_diary(cdata[ui->cc], ui, n);
	}
	if (ch == 'J')
		diary_read(cdata, pxx, ui, planet, zodiac);
		
	cdata_clear(cdata[ui->cc]);
	memcpy(cdata[ui->cc], tmp, sizeof(*cdata[ui->cc]));
	strncpy(cdata[ui->cc]->timezone, tz, MAXBUF);
	
	ui_resize(cdata, pxx, ui, planet, zodiac, FALSE);
	delwin(ui->pad.pad);
	ui->pad.pad = NULL;
	pad_clear(ui);
	free(tmp);
}
