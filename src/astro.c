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

#include <unistd.h>
#include <errno.h>
#include "swephexp.h"
#include "astro.h"
#include "ui.h"

void *ecalloc(size_t n, size_t size)
{
	void *p;
	if (!(p = calloc(n, size)))
		ERR_EXIT("ERR: calloc: out of memory");
	return p;
}

void *erealloc(void *p, size_t size)
{
	if (!(p = realloc(p, size)))
		ERR_EXIT("ERR: realloc: out of memory");
	return p;
}

char *xstrdup(const char *s)
{
	size_t l = strlen(s);
	char *d = ecalloc(1,l+1);
	return memcpy(d, s, l+1);
}

const char *xstrtok(char *s, const char *delim)
{ // doesnt skip repeating delims :3
	static char *p = NULL;
	static const char *e = "E";
	char *start;
	
	if (s)
		p = s;
	if (!p || !*p)
		return NULL;
	if (strchr(delim, *p))
	{
		p++;
		return e;
	}
	start = p;
	while (*p && !strchr(delim, *p))
		p++;
	if (*p)
		*p++ = 0;
	return start;
}

int estrtol(const char *s, int fallback)
{
	char *end;
	errno = 0;
	long v = strtol(s, &end, 10);
	
	if (s == end || errno == ERANGE || v < INT_MIN || v > INT_MAX)
		return fallback;
	return (int)v;
}

double estrtod(const char *s, double fallback)
{
	char *end;
	errno = 0;
	double v = strtod(s, &end);
	
	if (s == end || errno == ERANGE)
		return fallback;
	return v;
}

void norm360(double *n)
{
	while (*n >= 360.0)
		*n -= 360.0;
	while (*n <= 0.0)
		*n += 360.0;
}

static void iana_check(void)
{
	const char *iana_path[] = { 
	"/usr/share/zoneinfo/America/New_York",
	"/usr/share/lib/zoneinfo/America/New_York",
	"/usr/local/share/zoneinfo/America/New_York",
	"/usr/local/etc/zoneinfo/America/New_York"}; 
	int c = 1; 
	for (int i = 0; i < 4; ++i) 
		if (access(iana_path[i], F_OK) == 0) 
			c = 0; 
	if (c)
		ERR_EXIT("ERR: no IANA timezone data installed");
}

int main(int argc, char *argv[])
{
	int opt;
	while ((opt = getopt(argc, argv, "v")) != -1)
	{
		switch (opt)
		{
			case 'v':
				puts(VERSION);
				return 0;
			default:
				return 1;
		}
	}
	
	iana_check();
	datadir_check();
	
	char ephe_path[MAXPATH] = {0};
	path_check(ephe_path, "ephe");
	
	swe_set_ephe_path(ephe_path);

	initscr();
	set_escdelay(25);
	cbreak();
	noecho();
	
	struct cdata **cdata = ecalloc(DATAMAX, sizeof(*cdata));
	
	for (int i = 0; i < DATAMAX; ++i)
	{
		cdata[i] = ecalloc(1, sizeof(*cdata[i]));
		cdata[i]->city = ecalloc(1, MAXBUF);
		cdata[i]->state = ecalloc(1, MAXBUF);
		cdata[i]->country = ecalloc(1, MAXBUF);
		cdata[i]->timezone = ecalloc(1, MAXBUF);
		cdata[i]->chart_name = ecalloc(1, MAXBUF);
		cdata[i]->chart_path = ecalloc(1, MAXPATH);
		strncpy(cdata[i]->city, "0", MAXBUF);
		strncpy(cdata[i]->state, "0", MAXBUF);
		strncpy(cdata[i]->country, "0", MAXBUF);
	}
	
	struct zxx *zxx = ecalloc(1, sizeof(*zxx));
		
	int *zodiac[] = {
		zxx->iari, zxx->itau,
		zxx->igem, zxx->ican,
		zxx->ileo, zxx->ivir,
		zxx->ilib, zxx->isco,
		zxx->isag, zxx->icap,
		zxx->iaqu, zxx->ipis};
		
	zxx_init(zodiac); // fills essential dignities

	struct ui *ui = ecalloc(1, sizeof(*ui));
	
	ui_init(ui);
	
	struct pxx **pxx = ecalloc(DATAMAX, sizeof(*pxx));
	
	for (int i = 0; i < DATAMAX; ++i)
	{
		pxx[i] = ecalloc(1, sizeof(*pxx[i]));
	}
		
	double *planet[MAX_PL];
	
	for (int i = 0; i < DATAMAX; ++i)
	{
		for (int c = 0; c < MAX_PL; ++c)
		{
			planet_init(planet, i, pxx);
			planet[c][DRAWF] = TRUE;
		}
		planet_init(planet, i, pxx);
		cdata[i]->df = FALSE;
		cdata[i]->owf = SINGLE;
		cdata[i]->hsys = 'W';
		set_localtime(cdata[i]);
		config_init(cdata[i], ui, planet);
		ecst_init(planet, cdata[i]->se);
		cdata[i]->dt = FALSE;
		cdata[i]->gflag = SE_GREG_CAL;
		cdata[i]->last_jd_ut = cdata[i]->jd_ut;
	}
	
	planet_init(planet, ui->cc, pxx);
	wheel_init(ui->main_win, ui, 0, 0, 0);
	wheel_arrange(cdata, pxx, ui, planet, zodiac, 0, "");
	doupdate();
	
	int ch = 0;
	bool done = 0;

	while(!done && (ch = wgetch(ui->main_win)))
	{
		if (!paste(ui->main_win, ch))
			done = keybinds(cdata, pxx, ui, planet, zodiac, ch);
	}

	del_panel(ui->right_panel);
	del_panel(ui->left_panel);
	del_panel(ui->main_panel);
	delwin(ui->main_win);
	delwin(ui->right_win);
	delwin(ui->left_win);
	bracketed_paste(FALSE);
	endwin();
	swe_close();
	
	for (int i = 0; i < DATAMAX; ++i)
	{
		free(cdata[i]->state);
		free(cdata[i]->city);
		free(cdata[i]->country);
		free(cdata[i]->timezone);
		free(cdata[i]->chart_name);
		free(cdata[i]->chart_path);
		free(cdata[i]);
		free(pxx[i]);
	}
	
	free(cdata);
	free(pxx);
	free(zxx);
	free(ui->conf_timezone);
	free(ui);
	
	return 0;
} 
