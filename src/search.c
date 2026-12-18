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

#include <string.h>
#include <stdlib.h>
#include <ncurses.h>
#include <form.h>
#include <menu.h>
#include "swephexp.h"
#include "astro.h"
#include "ui.h"

#define GEONAMEID 0
#define SNAME 1
#define ASCIINAME 2
#define SLAT 4
#define SLON 5
#define COUNTRYCODE 8
#define SSTATE 10
#define STIMEZONE 17
#define SMAX 19

// [0]geonameid, [1]name, [2]asciiname, [3]alternatename, 
// [4]latitude, [5]longitude, [6]feature class, [7]feature code,
// [8]country code, [9]cc2, [10]admin1 code, [11]admin2 code,
// [12]admin3 code, [13]admin4 code, [14]population, 
// [15]elevation, [16]dem, [17]timezone, [18]modification date

static char *xstrcasestr(const char *h, const char *n)
{
	size_t i, nl = strlen(n);
	if (!nl)
		return (char *)h;
	for (; *h; h++)
	{
		for (i = 0; i < nl; i++)
			if (tolower((unsigned char)h[i]) != tolower((unsigned char)n[i]))
				break;
		if (i == nl)
			return (char *)h;
	}
	return NULL;
}

struct sr {
	char *city;
	char *state;
	char *country;
	char *timezone;
	char *latitude;
	char *longitude;
};

static ITEM **item_range(ITEM **items, size_t item_count, size_t first, size_t last)
{
	if (first > item_count)
		first = item_count;
	if (last > item_count)
		last = item_count;
		
	size_t count = last - first;
		
	ITEM **range = ecalloc(count + 1, sizeof *range);
		
	for (size_t i = 0; i < count; ++i)
		range[i] = items[first + i];
	range[count] = NULL;
	return range;
}

static void print_search_menu(struct cdata *cdata, struct ui *ui, FIELD *cdata_field[], FORM *cdata_form,
struct sr **search_result, ITEM **item_result, size_t search_count)
{
	size_t page_max_item = 16;
	size_t page_count = (search_count + page_max_item - 1) / page_max_item;
	size_t cur_page = 0;
	
	for(;;)
	{
		size_t first_page = cur_page * page_max_item;
		
		size_t remaining = search_count - first_page;
		size_t page_remaining_items = remaining < page_max_item ? remaining : page_max_item;
		
		size_t last_page = first_page + page_remaining_items;
		
		ITEM **item_visible = item_range(item_result, search_count, first_page, last_page);
		
		int height = (int)page_max_item + 3;
		int width = 56;
	
		if (width > COLS)
			width = COLS - 2;
		
		int starty = 2;
		int startx = (COLS - width);
	
		MENU *city_menu = new_menu(item_visible);	
		ui->search_win = newwin(height, width, starty, startx);
		ui->search_subwin = derwin(ui->search_win, height - 3, width - 2, 2, 1);
		
		mvwprintw(ui->search_win, 1, 9, "<- [h]-------page %ld/%ld-------[l] -> ", cur_page + 1, page_count);
		
		wbkgdset(ui->search_win, COLOR_PAIR(M_COLOR));
		keypad(ui->search_win, TRUE);
		box(ui->search_win, 0, 0);
				
		set_menu_win(city_menu, ui->search_win);
		set_menu_sub(city_menu, ui->search_subwin);
		
		set_menu_fore(city_menu, COLOR_PAIR(M_COLOR) | A_REVERSE);
		set_menu_back(city_menu, COLOR_PAIR(M_COLOR));
		menu_opts_off(city_menu, O_NONCYCLIC);
		
		post_menu(city_menu);
		
		ITEM *selected = NULL;
		
		int ch, iret, menu_done = 0, city_choice = 0;
		while(!menu_done && (ch = wgetch(ui->search_win)))
		{
			switch(ch)
			{
				case 'j': case KEY_DOWN:
					menu_driver(city_menu, REQ_DOWN_ITEM);
					break;
				case 'k': case KEY_UP:
					menu_driver(city_menu, REQ_UP_ITEM);
					break;
				case 'h': case KEY_LEFT:
					if (cur_page <= 0)
						cur_page = page_count - 1;
					else
						--cur_page;
					menu_done = 1;
					break;
				case 'l': case KEY_RIGHT:
					if (cur_page >= page_count - 1)
						cur_page = 0;
					else
						++cur_page;
					menu_done = 1;
						break;
				case '\n':
					selected = current_item(city_menu);
					iret = item_index(selected) + (int)first_page;
					
					set_field_buffer(cdata_field[CITY], 0, search_result[iret]->city);
					set_field_buffer(cdata_field[TIMEZONE], 0, search_result[iret]->timezone);
					set_field_buffer(cdata_field[LATITUDE], 0, search_result[iret]->latitude);
					set_field_buffer(cdata_field[LONGITUDE], 0, search_result[iret]->longitude);
					
					memcpy(cdata->city, search_result[iret]->city, strlen(search_result[iret]->city) + 1);
					
					memcpy(cdata->state, search_result[iret]->state, strlen(search_result[iret]->state) + 1);
					
					memcpy(cdata->country, search_result[iret]->country, strlen(search_result[iret]->country) + 1);
					
					werase(ui->search_win);
					menu_done = 1;
					city_choice = 1;
					break;
				case 'q': case 27:
					form_driver(cdata_form, REQ_CLR_FIELD);
					werase(ui->search_win);
					menu_done = 1;
					city_choice = 1;
					break;
			}	
			wrefresh(ui->search_win);
		}
		unpost_menu(city_menu);
		free_menu(city_menu);
		delwin(ui->search_subwin);
		delwin(ui->search_win);
		free(item_visible);
		
		if (city_choice)
			break;
	}
}


static int compare_cities(const void *a, const void *b)
{
	const struct sr *ca = *(const struct sr * const *)a;
	const struct sr *cb = *(const struct sr * const *)b;
	
	size_t la = strlen(ca->city);
	size_t lb = strlen(cb->city);
	
	if (la < lb)
		return -1;
	if (la > lb)
		return 1;
	return strcmp(ca->city, cb->city);
}

void city_search(struct cdata *cdata,  struct ui *ui, FIELD *cdata_field[], FORM *cdata_form, char *search)
{
	char db_path[MAXPATH] = {0};
	path_check(db_path, "city-db");
	
	FILE *fp = fopen(db_path, "r");
	if (fp == NULL)
		ERR_EXIT("ERR: city_search fopen");
	
	char *field[SMAX] = {0};
	for (int i = 0; i < SMAX; ++i)
		field[i] = ecalloc(MAXBUF, sizeof(*field[i]));
	
	size_t tmpmax = 16;
	struct sr **search_result = ecalloc(tmpmax, sizeof(struct sr *));
	
	size_t search_count = 0;
	
	char buffer[MAXBUF] = {0};
	while (fgets(buffer, sizeof(buffer), fp) != NULL)
	{
		for (int i = 0; i < SMAX; ++i)
			field[i][0] = '\0';
		    
		size_t len = strlen(buffer);
		if (len > 0 && buffer[len - 1] == '\n')
			buffer[len - 1] = '\0';
		
		char *token = xstrtok(buffer, "\t");
		int field_count = 0;
	
		while (token != NULL && field_count < SMAX)
		{
			memcpy(field[field_count], token, strlen(token) + 1);
			field_count++;
			token = xstrtok(NULL, "\t");
		}
		
		if (field[COUNTRYCODE] != NULL && field[TIMEZONE] != NULL &&
		xstrcasestr(field[ASCIINAME], search) != NULL)
		{
			if(search_count >= tmpmax)
			{
				tmpmax *= 2;
				struct sr **tmp = erealloc(search_result, tmpmax * sizeof(*search_result));
				search_result = tmp;
			}
			
			search_result[search_count] = ecalloc(1,sizeof(*search_result[search_count]));
				
			search_result[search_count]->city = xstrdup(field[ASCIINAME]);
			search_result[search_count]->country = xstrdup(field[COUNTRYCODE]);
			if (strcmp(field[COUNTRYCODE], "US") == 0)
				search_result[search_count]->state = xstrdup(field[SSTATE]);
			else
				search_result[search_count]->state = xstrdup("\0");
				
			search_result[search_count]->timezone = xstrdup(field[STIMEZONE]);
			search_result[search_count]->latitude = xstrdup(field[SLAT]);
			search_result[search_count]->longitude = xstrdup(field[SLON]);
	
			++search_count;
		}
	}
	fclose(fp);
	
	char **full_result = ecalloc(search_count, sizeof(char *));
	
	ITEM **item_result = ecalloc(search_count, sizeof(ITEM *));
		
	if (search_count == 0)
	{
		mvprintw((LINES / 2) - 5, (COLS / 2) - 5, "no results, press any key");
		getch();
		goto cleanup;
	}
	
	qsort(search_result, search_count, sizeof(*search_result), compare_cities);
	
	for (size_t i = 0; i < search_count; ++i)
	{
		full_result[i] = ecalloc(1,MAXBUF);
	
		snprintf(full_result[i], MAXBUF,
		"%-25.25s %.2s %-2.2s %-8s %-8s",
			search_result[i]->city,
			search_result[i]->country,
			search_result[i]->state,
			search_result[i]->latitude,
			search_result[i]->longitude);
			
	}
	
	for (size_t i = 0; i < search_count; i++)
		item_result[i] = new_item(full_result[i], NULL);
		
	print_search_menu(cdata, ui, cdata_field, cdata_form, search_result, item_result, search_count);
	
	cleanup:
	for (size_t i = 0; i < search_count; ++i)
	{
		free(full_result[i]);
		free_item(item_result[i]);
	    free(search_result[i]->city);
	    free(search_result[i]->state);
	    free(search_result[i]->country);
	    free(search_result[i]->timezone);
	    free(search_result[i]->latitude);
	    free(search_result[i]->longitude);
	    free(search_result[i]);
	}
	for (int i = 0; i < SMAX; ++i)
		free(field[i]);
	free(full_result);
	free(item_result);
	free(search_result);
}
