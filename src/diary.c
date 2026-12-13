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

#include <dirent.h>
#include <sys/stat.h>
#include <stdlib.h>
#include "swephexp.h"
#include "astro.h"
#include "ui.h"

static char *file_extension = ".md";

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
	n = snprintf(mon_path, MAXPATH, "%s/%d", year_path, mon);
	if (n > MAXPATH)
		ERR_EXIT("ERR: mon_path too long");
		
	if (access(mon_path, R_OK) == -1)
		if (mkdir(mon_path, 0755) == -1)
			ERR_EXIT("ERR: mon path mkdir");
		
	n = snprintf(full_path, MAXPATH, "%s/%s", mon_path, filename);
	if (n > MAXPATH)
		ERR_EXIT("ERR: diary.c full_path too long");
}

static void save_diary(struct cdata *cdata, struct ui *ui, char *buf, int size)
{
	int i = 0;
	for (; buf[i] != '\0' && isspace((unsigned char)buf[i]); ++i)
		;
	if (i == size || buf[i] == '\0')
		return;
		
	struct cdata time = {0};
	set_timezone(ui->conf_timezone);
	set_localtime(&time);
	set_timezone(cdata->timezone);
	
	char *tod = (time.hour > 11) ? "PM" : "AM";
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
	char *footer = "\n- - - - - - -";
	
	FILE *fp = fopen(full_path, "a");
	if (!fp)
		ERR_EXIT("ERR: diary fopen");

	fprintf(fp, "%s\n%s%s\n", header, buf, footer);
		
	fclose(fp);
}

static void end_line(char buf[PLINE][PCOL], int y)
{
	buf[y][NCOL] = '\n';
	buf[y][OCOL] = '\0';
}

static void minus_len(int len[PLINE], int y)
{
	if (len[y] > 0)
		--len[y];	
}

static void add_len(int len[PLINE], int y, int c)
{
	if ((len[y] + c) < NCOL)
		len[y] += c;
}

static void minus_x(int *x)
{
	if (--*x < 0)
		*x = 0;
}

static void add_x(int *x)
{
	if (++*x > CCOL)
		*x = CCOL;
}

static void center_pad(struct ui *ui, int y)
{
	while (y >= ui->bl)
		down_pad(ui);
	while (y <= ui->tl)
		up_pad(ui);
}

//static void copy_line_up(char buf[PLINE][PCOL], int len[PLINE], int y, int *my)
//{
//	(*my)--;
//	if (len[y-1] == 0 && y > 0)
//	{
//		for (int j = *my; j > y; j--)
//		{
//			memcpy(buf[j-1], buf[j], PCOL);
//			len[j-1] = len[j];
//		}
//	}
//}

static void move_word_down(char buf[PLINE][PCOL], int len[PLINE], int *y, int *x, int *my)
{
	int word_start = CCOL;
	int word_len = 0;
	
	while (!isblank((unsigned char)buf[*y][word_start-1]))
	{
		--word_start;
		++word_len;
	}
	if (len[*y+1] + word_len < CCOL)
	{
		for (int i = len[*y]+1; i >= word_len; --i)
			buf[*y+1][i] = buf[*y+1][i-word_len];
		
		int n = 0;
		for (int i = word_start; i < CCOL; i++, n++)
		{
			buf[*y+1][n] = buf[*y][i];
			buf[*y][i] = ' ';
			minus_len(len, *y);
		}
		if (*x == CCOL)
		{
			down_line(y);
			add_len(len, *y, word_len);
			*x = word_len;

			if (len[*y] >= CCOL)
				move_word_down(buf, len, y, x, my);
		}
		else
			add_len(len, *y+1, word_len);
	}
	else
	{
		(*my)++;
		for (int j = *my; j > *y; j--)
		{
			memcpy(buf[j+1], buf[j], PCOL);
			len[j+1] = len[j];
		}
		memset(buf[*y+1], 0, PCOL);
		len[*y+1] = 0;
	}
}

static void diary_write(struct cdata *cdata, struct ui *ui)
{
	int my = 0;
	int y = 0;
	int x = 0;
	
	char buf[PLINE][PCOL] = {0};
	int len[PLINE] = {0};
	int ts = 4;
	
	wmove(ui->pad, y, len[y]);
	pad_refresh(ui);
	curs_set(1);
	int ch;
	bool done = FALSE;
	while (!done && (ch = wgetch(ui->pad)) != ERR)
	{
		center_pad(ui, y);
		
		if (ch > 31 && ch < 127)
		{
			if (x < len[y] && len[y] < CCOL)
			{
				for (int i = len[y]+1; i > x; --i)
					buf[y][i] = buf[y][i-1];
			}
			buf[y][x] = ch;
			add_len(len, y, 1);
			add_x(&x);
			
			if (len[y] >= CCOL)
			{
				move_word_down(buf, len, &y, &x, &my);
			}
			if (x == CCOL)
			{
				down_line(&y);
				if (x > len[y])
					x = len[y];
			}
		}

		if (y > my)
			my = y;
		switch(ch)
		{
			case CTRLE:
				down_pad(ui);
				break;
			case CTRLY:
				up_pad(ui);
				break;
			case KEY_DOWN:
				down_line(&y);
				if (x > len[y])
					x = len[y];
				break;
			case KEY_UP:
				up_line(&y);
				if (x > len[y])
					x = len[y];
				break;
			case KEY_LEFT:
				minus_x(&x);
				break;
			case KEY_RIGHT:
				add_x(&x);
				if (x > len[y])
					x = len[y];
				break;
			case '\n':
				down_line(&y);
				x = len[y];
				break;
			case '\t':
				if (len[y]+ts < NCOL)
				{
					for (int i = 0; i < ts; ++i)
					{
						buf[y][len[y]+i] = ' ';
						add_x(&x);
					}
				}
				add_len(len, y, ts);
				break;
			case 127: case 8: case KEY_BACKSPACE:
				if (y == 0 && len[y] == 0)
					break;
				if (x == 0)
				{
					up_line(&y);
					x = len[y];
				}
				minus_x(&x);

				for (int j = x; j < NCOL; j++)
				{
					if (buf[y][j] == '\0')
						break;
					buf[y][j] = buf[y][j+1];
				}
				if (len[y]-- <= 0)
				{
					len[y] = 0;
					up_line(&y);
					minus_len(len, y);
					x = len[y];
					break;
				}
				break;
			case 27:
				done = TRUE;
				break;
		}
	
		my = (my < y) ? y : my;
		for (int i = my; i > 0; --i)
			end_line(buf, i);
			
		werase(ui->pad);
		for (int ty = 0; ty <= my; ty++)
			mvwprintw(ui->pad, ty, 0, "%s", buf[ty]);
	
		mvwprintw(ui->pad, 10, 0, "x: %d, y: %d, len[y]: %d ", x, y, len[y]);
		wmove(ui->pad, y, x);
		pad_refresh(ui);
	}
	curs_set(0);
	
	for(int j = 0; j <= my; ++j)
	{
		if (buf[j][0] == '\n' && buf[j+1][0] < 31)
			buf[j][0] = '\0';
	}
	
	char buf1[PMAX] = {0};
	int n = 0;
	for (int ty = 0; ty <= my; ++ty)
	{
		for(int z = 0; n < (PCOL + (PCOL * y)); ++n, ++z)
		{
			if (buf[ty][z] == '\0')
				break;
			buf1[n] = buf[ty][z];
		}
	}
	buf1[n] = '\0';
	
	save_diary(cdata, ui, buf1, n);
	
	delwin(ui->pad);
}

struct ct {
	int hour;
	int min;
	int sec;
	char y;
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
	for (int i = 0; i < 5; ++i, ++cp)
		cp = strchr(cp, '/');
	cp--;
	
	mvwprintw(ui->pad, 0, 0, "%.*s", PCOL, cp);

	bool s = FALSE;
	int c = 0;
	n = getline(&buf, &bm, fp);
	while ((n = getline(&buf, &bm, fp)) != -1)
	{
		mvwprintw(ui->pad, ly, 0, "%s", buf);
		
		if (s == TRUE)
		{
			char hour[3];
			char min[3];
			char sec[3];
			hour[0] = buf[0];
			hour[1] = buf[1];
			hour[2] = '\0';
			min[0] = buf[3];
			min[1] = buf[4];
			min[2] = '\0';
			sec[0] = buf[6];
			sec[1] = buf[7];
			sec[2] = '\0';
			
			ct[c]->hour = estrtol(hour, 1);
			if (buf[8] == 'P')
			{
				ct[c]->hour += 12;
				if (ct[c]->hour == 24)
					ct[c]->hour = 12;
			}
			ct[c]->min = estrtol(min, 0);
			ct[c]->sec = estrtol(sec, 0);
			ct[c]->y = ly;
			s = FALSE;
			c++;
		}
			
		if (buf[0] == '-' && buf[1] == ' ' && buf[2] == '-' && buf[3] == ' ' && buf[4] == '-')
		{
			s = TRUE;
		}
			
		ly++;
		if (ly == PLINE)
			wresize(ui->pad, bm, PCOL);
	}
	free(buf);
	return c-1;
}

static int next_page(struct cdata *cdata, struct ui *ui, char *path, struct ct **ct, int *c, int *cm, int *y, int sign)
{
	char np[MAXPATH];
	char cp[MAXPATH];
	memcpy(cp, path, MAXPATH);
	
	char buf[3][128] = {0};
	char *p;
	for (int i = 0; i < 3; ++i)
	{
		p = strrchr(cp, '/');
		memcpy(buf[i], p, strlen(p) + 1);
		*p = '\0';
	}
	
	int day = estrtol(buf[0]+1, 1) + sign;
	int month = estrtol(buf[1]+1, 1);
	int year = estrtol(buf[2]+1, 1970); 
	int base = year;
	
	while(TRUE)
	{
		int n = snprintf(np, MAXPATH, "%s/%d/%d/%02d%s", cp, year, month, day, file_extension);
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
		werase(ui->pad);
		memcpy(path, np, MAXPATH);
		snprintf(cdata->chart_name, MAXBUF, "%d/%d/%02d%s", year, month, day, file_extension);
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

static void next_entry(struct cdata *cdata, struct ui *ui, char *path, struct ct **ct, int *c, int *cm, int *y, int dif, int sign)
{
	bool f = FALSE;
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
	
	if (sign > 0 && f == FALSE)
	{
		*y = ct[*c]->y;
		while(*y+dif > ui->bl)
			down_pad(ui);
	}
	else if (sign < 0 && f == FALSE)
	{
		*y = ct[*c]->y;	
		int tmp = *y;
		tmp -= dif;
		if (tmp < 0)
			tmp = 0;
		while(tmp < ui->tl)
			up_pad(ui);
	}
		
	cdata->hour = ct[*c]->hour;
	cdata->min = ct[*c]->min;
	cdata->sec = ct[*c]->sec;
}

static void free_ct(struct ct **ct, int n)
{
	for (int i = 0; i < n; ++i)
		free(ct[i]);
	free(ct);
}

static void diary_read(struct cdata **cdata, struct pxx **pxx, struct ui *ui, double **planet, int **zodiac)
{
	int ent_max = 1024;	
	
	struct ct **ct = ecalloc(ent_max, sizeof(*ct));
	for (int i = 0; i < ent_max; ++i)
		ct[i] = ecalloc(1, sizeof(*ct[i]));
	
	char path[MAXPATH];
	path_check(path, "diary");
	
	print_fb(cdata[ui->cc], ui, path, "/diary", 'l', LOAD);
	if (ui->fb_cancel == TRUE)
	{
		ui->fb_cancel = FALSE;
		free_ct(ct, ent_max);
		return;
	}

	int cm = diary_to_pad(ui, ct, path);	
	int dif = LINES / 2;
	
	int c = 0;
	int y = ct[0]->y;
	
	wmove(ui->pad, y, 0);
	
	wheel_arrange(cdata, pxx, ui, planet, zodiac, WATER, "diary");
	wrefresh(ui->main_win);
	pad_refresh(ui);
	curs_set(1);

	int ch;
	bool done = FALSE;
	while (!done && (ch = wgetch(ui->pad)) != ERR)
	{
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
				next_entry(cdata[ui->cc], ui, path, ct, &c, &cm, &y, dif, 1);
				wheel_arrange(cdata, pxx, ui, planet, zodiac, WATER, "diary");
				break;
			case 'h':
				next_entry(cdata[ui->cc], ui, path, ct, &c, &cm, &y, dif, -1);
				wheel_arrange(cdata, pxx, ui, planet, zodiac, WATER, "diary");
				break;
			case KEY_DOWN: case 'j':
				down_line(&y);
				break;
			case KEY_UP: case 'k':
				up_line(&y);
				break;
			case 'J':
				path_check(path, "diary");
				print_fb(cdata[ui->cc], ui, path, "/diary", 'l', LOAD);
				if (ui->fb_cancel == TRUE)
				{
					ui->fb_cancel = FALSE;
					break;
				}
				werase(ui->pad);
				cm = diary_to_pad(ui, ct, path);
				break;
			case '\n':
				down_line(&y);
				break;
			case 'q': case 27:
				done = TRUE;
				break;
		}
		curs_set(1);
		enanosleep(10);
		flushinp();
	
		wmove(ui->pad, y, 0);
		pad_refresh(ui);
	}
	curs_set(0);
	
	for (int i = 0; i < ent_max; ++i)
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

	init_pad(ui);
	
	if (ch == 'j')
		diary_write(cdata[ui->cc], ui);
	if (ch == 'J')
		diary_read(cdata, pxx, ui, planet, zodiac);
		
	cdata_clear(cdata[ui->cc]);
	memcpy(cdata[ui->cc], tmp, sizeof(*cdata[ui->cc]));
	
	strncpy(cdata[ui->cc]->timezone, tz, MAXBUF);
	
	ui_resize(cdata, pxx, ui, planet, zodiac, FALSE);
	delwin(ui->pad);
	free(tmp);
}


