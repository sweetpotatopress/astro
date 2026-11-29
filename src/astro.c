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

#include <unistd.h>
#include <time.h>
#include <ncurses.h>
#include <panel.h>
#include "swephexp.h"
#include "astro.h"
#include "ui.h"
#include "chronos.h"

void *ecalloc(size_t n, size_t size)
{
	void *p;
	if (!(p = calloc(n, size)))
		ERR_EXIT("\ncalloc: out of memory\n");
	return p;
}

void *erealloc(void *p, size_t size)
{
	if (!(p = realloc(p, size)))
		ERR_EXIT("\nrealloc: out of memory\n");
	return p;
}

char *xstrdup(const char *s)
{
	size_t l = strlen(s);
	char *d = ecalloc(1,l+1);
	return memcpy(d, s, l+1);
}

char *xstrtok(char *s, const char *delim)
{ // doesnt skip repeating delims :3
	static char *p = NULL;
	static char *e = "E";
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

void set_chart(struct cdata **cdata, struct pxx **pxx, struct ui *ui, double **planet, int **zodiac, int ch)
{
	ui->cc = ch - '0';
	if (ui->cc >= CHARTMAX || ui->cc < 0)
		ui->cc = 10;
		
	set_localtime(cdata[TRANSIT]);
	ecst_init(planet, cdata[ui->cc]->se);
	planet_init(planet, ui->cc, pxx);
	new_chart(cdata[ui->cc], pxx[ui->cc], ui, planet, zodiac);
	doupdate();
	if (cdata[ui->cc]->rt)
		realtime_chart(cdata, pxx, ui, planet, zodiac);
}

void outer_wheel(struct cdata **cdata, struct pxx **pxx, struct ui *ui, double **planet, int **zodiac)
{
	int ret = item_menu("outer wheel", ui->sym.oname, ui->outer, ARR_COUNT(ui->outer));
	if (ret == TRANSIT)
	{
		transit(cdata, pxx, ui, planet, zodiac);
		ecst_init(planet, cdata[ui->cc]->se);
		planet_init(planet, ui->cc, pxx);
		new_chart(cdata[ui->cc], pxx[ui->cc], ui, planet, zodiac);
		doupdate();
	}
	else if (ret == SYNASTRY)
	{
		char ns[SNAME_MAX][MAXBUF];
		int syn[10] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9 };
		char *sname[SNAME_MAX] = { "0", "1", "2", "3", "4", "5", "6", "7", "8", "9" };
		const char *mn[SNAME_MAX];
		
		for (int i = 0; i < SNAME_MAX; ++i)
		{
			memcpy(ns[i], sname[i], strlen(sname[i])+1);
			mn[i] = ns[i];
		}
	
		for (int i = 0; i < ARR_COUNT(syn); ++i)
		{
			if (strlen(cdata[i]->chart_name) > 1)
			{
				memcpy(ns[i], cdata[i]->chart_name, strlen(cdata[i]->chart_name)+1);
				mn[i] = ns[i];
			}
		}
		int key = item_menu("synastry", mn, syn, ARR_COUNT(syn));
		
		synastry(cdata, pxx, ui, planet, zodiac, key);
		getch();
		planet_init(planet, ui->cc, pxx);
		ecst_init(planet, cdata[ui->cc]->se);
		new_chart(cdata[ui->cc], pxx[ui->cc], ui, planet, zodiac);
		doupdate();
	}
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
	
	struct cdata **cdata = ecalloc(CHARTMAX, sizeof(*cdata));
	
	for (int i = 0; i < CHARTMAX; ++i)
	{
		cdata[i] = ecalloc(1, sizeof(*cdata[i]));
		cdata[i]->city = ecalloc(1, MAXBUF);
		cdata[i]->state = ecalloc(1, MAXBUF);
		cdata[i]->country = ecalloc(1, MAXBUF);
		cdata[i]->timezone = ecalloc(1, MAXBUF);
		cdata[i]->chart_name = ecalloc(1, MAXBUF);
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
	
	struct pxx **pxx = ecalloc(CHARTMAX, sizeof(*pxx));
	
	for (int i = 0; i < CHARTMAX; ++i)
		pxx[i] = ecalloc(1, sizeof(*pxx[i]));
		
	double *planet[SPXXMAX];
	planet_init(planet, ui->cc, pxx);
	
	for (int i = 0; i < CHARTMAX; ++i)
	{
		cdata[i]->hsys = 'W';
		set_localtime(cdata[i]);
		config_init(cdata[i], ui);
		ecst_init(planet, cdata[i]->se);
		cdata[i]->dt = FALSE;
		cdata[i]->gflag = SE_GREG_CAL;
	}
	
	wheel_init(ui->main_win, ui, 0, 0, 0);
	new_chart(cdata[ui->cc], pxx[ui->cc], ui, planet, zodiac);
	doupdate();
	
	int ch = 0;
	bool done = 0;
	while(!done && (ch = wgetch(ui->main_win)))
	{
		if (isdigit(ch))
			set_chart(cdata, pxx, ui, planet, zodiac, ch);
			
		if (ch >= ALT0 && ch <= ALT9)
		{
			int key = ch - ALT0;
			if (key == 0)
				key = 10;
			synastry(cdata, pxx, ui, planet, zodiac, key);
			getch();
			planet_init(planet, ui->cc, pxx);
			ecst_init(planet, cdata[ui->cc]->se);
			new_chart(cdata[ui->cc], pxx[ui->cc], ui, planet, zodiac);
			doupdate();
		}
		
		if (table_trigger(ui, ch) == 1)
		{
			new_chart(cdata[ui->cc], pxx[ui->cc], ui, planet, zodiac);
			doupdate();
		}
		
		switch(ch)
		{
			case '\n':
				animate_chart(cdata, pxx, ui, planet, zodiac);
				new_chart(cdata[ui->cc], pxx[ui->cc], ui, planet, zodiac);
				doupdate();
				break;
			case 9: // tab
				ecst_init(planet, cdata[ui->cc]->se);
				realtime_chart(cdata, pxx, ui, planet, zodiac);
				doupdate();
				break;
			case 'd':
				cdata[ui->cc]->dt = !cdata[ui->cc]->dt;
				new_chart(cdata[ui->cc], pxx[ui->cc], ui, planet, zodiac);
				doupdate();
				break;
			case 'g':
				cdata[ui->cc]->gflag = !cdata[ui->cc]->gflag;
				new_chart(cdata[ui->cc], pxx[ui->cc], ui, planet, zodiac);
				doupdate();
				break;
			case 'z':
				zodiacal_releasing(cdata[ui->cc], pxx[ui->cc], ui, planet, zodiac);
				new_chart(cdata[ui->cc], pxx[ui->cc], ui, planet, zodiac);
				doupdate();
				break;
			case 't':
				outer_wheel(cdata, pxx, ui, planet, zodiac);
				break;
			case 'r':
				ecst_init(planet, cdata[ui->cc]->se);
				wheel_init(ui->main_win, ui, 0, 0, 0);
				new_chart(cdata[ui->cc], pxx[ui->cc], ui, planet, zodiac);
				doupdate();
				break;
			case 'R':
				cdata_clear(cdata[ui->cc]);
				ecst_init(planet, cdata[ui->cc]->se);
				planet_init(planet, ui->cc, pxx);
				config_init(cdata[ui->cc], ui);
				set_localtime(cdata[ui->cc]);
				wheel_init(ui->main_win, ui, 0, 0, 0);
				new_chart(cdata[ui->cc], pxx[ui->cc], ui, planet, zodiac);
				doupdate();
				break;
			case 'i':
				in_cdata(cdata[ui->cc], pxx[ui->cc], ui, planet, zodiac);
				ecst_init(planet, cdata[ui->cc]->se);
				new_chart(cdata[ui->cc], pxx[ui->cc], ui, planet, zodiac);
				doupdate();
				break;
			case 'w':
				save_chart(cdata[ui->cc], ui);
				new_chart(cdata[ui->cc], pxx[ui->cc], ui, planet, zodiac);
				doupdate();
				break;
			case 'e':
				load_chart(cdata[ui->cc], ui);
				ecst_init(planet, cdata[ui->cc]->se);
				new_chart(cdata[ui->cc], pxx[ui->cc], ui, planet, zodiac);
				doupdate();
				break;
			case 's':
				ecst_init(planet, cdata[ui->cc]->se);
				solar_return(cdata[ui->cc], pxx[ui->cc], ui, planet, zodiac);
				break;
			case 'c':
				config_menu(cdata[ui->cc], ui);
				new_chart(cdata[ui->cc], pxx[ui->cc], ui, planet, zodiac);
				doupdate();
				break;
			case 'h':
				cdata[ui->cc]->hsys = item_menu("house system", ui->sym.hname, ui->hsys, ARR_COUNT(ui->hsys));
				new_chart(cdata[ui->cc], pxx[ui->cc], ui, planet, zodiac);
				doupdate();
				break;
			case 'j': case 'J':
				diary(cdata[ui->cc], pxx[ui->cc], ui, planet, zodiac, ch);
				new_chart(cdata[ui->cc], pxx[ui->cc], ui, planet, zodiac);
				doupdate();
				break;
			case 'f':
				aspect_find(cdata[ui->cc], pxx[ui->cc], ui, planet, zodiac);
				new_chart(cdata[ui->cc], pxx[ui->cc], ui, planet, zodiac);
				doupdate();
				break;
			case 'q':
				done = 1;
				break;
		}
	}
	del_panel(ui->right_panel);
	del_panel(ui->left_panel);
	del_panel(ui->main_panel);
	delwin(ui->main_win);
	delwin(ui->right_win);
	delwin(ui->left_win);
	endwin();
	swe_close();
	
	for (int i = 0; i < CHARTMAX; ++i)
	{
		free(cdata[i]->state);
		free(cdata[i]->city);
		free(cdata[i]->country);
		free(cdata[i]->timezone);
		free(cdata[i]->chart_name);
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
