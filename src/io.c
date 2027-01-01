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
#include <stdlib.h>
#include <dirent.h>
#include <string.h>
#include <sys/stat.h>
#include "swephexp.h"
#include "astro.h"
#include "ui.h"

static void path_env(char *env, const char *xdg,  const char *f)
{
	const char *dir = getenv(xdg);
	if (dir && dir[0] != '\0')
	{
		snprintf(env, MAXBUF, "%s", dir);
		return;
	}
	const char *home = getenv("HOME");
	if (!home || home[0] == '\0')
		ERR_EXIT("ERR: $HOME not set");
	snprintf(env, MAXPATH, "%s/%s", home, f);
}

void path_check(char *path, const char *s)
{
	memset(path, 0, MAXPATH);
	char env[MAXBUF] = {0};
	
	if (strcmp("config_dir", s) == 0)
	{
		path_env(env, "XDG_CONFIG_HOME", ".config");
		snprintf(path, MAXPATH, "%s", env);
	}
	else if (strcmp("config_home", s) == 0)
	{
		path_env(env, "XDG_CONFIG_HOME", ".config");
		snprintf(path, MAXPATH, "%s/%s", env, "astro");
	}
	else if (strcmp("config", s) == 0)
	{
		path_env(env, "XDG_CONFIG_HOME", ".config");
		snprintf(path, MAXPATH, "%s/%s", env, "astro/config");
	}
	else if (strcmp("local_dir", s) == 0)
	{
		path_env(env, "XDG_DATA_HOME", ".local");
		snprintf(path, MAXPATH, "%s", env);
	}
	else if (strcmp("share_dir", s) == 0)
	{
		path_env(env, "XDG_DATA_HOME", ".local/share");
		snprintf(path, MAXPATH, "%s", env);
	}
	else if (strcmp("data_home", s) == 0)
	{
		path_env(env, "XDG_DATA_HOME", ".local/share");
		snprintf(path, MAXPATH, "%s/%s", env, "astro");
	}
	else if (strcmp("charts", s) == 0)
	{
		path_env(env, "XDG_DATA_HOME", ".local/share");
		snprintf(path, MAXPATH, "%s/%s", env, "astro/charts");
	}
	else if (strcmp("diary", s) == 0)
	{
		path_env(env, "XDG_DATA_HOME", ".local/share");
		snprintf(path, MAXPATH, "%s/%s", env, "astro/diary");
	}
	else if (strcmp("ephe", s) == 0)
	{
		snprintf(path, MAXPATH, "%s/%s", ASTRO_DATA_DIR, "ephe");
		if (strlen(path) > 255)
			ERR_EXIT("ERR: ephe path too long");
	}
	else if (strcmp("city-db", s) == 0)
		snprintf(path, MAXPATH, "%s/%s", ASTRO_DATA_DIR, "city-db");
	else
		ERR_EXIT("ERR: path_check string error");
}

void datadir_check(void)
{
	char path[MAXPATH] = {0};
	const char *check[] = { "local_dir", "share_dir", "config_dir", "config_home", "data_home", "charts", "diary" };
	
	for (int i = 0; i < ARR_COUNT(check); ++i)
	{
		path_check(path, check[i]);
		if (access(path, F_OK) == -1)
			if (mkdir(path, 0755) == -1)
				ERR_EXIT("ERR: datadir_check () mkdir");
	}
	
	path_check(path, "ephe");
	if (access(path, F_OK) == -1)
		ERR_EXIT("ERR: no ephe installed");
	path_check(path, "city-db");
	if (access(path, F_OK) == -1)
		ERR_EXIT("ERR: no city-db installed");
}

size_t file_count(const char *path, const int r)
{
	DIR *dir;
	struct dirent *entry;
	size_t count = 0;
	
	if ((dir = opendir(path)) != NULL)
	{
		while ((entry = readdir(dir)) != NULL)
		if (strcmp(entry->d_name, ".") != 0 && strcmp(entry->d_name, "..") != 0)
		{
			char filepath[MAXPATH];
			snprintf(filepath, sizeof(filepath), "%s/%s", path, entry->d_name);
			DIR *subdir = opendir(filepath);
			if (subdir && r)
			{
				closedir(subdir);
				count += file_count(filepath, 1);
			}
			else if (subdir)
				closedir(subdir);
			else
				count++;
		}
		closedir(dir);
	}
	return count;
}

void ftrim(FIELD *field, char *buf)
{
	int len = 0;
	field_info(field, NULL, &len, NULL, NULL, NULL, NULL);
	if (len <= 0)
	{
		buf[0] = '\0';
		return;
	}
	while(len > 0 && buf[len - 1] == ' ')
		--len;
	buf[len] = '\0';
}

static int compare_name(const void *a, const void *b)
{
	const struct fb *ca = a;
	const struct fb *cb = b;
	
	return strcmp(ca->name, cb->name);
}

static size_t name_to_item(char *filepath, struct fb *name, ITEM **item)
{
	struct dirent *entry;
	struct stat st;
	char buf[MAXPATH] = {0};
	DIR *dir = opendir(filepath);
	if (!dir)
		ERR_EXIT("ERR: name_to_item opendir failure");

	size_t count = 0;
	while ((entry = readdir(dir)) != NULL)
	{
		if (strcmp(entry->d_name, ".") != 0 && strcmp(entry->d_name, "..") != 0)
		{
			snprintf(buf, sizeof(buf), "%s/%s", filepath, entry->d_name);
			
			name[count].name = ecalloc(1,MAXBUF);
			name[count].desc = ecalloc(1,MAXBUF);
		
			if (stat(buf, &st) == -1)
				ERR_EXIT("ERR: name_to_item stat");
				
			snprintf(name[count].desc, sizeof(buf), "%s", entry->d_name);
			if (S_ISDIR(st.st_mode))
				snprintf(name[count].name, sizeof(buf), "[%s]", entry->d_name);
			else
				snprintf(name[count].name, sizeof(buf), " %s", entry->d_name);
				
			++count;
		}
	}

	qsort(name, count, sizeof(*name), compare_name);
		
	for (size_t i = 0; i < count; ++i)
		item[i] = new_item(name[i].name, name[i].desc);
	item[count] = NULL;
	
	closedir(dir);
	return count;
}

void back_dir(char *filepath, char *cur_dir)
{
	char *last = strrchr(filepath, '/');
	char name[128] = {0};
	if(last)
		*last = '\0';
	last = strrchr(filepath, '/');
	if(last)
		memcpy(name, last, strlen(last) + 1);
	snprintf(cur_dir, MAXPATH, " %s", name);
}

void popup_input(struct ui *ui, char *path, const char *s0, const char *s1)
{
	curs_set(1);
	int height = 7;
	int width = 30;
	int starty = ui->fb_height - height - 2;
	if (starty < 7)
		starty = (2 + height + ui->fb_height);
	int startx = (COLS - width) -2;
	WINDOW *win = newwin(height, width, starty, startx);
	WINDOW *subwin = derwin(win, height - 2, width - 2, 0, 0);
	
	keypad(win, TRUE);
	
	FIELD *field[2];
	field[0] = new_field(1, 25, 4, 2, 0, 0);
	set_field_back(field[0], COLOR_PAIR (M_COLOR) | A_UNDERLINE);
	field_opts_off(field[0], O_STATIC);
	field_opts_off(field[0], O_AUTOSKIP);
	field[1] = NULL;
	
	FORM *form = new_form(field);
	set_form_win(form, win);
	set_form_sub(form, subwin);
	post_form(form);
	
	box(win, 0, 0);
	int x0 = 1 + (width - 2 - (int)strlen(s0)) / 2;
	int x1 = 1 + (width - 2 - (int)strlen(s1)) / 2;
	mvwaddstr(win, 1, x0, s0);
	mvwaddstr(win, 2, x1, s1);
	
	set_current_field(form, field[0]);
	wrefresh(win);
	pos_form_cursor(form);
	
	bool done = FALSE;
	int ch = 0;
	while(done == FALSE && (ch = wgetch(win)))
	{
		if (paste(win, ch))
			continue;
		switch (ch)
		{
			case '\n':
				form_driver(form, REQ_VALIDATION);
				done = TRUE;
				break;
			case KEY_BACKSPACE:
				form_driver(form, REQ_DEL_PREV);
				break;
			case KEY_LEFT:
				form_driver(form, REQ_LEFT_CHAR);
				break;
			case KEY_RIGHT:
				form_driver(form, REQ_RIGHT_CHAR);
				break;
			case 27:
				if (esc_case(win) == TRUE)
				{
					path[0] = '\0';
					goto cleanup;
				}
				break;
			default:
				form_driver(form, ch);
				break;
		}
		wrefresh(win);
	}
	char *fn = field_buffer(field[0], 0);
	ftrim(field[0], fn);
	memcpy(path, fn, strlen(fn)+1);
	
	cleanup:
	unpost_form(form);
	werase(win);
	wrefresh(win);
	set_form_fields(form, NULL);
	for (size_t j = 0; j < 2; ++j)
		free_field(field[j]);
	free_form(form);
	delwin(subwin);
	delwin(win);
	curs_set(0);
}

static void print_menu_ui(struct ui *ui, const char *ls, bool lp)
{
	mvwhline(ui->fb_win, 0, 0, ' ', ui->fb_width);
	mvwprintw(ui->fb_win, 0, 1, "%s", ui->fb_cur_dir);
	mvwprintw(ui->fb_win, 0, ui->fb_width - 8, ": %s", ls);
	if (lp == TRUE)
		mvwprintw(ui->fb_win, 0, ui->fb_width - 19, "[c]comment ");
	
	mvwhline(ui->fb_win, 1, 1, ACS_HLINE, ui->fb_width - 2);
}

static void rebuild_menu(struct ui *ui, char *path, const char *ls, bool lp)
{
	unpost_menu(ui->fb_menu);
	set_menu_items(ui->fb_menu, NULL);
	for (size_t i = 0; i < ui->fb_c; ++i)
	{
		free_item(ui->fb_item[i]);
		free(ui->name[i].name);
		free(ui->name[i].desc);
	}
	werase(ui->fb_win);
	wnoutrefresh(ui->fb_win);
	
	ui->fb_c = name_to_item(path, ui->name, ui->fb_item);
	if (ui->fb_c == 0)
	{
		back_dir(path, ui->fb_cur_dir);
		ui->fb_restore_idx = ui->fb_saved_idx[--ui->fb_saved_c];
		ui->fb_c = name_to_item(path, ui->name, ui->fb_item);
	}
	
	ui->fb_height = (int)ui->fb_c + ui->fb_header;
	if (ui->fb_c > FB_HEIGHT)
		ui->fb_height = FB_HEIGHT + ui->fb_header;
			
	mvwin(ui->fb_win, ui->fb_sy, ui->fb_sx);
	wresize(ui->fb_win, ui->fb_height, ui->fb_width);
	wresize(ui->fb_subwin, ui->fb_height - ui->fb_header, ui->fb_width - 2);
	
	set_menu_items(ui->fb_menu, ui->fb_item);
	if (ui->fb_restore_idx >= 0 && ui->fb_c > 0)
	{
		int idx = ui->fb_restore_idx;
		if ((size_t)idx >= ui->fb_c)
			idx = ui->fb_c - 1;
			
		ITEM **items = menu_items(ui->fb_menu);
		if (items && items[idx])
			set_current_item(ui->fb_menu, items[idx]);
	}
	ui->fb_restore_idx = -1;
	print_menu_ui(ui, ls, lp);
}

static int save_options(struct ui *ui, char *path, const char *head, const char *ls)
{
	struct stat st;
	ITEM *cur = NULL;
	const char *selected = NULL;
	snprintf(ui->fb_cur_dir, MAXPATH, " %s", head);
	print_menu_ui(ui, ls, FALSE);
	
	bool done = FALSE;
	int ch = 0;
	while (!done && (ch = wgetch(ui->fb_win)))
	{
		if (paste(ui->fb_win, ch))
			continue;
		cur = current_item(ui->fb_menu);
		selected = item_description(cur);
	
		switch(ch)
		{
			case 'j': case KEY_DOWN:
				menu_driver(ui->fb_menu, REQ_DOWN_ITEM);
				break;
			case 'k': case KEY_UP:
				menu_driver(ui->fb_menu, REQ_UP_ITEM);
				break;
			case '\n':
				snprintf(ui->fb_newpath, MAXPATH, "%s/%s", path, selected);
				if (stat(ui->fb_newpath, &st) == 0 && S_ISDIR(st.st_mode))
				{
					if (ui->fb_saved_c >= FB_MAX_DIR)
						break;
	
					ui->fb_saved_idx[ui->fb_saved_c++] = item_index(cur);
					memcpy(path, ui->fb_newpath, strlen(ui->fb_newpath) + 1);
					snprintf(ui->fb_cur_dir, MAXPATH, "/%s", selected);
				}
				ui->fb_selected = xstrdup(selected);
				ui->fb_save = TRUE;
				done = TRUE;
				break;
			case 'l': case KEY_RIGHT:
				snprintf(ui->fb_newpath, MAXPATH, "%s/%s", path, selected);
				if (stat(ui->fb_newpath, &st) == 0 && S_ISDIR(st.st_mode))
				{
					if (ui->fb_saved_c >= FB_MAX_DIR)
						break;
					ui->fb_saved_idx[ui->fb_saved_c++] = item_index(cur);
	
					memcpy(path, ui->fb_newpath, strlen(ui->fb_newpath) + 1);
					snprintf(ui->fb_cur_dir, MAXPATH, " /%s", selected);
					break;
				}
				break;
			case 'h': case KEY_LEFT: 
				if (strcmp(path, ui->fb_base_dir) == 0)
					break;
				back_dir(path, ui->fb_cur_dir);
				ui->fb_restore_idx = ui->fb_saved_idx[--ui->fb_saved_c];
				break;
			case 'm':
			{
				if (ui->fb_saved_c >= FB_MAX_DIR)
					break;
				char mdir[MAXBUF] = {0};
				popup_input(ui, mdir, "- - makedir - -", "input directory name");
				
				if (strlen(mdir) > 0 && mdir[0] != '\0')
				{
					snprintf(ui->fb_newpath, MAXPATH, "%s/%s/", path, mdir);
					if (access(ui->fb_newpath, F_OK) == 0)
						break;
						
					if (mkdir(ui->fb_newpath, 0755) == -1)
						ERR_EXIT("ERR: menu mkdir fail");
				}
				break;
			}
			case 'q': case 27:
				if (ch == 'q' || esc_case(ui->fb_win) == TRUE)
					done = TRUE;
				break;
		}
		if (ch == 'h' || ch == 'l' || ch == KEY_LEFT || ch == KEY_RIGHT || ch == 'm')
			rebuild_menu(ui, path, ls, FALSE);
			
		post_menu(ui->fb_menu);
		doupdate();
	}
	return ui->fb_save;
}

static void save_file_name(struct ui *ui, struct cdata *cdata, char *path)
{
	char fn[MAXBUF];
	char s[MAXBUF];
	snprintf(s, MAXBUF, "?- -save to [%s]- -?", ui->fb_selected);
	popup_input(ui, fn, s, "o- - input name - -o");
	free(ui->fb_selected);
	if (strlen(fn) == 0 || fn[0] == '\0')
		return;
	
	char newpath[MAXPATH] = {0};
	snprintf(newpath, MAXPATH, "%s/%s", path, fn);
	
	if (access(newpath, F_OK) == 0)
	{
		popup_input(ui, fn, "overwrite?", "-o--(y/n)-o:");
		if (strcmp(fn, "y") != 0 && strcmp(fn, "yes") != 0)
			return;
	}
	if (strlen(cdata->city) < 2)
		strncpy(cdata->city, "0", MAXBUF);
	if (strlen(cdata->state) < 2)
		strncpy(cdata->state, "0", MAXBUF);
	if (strlen(cdata->country) < 2)
		strncpy(cdata->country, "0", MAXBUF);

	FILE *ifp = fopen(newpath, "w");
	if (!ifp)
		ERR_EXIT("ERR: save_chart ifp fopen");
		
	const char *sep = "#######";

	fprintf(ifp, "%s,%s,%s,%d,%d,%d,%d,%d,%d,%s,%f,%f,%d,%d\n%s\n",
		cdata->city,
		cdata->state,
		cdata->country,
		cdata->year,
		cdata->mon,
		cdata->mday,
		cdata->hour,
		cdata->min,
		cdata->sec,
		cdata->timezone,
		cdata->dlat,
		cdata->dlon,
		cdata->hsys,
		cdata->gflag,
		sep);
		
	fclose(ifp);
}

void load_chart_data(struct cdata *cdata, char *path)
{
	char buffer[MAXBUF] = {0};
	char field[FMAX][MAXBUF] = {0};
	
	int count = 0;
	
	FILE *fp = fopen(path, "r");
	if (fp == NULL)
		ERR_EXIT("ERR: load_chart_data path fopen");
		
	if (fgets(buffer, MAXBUF, fp) != NULL)
	{
		const char *it = xstrtok(buffer, ",");
				
		while(count < FMAX)
		{
			snprintf(field[count++], MAXBUF, "%s", it);
			it = xstrtok(NULL, ",");
		}
	}
	if (strlen(field[FHSYS]) > 3)
		snprintf(field[FHSYS], MAXBUF, "87");
				
	memcpy(cdata->city, field[FCITY], strlen(field[FCITY]) + 1);
	memcpy(cdata->state, field[FSTATE], strlen(field[FSTATE]) + 1);
	memcpy(cdata->country, field[FCOUNTRY], strlen(field[FCOUNTRY]) + 1);
	memcpy(cdata->chart_path, path, strlen(path) +1);
					
	cdata->year = estrtol(field[FYEAR], 1970);
	cdata->mon = estrtol(field[FMONTH], 1);
	cdata->mday = estrtol(field[FDAY], 1);
	cdata->hour = estrtol(field[FHOUR], 1);
	cdata->min = estrtol(field[FMIN], 1);
	cdata->sec = estrtol(field[FSEC], 0);
	
	set_timezone(field[FTZ]);
	memcpy(cdata->timezone, field[FTZ], strlen(field[FTZ]) + 1);
						
	cdata->dlat = estrtod(field[FLAT], 0.0);
	cdata->dlon = estrtod(field[FLON], 0.0);
						
	cdata->hsys = estrtol(field[FHSYS], 'W');
	
	gregjul(cdata, estrtol(field[CALENDAR], SE_GREG_CAL));

	fclose(fp);
}

void save_comment(struct ui *ui, char *path)
{
	char tmp[MAXPATH];
	if (snprintf(tmp, MAXPATH, "%s.tmp", path) >= MAXPATH)
		ERR_EXIT("ERR: save_comment path");
		
	FILE *in = fopen(path, "r");
	if (!in)
		ERR_EXIT("ERR: save_comment in fopen");
	FILE *out = fopen(tmp, "w");
	if (!out)
		ERR_EXIT("ERR: save_comment out fopen");
	char buffer[MAXBUF];
	for (int i = 0; i < 2; ++i)
	{
		if (fgets(buffer, sizeof buffer, in))
			fputs(buffer, out);
	}
	fputs(ui->pad.buf1, out);
	
	if (rename(tmp, path) != 0)
		ERR_EXIT("ERR: save_comment rename");

	fclose(in);
	fclose(out);
}

static void com_convert(char *path)
{
	FILE *fp = fopen(path, "r+");
	if (!fp)
		return;
	
	int ch, last = EOF;
	
	while ((ch = fgetc(fp)) != EOF)
	{
		if (ch == '\n')
		{
			fclose(fp);
			return;
		}
		last = ch;
	}
	
	if (ch == EOF && last != EOF)
	{
		fseek(fp, 0, SEEK_END);
		fputc('\n', fp);
	}
	rewind(fp);
	
	char buf[MAXBUF];
	
	if (!fgets(buf, sizeof buf, fp))
	{
		fclose(fp);
		return;
	}
	
	long pos = ftell(fp);
	if (!fgets(buf, sizeof buf, fp) || strcmp(buf, "#######\n") != 0)
	{
		fseek(fp, pos, SEEK_SET);
		fputs("#######\n", fp);
	}
	fclose(fp);
}

static void load_options(struct cdata **cdata, struct pxx **pxx, struct ui *ui, double **planet, int **zodiac,
char *path, const char *head, const char *ls, bool lp)
{
	struct stat st;
	ITEM *cur = NULL;
	const char *selected = NULL;
	
	snprintf(ui->fb_cur_dir, MAXPATH, " %s", head);
	print_menu_ui(ui, ls, lp);
	
	bool done = FALSE;
	int ch = 0;
	while (!done && (ch = wgetch(ui->fb_win)))
	{
		if (paste(ui->fb_win, ch))
			continue;
		cur = current_item(ui->fb_menu);
		selected = item_description(cur);
		
		if (snprintf(ui->fb_newpath, MAXPATH, "%s/%s", path, selected) >= MAXPATH)
			ERR_EXIT("ERR: load_chart_data newpath too long");
		com_convert(ui->fb_newpath);
	
		switch(ch)
		{
			case 'j': case KEY_DOWN:
				menu_driver(ui->fb_menu, REQ_DOWN_ITEM);
				break;
			case 'k': case KEY_UP:
				menu_driver(ui->fb_menu, REQ_UP_ITEM);
				break;
			case 'l': case KEY_RIGHT: case '\n':
				if ((int)ui->fb_c == 0)
					break;
	
				if (stat(ui->fb_newpath, &st) == 0 && S_ISDIR(st.st_mode))
				{
					if (ui->fb_saved_c >= FB_MAX_DIR)
						break;
					ui->fb_saved_idx[ui->fb_saved_c++] = item_index(cur);
	
					memcpy(path, ui->fb_newpath, strlen(ui->fb_newpath) + 1);
					snprintf(ui->fb_cur_dir, MAXPATH, " /%s", selected);
					break;
				}
				
				snprintf(cdata[ui->cc]->chart_name, MAXBUF, "%s", selected);
				load_chart_data(cdata[ui->cc], ui->fb_newpath);
				
				done = TRUE;
				break;
			case 'h': case KEY_LEFT:
				if (strcmp(path, ui->fb_base_dir) == 0)
					break;
				back_dir(path, ui->fb_cur_dir);
				ui->fb_restore_idx = ui->fb_saved_idx[--ui->fb_saved_c];
				break;
			case 'd':
			{
				char del[MAXBUF];
				char fn[MAXBUF];
				snprintf(fn, MAXBUF, "delete \"%s\"?", selected);
				popup_input(ui, del, fn, "!!! type \"DELETE\" !!!");
				if (strcmp(del, "DELETE") == 0)
				{
					ui->fb_restore_idx = item_index(cur);
					remove(ui->fb_newpath);
					pad_clear(ui);
					pad_refresh(ui);
				}
				break;
			}
			case 'c':
				if ((lp == TRUE) && (stat(ui->fb_newpath, &st) != 0 || !S_ISDIR(st.st_mode)))
				{
					pad_write(ui);
					save_comment(ui, ui->fb_newpath);
				}
				break;
			case 'q': case 27:
				if (ch == 'q' || esc_case(ui->fb_win) == TRUE)
				{
					done = TRUE;
					ui->fb_cancel = TRUE;
				}
				break;
		}
		if (done == TRUE)
			break;
		if (ch == 'h' || ch == 'l' || ch == '\n' || ch == KEY_LEFT || ch == KEY_RIGHT || ch == 'm' || ch == 'd')
			rebuild_menu(ui, path, ls, lp);
	
		cur = current_item(ui->fb_menu);
		selected = item_description(cur);
		
		if (snprintf(ui->fb_newpath, MAXPATH, "%s/%s", path, selected) >= MAXPATH)
			ERR_EXIT("ERR: load_chart_data newpath too long");
		com_convert(ui->fb_newpath);
	
		if (ch == 'h' || ch == 'l' || ch == 'j' || ch == 'k')
		{
			if (lp == TRUE)
				pad_fill(ui, ui->fb_newpath);
			if ((stat(ui->fb_newpath, &st) != 0 || !S_ISDIR(st.st_mode)))
			{
				snprintf(cdata[ui->cc]->chart_name, MAXBUF, "%s", selected);
				load_chart_data(cdata[ui->cc], ui->fb_newpath);
			}
			wheel_arrange(cdata, pxx, ui, planet, zodiac, 0, "");
			if (ui->pad.pad != NULL)
				pad_refresh(ui);
			print_menu_ui(ui, ls, lp);
		}
		
		unpost_menu(ui->fb_menu);
		post_menu(ui->fb_menu);
		doupdate();
	}
	cdata[ui->cc]->preview = FALSE;
	memset(ui->fb_cur_dir, 0, MAXBUF);
}

void print_fb(struct cdata **cdata, struct pxx **pxx, struct ui *ui, double **planet, int **zodiac,
char *path, const char *head, const char *ls, bool sl, bool lp)
{
	ui->fb_save = 0;
	ui->fb_c = file_count(path, 1) + 1;
	
	ui->name = ecalloc(ui->fb_c, sizeof *ui->name);
	ui->fb_item = ecalloc(ui->fb_c, sizeof *ui->fb_item);
	
	ui->fb_base_dir = ecalloc(1, MAXPATH);
	memcpy(ui->fb_base_dir, path, MAXPATH);
	
	ui->fb_c = name_to_item(path, ui->name, ui->fb_item);
	
	ui->fb_header = 2;
	ui->fb_width = FB_WIDTH;
	ui->fb_height = (int)ui->fb_c + ui->fb_header;
	if (ui->fb_c > FB_HEIGHT)
		ui->fb_height = FB_HEIGHT + ui->fb_header;
	
	ui->fb_sy = 2;
	ui->fb_sx = (COLS - 50);
	ui->fb_save = 0;
	
	ui->fb_win = newwin(ui->fb_height, ui->fb_width, ui->fb_sy, ui->fb_sx);
	ui->fb_subwin = derwin(ui->fb_win, ui->fb_height - ui->fb_header, ui->fb_width - 2, 2, 1);
	ui->fb_menu = new_menu(ui->fb_item);
	
	keypad(ui->fb_win, TRUE);
	wbkgdset(ui->fb_win, COLOR_PAIR(M_COLOR));
	
	menu_opts_off(ui->fb_menu, O_NONCYCLIC);
	menu_opts_off(ui->fb_menu, O_SHOWDESC);
	set_menu_fore(ui->fb_menu, COLOR_PAIR(M_COLOR) | A_REVERSE);
	set_menu_back(ui->fb_menu, COLOR_PAIR(M_COLOR));
	set_menu_win(ui->fb_menu, ui->fb_win);
	set_menu_sub(ui->fb_menu, ui->fb_subwin);
	
	print_menu_ui(ui, ls, lp);

	post_menu(ui->fb_menu);
	wrefresh(ui->fb_win);
	
	if (lp == TRUE)
	{
		init_pad(ui, SMALL_PAD_Y, SMALL_PAD_SCR_H);
		pad_refresh(ui);
		doupdate();
	}

	if (sl == SAVE)
	{
		if (save_options(ui, path, head, ls) == 1)
			save_file_name(ui, cdata[ui->cc], path);
	}
	else
	{
		load_options(cdata, pxx, ui, planet, zodiac, path, head, ls, lp);
		memcpy(path, ui->fb_newpath, strlen(ui->fb_newpath) + 1);
	}
	
	if (lp == TRUE)
	{
		delwin(ui->pad.pad);
		ui->pad.pad = NULL;
	}
	
	unpost_menu(ui->fb_menu);
	free_menu(ui->fb_menu);
	for (size_t i = 0; i < ui->fb_c; ++i)
	{
		free_item(ui->fb_item[i]);
		free(ui->name[i].name);
		free(ui->name[i].desc);
	}
	free(ui->name);
	free(ui->fb_item);
	free(ui->fb_base_dir);
	
	werase(ui->fb_win);
	wrefresh(ui->fb_win);
	delwin(ui->fb_subwin);
	delwin(ui->fb_win);
}

void io_chart(struct cdata **cdata, struct pxx **pxx, struct ui *ui, double **planet, int **zodiac,
const char *ls, bool sl, bool lp)
{
	char path[MAXPATH] = {0};
	path_check(path, "charts");
	
	cp_struct(cdata[CPWHEEL], cdata[ui->cc]);
	print_fb(cdata, pxx, ui, planet, zodiac, path, "/charts", ls, sl, lp);
	if (ui->fb_cancel == TRUE)
	{
		cp_struct(cdata[ui->cc], cdata[CPWHEEL]);
		ui->fb_cancel = FALSE;
	} 
}
