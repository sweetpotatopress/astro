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

static const char *xstrcasestr(const char *h, const char *n)
{
	size_t i, nl = strlen(n);
	if (!nl)
		return h;
	for (; *h; h++)
	{
		for (i = 0; i < nl; i++)
			if (tolower((unsigned char)h[i]) != tolower((unsigned char)n[i]))
				break;
		if (i == nl)
			return h;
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

static int print_search_menu(struct cdata *cdata, struct ui *ui, FIELD *cdata_field[], FORM *cdata_form,
struct sr **result, ITEM **item_result, size_t search_count)
{
	int cancel = 0;
	enum { PAGE_MAX_ITEMS = 16 };
	size_t page_count = (search_count + PAGE_MAX_ITEMS - 1) / PAGE_MAX_ITEMS;
	size_t cur_page = 0;
	
	for(;;)
	{
		size_t first_page = cur_page * PAGE_MAX_ITEMS;
		
		size_t remaining = search_count - first_page;
		size_t page_visible = remaining < PAGE_MAX_ITEMS ? remaining : PAGE_MAX_ITEMS;
		
		ITEM *item_visible[PAGE_MAX_ITEMS+1];
		
		for (size_t i = 0; i < page_visible; ++i)
			item_visible[i] = item_result[first_page + i];
		item_visible[page_visible] = NULL;
		
		int height = (int)PAGE_MAX_ITEMS + 3;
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
		
		int ch, iret, done = 0, city_choice = 0;
		while(!done && (ch = wgetch(ui->search_win)) != ERR)
		{ 
			if (paste(ui->search_win, ch))
				continue;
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
					done = TRUE;
					break;
				case 'l': case KEY_RIGHT:
					if (cur_page >= page_count - 1)
						cur_page = 0;
					else
						++cur_page;
					done = TRUE;
						break;
				case '\n':
					selected = current_item(city_menu);
					iret = item_index(selected) + (int)first_page;
					
					set_field_buffer(cdata_field[CITY], 0, result[iret]->city);
					set_field_buffer(cdata_field[TIMEZONE], 0, result[iret]->timezone);
					set_field_buffer(cdata_field[LATITUDE], 0, result[iret]->latitude);
					set_field_buffer(cdata_field[LONGITUDE], 0, result[iret]->longitude);
					
					memcpy(cdata->city, result[iret]->city, strlen(result[iret]->city) + 1);
					memcpy(cdata->state, result[iret]->state, strlen(result[iret]->state) + 1);
					memcpy(cdata->country, result[iret]->country, strlen(result[iret]->country) + 1);
					
					werase(ui->search_win);
					done = TRUE;
					city_choice = TRUE;
					break;
				case 'q': case 27:
					if (ch == 'q' || esc_case(ui->search_win) == TRUE)
					{
						form_driver(cdata_form, REQ_CLR_FIELD);
						werase(ui->search_win);
						done = TRUE;
						city_choice = TRUE;
						cancel = CANCEL;
					}
					break;
			}	
			wrefresh(ui->search_win);
		}
		unpost_menu(city_menu);
		free_menu(city_menu);
		delwin(ui->search_subwin);
		delwin(ui->search_win);
		
		if (city_choice)
			break;
	}
	return cancel;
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
		
	int cc = strcmp(ca->country, cb->country);
	if (cc != 0)
		return cc;
		
	return strcmp(ca->city, cb->city);
}

int city_search(struct cdata *cdata,  struct ui *ui, FIELD *cdata_field[], FORM *cdata_form, char *search)
{
	int cancel = FALSE;
	char db_path[MAXPATH] = {0};
	path_check(db_path, "city-db");
	
	FILE *fp = fopen(db_path, "r");
	if (fp == NULL)
		ERR_EXIT("ERR: city_search fopen");
	
	const char *field[SMAX] = {0};
	
	size_t tmpmax = 16;
	struct sr **result = ecalloc(tmpmax, sizeof(struct sr *));
	size_t search_count = 0;
	
	char buffer[MAXBUF] = {0};
	while (fgets(buffer, sizeof(buffer), fp) != NULL)
	{
		size_t len = strlen(buffer);
		if (len > 0 && buffer[len - 1] == '\n')
			buffer[len - 1] = '\0';
			
		memset(field, 0, sizeof field);
		
		const char *token = xstrtok(buffer, "\t");
		int field_count = 0;
	
		while (token != NULL && field_count < SMAX)
		{
			field[field_count++] = token;
			token = xstrtok(NULL, "\t");
		}
		
		if (field_count > STIMEZONE &&
		field[ASCIINAME] != NULL &&
		field[COUNTRYCODE] != NULL &&
		field[SSTATE] != NULL &&
		field[SLAT] != NULL &&
		field[SLON] != NULL &&
		xstrcasestr(field[ASCIINAME], search) != NULL)
		{
			if(search_count >= tmpmax)
			{
				tmpmax *= 2;
				result = erealloc(result, tmpmax * sizeof(*result));
			}
			
			result[search_count] = ecalloc(1,sizeof(*result[search_count]));
				
			result[search_count]->city = xstrdup(field[ASCIINAME]);
			result[search_count]->country = xstrdup(field[COUNTRYCODE]);
			if (strcmp(field[COUNTRYCODE], "US") == 0)
				result[search_count]->state = xstrdup(field[SSTATE]);
			else
				result[search_count]->state = xstrdup("\0");
				
			result[search_count]->timezone = xstrdup(field[STIMEZONE]);
			result[search_count]->latitude = xstrdup(field[SLAT]);
			result[search_count]->longitude = xstrdup(field[SLON]);
	
			++search_count;
		}
	}
	fclose(fp);
	
	char (*full)[64] = ecalloc(search_count, sizeof *full);
	ITEM **item_result = ecalloc(search_count, sizeof *item_result);
		
	if (search_count == 0)
	{
		cancel = CANCEL;
		goto cleanup;
	}
	
	qsort(result, search_count, sizeof(*result), compare_cities);
	
	for (size_t i = 0; i < search_count; ++i)
	{
		int n = snprintf(full[i], sizeof full[i],
		"%-25.25s %.2s %-2.2s %-8s %-8s",
			result[i]->city,
			result[i]->country,
			result[i]->state,
			result[i]->latitude,
			result[i]->longitude);
		
		if (n < 0)
			goto cleanup;
		
		item_result[i] = new_item(full[i], NULL);
	}
	
	cancel = print_search_menu(cdata, ui, cdata_field, cdata_form, result, item_result, search_count);
	
	cleanup:
	for (size_t i = 0; i < search_count; ++i)
	{
		if (item_result[i] != NULL)
			free_item(item_result[i]);
	    free(result[i]->city);
	    free(result[i]->state);
	    free(result[i]->country);
	    free(result[i]->timezone);
	    free(result[i]->latitude);
	    free(result[i]->longitude);
	    free(result[i]);
	}
	free(full);
	free(item_result);
	free(result);
	
	return cancel;
}
