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

#include "swephexp.h"
#include "astro.h"
#include "ui.h"

enum { F_SIGN0, F_SIGN1, F_PL0, F_PL1, F_LR, F_HR, F_ASPECT, F_ORB, F_FIND, F_NULL, F_MAX };

struct find {
	double sd0, su0, sd1, su1;
	bool has_s0, has_s1;
	int p0, p1, r0, r1;
	double orb, a;
	size_t size;
};

static void sign_long(struct ui *ui, char *str, double *d, double *u)
{
	if (strcmp(str, "all") == 0)
	{
		*d = 0.0;
		*u = 360.0;
	}
	else
	{
		for (int i = 0; i < 12; ++i)
		{
			if (strcmp(str, ui->sym.zo_sym[i]) == 0 || strcmp(str, ui->sym.zo_fname[i]) == 0)
			{
				*d = i*30;
				*u = (i+1)*30;
			}
		}
	}
}

static void pl_name(struct ui *ui, char *p)
{
	for (int i = 0; i < 12; ++i)
	{
		if (strcmp(p, ui->sym.pl_name[i]) == 0 || strcmp(p, ui->sym.pl_fname[i]) == 0)
			snprintf(p, strlen(p)+1, "%d", i);
	}
}

struct date {
	int year, mon, mday, hour, min, sec;
};

static void fill_date(struct date *dst, struct cdata *src)
{
	dst->year = src->year;
	dst->mon = src->mon;
	dst->mday = src->mday;
	dst->hour = src->hour;
	dst->min = src->min;
	dst->sec = src->sec;
}

static void fill_cdata(struct cdata *dst, struct date *date)
{
	dst->year = date->year;
	dst->mon = date->mon;
	dst->mday = date->mday;
	dst->hour = date->hour;
	dst->min = date->min;
	dst->sec = date->sec;
}

static void progress_bar(WINDOW *win, struct cdata *cdata, int r0, int r1)
{
	double whole = r1 - r0;
	int part = r1 - cdata->year;
	double percent = (part/whole) * 100;
	
	const char *dance[10] = { "<(^_^)>", "<(^.^<)~", "~(>^.^)>", "~(>^.^<)", "<(0.0)>"};
	
	int rp = 100 - (int)percent;
	
	int star = 0;
	if (rp > 0)
		star = rp / 10;
		
	for(int i = 0; i <= star; ++i)
	{
		srand((unsigned int)part);
		int d = rand() % 5;
		mvwprintw(win, 2, 3, "        ");
		mvwprintw(win, 2, 3, "%s", dance[d]);
		mvwprintw(win, 1, 0, "[");
		mvwprintw(win, 1, i+1, "|");
		mvwprintw(win, 1, 11, "]%d%%", rp);
		wrefresh(win);
	}
}

static void meantosouth(double *xx)
{
	xx[LONG] = (xx[LONG] + 180);
	norm360(&xx[LONG]);
}

static void record_hit(struct cdata *cdata, char ***list, struct date ***date, struct find *find, size_t *c)
{
	if (*c >= find->size)
	{
		find->size *= 2;
		*list = erealloc(*list, find->size * sizeof **list);
		*date = erealloc(*date, find->size * sizeof **date);
	}
	(*list)[*c] = ecalloc(1, 32);
	(*date)[*c] = ecalloc(1, sizeof *(*date)[*c]);
	fill_date((*date)[*c], cdata);
	snprintf((*list)[*c], 32, "%d.%d.%d ", cdata->year, cdata->mon, cdata->mday);
	(*c)++;
}

static size_t find_sign_ingress(WINDOW *win, struct cdata *cdata, struct date ***date, struct find *find, char ***list)
{
	werase(win);
	wrefresh(win);
	
	struct tm temp = {0};
	time_t t = 0;

	cpt(cdata, &temp, &t, IN);
	
	int iflag = SEFLG_SWIEPH;
	double xx[6];
	char serr[AS_MAXCH];
	time_t step = 43200;
	size_t c = 0;
	double last = 0;
	
	bool sn = FALSE;
	if (find->p0 == 10)
	{
		find->p0 = 11;
		sn = TRUE;
	}
		
	long iter = 0;
	for(;;)
	{
		calculate_utc(cdata);
	
		double jd_ut = swe_julday(cdata->utc_year, cdata->utc_mon, 
		cdata->utc_mday, cdata->utc_hour, cdata->gflag);
	
		swe_calc_ut(jd_ut, find->p0, iflag, xx, serr);
		
		if (sn == TRUE)
			meantosouth(xx);
			
		if (cdata->year < find->r0 || cdata->year > find->r1)
			return c;
	
		bool hit = xx[LONG] > find->sd0 && xx[LONG] < find->su0 && (last < find->sd0 || last > find->su0); 
		
		if (hit)
			record_hit(cdata, list, date, find, &c);
		
		t+= step;
		cpt(cdata, &temp, &t, OUT);
		
		if (iter++ % 10000 == 0)
		{
			progress_bar(win, cdata, find->r0, find->r1);
			enanosleep(10);
		}
		last = xx[LONG];
	}
}

static double aspect_error(double delta, double aspect)
{
	double err1 = remainder(delta - aspect, 360.0);
	double err2 = remainder(delta + aspect, 360.0);
	
	return (fabs(err1) <= fabs(err2)) ? err1 : err2;
}

static size_t find_aspect(WINDOW *win, struct cdata *cdata, struct date ***date, struct find *find, char ***list)
{
	werase(win);
	wrefresh(win);
	
	struct tm temp = {0};
	time_t t = 0;

	cpt(cdata, &temp, &t, IN);
	
	int iflag = SEFLG_SWIEPH | SEFLG_SPEED;
	double xx0[6], xx1[6];
	char serr[AS_MAXCH];
	time_t step = 1;
	size_t c = 0;
	
	const double day_sec = 86400.0, max_angle = 3.0, max_step = day_sec, min_step = 1.0;
	
	bool sn0 = FALSE, sn1 = FALSE;
	if (find->p0 == 10)
	{
		find->p0 = 11;
		sn0 = TRUE;
	}
	if (find->p1 == 10)
	{
		find->p1 = 11;
		sn1 = TRUE;
	}
		
	double delta, rate, error, prev_error = 0.0;
	bool in_orb = FALSE, have_prev = FALSE;
	long iter = 0;
	for(;;)
	{
		calculate_utc(cdata);
	
		double jd_ut = swe_julday(cdata->utc_year, cdata->utc_mon, 
		cdata->utc_mday, cdata->utc_hour, cdata->gflag);
	
		swe_calc_ut(jd_ut, find->p0, iflag, xx0, serr);
		swe_calc_ut(jd_ut, find->p1, iflag, xx1, serr);
		
		if (sn0 == TRUE)
			meantosouth(xx0);
		if (sn1 == TRUE)
			meantosouth(xx1);
	
		delta = (xx0[LONG] - xx1[LONG]);
		rate = xx0[LONG_S] - xx1[LONG_S];
		error = aspect_error(delta, find->a);
	
		const double tolerance = (fabs(rate) / day_sec) + 0.05;
		
		if (cdata->year < find->r0 || cdata->year > find->r1)
			return c;
	
		double max_angle_step = max_angle;
		if (find->orb > 0.0)
			max_angle_step = fmin(max_angle, find->orb / 2.0);
			
		double step_sec = max_step;
		if (fabs(rate) > 1e-9)
			step_sec = max_angle_step * day_sec / fabs(rate);
		else
			step_sec = max_step;
		
		if (step_sec > max_step)
			step_sec = max_step;
		if (step_sec < min_step)
			step_sec = min_step;
				
		step = (time_t)llround(step_sec);
		if (step < 1)
			step = 1;
			
		bool p0_in_s0 = find->has_s0 && xx0[LONG] >= find->sd0 && xx0[LONG] < find->su0;
		bool p1_in_s0 = find->has_s0 && xx1[LONG] >= find->sd0 && xx1[LONG] < find->su0;
			
		bool p0_in_s1 = find->has_s1 && xx0[LONG] >= find->sd1 && xx0[LONG] < find->su1;
		bool p1_in_s1 = find->has_s1 && xx1[LONG] >= find->sd1 && xx1[LONG] < find->su1;
		
		bool in;
		
		if (!find->has_s0 && !find->has_s1)
			in = TRUE;
		else if (find->has_s0 && find->has_s1)
			in = (p0_in_s0 && p1_in_s1) || (p0_in_s1 && p1_in_s0);
		else if (find->has_s0)
			in = p0_in_s0 && p1_in_s0;
		else
			in = p0_in_s1 && p1_in_s1;
		
		bool crossing =
		in && have_prev && 
		prev_error * error < 0.0 &&
		fabs(prev_error) + fabs(error) <= max_angle_step;
			
		bool hit = 
		in && fabs(error) <= find->orb + tolerance;
	
		if ((hit || crossing) && !in_orb)
			record_hit(cdata, list, date, find, &c);
		else if (fabs(rate) > 1e-9)
		{
			double correction_sec = (-error / rate) * day_sec;
			if (correction_sec > 0.0 && correction_sec < step)
			{
				step = (time_t)llround(correction_sec);
				if (step < 1)
					step = 1;
			}
		}
		
		in_orb = hit || crossing;
		prev_error = error;
		have_prev = TRUE;
		t+= step;
		cpt(cdata, &temp, &t, OUT);
		
		if (iter++ % 10000 == 0)
		{
			progress_bar(win, cdata, find->r0, find->r1);
			enanosleep(10);
		}
	}
}

static void print_asp_menu(struct cdata **cdata, struct pxx **pxx, struct ui *ui, double **planet, int **zodiac,
WINDOW *win, WINDOW *subwin, struct date **date, char **list, size_t c)
{
	ITEM **item = ecalloc(c+1, sizeof(*item));
	
	for (size_t i = 0; i < c; ++i)
		item[i] = new_item(list[i], NULL);
	item[c] = NULL;
	
	MENU *menu = new_menu(item);	
	
	set_menu_win(menu, win);
	set_menu_sub(menu, subwin);
	
	set_menu_fore(menu, COLOR_PAIR(M_COLOR) | A_REVERSE);
	set_menu_back(menu, COLOR_PAIR(M_COLOR));
	menu_opts_off(menu, O_NONCYCLIC);
	
	post_menu(menu);
	fill_cdata(cdata[ui->cc], date[0]);
	wheel_arrange(cdata, pxx, ui, planet, zodiac, WATER, "find");
	doupdate();
	
	ITEM *s = NULL;
	
	int ch, done = 0, iret = 0, up = 0;
	while(!done && (ch = wgetch(win)))
	{
		switch(ch)
		{
			case 'j': case KEY_DOWN:
				menu_driver(menu, REQ_DOWN_ITEM);
				up = TRUE;
				break;
			case 'k': case KEY_UP:
				menu_driver(menu, REQ_UP_ITEM);
				up = TRUE;
				break;
			case 'q': case 27:
				if (ch == 'q' || esc_case(win) == TRUE)
					done = TRUE;
				break;
		}	
		flushinp();
		enanosleep(10);
		
		if (up)
		{
			s = current_item(menu);
			iret = item_index(s);
			fill_cdata(cdata[ui->cc], date[iret]);
			wheel_arrange(cdata, pxx, ui, planet, zodiac, WATER, "find");
			doupdate();
			up = FALSE;
		}
	}
	unpost_menu(menu);
	set_menu_items(menu, NULL);
	free_menu(menu);
	
	for (size_t i = 0; i < c; ++i)
		free_item(item[i]);
	free(item);
}

static struct field_spec ingress_field[] = {
	{ F_SIGN0,	"sign",		12,	1,	1,	FALSE,	NULL },
	{ F_PL0,	"planet",	12,	4,	1,	FALSE,	NULL },
	{ F_LR,		"lo year",	12,	7,	1,	FALSE,	NULL },
	{ F_HR,		"hi year",	12,	10,	1,	FALSE,	NULL },
	{ F_FIND,	" ",		8,	13,	1,	TRUE,	"[ find ]"}
};

static struct field_spec aspect_field[] = {
	{ F_SIGN0,	"sign",		12,	1,	1,	FALSE,	NULL },
	{ F_SIGN1,	"sign",		12,	4,	1,	FALSE,	NULL },
	{ F_PL0,	"planet",	12,	7,	1,	FALSE,	NULL },
	{ F_PL1,	"planet",	12,	10,	1,	FALSE,	NULL },
	{ F_LR,		"lo year",	12,	13,	1,	FALSE,	NULL },
	{ F_HR,		"hi year",	12,	16,	1,	FALSE,	NULL },
	{ F_ASPECT,	"aspect",	12,	19, 1,	FALSE,	"0" },
	{ F_ORB,	"orb",		12,	22,	1,	FALSE,	"0" },
	{ F_FIND,	" ",		8, 25,	1,	TRUE,	"[ find ]"}
};

FIELD *make_field(const struct field_spec *spec)
{
	FIELD *field = new_field(1, spec->width, spec->row, spec->col, 0, 0);

	if (spec->initial_val)
		set_field_buffer(field, 0, spec->initial_val);
	if (spec->button == TRUE)
	{
		set_field_back(field, COLOR_PAIR(M_COLOR));
		field_opts_off(field, O_EDIT);
	}
	else
	{
		set_field_back(field, COLOR_PAIR(M_COLOR) | A_UNDERLINE);
		field_opts_off(field, O_AUTOSKIP);
	}
	return field;
}

static FIELD *fid(struct field_spec *spec, FIELD **field, size_t count, int id)
{
	for (size_t i = 0; i < count; ++i)
	{
		if (spec[i].id == id)
			return field[i];
	}
	return NULL;
}

static char *fval(struct ui *ui, struct field_spec *spec, struct find *find, FIELD **field, size_t count, int id)
{
	FIELD *f = fid(spec, field, count, id);
	char *val = field_buffer(f, 0);
	if (!val)
		return NULL;
	ftrim(f, val);
	if (id == F_PL0 || id == F_PL1)
		pl_name(ui, val);
	if (id == F_SIGN0)
	{
		find->has_s0 = val[0] != '\0' && strcmp(val, "all") != 0;
		if (find->has_s0)
			sign_long(ui, val, &find->sd0, &find->su0);
	}
	if (id == F_SIGN1)
	{
		find->has_s1 = val[0] != '\0' && strcmp(val, "all") != 0;
		if (find->has_s1)
			sign_long(ui, val, &find->sd1, &find->su1);
	}
	return val;
}

FORM *make_form(WINDOW *win, WINDOW *subwin, struct field_spec *spec, size_t count,  FIELD **field)
{
	for (size_t i = 0; i < count; ++i)
		field[i] = make_field(&spec[i]);
		
	field[count] = NULL;
	
	FORM *form = new_form(field);
	
	set_form_win(form, win);
	set_form_sub(form, subwin);
	return form;
}
		
void aspect_find(struct cdata **cdata, struct pxx **pxx, struct ui *ui, double **planet, int **zodiac)
{
	int ret = item_menu("find", ui->sym.find_name, ui->find, ARR_COUNT(ui->find));
	if (ret == CANCEL)
		return;
		
	struct find *find = ecalloc(1, sizeof *find);
	struct field_spec *spec = NULL;
	size_t count = 0;
	if (ret == FIND_ASPECT)
	{
		spec = aspect_field;
		count = ARR_COUNT(aspect_field);
	}
	else if (ret == FIND_INGRESS)
	{
		spec = ingress_field;
		count = ARR_COUNT(ingress_field);
	}
		
	int width = 16, sy = 3, sx = (COLS - width), height = (ret == FIND_ASPECT) ? 28 : 17;
	
	WINDOW *win = newwin(height, width, sy, sx);
	WINDOW *subwin = derwin(win, height - 2, width - 2, 1, 1);
	FIELD *field[F_MAX];
	
	wbkgdset(win, COLOR_PAIR(M_COLOR));
	keypad(win, TRUE);	
	
	FORM *form = make_form(win, subwin, spec, count, field);
	post_form(form);
	
	for (size_t i = 0; i < count; ++i)
		mvwaddstr(win, spec[i].row, 1, spec[i].label);
	
	box(win, 0, 0);
	
	set_current_field(form, field[0]);
	wrefresh(win);
	pos_form_cursor(form);
	curs_set(1);
	
	find->size = MAXBUF;
	char **list = ecalloc(find->size, sizeof(*list));
	struct date **date = ecalloc(find->size, sizeof(*date));
	
	int done = 0, ch = 0;
	size_t c = 0;
	
	FIELD *find_field = fid(spec, field, count, F_FIND);
	
	while(!done && (ch = wgetch(win)))
	{
		if (paste(win, ch))
			continue;
		switch (ch)
		{
			case '\\': case '[': case ']':
				form_driver(form, REQ_VALIDATION);
				done = 1;
				break;	
			case '\n':
				if (current_field(form) == find_field)
				{
					form_driver(form, REQ_VALIDATION);
					done = 1;
					break;
				}
	
				form_driver(form, REQ_NEXT_FIELD);
				form_driver(form, REQ_END_LINE);
				break;
			case KEY_DOWN:
				form_driver(form, REQ_NEXT_FIELD);
				form_driver(form, REQ_END_LINE);
				break;
			case KEY_UP:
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
			case 27:
				if (esc_case(win) == TRUE)
					goto cleanup;
				break;
			default:
				form_driver(form, ch);
				break;
		}
		
		if (current_field(form) == find_field)
			set_field_back(find_field, COLOR_PAIR (M_COLOR) | A_REVERSE);
		else
			set_field_back(find_field, COLOR_PAIR (M_COLOR));
			
		pos_form_cursor(form);
		box(win, 0, 0);
		wrefresh(win);
	}
	curs_set(0);
	
	cdata[ui->cc]->mon = 1;
	cdata[ui->cc]->mday = 1;
	
	if (ret == FIND_ASPECT)
	{
		fval(ui, spec, find, field, count, F_SIGN0);
		fval(ui, spec, find, field, count, F_SIGN1);
		find->p0 = estrtol(fval(ui, spec, find, field, count, F_PL0), SE_SUN);
		find->p1 = estrtol(fval(ui, spec, find, field, count, F_PL1), SE_MOON);
		find->r0 = estrtol(fval(ui, spec, find, field, count, F_LR), 1970);
		find->r1 = estrtol(fval(ui, spec, find, field, count, F_HR), 1970);
		find->orb = estrtod(fval(ui, spec, find, field, count, F_ORB), 0.0);
		find->a = estrtod(fval(ui, spec, find, field, count, F_ASPECT), 0.0);
		cdata[ui->cc]->year = find->r0;
		
		c = find_aspect(win, cdata[ui->cc], &date, find, &list);
	}
	
	if (ret == FIND_INGRESS)
	{
		fval(ui, spec, find, field, count, F_SIGN0);
		find->p0 = estrtol(fval(ui, spec, find, field, count, F_PL0), SE_SUN);
		find->r0 = estrtol(fval(ui, spec, find, field, count, F_LR), 1970);
		find->r1 = estrtol(fval(ui, spec, find, field, count, F_HR), 1970);
		cdata[ui->cc]->year = find->r0;
	
		c = find_sign_ingress(win, cdata[ui->cc], &date, find, &list);
	}
	
	if (c > 0)
	{
		werase(win);
		print_asp_menu(cdata, pxx, ui, planet, zodiac, win, subwin, date, list, c);
	}
	
	cleanup:
	unpost_form(form);
	set_form_fields(form, NULL);
	for (size_t i = 0; i < count; ++i)
		free_field(field[i]);
	free_form(form);
	
	werase(subwin);
	wrefresh(subwin);
	werase(win);
	wrefresh(win);
	delwin(subwin);
	delwin(win);
	
	for (size_t i = 0; i < c; ++i)
		free(list[i]);
	free(list);
	for (size_t i = 0; i < c; ++i)
		free(date[i]);
	free(find);
	free(date);
}
