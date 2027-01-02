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

#include <math.h>
#include "swephexp.h"
#include "astro.h"
#include "ui.h"

#define PP_PL_MAX 0
#define PP_AN_MAX 1
#define PP_D_MAX 2
#define PP_COUNT 3
#define PP_LOW 4

void zo_color(WINDOW *win, struct ui *ui, int y, int x, int sign)
{
	wattron(win, COLOR_PAIR(ui->sign_elem[sign]));
	mvwaddstr(win, y, x, ui->sym.zo_sym[sign]);
	wattroff(win, COLOR_PAIR(ui->sign_elem[sign]));
}

void degree_color(WINDOW *win, struct cdata *cdata, struct ui *ui, int y, int x, int count, double *planet[])
{
	int sign = (int)planet[count][SIGN];
	int deg = DEGREE;
	int min = MIN;
	
	if (cdata->owf == TWELFTH)
	{
		sign = (int)planet[count][DOD_SIGN];
		deg = DOD_DEGREE;
		min = DOD_MIN;
	}
	if (cdata->owf == ANTISCIA)
	{
		sign = (int)planet[count][ANT_SIGN];
		deg = ANT_DEGREE;
		min = ANT_MIN;
	}
	if (cdata->owf == CANTISCIA)
	{
		sign = (int)planet[count][CANT_SIGN];
		deg = CANT_DEGREE;
		min = CANT_MIN;
	}
	if (sign > 11)
		sign = 11;
	
	wattron(win, COLOR_PAIR(ui->sign_elem[sign]));
	mvwprintw(win, y, x, "%.0f*%02.0f",
	planet[count][deg], planet[count][min]);
	wattroff(win, COLOR_PAIR(ui->sign_elem[sign]));
}

void string_color(WINDOW *win, int y, int x, const char *str, int color)
{
	wattron(win, COLOR_PAIR(color));
	mvwprintw(win, y, x, "%s", str);
	wattroff(win, COLOR_PAIR(color));
}

static void pp_counts(struct cdata *cdata, int *max_count)
{
	if (cdata->owf != FIXED)
	{
		max_count[PP_PL_MAX] = 12;
		max_count[PP_AN_MAX] = 16;
		max_count[PP_D_MAX] = max_count[PP_PL_MAX];
		max_count[PP_COUNT] = (cdata->hsys == 'N' || cdata->owf == TRANSIT) ? 12 : 16;
		max_count[PP_LOW] = 0;

		if (cdata->owf == SYNASTRY || cdata->owf == TWELFTH || 
			cdata->owf == ANTISCIA || cdata->owf == CANTISCIA)
		{
			max_count[PP_D_MAX] = MAX_OW;
			max_count[PP_COUNT] = MAX_OW;
		}
	}
	else
	{
		max_count[PP_COUNT] = MAX_PL;
		max_count[PP_D_MAX] = MAX_PL;
		max_count[PP_PL_MAX] = MAX_PL;
		max_count[PP_LOW] = PLLIM;
	}
}

void planet_pos(WINDOW *win, struct cdata *cdata, struct pxx *pxx, struct ui *ui, double **planet)
{
	const int iter_count = 32;
	const int max_distance = 11;
	const double convergence_thresh = 0.1;
	const double str_base = 3.0;
	const double min_gap = 0.01;
	const double front_edge_buffer = 2.5;
	const double back_edge_buffer = 3.0;

	int max_count[5] = {0};
	pp_counts(cdata, max_count);

	int ld = LONG;
	if (cdata->owf == TWELFTH)
		ld = DOD;
	else if (cdata->owf == ANTISCIA)
		ld = ANT;
	else if (cdata->owf == CANTISCIA)
		ld = CANT;

	double adjusted_pos[MAX_PL] = {0};

	for (int i = max_count[PP_LOW]; i < max_count[PP_COUNT]; ++i)
		adjusted_pos[i] = planet[i][ld];

	int order[MAX_PL];
	int n = 0;

	for (int i = max_count[PP_LOW]; i < max_count[PP_D_MAX]; ++i)
	{
		if (planet[i][DRAWF] == TRUE && n < MAX_PL)
			order[n++] = i;
	}

	for (int i = 1; i < n; ++i)
	{
		int key = order[i];
		int j = i - 1;

		while (j >= 0 && planet[order[j]][ld] > planet[key][ld])
		{
			order[j + 1] = order[j];
			--j;
		}
		order[j + 1] = key;
	}
	
	int hf[12] = {0};
	int hb[12] = {0};
	
	for (int k = 0; k < n; ++k)
	{ // detect if planets are in both buffers
		int i = order[k];
		double pos = fmod(planet[i][ld], 360.0);
		if (pos < 0.0)
			pos += 360.0;
		int sign = (int)(pos / 30.0);
		double in_sign = pos - sign * 30.0;
		if (in_sign <= front_edge_buffer)
			hf[sign] = 1;
		if (30.0 - in_sign <= back_edge_buffer)
			hb[sign] = 1;
	}

	double old_pos[MAX_PL];
	double proposed[MAX_PL];

	for (int iter = 0; iter < iter_count && n > 1; ++iter)
	{
		double max_change = 0.0;

		for (int k = 0; k < n; ++k)
		{
			double p = adjusted_pos[order[k]];

			if (k > 0)
			{
				while (p < old_pos[k - 1])
					p += 360.0;
			}

			old_pos[k] = p;
		}

		for (int k = 0; k < n; ++k)
		{
			double offset = 0.0;

			for (int m = 0; m < n; ++m)
			{
				if (m != k)
				{
					double signed_distance = old_pos[m] - old_pos[k];

					while (signed_distance > 180.0)
						signed_distance -= 360.0;
					while (signed_distance < -180.0)
						signed_distance += 360.0;

					double angle_distance = fabs(signed_distance);

					if (angle_distance < max_distance)
					{
						double strength = (max_distance - angle_distance) / max_distance;
						int place = (signed_distance > 0.0) ? -1 : 1;

						offset += str_base * strength * place;
					}
				}
			}
			proposed[k] = old_pos[k] + offset;
		}

		for (int k = 0; k < n; ++k)
		{
			int prev = (k + n - 1) % n;
			int next = (k + 1) % n;

			double lower = old_pos[prev] + min_gap;
			double upper = old_pos[next] - min_gap;

			if (k == 0)
				lower -= 360.0;
			if (k == n - 1)
				upper += 360.0;

			double p = proposed[k];
			while (p - old_pos[k] > 180.0)
				p -= 360.0;
			while (p - old_pos[k] < -180.0)
				p += 360.0;
				
			double original = planet[order[k]][ld];
			while (original - old_pos[k] > 180.0)
				original -= 360.0;
			while (original - old_pos[k] < -180.0)
				original += 360.0;
			
			double sign_start = floor(original / 30.0) * 30.0;
			double sign_end = sign_start + 30.0;
			int sign = (int)(floor(original / 30.0)) % 12;
			if (sign < 0)
				sign += 12;
			
			int both_edges = hf[sign] && hb[sign];
			if (original - sign_start <= front_edge_buffer)
			{
				double target = sign_start + front_edge_buffer;
				
				if (p < target && target >= lower && target <= upper)
					p = target;
			}
			else if (!both_edges && sign_end - original <= back_edge_buffer)
			{
				double target = sign_end - back_edge_buffer;
				
				if (p > target && target >= lower && target <= upper)
					p = target;
			}

			if (lower > upper)
				p = old_pos[k];
			else
			{
				if (p < lower)
					p = lower;
				if (p > upper)
					p = upper;
			}

			double change = fabs(p - old_pos[k]);
			if (change > max_change)
				max_change = change;

			adjusted_pos[order[k]] = p;
		}

		if (max_change < convergence_thresh)
			break;
	}

	for (int k = 0; k < n; ++k)
		norm360(&adjusted_pos[order[k]]);

	const char **symbol = ui->sym.pl_sym;

	for (int i = max_count[PP_LOW]; i < max_count[PP_COUNT]; ++i)
	{
		int radius = (i >= max_count[PP_PL_MAX]) ? ui->ar : ui->pr;

		if (cdata->owf == SYNASTRY || cdata->owf == TWELFTH ||
			cdata->owf == ANTISCIA || cdata->owf == CANTISCIA)
			radius = ui->pr;

		double anchor = pxx->dasc[LONG];

		if (cdata->hsys == 'W')
			anchor = floor(cdata->sign_cusp[0] / 30.0) * 30.0;
		if (cdata->hsys == 'N' || cdata->owf > SYNASTRY)
			anchor = cdata->cusp[0];
		if (cdata->owf >= TRANSIT)
			anchor = cdata->t_cusp;

		double zo_pos_radian = (adjusted_pos[i] - anchor) * M_PI / 180.0;
		double cos_rad = cos(zo_pos_radian);
		double sin_rad = sin(zo_pos_radian);

		int sym_len = (int)strlen(symbol[i]);

		int pl_x = (ui->cx - (int)lround(radius * cos_rad)) - sym_len / 2;
		int deg_x = ui->cx - (int)lround(radius * cos_rad);
		int y = ui->cy + (int)lround(radius * sin_rad * 0.5);

		int x_in = ui->cx - (int)lround(ui->ir * cos_rad);
		int y_in = ui->cy + (int)lround(ui->ir * sin_rad * 0.5);

		planet[i][PL_X] = x_in;
		planet[i][PL_Y] = y_in;

		if (planet[i][DRAWF] == TRUE)
		{
			if (y < 0)
				y = 1;
			if (y >= LINES-1)
				y = LINES-2;

			degree_color(win, cdata, ui, y+1, deg_x-2, i, planet);
			mvwaddstr(win, y, pl_x, symbol[i]);

			if (cdata->owf <= SYNASTRY)
			{
				if (planet[i][RETRO] > 0 && i != SE_TRUE_NODE)
					string_color(win, y, pl_x-1, "r", FIRE);

				if ((int)planet[i][STATION] == STATION_R)
					string_color(win, y, pl_x-2, "sr", EARTH);
				else if ((int)planet[i][STATION] == STATION_D)
					string_color(win, y, pl_x-2, "sd", EARTH);
			}
		}
	}
}

static void zo_pos(WINDOW *win, struct cdata *cdata, struct pxx *pxx, struct ui *ui)
{
	int asc_sign = (int)pxx->dasc[SIGN];
	for (int i = ARI; i < ZMAX; ++i)
	{
		int sign = ((i + asc_sign) % 12);

		double rad = (cdata->sign_cusp[i] + 15 - cdata->anchor) * M_PI / 180.0;
		
		int x = ui->cx - (int)lround(ui->zr * cos(rad));
		int y = ui->cy + (int)lround(ui->zr * sin(rad) * 0.5);
		
		if (x > ui->cx)
			x-=2;
		if (y > ui->cy)
			y-=1;
			
		zo_color(win, ui, y, x, sign);
	}
}

static void draw_circle(WINDOW *win, struct cdata *cdata, struct ui *ui, int radius, chtype ch, bool f)
{
	const double pi = acos(-1.0);
	int steps = radius * 6;
	if (steps < 180)
		steps = 180;

	for (int i = 0; i < steps; i++)
	{
		double deg = 360.0 * i / steps;
		double rad = deg * pi / 180.0;
		
		int x = ui->cx - (int)lround(radius * cos(rad));
		int y = ui->cy + (int)lround(radius * sin(rad) * 0.5);
		
		double longitude = deg + cdata->anchor;
		norm360(&longitude);
			
		int sign = (int)(longitude / 30);
		if (sign > 11)
			sign = 11;
		
		if (f)
		{
			wattron(win, COLOR_PAIR(ui->sign_elem[sign]));
			mvwaddch(win, y, x, ch);
			wattroff(win, COLOR_PAIR(ui->sign_elem[sign]));
		}
		else
			mvwaddch(win, y, x, ch);
	}
}

struct house_deg {
	int sign;
	int deg;
	int min;
	int y;
	int x;
};

static void draw_line(WINDOW *win, struct cdata *cdata, struct ui *ui,
double *cusp, chtype ch, int edge, int half, struct house_deg **hd, bool f)
{
	for (int i = ARI; i < ZMAX; ++i)
	{
		double rad = (cusp[i] - cdata->anchor) * M_PI / 180.0;
		
		int edge_x = ui->cx - (int)lround(edge * cos(rad));
		int edge_y = ui->cy + (int)lround(edge * sin(rad) * 0.5);
		
		int half_x = ui->cx - (int)lround(half * cos(rad));
		int half_y = ui->cy + (int)lround(half * sin(rad) * 0.5);
		
		int dx = edge_x - half_x;
		int dy = edge_y - half_y;
		
		int distance = (int)lround(sqrt((double)(dx * dx + dy * dy)));
		if (distance == 0)
			distance = 1;
		
		for(int j = 0; j <= distance; j++)
		{
			double t = (double) j / distance;
			int x = (int)lround(half_x + dx * t);
			int y = (int)lround(half_y + dy * t);
			mvwaddch(win, y, x, ch);
			
			if (j == 1 && f == TRUE)
			{
				hd[i]->sign = (int)cdata->cusp[i] / 30;
				hd[i]->deg = (int)cdata->cusp[i] % 30;
				hd[i]->min = (int)((cdata->cusp[i] - (int)cdata->cusp[i]) * 60);
				hd[i]->y = y;
				hd[i]->x = x-2;
			}
		}
	}
}	

static void draw_hd(WINDOW *win, struct cdata *cdata, struct ui *ui, struct house_deg **hd)
{
	for (int i = ARI; i < ZMAX; ++i)
	{
		if (cdata->hsys == 'M')
		{
			wattron(win, COLOR_PAIR(ui->sign_elem[hd[i]->sign]));
			mvwprintw(win, hd[i]->y, hd[i]->x, "%d*%02d", hd[i]->deg, hd[i]->min);
			wattroff(win, COLOR_PAIR(ui->sign_elem[hd[i]->sign]));
		}
		else if (i != 0 && i != 3 && i != 6 && i != 9)
		{
			wattron(win, COLOR_PAIR(ui->sign_elem[hd[i]->sign]));
			mvwprintw(win, hd[i]->y, hd[i]->x, "%d*%02d", hd[i]->deg, hd[i]->min);
			wattroff(win, COLOR_PAIR(ui->sign_elem[hd[i]->sign]));
		}
	}
}

static void draw_aspect_line(WINDOW *win, int y0, int x0, int y1, int x1, chtype ch)
{
	int dx = abs(x1 - x0);
	int sx = (x0 < x1) ? 1 : -1;
	int dy = -abs(y1 - y0);
	int sy = (y0 < y1) ? 1 : -1;
	int err = dx + dy;
	
	for (;;) 
	{
		mvwaddch(win, y0, x0, ch);
		
		if (x0 == x1 && y0 == y1)
			break;
		
		int e2 = 2 * err;
		
		if (e2 >= dy)
		{
			err += dy;
			x0 += sx;
		}
		if (e2 <= dx)
		{
			err += dx;
			y0 += sy;
		}
	}
}

static chtype line_char(int y0, int x0, int y1, int x1)
{
	int dx = abs(x1 - x0);
	int dy = abs(y1 - y0);
	
	if (dx > dy * 2)
		return '`';
	if (dy > dx * 2)
		return '`';
	if ((x1 - x0) * (y1 - y0) < 0)
		return '.';
		
	return '.';
}

static void draw_aspect(WINDOW *win, struct cdata *cdata, double **planet)
{
	const double sextile = 60.0;
	const double square = 90.0;
	const double trine = 120.0;
	const double opposition = 180.0;
	
	const double aspects[4] = { sextile, square, trine, opposition };
	const int aspect_color[4] = { EARTH, FIRE, WATER, FIRE };
	
	for (int i = 0; i <= SE_PLUTO; ++i)
	{
		for (int j = i+1; j <= SE_PLUTO; ++j)
		{
			double diff = fmod(fabs(planet[i][LONG] - planet[j][LONG]), 360);
			if (diff > 180)
				diff = 360.0 - diff;
			double house_diff = fabs(planet[i][DEGREE] - planet[j][DEGREE]);
			
			chtype ch = line_char((int)planet[i][PL_Y], (int)planet[i][PL_X],
				(int)planet[j][PL_Y], (int)planet[j][PL_X]);
				
			if ((planet[i][LONG_S] > planet[j][LONG_S] && planet[i][DEGREE] <= planet[j][DEGREE]) ||
			(planet[j][LONG_S] > planet[i][LONG_S] && planet[j][DEGREE] <= planet[i][DEGREE]))
				ch = '+';
			
			for (int c = 0; c < 4; ++c)
			{
				if (fabs(diff - aspects[c]) <= 7.0 && house_diff <= 7)
				{
					wattron(win, COLOR_PAIR(aspect_color[c]));
					draw_aspect_line(win, (int)planet[i][PL_Y], (int)planet[i][PL_X],
						(int)planet[j][PL_Y], (int)planet[j][PL_X], ch);
					wattroff(win, COLOR_PAIR(aspect_color[c]));
				}
			}

		}
		if (cdata->owf < TRANSIT)
			mvwaddch(win, (int)planet[i][PL_Y], (int)planet[i][PL_X], '+');
	}
}

void draw_chart(WINDOW *win, struct cdata *cdata, struct pxx *pxx, struct ui *ui, double **planet)
{
	curs_set(0);
	werase(win);

	draw_circle(win, cdata, ui, ui->or, '`', TRUE);
	draw_circle(win, cdata, ui, ui->radius, '`', TRUE);
	draw_circle(win, cdata, ui, ui->ir, '`', FALSE);
	
	struct house_deg **hd = ecalloc(ZMAX, sizeof(*hd));
	for (int i = 0; i < ZMAX; ++i)
		hd[i] = ecalloc(1, sizeof(*hd[i]));
		
	draw_line(win, cdata, ui, cdata->cusp, '.', ui->hr, ui->hr/2, hd, TRUE);
	
	zo_pos(win, cdata, pxx, ui);
	draw_line(win, cdata, ui, cdata->sign_cusp, '.', ui->or, ui->zr-2, hd, FALSE);
	
	planet_pos(win, cdata, pxx, ui, planet);
	
	if (!ui->aspect_trig)
		draw_aspect(win, cdata, planet);
	
	if (cdata->hsys != 'W' && cdata->hsys != 'N')
		draw_hd(win, cdata, ui, hd);
	
	// status bar
	const int bar_end = 20;
	mvwhline(win, 1, ui->win_w - bar_end, '-', COLS);
	mvwvline(win, 0, ui->win_w - bar_end, ':', 1);
	
	mvwprintw(win, 0, ui->win_w - (bar_end - 2), "%d :", ui->cc);
	
	if (cdata->dt == TRUE)
		string_color(win, 0, ui->win_w - (bar_end + 2), "d", WATER);
	if (cdata->gtog == TRUE)
		string_color(win, 0, ui->win_w - (bar_end + 4), "g", EARTH);
		
	for (int i = 0; i < ZMAX; ++i)
		free(hd[i]);
	free(hd);
}
