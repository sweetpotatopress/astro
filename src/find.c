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
#include <time.h>
#include "swephexp.h"
#include "astro.h"
#include "ui.h"

#define F_SIGN 0
#define F_PL0 1
#define F_PL1 2
#define F_LR 3
#define F_HR 4
#define F_ASPECT 5
#define F_ORB 6
#define F_FIND 7
#define F_NULL 8
#define F_MAX F_NULL+1

static void sign_long(struct ui *ui, char *str, int *du)
{
	if (strcmp(str, "all") == 0)
	{
		du[0] = 0.0;
		du[1] = 360.0;
	}
	else
	{
		for (int i = 0; i < 12; ++i)
		{
			if (strcmp(str, ui->sym.zo_sym[i]) == 0 || strcmp(str, ui->sym.zo_fname[i]) == 0)
			{
				du[0] = i*30;
				du[1] = (i+1)*30;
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
	int year;
	int mon;
	int mday;
	int hour;
	int min;
	int sec;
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
	double part = r1 - cdata->year;
	double percent = (part/whole) * 100;
	
	char *dance[10] = { "<(^_^)>", "<(^.^<)~", "~(>^.^)>", "~(>^.^<)", "<(0.0)>"};
	
	int rp = 100 - percent;
	
	int star = 0;
	if (rp > 0)
		star = rp / 10;
		
	for(int i = 0; i <= star; ++i)
	{
		srand(part);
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

static double wrap180(double angle)
{
	angle = fmod(angle + 180, 360.0);
	if (angle < 0.0)
		angle += 360;
	return angle - 180.0;
}

static double aspect_error(double delta, double aspect)
{
	double err1 = wrap180(delta - aspect);
	double err2 = wrap180(delta + aspect);
	
	return (fabs(err1) <= fabs(err2)) ? err1 : err2;
}

static int find_sign_entry(WINDOW *win, struct cdata *cdata, struct date **date, double d, double u, int p0, int r0, int r1, char **list)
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
	int c = 0;
	double last = 0;
	
	bool sn = FALSE;
	if (p0 == 10)
	{
		p0 = 11;
		sn = TRUE;
	}
		
	long iter = 0;
	for(;;)
	{
		calculate_utc(cdata);
	
		double jd_ut = swe_julday(cdata->utc_year, cdata->utc_mon, 
		cdata->utc_mday, cdata->utc_hour, cdata->gflag);
	
		swe_calc_ut(jd_ut, p0, iflag, xx, serr);
		
		if (sn == TRUE)
			meantosouth(xx);
			
		if (cdata->year < r0 || cdata->year > r1)
			return c;
	
		bool hit = xx[LONG] > d && xx[LONG] < u && (last < d || last > u); 
		
		if (hit)
		{
			if (c >= MAXBUF)
				return c;
				
			list[c] = ecalloc(1, MAXBUF);
			date[c] = ecalloc(1, sizeof(*date[c]));
			fill_date(date[c], cdata);
			snprintf(list[c], MAXBUF, "%d.%d.%d ", cdata->year, cdata->mon, cdata->mday);
			c++;
		}
		
		t+= step;
		cpt(cdata, &temp, &t, OUT);
		
		if (iter++ % 10000 == 0)
		{
			progress_bar(win, cdata, r0, r1);
			enanosleep(10);
		}
		last = xx[LONG];
	}
}

static int find_aspect(WINDOW *win, struct cdata *cdata, struct date **date,
double d, double u, int p0, int p1, int r0, int r1, double orb, double a, char **list)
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
	int c = 0;
	
	const double day_sec = 86400.0, max_angle = 0.5, max_step = day_sec, min_step = 1.0;
	
	bool sn0 = FALSE, sn1 = FALSE;
	if (p0 == 10)
	{
		p0 = 11;
		sn0 = TRUE;
	}
	if (p1 == 10)
	{
		p1 = 11;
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
	
		swe_calc_ut(jd_ut, p0, iflag, xx0, serr);
		swe_calc_ut(jd_ut, p1, iflag, xx1, serr);
		
		if (sn0 == TRUE)
			meantosouth(xx0);
		if (sn1 == TRUE)
			meantosouth(xx1);
	
		delta = (xx0[LONG] - xx1[LONG]);
		rate = xx0[LONG_S] - xx1[LONG_S];
		error = aspect_error(delta, a);
	
		const double tolerance = (fabs(rate) / day_sec) + 0.05;
		
		if (cdata->year < r0 || cdata->year > r1)
			return c;
	
		double max_angle_step = max_angle;
		if (orb > 0.0)
			max_angle_step = fmin(max_angle, orb / 2.0);
			
		double step_sec;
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
			
		bool in_sign =
		xx0[LONG] > d && xx0[LONG] < u &&
		xx1[LONG] > d && xx1[LONG] < u;
	
		bool crossing =
		in_sign && have_prev && 
		prev_error * error < 0.0 &&
		fabs(prev_error) + fabs(error) <= max_angle_step;
			
		bool hit = 
		in_sign && fabs(error) <= orb + tolerance;
	
		if ((hit || crossing) && !in_orb)
		{
			if (c >= MAXBUF)
				return c;
				
			list[c] = ecalloc(1, MAXBUF);
			date[c] = ecalloc(1, sizeof(*date[c]));
			fill_date(date[c], cdata);
			snprintf(list[c], MAXBUF, "%d.%d.%d ", cdata->year, cdata->mon, cdata->mday);
			c++;
		}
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
			progress_bar(win, cdata, r0, r1);
			enanosleep(10);
		}
	}
	return -1;
}

static void print_asp_menu(struct cdata **cdata, struct pxx **pxx, struct ui *ui, double **planet, int **zodiac,
WINDOW *win, WINDOW *subwin, struct date **date, char **list, int c)
{
	ITEM **item = ecalloc(c+1, sizeof(*item));
	
	for (int i = 0; i < c; ++i)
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
	
	for (int i = 0; i < c; ++i)
		free_item(item[i]);
	free(item);
}

struct field_spec {
	int id;
	const char *label;
	int width;
	int row;
	bool is_int;
	int min;
	int max;
	const char *initial_val;
};

static struct field_spec entry_field[] = {
	{ F_SIGN,	"sign",		12,	1,	FALSE,	0,	0,	NULL },
	{ F_PL0,	"planet",	12,	4,	FALSE,	0,	0,	NULL },
	{ F_LR,		"lo year",	12,	7,	TRUE,	MIN_YEAR,	MAX_YEAR,	NULL },
	{ F_HR,		"hi year",	12,	10,	TRUE,	MIN_YEAR,	MAX_YEAR,	NULL },
	{ F_FIND,	" ",		8,	13,	FALSE,	0,	0,	"[ find ]"}
};

static struct field_spec aspect_field[] = {
	{ F_SIGN,	"sign",		12,	1, FALSE,	0,	0,	NULL },
	{ F_PL0,	"planet",	12,	4,	FALSE,	0,	0,	NULL },
	{ F_PL1,	"planet",	12,	7, FALSE,	0,	0,	NULL },
	{ F_LR,		"lo year",	12,	10, TRUE,	MIN_YEAR,	MAX_YEAR,	NULL },
	{ F_HR,		"hi year",	12,	13,	TRUE,	MIN_YEAR,	MAX_YEAR,	NULL },
	{ F_ASPECT,	"aspect",	12,	16, TRUE,	0,	180,	"0" },
	{ F_ORB,	"orb",		12,	19,	TRUE,	0,	180,	"0" },
	{ F_FIND,	" ",		8, 22,	FALSE,	0,	0,	"[ find ]"}
};

static FIELD *make_field(const struct field_spec *spec)
{
	FIELD *field = new_field(1, spec->width, spec->row, 1, 0, 0);

	if (spec->initial_val)
		set_field_buffer(field, 0, spec->initial_val);
	if (spec->id == F_FIND)
	{
		set_field_back(field, COLOR_PAIR(M_COLOR));
		field_opts_off(field, O_EDIT);
	}
	else
	{
		set_field_back(field, COLOR_PAIR(M_COLOR) | A_UNDERLINE);
		field_opts_off(field, O_STATIC | O_AUTOSKIP);
		if (spec->is_int)
			set_field_type(field, TYPE_INTEGER, 0, spec->min, spec->max);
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

static char *fval(struct field_spec *spec, FIELD **field, size_t count, int id)
{
	FIELD *f = fid(spec, field, count, id);
	char *val = field_buffer(f, 0);
	ftrim(f, val);
	return val;
}

static FORM *make_form(WINDOW *win, WINDOW *subwin,
struct field_spec *spec, size_t count,  FIELD *field[F_MAX])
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
		
	struct field_spec *spec = NULL;
	size_t count = 0;
	if (ret == FIND_ASPECT)
	{
		spec = aspect_field;
		count = ARR_COUNT(aspect_field);
	}
	else if (ret == FIND_ENTRY)
	{
		spec = entry_field;
		count = ARR_COUNT(entry_field);
	}
		
	int width = 16, sy = 3, sx = (COLS - width), height = (ret == FIND_ASPECT) ? 26 : 17;
	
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
	
	char **list = ecalloc(MAXBUF, sizeof(*list));
	struct date **date = ecalloc(MAXBUF, sizeof(*date));
	
	int done = 0, ch = 0, c = 0;
	
	FIELD *find_field = fid(spec, field, count, F_FIND);
	
	while(!done && (ch = wgetch(win)))
	{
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
	
	char *sign, *p0, *p1, *r0, *r1, *a, *orb;
	int du[2] = {0};
	
	if (ret == FIND_ASPECT)
	{
		sign = fval(spec, field, count, F_SIGN);
		p0 = fval(spec, field, count, F_PL0);
		p1 = fval(spec, field, count, F_PL1);
		r0 = fval(spec, field, count, F_LR);
		r1 = fval(spec, field, count, F_HR);
		a = fval(spec, field, count, F_ASPECT);
		orb = fval(spec, field, count, F_ORB);
		
		sign_long(ui, sign, du);
		pl_name(ui, p0);
		pl_name(ui, p1);
		cdata[ui->cc]->year = estrtol(r0, 1970);
		
		c = find_aspect(win, cdata[ui->cc], date, du[0], du[1], 
		estrtol(p0, SE_SUN), estrtol(p1, SE_MOON), estrtol(r0, 1970),
		estrtol(r1, 1970), estrtod(orb, 1.0), estrtod(a, 0.0), list);
	}
	
	if (ret == FIND_ENTRY)
	{
		sign = fval(spec, field, count, F_SIGN);
		p0 = fval(spec, field, count, F_PL0);
		r0 = fval(spec, field, count, F_LR);
		r1 = fval(spec, field, count, F_HR);
		
		sign_long(ui, sign, du);
		pl_name(ui, p0);
		cdata[ui->cc]->year = estrtol(r0, 1970);
		
		c = find_sign_entry(win, cdata[ui->cc], date, du[0], du[1],
		estrtol(p0, SE_SUN), estrtol(r0, 1970), estrtol(r1, 1970), list);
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
	
	for (int i = 0; i < c; ++i)
		free(list[i]);
	free(list);
	for (int i = 0; i < c; ++i)
		free(date[i]);
	free(date);
}
